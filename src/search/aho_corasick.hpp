// Aho-Corasick: nhiều mẫu cùng lúc, mỗi byte văn bản đúng một phép chuyển trạng thái.
#pragma once
#include <algorithm>
#include <stdexcept>

#include "match.hpp"

class AhoCorasick {
    static constexpr std::uint32_t OUT = 0x80000000u;  // bit đánh dấu trạng thái có khớp
    std::vector<std::uint32_t> next_;       // next_[s*256 + c]: trạng thái kế tiếp (kèm bit OUT)
    std::vector<std::uint32_t> out_begin_;  // các mẫu kết thúc tại s nằm ở
    std::vector<std::uint32_t> out_list_;   //   out_list_[out_begin_[s] .. out_begin_[s+1])
    std::vector<std::uint32_t> len_;
    std::size_t max_len_ = 0;

public:
    explicit AhoCorasick(const Patterns& pats) {
        constexpr std::uint32_t NONE = 0xFFFFFFFFu;
        // Bước 1: dựng trie.
        std::vector<std::vector<std::uint32_t>> out(1);
        next_.assign(256, NONE);
        for (std::uint32_t id = 0; id < pats.size(); ++id) {
            if (pats[id].empty()) throw std::runtime_error("Mau rong");
            std::uint32_t s = 0;
            for (char ch : pats[id]) {
                const std::size_t e = s * std::size_t{256} + static_cast<Byte>(ch);
                if (next_[e] == NONE) {
                    next_[e] = static_cast<std::uint32_t>(out.size());
                    out.emplace_back();
                    next_.resize(next_.size() + 256, NONE);
                }
                s = next_[e];
            }
            out[s].push_back(id);
            len_.push_back(static_cast<std::uint32_t>(pats[id].size()));
            max_len_ = std::max(max_len_, pats[id].size());
        }
        // Bước 2: duyệt BFS, tính liên kết thất bại và điền kín bảng chuyển.
        const std::size_t states = out.size();
        std::vector<std::uint32_t> fail(states, 0), queue;
        queue.reserve(states);
        for (int c = 0; c < 256; ++c) {
            if (next_[c] == NONE) next_[c] = 0;
            else queue.push_back(next_[c]);
        }
        for (std::size_t h = 0; h < queue.size(); ++h) {
            const std::size_t s = queue[h], f = fail[s];
            // f nông hơn s nên out[f] đã hoàn chỉnh; nối vào sau => mẫu dài trước.
            out[s].insert(out[s].end(), out[f].begin(), out[f].end());
            for (int c = 0; c < 256; ++c) {
                std::uint32_t& t = next_[s * 256 + c];
                if (t == NONE) t = next_[f * 256 + c];
                else {
                    fail[t] = next_[f * 256 + c];
                    queue.push_back(t);
                }
            }
        }
        // Bước 3: dàn phẳng danh sách khớp, gắn bit OUT vào mục chuyển.
        out_begin_.push_back(0);
        for (auto& v : out) {
            out_list_.insert(out_list_.end(), v.begin(), v.end());
            out_begin_.push_back(static_cast<std::uint32_t>(out_list_.size()));
        }
        for (auto& t : next_)
            if (!out[t].empty()) t |= OUT;
    }
    std::size_t max_len() const { return max_len_; }
    std::size_t states() const { return next_.size() / 256; }

    void scan(const Byte* buf, std::size_t from, std::size_t own, std::size_t to,
              std::int64_t base, Matches& out) const {
        const std::uint32_t* next = next_.data();
        std::uint32_t s = 0;
        for (std::size_t i = from; i < to; ++i) {
            const std::uint32_t t = next[s * std::size_t{256} + buf[i]];
            s = t & ~OUT;
            if ((t & OUT) && i >= own)
                for (std::uint32_t k = out_begin_[s]; k < out_begin_[s + 1]; ++k) {
                    const std::uint32_t id = out_list_[k];
                    out.push_back({static_cast<std::uint64_t>(base + (std::int64_t)(i + 1 - len_[id])), id});
                }
        }
    }
};
