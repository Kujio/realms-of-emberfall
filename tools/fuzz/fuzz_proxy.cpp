// libFuzzer target (Phase 34): PROXY headers from relays, and the UDP relay sessions built on them.
// Build with the "fuzz" preset (Clang), then: build/fuzz/tools/fuzz/emberfall-fuzz-proxy -max_total_time=120
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

#include "net/proxy_protocol.hpp"

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, std::size_t size) {
  const std::span<const std::uint8_t> in(data, size);
  ef::net::ProxyHeader h;
  std::size_t n = 0;
  const auto r = ef::net::parse_proxy_header(in, h, n);
  if (r == ef::net::ProxyParse::Ok && (n > size || n > ef::net::kMaxProxyHeader)) __builtin_trap();
  if (r == ef::net::ProxyParse::Incomplete && n == 0) __builtin_trap();
  // The same bytes as a run of datagrams on a few relay sessions (fresh for each input).
  ef::net::ProxySessions sessions(60.0, 4);
  double now = 0.0;
  for (std::size_t at = 0; at < size; at += 64) {
    const auto part = in.subspan(at, size - at < 64 ? size - at : 64);
    const auto v = sessions.on_datagram(part.empty() ? 0 : part[0] % 8, part, now += 7.0);
    if (at % 128 == 0) sessions.touch(part.empty() ? 0 : part[0] % 8, now);
    if (v.strip > part.size()) __builtin_trap();
  }
  std::vector<std::string> list;
  std::string bad;
  ef::net::parse_trusted_proxies(std::string_view(reinterpret_cast<const char*>(data), size), list, bad);
  return 0;
}
