#pragma once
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
