#include <catch2/catch_test_macros.hpp>

#include <filesystem>
#include <fstream>
#include <map>

#include "core/config.hpp"

using namespace ef;

namespace {
EnvLookup fake_env(std::map<std::string, std::string> vars) {
  return [vars = std::move(vars)](const char* name) -> std::optional<std::string> {
    auto it = vars.find(name);
    if (it == vars.end()) return std::nullopt;
    return it->second;
  };
}
}  // namespace

TEST_CASE("defaults are valid", "[config]") {
  auto cfg = load_config("", fake_env({}));
  CHECK(cfg.port == 7777);
  CHECK(cfg.tick_rate == 20);
}

TEST_CASE("env overrides file", "[config]") {
  const auto path = std::filesystem::temp_directory_path() / "emberfall_test_config.json";
  {
    std::ofstream f(path);
    f << R"({"port": 9000, "max_players": 50, "db_path": "x.db"})";
  }
  auto cfg = load_config(path.string(), fake_env({{"EMBERFALL_PORT", "9100"}, {"EMBERFALL_TICK_RATE", "30"}, {"EMBERFALL_RNG_SEED", "4242"}}));
  CHECK(cfg.port == 9100);
  CHECK(cfg.rng_seed == 4242);  // Phase 12: the smoke test pins the dice
  CHECK(cfg.max_players == 50);
  CHECK(cfg.tick_rate == 30);
  CHECK(cfg.db_path == "x.db");
  std::filesystem::remove(path);
}

TEST_CASE("bad config fails fast with a clear error", "[config]") {
  CHECK_THROWS_AS(load_config("", fake_env({{"EMBERFALL_PORT", "notanumber"}})), ConfigError);
  CHECK_THROWS_AS(load_config("", fake_env({{"EMBERFALL_PORT", "70000"}})), ConfigError);
  CHECK_THROWS_AS(load_config("", fake_env({{"EMBERFALL_TICK_RATE", "0"}})), ConfigError);
  CHECK_THROWS_AS(load_config("/nonexistent/emberfall.json", fake_env({})), ConfigError);

  const auto path = std::filesystem::temp_directory_path() / "emberfall_test_config_bad.json";
  {
    std::ofstream f(path);
    f << R"({"prot": 9000})";
  }
  CHECK_THROWS_AS(load_config(path.string(), fake_env({})), ConfigError);
  std::filesystem::remove(path);
}

TEST_CASE("trusted proxies: a list of addresses, from the file or the environment", "[config][proxy]") {
  const Config c = load_config("", fake_env({{"EMBERFALL_TRUSTED_PROXIES", "10.0.0.1, ::1"}, {"EMBERFALL_PROXY_SESSION_SECONDS", "90"}}));
  CHECK(c.trusted_proxies == "10.0.0.1, ::1");
  CHECK(c.proxy_session_seconds == 90);
  CHECK(load_config("", fake_env({})).trusted_proxies.empty());  // none by default: nobody's header is read
  try {
    load_config("", fake_env({{"EMBERFALL_TRUSTED_PROXIES", "10.0.0.1, kujio.org"}}));
    FAIL("a host name was accepted");
  } catch (const ConfigError& e) {
    CHECK(std::string(e.what()).find("not 'kujio.org'") != std::string::npos);
  }
  CHECK_THROWS_AS(load_config("", fake_env({{"EMBERFALL_TRUSTED_PROXIES", "10.0.0.0/24"}})), ConfigError);
  CHECK_THROWS_AS(load_config("", fake_env({{"EMBERFALL_PROXY_SESSION_SECONDS", "2"}})), ConfigError);
  const auto path = std::filesystem::temp_directory_path() / "emberfall_test_config_proxy.json";
  {
    std::ofstream f(path);
    f << R"({"trusted_proxies": "10.0.0.1", "proxy_session_seconds": 70})";
  }
  const Config fromfile = load_config(path.string(), fake_env({}));
  CHECK(fromfile.trusted_proxies == "10.0.0.1");
  CHECK(fromfile.proxy_session_seconds == 70);
  std::filesystem::remove(path);
}

TEST_CASE("the client download link: the project's releases by default, an http(s) address, or none", "[config]") {
  CHECK(load_config("", fake_env({})).client_download_url.starts_with("https://"));
  CHECK(load_config("", fake_env({{"EMBERFALL_CLIENT_DOWNLOAD_URL", ""}})).client_download_url.empty());
  CHECK(load_config("", fake_env({{"EMBERFALL_CLIENT_DOWNLOAD_URL", "https://example.org/get"}})).client_download_url == "https://example.org/get");
  for (const char* bad : {"ftp://example.org/x", "example.org/x", "https://", "https://exa mple.org", "javascript:alert(1)"})
    CHECK_THROWS_AS(load_config("", fake_env({{"EMBERFALL_CLIENT_DOWNLOAD_URL", bad}})), ConfigError);
  CHECK_THROWS_AS(load_config("", fake_env({{"EMBERFALL_CLIENT_DOWNLOAD_URL", "https://example.org/" + std::string(120, 'a')}})), ConfigError);
  CHECK_FALSE(valid_download_url("https://example.org/\x01"));
  for (const char* no_host : {"https://?release=latest", "https:///releases", "https://#x", "https://:443/x", "https://me@example.org/x", "https://example.org\\client.exe"})
    CHECK_FALSE(valid_download_url(no_host));
  CHECK_FALSE(valid_download_url("http://example.org/get"));  // Phase 68
  CHECK(valid_download_url("https://example.org:8443/get?v=1#latest"));
  CHECK(valid_download_url("https://[2001:db8::1]:8080/client.exe"));
  CHECK(valid_download_url("https://[2001:db8::1]/client.exe"));
  for (const char* bad_port : {"https://example.org:7z/client.exe", "https://example.org:/x", "https://example.org:0/x",
                               "https://example.org:65536/x", "https://example.org:123456/x", "http://[2001:db8::1/x",
                               "http://[]/x", "http://[::1]x/y"})
    CHECK_FALSE(valid_download_url(bad_port));
  const auto path = std::filesystem::temp_directory_path() / "emberfall_test_config_download.json";
  {
    std::ofstream f(path);
    f << R"({"client_download_url": "https://example.org/emberfall"})";
  }
  CHECK(load_config(path.string(), fake_env({})).client_download_url == "https://example.org/emberfall");
  std::filesystem::remove(path);
}
