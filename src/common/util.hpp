// Tiện ích dùng chung: đồng hồ, đọc tham số dòng lệnh, bộ nhớ đỉnh.
#pragma once
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <map>
#include <stdexcept>
#include <string>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <psapi.h>
#else
#include <sys/resource.h>
#endif

// Không dùng omp_get_wtime: trên MinGW nó chỉ có độ phân giải khoảng 1 ms.
inline double now() {
    using namespace std::chrono;
    return duration<double>(steady_clock::now().time_since_epoch()).count();
}

// Bộ nhớ vật lý đỉnh của tiến trình (MB).
inline double peak_mem_mb() {
#ifdef _WIN32
    PROCESS_MEMORY_COUNTERS c{};
    GetProcessMemoryInfo(GetCurrentProcess(), &c, sizeof c);
    return c.PeakWorkingSetSize / 1048576.0;
#else
    rusage r{};
    getrusage(RUSAGE_SELF, &r);
    return r.ru_maxrss / 1024.0;
#endif
}

// Tham số dạng: --ten gia_tri
class Args {
    std::map<std::string, std::string> kv_;

public:
    Args(int argc, char** argv) {
        for (int i = 1; i < argc; i += 2) {
            std::string k = argv[i];
            if (k.rfind("--", 0) != 0 || i + 1 >= argc)
                throw std::runtime_error("Tham so sai: " + k);
            kv_[k.substr(2)] = argv[i + 1];
        }
    }
    std::string str(const std::string& k, const std::string& def) const {
        auto it = kv_.find(k);
        return it == kv_.end() ? def : it->second;
    }
    long long num(const std::string& k, long long def) const {
        auto it = kv_.find(k);
        return it == kv_.end() ? def : std::stoll(it->second);
    }
};
