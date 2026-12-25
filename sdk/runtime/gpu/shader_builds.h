// Shaders and pipelines built off the render thread.
#pragma once
#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <d3dcommon.h>
#include <wrl/client.h>
#else
#include "gpu/win_types.h"
#endif

#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <mutex>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace gpu {

// longest a frame missing draws keeps the last whole frame on screen
constexpr auto kHoldMax = std::chrono::milliseconds(200);

// runs job on a build thread
void PostBuild(std::function<void()> job);
// drops the jobs not started and waits for the running ones, before the renderer they reach goes
void DropBuilds();

// Records kept from one session to the next in CacheDir()/shadercache, any thread. Only this very executable reads them
// back; what a kill cut short is dropped.
class RecordFile {
public:
    ~RecordFile();
    // hands each record to take, then opens the file for more; the name is without folder or extension
    void Open(const std::string& name, const std::function<void(const uint8_t*, size_t)>& take);
    void Append(const void* data, size_t size, const void* more = nullptr, size_t more_size = 0);

private:
    FILE* f_ = nullptr;
    std::mutex lock_;
};

struct PsoKey;
// the pipelines past sessions drew with, to build before the title asks for them
class PipelineList {
public:
    std::vector<PsoKey> Open(const std::string& name);
    void Add(const PsoKey& k);  // the render thread

private:
    RecordFile file_;
    std::unordered_set<uint64_t> known_;
};

// Shaders by source hash, any thread. Register keeps the source, Code compiles it the first time it is asked for.
class ShaderBuilds {
public:
    // null with the errors when it fails
    using Compiler = Microsoft::WRL::ComPtr<ID3DBlob> (*)(const std::string& src, const std::string& entry,
                                                          const std::string& profile, std::string& errors);
    explicit ShaderBuilds(Compiler compiler = CompileDxbc) : compiler_(compiler) {}
    uint64_t Register(std::string src, const char* entry, const char* profile);
    ID3DBlob* Code(uint64_t hash);  // null when it does not compile, the errors logged once
    bool Ready(uint64_t hash);      // Code returns at once
    void Keep(const std::string& name);  // past sessions' shaders are there from the start, new ones are saved

private:
    static Microsoft::WRL::ComPtr<ID3DBlob> CompileDxbc(const std::string& src, const std::string& entry,
                                                        const std::string& profile, std::string& errors);
    enum class State { Source, Compiling, Done };
    struct Shader {
        std::string text;
        std::string entry;
        std::string profile;
        Microsoft::WRL::ComPtr<ID3DBlob> code;
        State state = State::Source;
    };
    Compiler compiler_;
    std::unordered_map<uint64_t, Shader> shaders_;
    std::mutex lock_;
    std::condition_variable done_;
    RecordFile file_;
};

}  // namespace gpu
