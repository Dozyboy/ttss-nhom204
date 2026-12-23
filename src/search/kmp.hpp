// Knuth-Morris-Pratt: một mẫu, O(n + m).
#pragma once
#include <stdexcept>

#include "match.hpp"

class Kmp {
    std::string p_;
    std::vector<std::uint32_t> fail_;

public:
    explicit Kmp(const Patterns& pats) {
        if (pats.size() != 1) throw std::runtime_error("KMP chi nhan dung mot mau");
        p_ = pats[0];
        // fail_[i]: độ dài tiền tố thực sự dài nhất của p[0..i] cũng là hậu tố của nó.
        fail_.assign(p_.size(), 0);
        for (std::size_t i = 1, k = 0; i < p_.size(); ++i) {
            while (k > 0 && p_[i] != p_[k]) k = fail_[k - 1];
            if (p_[i] == p_[k]) ++k;
            fail_[i] = static_cast<std::uint32_t>(k);
        }
    }
    std::size_t max_len() const { return p_.size(); }
    const std::vector<std::uint32_t>& fail() const { return fail_; }

    void scan(const Byte* buf, std::size_t from, std::size_t own, std::size_t to,
              std::int64_t base, Matches& out) const {
        const Byte* p = reinterpret_cast<const Byte*>(p_.data());
        const std::size_t m = p_.size();
        std::size_t k = 0;  // số ký tự của mẫu đang khớp
        for (std::size_t i = from; i < to; ++i) {
            while (k > 0 && buf[i] != p[k]) k = fail_[k - 1];
            if (buf[i] == p[k]) ++k;
            if (k == m) {
                if (i >= own)
                    out.push_back({static_cast<std::uint64_t>(base + (std::int64_t)(i + 1 - m)), 0});
                k = fail_[k - 1];  // tiếp tục, để không bỏ sót các lần khớp chồng lấn
            }
        }
    }
};
