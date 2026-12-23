#include "dot.hpp"

#include <omp.h>

#include <stdexcept>
#include <vector>

// Bản tuần tự: mốc để tính speedup.
double dot_seq(const double* a, const double* b, std::size_t n) {
    double s = 0;
    for (std::size_t i = 0; i < n; ++i) s += a[i] * b[i];
    return s;
}

// Tuần tự nhưng cho phép trình biên dịch dùng lệnh SIMD (AVX: 4 double/lệnh).
double dot_seq_simd(const double* a, const double* b, std::size_t n) {
    double s = 0;
#pragma omp simd reduction(+ : s)
    for (std::size_t i = 0; i < n; ++i) s += a[i] * b[i];
    return s;
}

// Mỗi luồng có một bản s riêng, OpenMP cộng lại ở cuối.
double dot_reduction(const double* a, const double* b, std::size_t n, int p) {
    double s = 0;
#pragma omp parallel for num_threads(p) schedule(static) reduction(+ : s)
    for (std::size_t i = 0; i < n; ++i) s += a[i] * b[i];
    return s;
}

// Hai mức song song: đa luồng và SIMD trong từng luồng.
double dot_reduction_simd(const double* a, const double* b, std::size_t n, int p) {
    double s = 0;
#pragma omp parallel for simd num_threads(p) schedule(static) reduction(+ : s)
    for (std::size_t i = 0; i < n; ++i) s += a[i] * b[i];
    return s;
}

// Tự viết lại reduction: tổng cục bộ, mỗi luồng vào critical đúng một lần.
double dot_critical(const double* a, const double* b, std::size_t n, int p) {
    double s = 0;
#pragma omp parallel num_threads(p)
    {
        double local = 0;
#pragma omp for schedule(static) nowait
        for (std::size_t i = 0; i < n; ++i) local += a[i] * b[i];
#pragma omp critical
        s += local;
    }
    return s;
}

// PHẢN VÍ DỤ: đồng bộ ở từng phần tử, đúng nhưng rất chậm.
double dot_atomic(const double* a, const double* b, std::size_t n, int p) {
    double s = 0;
#pragma omp parallel for num_threads(p) schedule(static)
    for (std::size_t i = 0; i < n; ++i) {
        const double t = a[i] * b[i];
#pragma omp atomic
        s += t;
    }
    return s;
}

// Mỗi luồng cộng vào ô riêng sum[tid * stride]. volatile buộc ghi ra bộ nhớ ở
// mỗi vòng lặp; nếu không, trình biên dịch giữ tổng trong thanh ghi và hiệu
// ứng false sharing biến mất.
static double dot_slots(const double* a, const double* b, std::size_t n, int p,
                        std::size_t stride) {
    std::vector<double> sum(static_cast<std::size_t>(p) * stride + stride, 0.0);
#pragma omp parallel num_threads(p)
    {
        volatile double* slot = &sum[omp_get_thread_num() * stride];
#pragma omp for schedule(static)
        for (std::size_t i = 0; i < n; ++i) *slot = *slot + a[i] * b[i];
    }
    double s = 0;
    for (int t = 0; t < p; ++t) s += sum[t * stride];
    return s;
}

// PHẢN VÍ DỤ: các ô kề nhau, 8 ô nằm chung một cache line 64 byte.
double dot_false_sharing(const double* a, const double* b, std::size_t n, int p) {
    return dot_slots(a, b, n, p, 1);
}

// Giãn cách 16 double = 128 byte: hai luồng không bao giờ chung cache line.
double dot_padded(const double* a, const double* b, std::size_t n, int p) {
    return dot_slots(a, b, n, p, 16);
}

double dot_run(const std::string& name, const double* a, const double* b,
               std::size_t n, int p) {
    if (name == "seq") return dot_seq(a, b, n);
    if (name == "seq_simd") return dot_seq_simd(a, b, n);
    if (name == "reduction") return dot_reduction(a, b, n, p);
    if (name == "reduction_simd") return dot_reduction_simd(a, b, n, p);
    if (name == "critical") return dot_critical(a, b, n, p);
    if (name == "atomic") return dot_atomic(a, b, n, p);
    if (name == "false_sharing") return dot_false_sharing(a, b, n, p);
    if (name == "padded") return dot_padded(a, b, n, p);
    throw std::runtime_error("Khong co phien ban: " + name);
}
