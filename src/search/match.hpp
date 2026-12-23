// Kiểu dữ liệu chung cho bài tìm mẫu.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

using Byte = unsigned char;
using Patterns = std::vector<std::string>;

// Một lần khớp: vị trí byte ĐẦU TIÊN trong tệp và số thứ tự mẫu.
struct Match {
    std::uint64_t pos;
    std::uint32_t pat;
    bool operator==(const Match& o) const { return pos == o.pos && pat == o.pat; }
};
using Matches = std::vector<Match>;

// Quy ước chung của các bộ tìm (Naive, Kmp, AhoCorasick):
//   scan(buf, from, own, to, base, out)
// - quét buf[from, to) từ trạng thái ban đầu;
// - chỉ ghi nhận lần khớp có byte CUỐI nằm trong [own, to);
// - base là vị trí trong tệp ứng với buf[0].
// Kết quả theo thứ tự byte cuối tăng dần; cùng byte cuối thì mẫu dài trước.
