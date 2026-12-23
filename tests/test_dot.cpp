// Kiểm thử A1: mọi phiên bản phải khớp bản tuần tự.
#include <cmath>
#include <cstdio>
#include <random>
#include <vector>

#include "../src/dot/dot.hpp"

int main() {
    const char* names[] = {"seq", "seq_simd", "reduction", "reduction_simd",
                           "critical", "atomic", "false_sharing", "padded"};
    std::mt19937_64 rng(204);
    std::uniform_real_distribution<double> real(-1, 1);
    std::uniform_int_distribution<int> small(-50, 50);
    int checks = 0, fails = 0;
    for (std::size_t n : {0, 1, 2, 3, 7, 8, 9, 100, 1023, 65537}) {
        std::vector<double> a(n), b(n), x(n), y(n);
        long long exact = 0;
        double mag = 0;
        for (std::size_t i = 0; i < n; ++i) {
            const int u = small(rng), v = small(rng);
            a[i] = u, b[i] = v;  // số nguyên nhỏ: kết quả phải đúng tuyệt đối
            exact += 1LL * u * v;
            x[i] = real(rng), y[i] = real(rng);
            mag += std::fabs(x[i] * y[i]);
        }
        const double ref = dot_seq(x.data(), y.data(), n);
        // Chặn sai số cộng dồn: |sai số| <= n * eps * sum|x_i y_i| (cho cả hai vế)
        const double tol = 2 * n * 2.3e-16 * mag;
        for (const char* name : names)
            for (int p : {1, 2, 3, 4, 8, 13}) {
                checks += 2;
                if (dot_run(name, a.data(), b.data(), n, p) != static_cast<double>(exact)) {
                    ++fails;
                    std::printf("SAI (nguyen) %s n=%zu p=%d\n", name, n, p);
                }
                if (std::fabs(dot_run(name, x.data(), y.data(), n, p) - ref) > tol) {
                    ++fails;
                    std::printf("SAI (thuc) %s n=%zu p=%d\n", name, n, p);
                }
            }
    }
    std::printf("test_dot: %d kiem tra, %d loi\n", checks, fails);
    return fails != 0;
}
