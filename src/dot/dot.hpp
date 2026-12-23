// Bài chung A1: tích vô hướng s = sum a[i]*b[i].
#pragma once
#include <cstddef>
#include <string>

double dot_seq(const double* a, const double* b, std::size_t n);
double dot_seq_simd(const double* a, const double* b, std::size_t n);
double dot_reduction(const double* a, const double* b, std::size_t n, int p);
double dot_reduction_simd(const double* a, const double* b, std::size_t n, int p);
double dot_critical(const double* a, const double* b, std::size_t n, int p);
double dot_atomic(const double* a, const double* b, std::size_t n, int p);
double dot_false_sharing(const double* a, const double* b, std::size_t n, int p);
double dot_padded(const double* a, const double* b, std::size_t n, int p);

// Gọi theo tên; bản tuần tự bỏ qua p.
double dot_run(const std::string& name, const double* a, const double* b,
               std::size_t n, int p);
