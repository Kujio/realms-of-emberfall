// Phase 34: PROXY protocol headers (v1 and v2) and the UDP relay sessions built on them.
#include <catch2/catch_test_macros.hpp>

#include <array>
#include <cstdint>
#include <random>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "net/proxy_protocol.hpp"

using namespace ef::net;

namespace {

std::vector<std::uint8_t> bytes(std::string_view s) { return {s.begin(), s.end()}; }

std::vector<std::uint8_t> v2(std::uint8_t ver_cmd, std::uint8_t fam, const std::vector<std::uint8_t>& block) {
  std::vector<std::uint8_t> out = {0x0D, 0x0A, 0x0D, 0x0A, 0x00, 0x0D, 0x0A, 0x51, 0x55, 0x49, 0x54, 0x0A, ver_cmd, fam,
                                   static_cast<std::uint8_t>(block.size() >> 8), static_cast<std::uint8_t>(block.size() & 0xFF)};
  out.insert(out.end(), block.begin(), block.end());
  return out;
}

ProxyParse parse(const std::vector<std::uint8_t>& d, ProxyHeader& h, std::size_t& n) { return parse_proxy_header(d, h, n); }

}  // namespace

TEST_CASE("PROXY v1 headers: addresses, UNKNOWN, and what is refused", "[net][proxy]") {
  ProxyHeader h;
  std::size_t n = 0;
  const std::string line = "PROXY TCP4 203.0.113.7 10.0.0.1 51234 7779\r\n";
  auto d = bytes(line + "\x16\x03\x01 tls follows");
  REQUIRE(parse(d, h, n) == ProxyParse::Ok);
  CHECK(n == line.size());  // the TLS bytes after it are left alone
  CHECK(h.has_address);
  CHECK(h.source_ip == "203.0.113.7");
  CHECK(h.source_port == 51234);
  CHECK(h.version == 1);

  // nginx says TCP4 even for UDP; UDP4/UDP6 are accepted too, and IPv6 comes out canonical.
  REQUIRE(parse(bytes("PROXY TCP6 2001:DB8:0:0::1 ::1 1 2\r\n"), h, n) == ProxyParse::Ok);
  CHECK(h.source_ip == "2001:db8::1");
  REQUIRE(parse(bytes("PROXY UDP4 198.51.100.2 10.0.0.1 9 7777\r\n"), h, n) == ProxyParse::Ok);
  CHECK(h.source_ip == "198.51.100.2");

  // UNKNOWN: the relay vouches for nothing.
  REQUIRE(parse(bytes("PROXY UNKNOWN\r\n"), h, n) == ProxyParse::Ok);
  CHECK_FALSE(h.has_address);
  CHECK(n == 15);
  REQUIRE(parse(bytes("PROXY UNKNOWN whatever follows\r\n"), h, n) == ProxyParse::Ok);
  CHECK_FALSE(h.has_address);

  for (const char* bad : {"PROXY TCP4 203.0.113.7 10.0.0.1 51234\r\n",          // a field missing
                          "PROXY TCP4 203.0.113.7  10.0.0.1 1 2\r\n",            // two spaces
                          "PROXY TCP4 2001:db8::1 10.0.0.1 1 2\r\n",             // v6 address in a TCP4 line
                          "PROXY TCP6 203.0.113.7 ::1 1 2\r\n",                  // and the reverse
                          "PROXY TCP4 203.0.113.700 10.0.0.1 1 2\r\n",           // not an address
                          "PROXY TCP4 203.0.113.7 10.0.0.1 65536 2\r\n",         // port out of range
                          "PROXY TCP4 203.0.113.7 10.0.0.1 080 2\r\n",           // leading zero
                          "PROXY TCP4 203.0.113.7 10.0.0.1 -1 2\r\n",            // sign
                          "PROXY tcp4 203.0.113.7 10.0.0.1 1 2\r\n",             // case matters
                          "PROXY SCTP 203.0.113.7 10.0.0.1 1 2\r\n",             // unknown protocol
                          "PROXY TCP4 203.0.113.7 10.0.0.1 1 2\r\r",             // CR not followed by LF
                          "PROXY TCP4 203.0.113.7\t10.0.0.1 1 2\r\n",            // a tab
                          "PROXX TCP4 203.0.113.7 10.0.0.1 1 2\r\n",             // wrong word
                          "GET / HTTP/1.1\r\n"}) {
    INFO(bad);
    CHECK(parse(bytes(bad), h, n) == ProxyParse::Invalid);
  }
  // Longer than the spec's 107 bytes (the CRLF ending at byte 108) is refused; at 107 it is accepted.
  std::string at_limit = "PROXY UNKNOWN ";
  at_limit += std::string(107 - at_limit.size() - 2, 'x') + "\r\n";
  REQUIRE(at_limit.size() == 107);
  CHECK(parse(bytes(at_limit), h, n) == ProxyParse::Ok);
  std::string over = "PROXY UNKNOWN ";
  over += std::string(108 - over.size() - 2, 'x') + "\r\n";
  CHECK(parse(bytes(over), h, n) == ProxyParse::Invalid);
  CHECK(parse(bytes("PROXY UNKNOWN " + std::string(200, 'x')), h, n) == ProxyParse::Invalid);  // no CRLF in sight
}

TEST_CASE("PROXY headers read in pieces never ask for bytes past the header", "[net][proxy]") {
  const std::string tls_after = "\x16\x03\x01";
  for (const std::vector<std::uint8_t>& header :
       {bytes("PROXY TCP4 203.0.113.7 10.0.0.1 51234 7779\r\n"), bytes("PROXY UNKNOWN\r\n"),
        v2(0x21, 0x11, {203, 0, 113, 7, 10, 0, 0, 1, 0xC8, 0x22, 0x1E, 0x63}), v2(0x20, 0x00, {})}) {
    std::vector<std::uint8_t> stream = header;
    stream.insert(stream.end(), tls_after.begin(), tls_after.end());
    // Read as a non-blocking socket would: only as many bytes as the parser asks for.
    std::vector<std::uint8_t> got;
    ProxyHeader h;
    std::size_t n = 0;
    ProxyParse r = ProxyParse::Incomplete;
    for (int guard = 0; guard < 400 && r == ProxyParse::Incomplete; ++guard) {
      r = parse_proxy_header(got, h, n);
      if (r != ProxyParse::Incomplete) break;
      REQUIRE(n >= 1);
      REQUIRE(got.size() + n <= header.size());  // never past the header's end
      got.insert(got.end(), stream.begin() + static_cast<std::ptrdiff_t>(got.size()),
                 stream.begin() + static_cast<std::ptrdiff_t>(got.size() + n));
    }
    REQUIRE(r == ProxyParse::Ok);
    CHECK(n == header.size());
    CHECK(got.size() == header.size());
  }
}

TEST_CASE("PROXY v2 headers: IPv4, IPv6, LOCAL, TLVs, and what is refused", "[net][proxy]") {
  ProxyHeader h;
  std::size_t n = 0;
  // INET over STREAM, with a TLV after the addresses (skipped).
  auto d = v2(0x21, 0x11, {203, 0, 113, 7, 10, 0, 0, 1, 0xC8, 0x22, 0x1E, 0x63, 0x04, 0x00, 0x01, 0x00});
  REQUIRE(parse(d, h, n) == ProxyParse::Ok);
  CHECK(n == d.size());
  CHECK(h.has_address);
  CHECK(h.source_ip == "203.0.113.7");
  CHECK(h.source_port == 0xC822);
  CHECK(h.version == 2);
  // INET6 over DGRAM.
  std::vector<std::uint8_t> six(36, 0);
  six[0] = 0x20;
  six[1] = 0x01;
  six[2] = 0x0D;
  six[3] = 0xB8;
  six[15] = 0x05;
  six[32] = 0x12;
  six[33] = 0x34;
  REQUIRE(parse(v2(0x21, 0x22, six), h, n) == ProxyParse::Ok);
  CHECK(h.source_ip == "2001:db8::5");
  CHECK(h.source_port == 0x1234);
  // LOCAL (a relay's own health check) and UNSPEC carry no address.
  REQUIRE(parse(v2(0x20, 0x11, {1, 2, 3, 4, 5, 6, 7, 8, 0, 1, 0, 2}), h, n) == ProxyParse::Ok);
  CHECK_FALSE(h.has_address);
  REQUIRE(parse(v2(0x21, 0x00, {}), h, n) == ProxyParse::Ok);
  CHECK_FALSE(h.has_address);

  CHECK(parse(v2(0x11, 0x11, {203, 0, 113, 7, 10, 0, 0, 1, 0, 1, 0, 2}), h, n) == ProxyParse::Invalid);  // version 1 byte
  CHECK(parse(v2(0x22, 0x11, {203, 0, 113, 7, 10, 0, 0, 1, 0, 1, 0, 2}), h, n) == ProxyParse::Invalid);  // command 2
  CHECK(parse(v2(0x21, 0x11, {203, 0, 113, 7, 10, 0, 0, 1}), h, n) == ProxyParse::Invalid);              // too short for INET
  CHECK(parse(v2(0x21, 0x21, std::vector<std::uint8_t>(20, 0)), h, n) == ProxyParse::Invalid);           // too short for INET6
  CHECK(parse(v2(0x21, 0x41, std::vector<std::uint8_t>(12, 0)), h, n) == ProxyParse::Invalid);           // family 4
  CHECK(parse(v2(0x21, 0x13, std::vector<std::uint8_t>(12, 0)), h, n) == ProxyParse::Invalid);           // transport 3
  CHECK(parse(v2(0x21, 0x11, std::vector<std::uint8_t>(kMaxProxyHeader, 0)), h, n) == ProxyParse::Invalid);  // too long
  // A length beyond what arrived is a header still coming, not a broken one.
  auto cut = v2(0x21, 0x11, {203, 0, 113, 7, 10, 0, 0, 1, 0, 1, 0, 2});
  cut.resize(20);
  REQUIRE(parse(cut, h, n) == ProxyParse::Incomplete);
  CHECK(n == 8);
}

TEST_CASE("trusted proxy lists", "[net][proxy]") {
  std::vector<std::string> out;
  std::string bad;
  CHECK(parse_trusted_proxies("", out, bad));
  CHECK(out.empty());
  REQUIRE(parse_trusted_proxies(" 10.0.0.1, 2001:DB8::1 ,10.0.0.1", out, bad));
  CHECK(out == std::vector<std::string>{"10.0.0.1", "2001:db8::1"});
  CHECK_FALSE(parse_trusted_proxies("10.0.0.1, kujio.org", out, bad));
  CHECK(bad == "kujio.org");
  CHECK_FALSE(parse_trusted_proxies("10.0.0.0/24", out, bad));  // ranges are not accepted
  CHECK_FALSE(parse_trusted_proxies("10.0.0.1,", out, bad));
  CHECK_FALSE(parse_trusted_proxies(",10.0.0.1", out, bad));
  CHECK(canonical_ip("010.0.0.1").empty());  // no octal-looking forms
  CHECK(canonical_ip("::ffff:10.0.0.1") == "::ffff:10.0.0.1");
  // A NUL ends the address for inet_pton: what follows it must not be ignored.
  constexpr std::string_view with_nul("10.0.0.1\0junk", 13);
  CHECK(canonical_ip(with_nul).empty());
  CHECK_FALSE(parse_trusted_proxies(with_nul, out, bad));
  CHECK(parse_trusted_proxies("10.0.0.1", out, bad));
}

TEST_CASE("UDP relay sessions: the first datagram names the player; later ones never can", "[net][proxy]") {
  ProxySessions s(65.0);
  const std::uint64_t key = (std::uint64_t{0x0A000001} << 16) | 40001;  // the relay's 10.0.0.1:40001
  const std::string header = "PROXY TCP4 203.0.113.7 149.56.47.141 51234 7777\r\n";
  auto first = bytes(header + "enet-connect");
  auto r = s.on_datagram(key, first, 100.0);
  CHECK(r.verdict == ProxySessions::Verdict::Pass);
  CHECK(r.strip == header.size());
  CHECK(s.client_address(key) == "203.0.113.7:51234");
  CHECK(s.client_ip(key) == "203.0.113.7");

  // A player's later datagram that looks like a header is passed through as data, not believed.
  auto spoof = bytes("PROXY TCP4 198.51.100.66 149.56.47.141 1 7777\r\nenet");
  r = s.on_datagram(key, spoof, 105.0);
  CHECK(r.verdict == ProxySessions::Verdict::Pass);
  CHECK(r.strip == 0);
  CHECK(s.client_ip(key) == "203.0.113.7");

  // Quiet for longer than the relay's timeout: the relay's session has ended, and a new one on the same
  // port starts with its own header.
  r = s.on_datagram(key, bytes("PROXY TCP4 198.51.100.9 149.56.47.141 2222 7777\r\nnext"), 105.0 + 66.0);
  CHECK(r.strip > 0);
  CHECK(s.client_address(key) == "198.51.100.9:2222");

  // Another session whose first datagram carried no header (lost on the way): its address stays unknown,
  // and its datagrams pass untouched.
  const std::uint64_t other = (std::uint64_t{0x0A000001} << 16) | 40002;
  r = s.on_datagram(other, bytes("enet-data"), 200.0);
  CHECK(r.verdict == ProxySessions::Verdict::Pass);
  CHECK(r.strip == 0);
  CHECK(s.client_address(other).empty());
  r = s.on_datagram(other, bytes("PROXY TCP4 198.51.100.66 149.56.47.141 1 7777\r\nx"), 201.0);
  CHECK(r.strip == 0);  // still not believed
  CHECK(s.client_ip(other).empty());

  // A broken or cut-short header on a new session is dropped, and the session is not started by it.
  const std::uint64_t third = (std::uint64_t{0x0A000001} << 16) | 40003;
  CHECK(s.on_datagram(third, bytes("PROXY TCP4 203.0.113.7 10.0.0.1 99999 7777\r\nx"), 210.0).verdict == ProxySessions::Verdict::Drop);
  CHECK(s.on_datagram(third, bytes("PROXY TCP4 203.0.113.7"), 210.0).verdict == ProxySessions::Verdict::Drop);
  CHECK(s.on_datagram(third, bytes("PROXY TCP4 203.0.113.8 10.0.0.1 5 7777\r\nok"), 211.0).strip > 0);
  CHECK(s.client_ip(third) == "203.0.113.8");
  // A header with nothing after it starts the session but has nothing for ENet.
  const std::uint64_t fourth = (std::uint64_t{0x0A000001} << 16) | 40004;
  CHECK(s.on_datagram(fourth, bytes("PROXY TCP4 203.0.113.9 10.0.0.1 5 7777\r\n"), 212.0).verdict == ProxySessions::Verdict::Drop);
  CHECK(s.client_ip(fourth) == "203.0.113.9");

  // Idle sessions are forgotten.
  s.expire(1000.0);
  CHECK(s.size() == 0);
}

TEST_CASE("UDP relay sessions stay bounded, and a live one is never forgotten", "[net][proxy]") {
  ProxySessions s(60.0, 4);
  const auto header = [](std::uint64_t k) { return bytes("PROXY TCP4 203.0.113." + std::to_string(k) + " 10.0.0.1 5 7777\r\nx"); };
  for (std::uint64_t k = 1; k <= 10; ++k) {
    const auto r = s.on_datagram(k, header(k), static_cast<double>(k));
    CHECK(r.verdict == (k <= 4 ? ProxySessions::Verdict::Pass : ProxySessions::Verdict::Drop));  // full: refused
  }
  CHECK(s.size() == 4);
  CHECK(s.client_ip(1) == "203.0.113.1");  // the live sessions are kept
  CHECK(s.client_ip(10).empty());
  // Session 1 still under way: a "header" in it is still its player's bytes.
  CHECK(s.on_datagram(1, bytes("enet"), 9.0).strip == 0);
  CHECK(s.on_datagram(1, bytes("enet"), 18.0).strip == 0);
  CHECK(s.on_datagram(1, header(66), 25.0).strip == 0);
  CHECK(s.client_ip(1) == "203.0.113.1");
  // Once the others have been quiet past the timeout, a new session finds room.
  CHECK(s.on_datagram(11, header(11), 75.0).verdict == ProxySessions::Verdict::Pass);
  CHECK(s.client_ip(11) == "203.0.113.11");
  CHECK(s.client_ip(1) == "203.0.113.1");  // last heard at 25: still live at 75
  CHECK(s.size() == 2);
}

TEST_CASE("UDP relay sessions: the server's own traffic keeps a session alive", "[net][proxy]") {
  ProxySessions s(65.0, 16);
  s.on_datagram(7, bytes("PROXY TCP4 203.0.113.7 10.0.0.1 5 7777\r\nx"), 0.0);
  // The player goes quiet; the server keeps pinging, so the relay keeps the session (its timeout counts both
  // ways), long past both timeouts.
  for (double t = 1.0; t <= 200.0; t += 1.0) s.touch(7, t);
  s.touch(8, 15.0);  // touching a session that does not exist does nothing
  CHECK(s.size() == 1);
  s.expire(200.0);
  CHECK(s.client_ip(7) == "203.0.113.7");
  const auto r = s.on_datagram(7, bytes("PROXY TCP4 198.51.100.1 10.0.0.1 5 7777\r\nx"), 201.0);
  CHECK(r.strip == 0);  // quiet for only 1 s: not a new session, so a player cannot slip in a header
  CHECK(s.client_ip(7) == "203.0.113.7");
}

TEST_CASE("UDP relay sessions: a relay reopening a quiet session's port starts a new one", "[net][proxy]") {
  ProxySessions s(65.0, 16);
  s.on_datagram(7, bytes("PROXY TCP4 203.0.113.7 10.0.0.1 5 7777\r\nx"), 0.0);
  s.on_datagram(7, bytes("bye"), 1.0);
  // The relay's session ended at 61 (its 60 s timeout, before our 65 s); at 63 it opens a new one on the
  // same port. Its header is read, not passed to ENet as a connect, and names the new player.
  auto r = s.on_datagram(7, bytes("PROXY TCP4 198.51.100.2 10.0.0.1 6 7777\r\nconnect"), 63.0);
  CHECK(r.verdict == ProxySessions::Verdict::Pass);
  CHECK(r.strip > 0);
  CHECK(s.client_address(7) == "198.51.100.2:6");
  // Busy again: a header in it is the player's bytes once more.
  CHECK(s.on_datagram(7, bytes("PROXY TCP4 192.0.2.1 10.0.0.1 7 7777\r\nx"), 64.0).strip == 0);
  CHECK(s.client_ip(7) == "198.51.100.2");
  // Quiet again, and the reopened session's header is lost or cut short: the broken one is dropped, and
  // the next datagram starts the session with its player unknown, not the previous player's address.
  CHECK(s.on_datagram(7, bytes("PROXY TCP4 192.0.2.1"), 80.0).verdict == ProxySessions::Verdict::Drop);
  CHECK(s.client_ip(7) == "198.51.100.2");
  r = s.on_datagram(7, bytes("connect"), 80.5);
  CHECK(r.verdict == ProxySessions::Verdict::Pass);
  CHECK(r.strip == 0);
  CHECK(s.client_ip(7).empty());
}

TEST_CASE("UDP relay sessions: a stalled loop's touch is no evidence the relay kept a session", "[net][proxy]") {
  ProxySessions s(65.0, 16);
  s.on_datagram(7, bytes("PROXY TCP4 203.0.113.7 10.0.0.1 5 7777\r\nx"), 0.0);
  s.on_datagram(7, bytes("data"), 1.0);
  s.touch(7, 2.0);  // the server's once-a-second touch keeps it alive
  s.touch(7, 3.0);
  // The loop stalls for a minute: nginx's session (60 s) has ended, though ours (65 s) has not. The late
  // touch does not refresh it, so the relay's reopened session on that port is read as new.
  s.touch(7, 63.0);
  const auto r = s.on_datagram(7, bytes("PROXY TCP4 198.51.100.4 10.0.0.1 8 7777\r\nconnect"), 63.5);
  CHECK(r.strip > 0);
  CHECK(s.client_ip(7) == "198.51.100.4");
}

TEST_CASE("UDP relay sessions: the server's traffic never revives an ended session", "[net][proxy]") {
  ProxySessions s(65.0, 16);
  s.on_datagram(7, bytes("PROXY TCP4 203.0.113.7 10.0.0.1 5 7777\r\nx"), 0.0);
  // The main thread stalls past the timeout, then touches the session before expiring anything.
  s.touch(7, 100.0);
  s.expire(100.0);
  CHECK(s.size() == 0);
  s.on_datagram(8, bytes("PROXY TCP4 203.0.113.8 10.0.0.1 5 7777\r\nx"), 0.0);
  s.touch(8, 100.0);
  // The relay reopens the port: the new session's header is read, not taken for the old player's bytes.
  CHECK(s.on_datagram(8, bytes("PROXY TCP4 198.51.100.3 10.0.0.1 9 7777\r\nx"), 100.0).strip > 0);
  CHECK(s.client_ip(8) == "198.51.100.3");
  // The shortest allowed session timeout (5 s) is under kReuseQuiet: a late touch must not revive it either.
  ProxySessions shorter(5.0, 16);
  shorter.on_datagram(9, bytes("PROXY TCP4 203.0.113.9 10.0.0.1 5 7777\r\nx"), 0.0);
  shorter.touch(9, 6.0);
  shorter.expire(6.0);
  CHECK(shorter.size() == 0);
}

TEST_CASE("PROXY header parsing survives random bytes", "[net][proxy][fuzz]") {
  std::mt19937 rng(34);
  std::uniform_int_distribution<int> byte(0, 255);
  std::uniform_int_distribution<int> len(0, 600);
  const std::vector<std::vector<std::uint8_t>> seeds = {bytes("PROXY TCP4 203.0.113.7 10.0.0.1 51234 7779\r\n"),
                                                         v2(0x21, 0x11, {203, 0, 113, 7, 10, 0, 0, 1, 0, 1, 0, 2})};
  ProxySessions sessions(60.0, 64);
  for (int i = 0; i < 20000; ++i) {
    std::vector<std::uint8_t> d;
    if (i % 2 == 0) {
      d = seeds[static_cast<std::size_t>(i / 2) % seeds.size()];
      for (int k = 0; k < 3 && !d.empty(); ++k) d[static_cast<std::size_t>(byte(rng)) % d.size()] = static_cast<std::uint8_t>(byte(rng));
      d.resize(static_cast<std::size_t>(len(rng)) % (d.size() + 8));
    } else {
      d.resize(static_cast<std::size_t>(len(rng)));
      for (auto& b : d) b = static_cast<std::uint8_t>(byte(rng));
    }
    ProxyHeader h;
    std::size_t n = 0;
    const ProxyParse r = parse_proxy_header(d, h, n);
    if (r == ProxyParse::Ok) {
      REQUIRE(n <= d.size());
      REQUIRE(n <= kMaxProxyHeader);
    }
    if (r == ProxyParse::Incomplete) REQUIRE(n >= 1);
    const auto v = sessions.on_datagram(static_cast<std::uint64_t>(i % 100), d, static_cast<double>(i));
    REQUIRE(v.strip <= d.size());
  }
}

TEST_CASE("UDP relay sessions: just after a restart, a header on an unseen session is not believed", "[net][proxy]") {
  // nginx's sessions outlive a server restart: the next datagram of one begun before it is the player's.
  ProxySessions s(65.0, 16, 1000.0);
  const auto r = s.on_datagram(3, bytes("PROXY TCP4 198.51.100.1 10.0.0.1 5 7777\r\nx"), 1010.0);
  CHECK(r.verdict == ProxySessions::Verdict::Pass);
  CHECK(r.strip == 0);  // passed on as the player's bytes (ENet drops them as garbage)
  CHECK(s.client_ip(3).empty());
  // Once every session from before the restart has timed out, new sessions' headers are read again.
  const auto later = s.on_datagram(4, bytes("PROXY TCP4 203.0.113.4 10.0.0.1 5 7777\r\nx"), 1070.0);
  CHECK(later.strip > 0);
  CHECK(s.client_ip(4) == "203.0.113.4");
}
