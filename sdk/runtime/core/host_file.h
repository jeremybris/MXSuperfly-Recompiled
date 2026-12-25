#pragma once
#include <cstdio>
#include <filesystem>
#include <string>

#ifndef _WIN32
#include <fcntl.h>
#include <sys/file.h>
#include <unistd.h>
#else
#include <share.h>
#endif

// a file by its path, whatever letters are in it: the name is wide on Windows, UTF-8 on Linux; mode as fopen's
inline std::FILE* OpenHostFile(const std::filesystem::path& path, const char* mode) {
#ifdef _WIN32
    return _wfopen(path.c_str(), std::wstring(mode, mode + std::char_traits<char>::length(mode)).c_str());
#else
    return std::fopen(path.c_str(), (std::string(mode) + "e").c_str());
#endif
}

// opened for writing by one copy of the game at a time, null while another has it; "ab" or "wb"
inline std::FILE* OpenOwnFile(const std::filesystem::path& path, const char* mode) {
#ifdef _WIN32
    return _wfsopen(path.c_str(), std::wstring(mode, mode + std::char_traits<char>::length(mode)).c_str(), _SH_DENYWR);
#else
    // locked before it is cut: another copy may be reading what it holds
    int fd = ::open(path.c_str(), O_WRONLY | O_CREAT | O_APPEND | O_CLOEXEC, 0644);
    if (fd < 0) return nullptr;
    std::FILE* f = nullptr;
    if (::flock(fd, LOCK_EX | LOCK_NB) == 0 && (mode[0] != 'w' || ::ftruncate(fd, 0) == 0)) f = ::fdopen(fd, "ab");
    if (!f) ::close(fd);
    return f;
#endif
}
