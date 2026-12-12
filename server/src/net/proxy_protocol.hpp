// Phase 34: the PROXY protocol (HAProxy's, versions 1 and 2), so a relay in front of the server (nginx's
// stream module on a VPS, say) can pass on each player's real address. Only relays listed in the
// `trusted_proxies` config may send a header; anyone else's bytes are never read as one.
//
// TCP (the TLS login): the header comes first on the connection, before the TLS handshake.
// UDP (the game, ENet): nginx puts the header at the front of the first datagram of each relay session
// (one session per player, on its own source port) and never again. ProxySessions remembers, per relay
// source port, the address that first datagram named. A later datagram is not read as a header, even if
// it looks like one: its bytes come from the player, who could otherwise claim any address. The exception
// is a session quiet for kReuseQuiet seconds, which the relay may have ended and reopened on the same
// port (its timeout ends a little before ours): its next datagram starts a new session, read as a first
// one (a header names the player; none leaves the player unknown, never the previous one's). A player who
// keeps silent that long on a session could then name another address, but UDP addresses only label logs
// (limits per address are the relay's; see the Phase 34 decisions).
//
// Pure: no sockets, no clock (callers pass the time), so all of it is unit-tested and fuzzed.
#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace ef::net {

// What a header said. `has_address` is false for a v1 "UNKNOWN" or a v2 LOCAL (or non-IP) header: the
// relay vouches for no address, and the connection's own one is used.
struct ProxyHeader {
  bool has_address = false;
  std::string source_ip;  // "203.0.113.7", "2001:db8::1"
  std::uint16_t source_port = 0;
  int version = 0;  // 1 or 2
};

enum class ProxyParse {
  Ok,          // a whole header: `size` is its length (the bytes to skip)
  Incomplete,  // the start of a header: `size` is at least how many more bytes it needs (never over-read)
  Invalid,     // not a valid header (or longer than kMaxProxyHeader)
};

// How long a relay session must be quiet (no datagram either way) before its next datagram is taken as a
// new session's first (the relay may have reopened the port; see ProxySessions).
inline constexpr double kReuseQuiet = 10.0;

// The longest header accepted: v1 is at most 107 bytes; v2's address block (TLVs included) is capped here.
inline constexpr std::size_t kMaxProxyHeader = 536;

// Reads a PROXY header at the start of `data`. On Ok, `out` and `size` (the header's length) are set;
// on Incomplete, `size` is how many more bytes to read before calling again (reading no further than
// that never takes bytes that follow the header).
ProxyParse parse_proxy_header(std::span<const std::uint8_t> data, ProxyHeader& out, std::size_t& size);

// True when `data` could be the start of a header (v1 "PROXY " or the v2 signature), however short.
bool looks_like_proxy_header(std::span<const std::uint8_t> data);

// The relays allowed to send a header, from the config's comma-separated `trusted_proxies`
// ("10.0.0.1, 10.0.0.5"). Each must be an IPv4 or IPv6 address (no ranges). Returns false (and the
// offending item in `bad`) on a malformed list; an empty string is an empty list.
bool parse_trusted_proxies(std::string_view list, std::vector<std::string>& out, std::string& bad);

// The address in canonical text form (as inet_ntop writes it), or "" if it is not an IP address.
std::string canonical_ip(std::string_view ip);

// Per relay session (a relay's source address and port), the player's address named by the header on
// the session's first datagram. A session idle longer than `idle_seconds` (the relay's own timeout, plus
// a margin) has ended: the relay may start a new one on the same port, whose first datagram again carries
// a header. A relay's timeout counts traffic both ways, so the server touches a session whenever it is
// still sending to it. Bounded: at most `max_sessions`; when all are live, new sessions are refused (a
// live one is never forgotten, or its next datagram would be read as a first one).
class ProxySessions {
 public:
  // `started`: when the server started (on the clock `now` uses). For one idle period after it, a session
  // the server has not seen may be one the relay began before a restart, whose next datagram is the
  // player's: its "header" is not believed (the session's player stays unknown).
  explicit ProxySessions(double idle_seconds, std::size_t max_sessions = 65536, double started = -1e18);

  enum class Verdict { Pass, Drop };
  struct Result {
    Verdict verdict = Verdict::Pass;
    std::size_t strip = 0;  // header bytes to skip at the front of the datagram before ENet reads it
  };
  // A datagram from a trusted relay, `key` naming the relay session (its address and source port).
  Result on_datagram(std::uint64_t key, std::span<const std::uint8_t> data, double now);

  // The player's "ip:port" for a relay session, or "" if its first datagram named none (or was lost).
  std::string client_address(std::uint64_t key) const;
  // The player's IP alone ("" if unknown).
  std::string client_ip(std::uint64_t key) const;

  // Traffic the other way (server to player) on a session: it is still alive at the relay. Only a session
  // touched or heard within kReuseQuiet is refreshed; a quiet one may have ended at the relay.
  void touch(std::uint64_t key, double now);
  // Forgets sessions idle longer than idle_seconds.
  void expire(double now);
  std::size_t size() const { return sessions_.size(); }

 private:
  struct Session {
    std::string ip;  // "" = unknown
    std::uint16_t port = 0;
    double last = 0.0;
  };
  double idle_;
  std::size_t max_;
  double last_full_scan_ = -1e9;
  double started_;
  std::unordered_map<std::uint64_t, Session> sessions_;
};

}  // namespace ef::net
