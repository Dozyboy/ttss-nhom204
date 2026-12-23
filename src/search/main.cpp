// Tìm mẫu trong tệp lớn, in CSV thời gian (stdout).
// Ví dụ: build/search --file data/t64.txt --patterns data/p100.txt --algo ac
//                     --io block --block-kb 16384 --threads 4 --reps 7
// --threads 0: bản tuần tự.   --out tep: ghi vị trí khớp (vi_tri<TAB>mau).
#include <cstdio>
#include <exception>
#include <fstream>
#include <set>

#include "aho_corasick.hpp"
#include "file_io.hpp"
#include "kmp.hpp"
#include "naive.hpp"

// Mỗi dòng một mẫu; bỏ dòng trống và mẫu lặp.
static Patterns load_patterns(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    if (!f) throw std::runtime_error("Khong mo duoc tep mau: " + path);
    Patterns v;
    std::set<std::string> seen;
    for (std::string s; std::getline(f, s);) {
        if (!s.empty() && s.back() == '\r') s.pop_back();
        if (!s.empty() && seen.insert(s).second) v.push_back(s);
    }
    if (v.empty()) throw std::runtime_error("Khong co mau nao");
    return v;
}

// Dấu vân tay FNV-1a của danh sách khớp: so nhanh kết quả giữa các phiên bản.
static std::uint64_t fingerprint(const Matches& ms) {
    std::uint64_t h = 1469598103934665603ull;
    for (const Match& m : ms)
        for (std::uint64_t x : {m.pos, static_cast<std::uint64_t>(m.pat)}) h = (h ^ x) * 1099511628211ull;
    return h;
}

template <class M>
static void bench(const Args& a, const Patterns& pats) {
    const std::string file = a.str("file", ""), io = a.str("io", "whole");
    const bool direct = a.num("direct", 0) != 0;
    const std::size_t block = static_cast<std::size_t>(a.num("block-kb", 16384)) * 1024;
    const int reps = static_cast<int>(a.num("reps", 7));
    ParOptions opt;
    opt.threads = static_cast<int>(a.num("threads", omp_get_max_threads()));
    opt.chunk = static_cast<std::size_t>(a.num("chunk-kb", 0)) * 1024;
    opt.sched = a.str("sched", "static");
    opt.gather = a.str("gather", "local");

    std::puts("algo,file,patterns,io,direct,block_kb,threads,chunk_kb,sched,gather,rep,bytes,matches,"
              "hash,build_s,io_s,compute_s,gather_s,wait_s,total_s,peak_mb");
    for (int r = a.num("warmup", 1) ? 0 : 1; r <= reps; ++r) {  // lần 0 để làm nóng, không ghi
        const double t0 = now();
        const M matcher(pats);
        const double build = now() - t0;
        Timing tm;
        std::uint64_t bytes = 0;
        const Matches ms = search_file(matcher, io, file, direct, block, opt, tm, bytes);
        const double total = now() - t0;
        if (r == 0) continue;
        std::printf("%s,%s,%zu,%s,%d,%zu,%d,%zu,%s,%s,%d,%llu,%zu,%016llx,%.6f,%.6f,%.6f,%.6f,%.6f,%.6f,%.1f\n",
                    a.str("algo", "ac").c_str(), file.c_str(), pats.size(), io.c_str(), direct,
                    io == "whole" ? 0 : block / 1024, opt.threads, opt.chunk / 1024, opt.sched.c_str(),
                    opt.gather.c_str(), r, (unsigned long long)bytes, ms.size(),
                    (unsigned long long)fingerprint(ms), build, tm.io, tm.compute, tm.gather, tm.wait,
                    total, peak_mem_mb());
        std::fflush(stdout);
        if (r == reps && !a.str("out", "").empty()) {
            std::ofstream f(a.str("out", ""), std::ios::binary);
            for (const Match& m : ms) f << m.pos << '\t' << pats[m.pat] << '\n';
        }
    }
}

int main(int argc, char** argv) try {
    const Args a(argc, argv);
    const Patterns pats = load_patterns(a.str("patterns", ""));
    const std::string algo = a.str("algo", "ac");
    if (algo == "ac") bench<AhoCorasick>(a, pats);
    else if (algo == "kmp") bench<Kmp>(a, pats);
    else if (algo == "naive") bench<Naive>(a, pats);
    else throw std::runtime_error("algo phai la kmp, ac hoac naive");
} catch (const std::exception& e) {
    std::fprintf(stderr, "Loi: %s\n", e.what());
    return 1;
}
