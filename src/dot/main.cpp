// Đo thời gian tích vô hướng, in CSV.
// Ví dụ: build/dot --algo reduction --n 10000000 --threads 4 --reps 7
#include <omp.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <exception>
#include <vector>

#include "../common/util.hpp"
#include "dot.hpp"

int main(int argc, char** argv) try {
    Args args(argc, argv);
    const std::string algo = args.str("algo", "reduction");
    const std::size_t n = args.num("n", 10000000);
    const int p = static_cast<int>(args.num("threads", omp_get_max_threads()));
    const int reps = static_cast<int>(args.num("reps", 7));
    if (n == 0 || p < 1 || reps < 1) throw std::runtime_error("n, threads, reps phai > 0");

    const double t0 = now();
    std::vector<double> a(n), b(n);
    // Công thức theo chỉ số nên dữ liệu giống nhau ở mọi lần chạy.
    for (std::size_t i = 0; i < n; ++i) {
        a[i] = 0.5 + (i * 7919 % 1000) / 1000.0;
        b[i] = 1.5 - (i * 104729 % 1000) / 1000.0;
    }
    const double init = now() - t0;

    // Vector nhỏ chạy quá nhanh so với độ phân giải đồng hồ: lặp lại rồi chia đều.
    const long long def = std::max<long long>(1, 20000000 / static_cast<long long>(n));
    const long long inner = std::max<long long>(1, args.num("inner", def));

    const double ref = dot_seq(a.data(), b.data(), n);
    std::puts("algo,n,threads,rep,init_s,time_s,rel_err");
    for (int r = 0; r <= reps; ++r) {  // lần 0 để làm nóng, không ghi
        double s = 0;
        const double t = now();
        for (long long k = 0; k < inner; ++k) s = dot_run(algo, a.data(), b.data(), n, p);
        const double dt = (now() - t) / inner;
        if (r > 0)
            std::printf("%s,%zu,%d,%d,%.6f,%.9f,%.3e\n", algo.c_str(), n, p, r, init, dt,
                        std::fabs(s - ref) / std::fabs(ref));
    }
} catch (const std::exception& e) {
    std::fprintf(stderr, "Loi: %s\n", e.what());
    return 1;
}
