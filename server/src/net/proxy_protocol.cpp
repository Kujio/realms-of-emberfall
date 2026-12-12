#include "net/proxy_protocol.hpp"

#include <algorithm>
#include <array>

#include <arpa/inet.h>
#include <netinet/in.h>

namespace ef::net {

namespace {

constexpr std::string_view kV1Prefix = "PROXY ";
constexpr std::array<std::uint8_t, 12> kV2Signature = {0x0D, 0x0A, 0x0D, 0x0A, 0x00, 0x0D, 0x0A, 0x51, 0x55, 0x49, 0x54, 0x0A};
constexpr std::size_t kV1Max = 107;      // the spec's longest v1 line, CRLF included
constexpr std::size_t kV1Shortest = 15;  // "PROXY UNKNOWN\r\n"
constexpr std::size_t kV2Fixed = 16;

// How many leading bytes of `data` agree with `prefix` (stops at the shorter of the two).
template <typename Prefix>
bool matches_prefix(std::span<const std::uint8_t> data, const Prefix& prefix) {
  const std::size_t n = std::min(data.size(), static_cast<std::size_t>(prefix.size()));
  for (std::size_t i = 0; i < n; ++i)
    if (data[i] != static_cast<std::uint8_t>(prefix[i])) return false;
  return true;
}

std::string ntop(int family, const void* addr) {
  std::array<char, INET6_ADDRSTRLEN> buf{};
  if (::inet_ntop(family, addr, buf.data(), buf.size()) == nullptr) return {};
  return buf.data();
}

// A v1 port: 1-5 decimal digits, no leading zero (except "0" itself), at most 65535.
bool parse_port(std::string_view s, std::uint16_t& out) {
  if (s.empty() || s.size() > 5 || (s.size() > 1 && s[0] == '0')) return false;
  std::uint32_t v = 0;
  for (const char ch : s) {
    if (ch < '0' || ch > '9') return false;
    v = v * 10 + static_cast<std::uint32_t>(ch - '0');
  }
  if (v > 65535) return false;
  out = static_cast<std::uint16_t>(v);
  return true;
}

// A v1 address of the given family, in canonical form ("" if it is not one).
std::string parse_ip(std::string_view s, int family) {
  // (inet_pton reads to the first NUL: "10.0.0.1\0junk" must not pass as 10.0.0.1)
  if (s.empty() || s.size() >= INET6_ADDRSTRLEN || s.find('\0') != std::string_view::npos) return {};
  const std::string text(s);
  std::array<std::uint8_t, 16> raw{};
  if (::inet_pton(family, text.c_str(), raw.data()) != 1) return {};
  return ntop(family, raw.data());
}

ProxyParse parse_v1(std::span<const std::uint8_t> data, ProxyHeader& out, std::size_t& size) {
  // Find the CRLF within the longest line allowed (the CR by index 105, so the LF ends by byte 107); every
  // byte before it must be printable ASCII.
  const std::size_t limit = std::min(data.size(), kV1Max - 1);
  std::size_t crlf = 0;
  for (std::size_t i = 0; i < limit; ++i) {
    const std::uint8_t ch = data[i];
    if (ch == '\r') {
      if (i + 1 >= data.size()) {  // the LF may follow
        size = 1;
        return ProxyParse::Incomplete;
      }
      if (data[i + 1] != '\n') return ProxyParse::Invalid;
      crlf = i;
      break;
    }
    if (ch < 0x20 || ch > 0x7E) return ProxyParse::Invalid;
  }
  if (crlf == 0) {
    if (data.size() >= kV1Max - 1) return ProxyParse::Invalid;
    size = data.size() < kV1Shortest ? kV1Shortest - data.size() : 1;
    return ProxyParse::Incomplete;
  }
  const std::string_view line(reinterpret_cast<const char*>(data.data()) + kV1Prefix.size(), crlf - kV1Prefix.size());
  std::vector<std::string_view> parts;
  std::size_t start = 0;
  for (std::size_t i = 0; i <= line.size(); ++i) {
    if (i == line.size() || line[i] == ' ') {
      parts.push_back(line.substr(start, i - start));
      start = i + 1;
    }
  }
  size = crlf + 2;
  out = {};
  out.version = 1;
  if (parts.empty()) return ProxyParse::Invalid;
  if (parts[0] == "UNKNOWN") return ProxyParse::Ok;  // the relay vouches for no address; the rest is ignored
  int family = 0;
  if (parts[0] == "TCP4" || parts[0] == "UDP4") family = AF_INET;
  else if (parts[0] == "TCP6" || parts[0] == "UDP6") family = AF_INET6;
  else return ProxyParse::Invalid;
  if (parts.size() != 5) return ProxyParse::Invalid;
  std::uint16_t sport = 0;
  std::uint16_t dport = 0;
  const std::string src = parse_ip(parts[1], family);
  if (src.empty() || parse_ip(parts[2], family).empty() || !parse_port(parts[3], sport) || !parse_port(parts[4], dport))
    return ProxyParse::Invalid;
  out.has_address = true;
  out.source_ip = src;
  out.source_port = sport;
  return ProxyParse::Ok;
}

ProxyParse parse_v2(std::span<const std::uint8_t> data, ProxyHeader& out, std::size_t& size) {
  if (data.size() < kV2Fixed) {
    size = kV2Fixed - data.size();
    return ProxyParse::Incomplete;
  }
  const std::uint8_t ver_cmd = data[12];
  const std::uint8_t fam = data[13];
  if ((ver_cmd >> 4) != 2) return ProxyParse::Invalid;
  const int cmd = ver_cmd & 0x0F;
  if (cmd > 1) return ProxyParse::Invalid;
  const std::size_t len = (static_cast<std::size_t>(data[14]) << 8) | data[15];
  const std::size_t total = kV2Fixed + len;
  if (total > kMaxProxyHeader) return ProxyParse::Invalid;
  if (data.size() < total) {
    size = total - data.size();
    return ProxyParse::Incomplete;
  }
  const int af = fam >> 4;
  const int transport = fam & 0x0F;
  if (af > 3 || transport > 2) return ProxyParse::Invalid;
  size = total;
  out = {};
  out.version = 2;
  if (cmd == 0) return ProxyParse::Ok;  // LOCAL: the relay's own connection (a health check), no address
  const auto port_at = [&](std::size_t at) {
    return static_cast<std::uint16_t>((static_cast<std::uint16_t>(data[at]) << 8) | data[at + 1]);
  };
  if (af == 1) {  // INET: src(4) dst(4) sport(2) dport(2)
    if (len < 12) return ProxyParse::Invalid;
    out.source_ip = ntop(AF_INET, data.data() + kV2Fixed);
    out.source_port = port_at(kV2Fixed + 8);
  } else if (af == 2) {  // INET6: src(16) dst(16) sport(2) dport(2)
    if (len < 36) return ProxyParse::Invalid;
    out.source_ip = ntop(AF_INET6, data.data() + kV2Fixed);
    out.source_port = port_at(kV2Fixed + 32);
  } else {
    return ProxyParse::Ok;  // UNSPEC or UNIX: no IP address to use
  }
  if (out.source_ip.empty()) return ProxyParse::Invalid;
  out.has_address = true;
  return ProxyParse::Ok;
}

}  // namespace

bool looks_like_proxy_header(std::span<const std::uint8_t> data) {
  return matches_prefix(data, kV1Prefix) || matches_prefix(data, kV2Signature);
}

ProxyParse parse_proxy_header(std::span<const std::uint8_t> data, ProxyHeader& out, std::size_t& size) {
  size = 0;
  if (data.empty()) {
    size = kV1Shortest;  // both versions are at least this long
    return ProxyParse::Incomplete;
  }
  if (matches_prefix(data, kV2Signature)) {
    if (data.size() < kV2Signature.size()) {
      size = kV2Fixed - data.size();
      return ProxyParse::Incomplete;
    }
    return parse_v2(data, out, size);
  }
  if (matches_prefix(data, kV1Prefix)) {
    if (data.size() < kV1Prefix.size()) {
      size = kV1Shortest - data.size();
      return ProxyParse::Incomplete;
    }
    return parse_v1(data, out, size);
  }
  return ProxyParse::Invalid;
}

std::string canonical_ip(std::string_view ip) {
  std::string c = parse_ip(ip, AF_INET);
  return c.empty() ? parse_ip(ip, AF_INET6) : c;
}

bool parse_trusted_proxies(std::string_view list, std::vector<std::string>& out, std::string& bad) {
  out.clear();
  std::size_t start = 0;
  while (start <= list.size()) {
    const std::size_t comma = list.find(',', start);
    std::string_view item = list.substr(start, comma == std::string_view::npos ? std::string_view::npos : comma - start);
    while (!item.empty() && (item.front() == ' ' || item.front() == '\t')) item.remove_prefix(1);
    while (!item.empty() && (item.back() == ' ' || item.back() == '\t')) item.remove_suffix(1);
    if (!item.empty()) {
      const std::string ip = canonical_ip(item);
      if (ip.empty()) {
        bad = std::string(item);
        return false;
      }
      if (std::find(out.begin(), out.end(), ip) == out.end()) out.push_back(ip);
    } else if (comma != std::string_view::npos || start > 0) {
      bad = "(an empty item)";
      return false;
    }
    if (comma == std::string_view::npos) break;
    start = comma + 1;
  }
  return true;
}

ProxySessions::ProxySessions(double idle_seconds, std::size_t max_sessions, double started)
    : idle_(idle_seconds), max_(std::max<std::size_t>(max_sessions, 1)), started_(started) {}

ProxySessions::Result ProxySessions::on_datagram(std::uint64_t key, std::span<const std::uint8_t> data, double now) {
  if (auto it = sessions_.find(key); it != sessions_.end() && now - it->second.last <= idle_ && now - it->second.last < kReuseQuiet) {
    it->second.last = now;
    return {};  // a session under way: its bytes are the player's, never a header
  }
  // A new session; or one quiet for kReuseQuiet, which the relay may have ended (its timeout ends before
  // ours) and begun again on the same port. A busy session never goes that quiet (ENet pings every half
  // second, and the server touches a session while it holds a peer for it), so a quiet one's next datagram
  // starts afresh: its header is read, and without one its player is unknown (never the previous player's).
  // (ENet's own datagrams never start like a header: "PR" would be a compressed one, which this server
  // never accepts, and the v2 signature an impossible peer ID.)
  ProxyHeader h;
  std::size_t n = 0;
  const ProxyParse r = parse_proxy_header(data, h, n);
  if (r != ProxyParse::Ok && looks_like_proxy_header(data)) return {Verdict::Drop, 0};  // a broken header
  if (sessions_.size() >= max_ && !sessions_.contains(key)) {
    if (now - last_full_scan_ >= 1.0) {  // a flood of new sessions rescans the full table once a second, not each time
      last_full_scan_ = now;
      expire(now);
    }
    // Still full of live sessions: refuse the new one rather than forget a live one, whose next datagram
    // would then be read as a first one (and a player could put a header in it).
    if (sessions_.size() >= max_) return {Verdict::Drop, 0};
  }
  Session& s = sessions_[key];
  s = {};
  s.last = now;
  if (r != ProxyParse::Ok) return {};  // no header (lost on the way): the player is unknown
  if (now - started_ <= idle_) return {};  // just after a restart: possibly a session under way
  if (h.has_address) {
    s.ip = h.source_ip;
    s.port = h.source_port;
  }
  if (n >= data.size()) return {Verdict::Drop, n};  // a header with nothing after it
  return {Verdict::Pass, n};
}

std::string ProxySessions::client_ip(std::uint64_t key) const {
  const auto it = sessions_.find(key);
  return it == sessions_.end() ? std::string() : it->second.ip;
}

std::string ProxySessions::client_address(std::uint64_t key) const {
  const auto it = sessions_.find(key);
  if (it == sessions_.end() || it->second.ip.empty()) return {};
  const Session& s = it->second;
  const bool v6 = s.ip.find(':') != std::string::npos;
  return (v6 ? "[" + s.ip + "]" : s.ip) + ":" + std::to_string(s.port);
}

void ProxySessions::touch(std::uint64_t key, double now) {
  // The server touches its sessions once a second. A gap of kReuseQuiet or more (the game loop stalled) is
  // no evidence the relay kept the session: it may have ended and reopened the port, so the session is left
  // quiet, and its next datagram starts afresh. (Nor is a session past its idle time ever revived.)
  if (auto it = sessions_.find(key); it != sessions_.end()) {
    const double age = now - it->second.last;
    if (age <= idle_ && age < kReuseQuiet) it->second.last = std::max(it->second.last, now);
  }
}

void ProxySessions::expire(double now) {
  std::erase_if(sessions_, [&](const auto& kv) { return now - kv.second.last > idle_; });
}

}  // namespace ef::net
