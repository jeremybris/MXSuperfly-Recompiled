#pragma once
#include <cstdlib>
#include <filesystem>

// diagnostics switched on by environment variables, read once
namespace diag {

// XBE_PERF set: perf log lines once a second and the read-backs named
inline bool Perf() {
    static const bool on = std::getenv("XBE_PERF") != nullptr;
    return on;
}

// XBE_FRAMES: a file that gets one line for each frame shown or held, with where its time went (local change)
inline const wchar_t* Frames() {
    static const wchar_t* v = _wgetenv(L"XBE_FRAMES");
    return v;
}

// XBE_CAPTURE_DIR: where F3 saves a frame, empty: captures beside the exe
inline const std::filesystem::path& CaptureDir() {
    static const std::filesystem::path dir = [] {
        const wchar_t* v = _wgetenv(L"XBE_CAPTURE_DIR");
        return v ? std::filesystem::path(v) : std::filesystem::path();
    }();
    return dir;
}

}  // namespace diag
