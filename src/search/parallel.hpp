// Tìm song song trên một vùng nhớ: chia khối, gối đầu, gom kết quả.
#pragma once
#include <omp.h>

#include <algorithm>
#include <stdexcept>

#include "../common/util.hpp"
#include "match.hpp"

struct ParOptions {
    int threads = 0;             // 0: chạy tuần tự, không tạo vùng song song
    std::size_t chunk = 0;       // cỡ khối (byte); 0: chia đều, mỗi luồng một khối
    std::string sched = "static";   // static | dynamic
    std::string gather = "local";   // local: gom bằng prefix sum | critical: vector chung
};

struct Timing {
    double io = 0;       // đọc tệp
    double compute = 0;  // quét văn bản
    double gather = 0;   // ghép kết quả
    double wait = 0;     // (hai bộ đệm) luồng chính chờ luồng đọc
};

// Tìm các lần khớp có byte cuối trong buf[own, end). Vùng buf[lo, own) là ngữ cảnh
// bên trái đã có sẵn trong bộ nhớ (phần cuối của khối đọc trước).
// Kết quả nối vào out, đúng thứ tự như bản tuần tự.
template <class M>
void search_region(const M& matcher, const Byte* buf, std::size_t lo, std::size_t own,
                   std::size_t end, std::int64_t base, const ParOptions& opt,
                   Matches& out, Timing& tm) {
    const std::size_t overlap = matcher.max_len() - 1;
    if (own >= end) return;
    // Lùi tối đa overlap byte để khởi động automat, không vượt quá lo.
    auto warm = [&](std::size_t b) { return b - std::min(overlap, b - lo); };

    double t0 = now();
    if (opt.threads <= 0) {
        matcher.scan(buf, warm(own), own, end, base, out);
        tm.compute += now() - t0;
        return;
    }

    const std::size_t n = end - own;
    const std::size_t p = static_cast<std::size_t>(opt.threads);
    const std::size_t size = opt.chunk ? opt.chunk : (n + p - 1) / p;
    const std::int64_t chunks = static_cast<std::int64_t>((n + size - 1) / size);
    if (opt.sched != "static" && opt.sched != "dynamic")
        throw std::runtime_error("sched phai la static hoac dynamic");
    omp_set_schedule(opt.sched == "dynamic" ? omp_sched_dynamic : omp_sched_static, 1);

    if (opt.gather == "critical") {
        // Phương án so sánh: mọi luồng đẩy từng kết quả vào một vector chung.
        Matches shared;
#pragma omp parallel for num_threads(opt.threads) schedule(runtime)
        for (std::int64_t c = 0; c < chunks; ++c) {
            const std::size_t b = own + c * size, e = std::min(b + size, end);
            Matches local;
            matcher.scan(buf, warm(b), b, e, base, local);
            for (const Match& m : local) {
#pragma omp critical(push_match)
                shared.push_back(m);
            }
        }
        tm.compute += now() - t0;
        t0 = now();
        // Thứ tự phụ thuộc lịch chạy nên phải sắp xếp lại.
        std::sort(shared.begin(), shared.end(), [](const Match& x, const Match& y) {
            return x.pos != y.pos ? x.pos < y.pos : x.pat < y.pat;
        });
        out.insert(out.end(), shared.begin(), shared.end());
        tm.gather += now() - t0;
        return;
    }
    if (opt.gather != "local") throw std::runtime_error("gather phai la local hoac critical");

    // Mỗi khối có vector riêng: không luồng nào ghi vào dữ liệu của luồng khác.
    std::vector<Matches> part(chunks);
#pragma omp parallel for num_threads(opt.threads) schedule(runtime)
    for (std::int64_t c = 0; c < chunks; ++c) {
        const std::size_t b = own + c * size, e = std::min(b + size, end);
        Matches local;  // biến cục bộ, tránh false sharing giữa các phần tử của part
        matcher.scan(buf, warm(b), b, e, base, local);
        part[c] = std::move(local);
    }
    tm.compute += now() - t0;

    t0 = now();
    // Prefix sum theo số khối cho biết khối c ghi từ vị trí nào => chép song song được.
    std::vector<std::size_t> offset(chunks + 1, out.size());
    for (std::int64_t c = 0; c < chunks; ++c) offset[c + 1] = offset[c] + part[c].size();
    out.resize(offset[chunks]);
#pragma omp parallel for num_threads(opt.threads) schedule(static)
    for (std::int64_t c = 0; c < chunks; ++c)
        std::copy(part[c].begin(), part[c].end(), out.begin() + offset[c]);
    tm.gather += now() - t0;
}
