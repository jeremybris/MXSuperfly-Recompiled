#include "gpu/shader_builds.h"

#ifdef _WIN32
#include <d3dcompiler.h>
#else
#include <sys/stat.h>
#endif

#include <algorithm>
#include <cstring>
#include <deque>
#include <filesystem>
#include <thread>

#include "app/app.h"
#include "core/host_file.h"
#include "core/log.h"
#include "gpu/backend_common.h"
#include "gpu/shaders.h"

using Microsoft::WRL::ComPtr;

namespace gpu {

namespace {

struct Pool {
    std::mutex lock;
    std::condition_variable wake;
    std::condition_variable idle;  // running fell to 0
    std::deque<std::function<void()>> jobs;
    bool started = false;
    int running = 0;
};

// never freed: build threads may still run when the process exits
Pool& Builds() {
    static Pool* p = new Pool;
    return *p;
}

void Run() {
    Pool& p = Builds();
    for (;;) {
        std::function<void()> job;
        {
            std::unique_lock lock(p.lock);
            p.wake.wait(lock, [&] { return !p.jobs.empty(); });
            job = std::move(p.jobs.front());
            p.jobs.pop_front();
            p.running++;
        }
        job();
        std::lock_guard lock(p.lock);
        if (--p.running == 0) p.idle.notify_all();
    }
}

void StartThreads() {
    // the title's thread, the render thread and audio keep theirs
    int cores = int(std::thread::hardware_concurrency());
    int n = std::clamp(cores - 3, 1, 4);
    for (int i = 0; i < n; i++) std::thread(Run).detach();
    LOGR("Shader build threads: %d", n);
}

}  // namespace

void PostBuild(std::function<void()> job) {
    Pool& p = Builds();
    {
        std::lock_guard lock(p.lock);
        p.jobs.push_back(std::move(job));
        if (!p.started) StartThreads();
        p.started = true;
    }
    p.wake.notify_one();
}

void DropBuilds() {
    Pool& p = Builds();
    std::unique_lock lock(p.lock);
    p.jobs.clear();
    p.idle.wait(lock, [&] { return p.running == 0; });
}

ComPtr<ID3DBlob> ShaderBuilds::CompileDxbc(const std::string& src, const std::string& entry,
                                           const std::string& profile, std::string& errors) {
#ifdef _WIN32
    ComPtr<ID3DBlob> code;
    ComPtr<ID3DBlob> err;
    HRESULT hr = D3DCompile(src.data(), src.size(), nullptr, nullptr, nullptr, entry.c_str(), profile.c_str(),
                            D3DCOMPILE_OPTIMIZATION_LEVEL1, 0, &code, &err);
    if (SUCCEEDED(hr)) return code;
    if (err) errors = static_cast<const char*>(err->GetBufferPointer());
#else
    errors = "no Direct3D here";
#endif
    return nullptr;
}

uint64_t ShaderBuilds::Register(std::string src, const char* entry, const char* profile) {
    // one source can hold several entry points
    uint64_t profile_seed = Hash(profile, std::strlen(profile));
    uint64_t entry_seed = Hash(entry, std::strlen(entry), profile_seed);
    uint64_t hash = Hash(src.data(), src.size(), entry_seed);
    std::lock_guard lock(lock_);
    auto [it, fresh] = shaders_.try_emplace(hash);
    if (fresh) {
        it->second.text = std::move(src);
        it->second.entry = entry;
        it->second.profile = profile;
    }
    return hash;
}

namespace {

struct RecordHeader {
    uint32_t size;
    uint32_t check;
};
constexpr uint32_t kRecordMax = 16u << 20;

uint32_t Check(const uint8_t* p, size_t n) {
    uint64_t h = Hash(p, n);
    return uint32_t(h ^ h >> 32);
}

// the link's time stamp: another build may write its shaders or keys differently
// (Linux: the executable file's size and time)
uint64_t BuildId() {
#ifndef _WIN32
    struct stat s {};
    ::stat("/proc/self/exe", &s);
    const int64_t of[] = {int64_t(s.st_size), int64_t(s.st_mtim.tv_sec), int64_t(s.st_mtim.tv_nsec)};
    return Hash(of, sizeof(of));
#else
    auto base = reinterpret_cast<const uint8_t*>(GetModuleHandleW(nullptr));
    auto nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(base + reinterpret_cast<const IMAGE_DOS_HEADER*>(base)->e_lfanew);
    return uint64_t(nt->FileHeader.TimeDateStamp) << 32 | nt->OptionalHeader.SizeOfImage;
#endif
}

}  // namespace

RecordFile::~RecordFile() {
    if (f_) std::fclose(f_);
}

void RecordFile::Open(const std::string& name, const std::function<void(const uint8_t*, size_t)>& take) {
    std::lock_guard lock(lock_);
    if (f_) return;
    std::error_code ec;
    std::filesystem::path dir = app::CacheDir() / "shadercache";
    std::filesystem::create_directories(dir, ec);
    std::filesystem::path path = dir / (name + ".bin");
    std::vector<uint8_t> data;
    if (FILE* f = OpenHostFile(path, "rb")) {
        std::fseek(f, 0, SEEK_END);
        long size = std::ftell(f);
        std::fseek(f, 0, SEEK_SET);
        data.resize(size > 0 ? size_t(size) : 0);
        data.resize(std::fread(data.data(), 1, data.size(), f));
        std::fclose(f);
    }
    const uint64_t id = BuildId();
    size_t good = 0;
    if (data.size() >= sizeof(id) && !std::memcmp(data.data(), &id, sizeof(id))) {
        good = sizeof(id);
        RecordHeader h;
        while (good + sizeof(h) <= data.size()) {
            std::memcpy(&h, data.data() + good, sizeof(h));
            const uint8_t* p = data.data() + good + sizeof(h);
            if (h.size > kRecordMax || h.size > data.size() - good - sizeof(h) || Check(p, h.size) != h.check) break;
            take(p, h.size);
            good += sizeof(h) + h.size;
        }
        if (good < data.size()) std::filesystem::resize_file(path, good, ec);
    }
    // a second copy of the game running keeps nothing
    f_ = OpenOwnFile(path, good ? "ab" : "wb");
    if (f_ && !good) {
        std::fwrite(&id, sizeof(id), 1, f_);
        std::fflush(f_);
    }
}

void RecordFile::Append(const void* data, size_t size, const void* more, size_t more_size) {
    std::vector<uint8_t> r(sizeof(RecordHeader) + size + more_size);
    uint8_t* p = r.data() + sizeof(RecordHeader);
    std::memcpy(p, data, size);
    if (more_size) std::memcpy(p + size, more, more_size);
    RecordHeader h{uint32_t(size + more_size), Check(p, size + more_size)};
    std::memcpy(r.data(), &h, sizeof(h));
    std::lock_guard lock(lock_);
    if (!f_ || h.size > kRecordMax) return;
    std::fwrite(r.data(), 1, r.size(), f_);
    std::fflush(f_);
}

std::vector<PsoKey> PipelineList::Open(const std::string& name) {
    std::vector<PsoKey> keys;
    file_.Open(name, [&](const uint8_t* p, size_t n) {
        PsoKey k;
        if (n != sizeof(k)) return;
        std::memcpy(&k, p, n);
        if (known_.insert(Hash(&k, sizeof(k))).second) keys.push_back(k);
    });
    return keys;
}

void PipelineList::Add(const PsoKey& k) {
    if (known_.insert(Hash(&k, sizeof(k))).second) file_.Append(&k, sizeof(k));
}

void ShaderBuilds::Keep(const std::string& name) {
    size_t n = 0;
    file_.Open(name, [&](const uint8_t* p, size_t size) {
        uint64_t hash;
        if (size <= sizeof(hash)) return;
        std::memcpy(&hash, p, sizeof(hash));
        ComPtr<ID3DBlob> code;
#ifdef _WIN32
        if (FAILED(D3DCreateBlob(size - sizeof(hash), &code))) return;
#else
        code.Attach(new ID3DBlob(size - sizeof(hash)));
#endif
        std::memcpy(code->GetBufferPointer(), p + sizeof(hash), size - sizeof(hash));
        std::lock_guard lock(lock_);
        Shader& s = shaders_[hash];
        if (s.state != State::Source) return;
        s.code = std::move(code);
        s.state = State::Done;
        n++;
    });
    LOGR("Shaders kept from earlier sessions: %zu", n);
}

bool ShaderBuilds::Ready(uint64_t hash) {
    std::lock_guard lock(lock_);
    auto it = shaders_.find(hash);  // one not registered yet must stay unknown, Register gives it its source
    return it != shaders_.end() && it->second.state == State::Done;
}

ID3DBlob* ShaderBuilds::Code(uint64_t hash) {
    std::unique_lock lock(lock_);
    Shader& s = shaders_[hash];
    done_.wait(lock, [&] { return s.state != State::Compiling; });
    if (s.state == State::Done) return s.code.Get();
    s.state = State::Compiling;
    lock.unlock();
    std::string errors;
    ComPtr<ID3DBlob> code = compiler_(s.text, s.entry, s.profile, errors);
    if (!code) {
        LOGE("%s compile failed: %s", s.profile.c_str(), errors.c_str());
        LOGE("%s", s.text.c_str());
    }
    if (code) file_.Append(&hash, sizeof(hash), code->GetBufferPointer(), code->GetBufferSize());
    lock.lock();
    s.code = std::move(code);
    s.text = {};
    s.state = State::Done;
    done_.notify_all();
    return s.code.Get();
}

}  // namespace gpu
