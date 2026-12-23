// Vét cạn: chậm nhưng hiển nhiên đúng, dùng làm đối chứng khi kiểm thử.
#pragma once
#include <algorithm>
#include <cstring>
#include <numeric>

#include "match.hpp"

class Naive {
    Patterns pats_;
    std::vector<std::uint32_t> order_;  // chỉ số mẫu, dài trước
    std::size_t max_len_ = 0;

public:
    explicit Naive(const Patterns& p) : pats_(p), order_(p.size()) {
        std::iota(order_.begin(), order_.end(), 0u);
        std::stable_sort(order_.begin(), order_.end(), [&](auto x, auto y) {
            return pats_[x].size() > pats_[y].size();
        });
        for (auto& s : pats_) max_len_ = std::max(max_len_, s.size());
    }
    std::size_t max_len() const { return max_len_; }

    void scan(const Byte* buf, std::size_t from, std::size_t own, std::size_t to,
              std::int64_t base, Matches& out) const {
        for (std::size_t i = own; i < to; ++i)  // i là byte cuối
            for (auto id : order_) {
                const std::size_t m = pats_[id].size();
                if (i + 1 >= from + m && std::memcmp(buf + i + 1 - m, pats_[id].data(), m) == 0)
                    out.push_back({static_cast<std::uint64_t>(base + (std::int64_t)(i + 1 - m)), id});
            }
    }
};
