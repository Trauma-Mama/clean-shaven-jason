#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <bcrypt.h>
#include <cwchar>
#include <optional>
#include "appearance.hpp"

namespace {
std::optional<csj::Groom> plugin;
vise_handle_t token{};
wchar_t config[1024]{};
ULONGLONG nextConfig = 0;

// Hash only once at load. Never send a path or file hash off the machine.
bool supportedRunner() noexcept {
    wchar_t path[1024]{};
    const auto n = GetModuleFileNameW(nullptr, path, 1024);
    if (!n || n >= 1024) return false;
    const auto file = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, nullptr,
                                  OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
    if (file == INVALID_HANDLE_VALUE) return false;

    BCRYPT_ALG_HANDLE alg = nullptr;
    BCRYPT_HASH_HANDLE hash = nullptr;
    bool ok = BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, nullptr, 0) >= 0 &&
              BCryptCreateHash(alg, &hash, nullptr, 0, nullptr, 0, 0) >= 0;
    unsigned char buf[16384], digest[32]{};
    while (ok) {
        DWORD bytes = 0;
        if (!ReadFile(file, buf, sizeof(buf), &bytes, nullptr)) {
            ok = false;
            break;
        }
        if (!bytes) break;
        ok = BCryptHashData(hash, buf, bytes, 0) >= 0;
    }
    if (ok) ok = BCryptFinishHash(hash, digest, sizeof(digest), 0) >= 0;
    if (hash) BCryptDestroyHash(hash);
    if (alg) BCryptCloseAlgorithmProvider(alg, 0);
    CloseHandle(file);
    if (!ok) return false;

    constexpr char hex[] = "0123456789ABCDEF";
    char text[65]{};
    for (std::size_t i = 0; i < sizeof(digest); ++i) {
        text[2 * i] = hex[digest[i] >> 4];
        text[2 * i + 1] = hex[digest[i] & 15];
    }
    return csj::supportedRunnerHash(text);
}

bool configPath() noexcept {
    HMODULE mod = nullptr;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                                GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                            reinterpret_cast<LPCWSTR>(&token), &mod))
        return false;
    const auto len = GetModuleFileNameW(mod, config, 1024);
    if (!len || len >= 1024) return false;
    auto ext = std::wcsrchr(config, L'.');
    if (!ext || _wcsicmp(ext, L".asi") != 0) return false;
    return wcscpy_s(ext, 5, L".ini") == 0;
}

csj::Settings readSettings() noexcept {
    const auto get = [](const wchar_t* key, int fallback) {
        return GetPrivateProfileIntW(L"CleanShavenJason", key, fallback, config);
    };
    // Missing settings default to no change. The distributed INI enables shaving.
    const auto mode = get(L"Enabled", 0) != 1       ? csj::Mode::disabled
                      : get(L"PreviewOnly", 1) == 0 ? csj::Mode::shave
                                                    : csj::Mode::observe;
    return {mode, get(L"PollMs", 300), get(L"Diagnostics", 0) == 1};
}

void VISE_CALL onTick(void*, double) noexcept {
    if (!plugin) return;
    const auto now = GetTickCount64();
    if (now >= nextConfig) {
        nextConfig = now + 2000;
        plugin->configure(readSettings());
    }
    plugin->tick(now);
}
} // namespace

VISE_PLUGIN_ENTRY(const vise_host_api_v1* api, vise_plugin_info_v1* info) {
    vise::Host host(api);
    if (host.check() != VISE_OK) return VISE_ERR_ABI_MISMATCH;
    auto status = vise::fill_info(info, "Clean-Shaven Jason", CSJ_VERSION, "Trauma-Mama");
    if (status != VISE_OK) return status;
    if (!supportedRunner()) {
        host.log(VISE_LOG_WARN,
                 "CSJ inactive: unsupported runner. Requires a verified VODKA 0.7.5 executable.");
        return VISE_OK;
    }
    if (!configPath()) {
        host.log(VISE_LOG_WARN, "CSJ inactive: cannot locate the plugin directory.");
        return VISE_OK;
    }
    nextConfig = 0;
    plugin.emplace(host);
    status = host.register_tick(onTick, nullptr, &token);
    if (status != VISE_OK) {
        plugin.reset();
        return status;
    }
    host.log(VISE_LOG_INFO, "CSJ loaded on VODKA 0.7.5. Waiting for GTA VI 1.0.2.1.");
    return VISE_OK;
}

VISE_PLUGIN_SHUTDOWN(const vise_host_api_v1* api) {
    if (token.id) vise::Host(api).unregister_tick(token);
    token = {};
    plugin.reset();
}
