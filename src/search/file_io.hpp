// Đọc tệp và ba chiến lược: đọc toàn bộ, đọc theo khối, đọc theo khối với hai bộ đệm.
#pragma once
#include <cstdio>
#include <cstring>
#include <future>
#include <memory>
#include <new>

#include "parallel.hpp"

constexpr std::size_t PAGE = 4096;

struct AlignedDelete {
    void operator()(Byte* p) const { ::operator delete[](p, std::align_val_t{PAGE}); }
};
using Buffer = std::unique_ptr<Byte[], AlignedDelete>;
inline Buffer make_buffer(std::size_t n) {
    return Buffer(static_cast<Byte*>(::operator new[](n, std::align_val_t{PAGE})));
}
inline std::size_t round_up(std::size_t n) { return (n + PAGE - 1) / PAGE * PAGE; }

// direct = true: bỏ qua page cache của Windows (FILE_FLAG_NO_BUFFERING) để đo tốc độ
// đĩa thật. Khi đó địa chỉ bộ đệm và số byte yêu cầu phải là bội của PAGE.
class FileReader {
#ifdef _WIN32
    HANDLE h_;

public:
    FileReader(const std::string& path, bool direct) {
        h_ = CreateFileA(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING,
                         direct ? FILE_FLAG_NO_BUFFERING : FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
        if (h_ == INVALID_HANDLE_VALUE) throw std::runtime_error("Khong mo duoc tep: " + path);
    }
    ~FileReader() { CloseHandle(h_); }
    std::size_t size() const {
        LARGE_INTEGER s;
        if (!GetFileSizeEx(h_, &s)) throw std::runtime_error("Khong lay duoc co tep");
        return static_cast<std::size_t>(s.QuadPart);
    }
    // Đọc tối đa n byte (n là bội của PAGE); trả về ít hơn n khi hết tệp.
    std::size_t read(Byte* dst, std::size_t n) {
        std::size_t got = 0;
        while (got < n) {
            const DWORD want = static_cast<DWORD>(std::min<std::size_t>(n - got, 64u << 20));
            DWORD r = 0;
            if (!ReadFile(h_, dst + got, want, &r, nullptr)) {
                if (GetLastError() == ERROR_HANDLE_EOF) break;
                throw std::runtime_error("Loi doc tep");
            }
            got += r;
            if (r < want) break;
        }
        return got;
    }
#else
    std::FILE* f_;

public:
    FileReader(const std::string& path, bool direct) {
        if (direct) throw std::runtime_error("--direct chi ho tro tren Windows");
        f_ = std::fopen(path.c_str(), "rb");
        if (!f_) throw std::runtime_error("Khong mo duoc tep: " + path);
    }
    ~FileReader() { std::fclose(f_); }
    std::size_t size() const {
        std::fseek(f_, 0, SEEK_END);
        const long s = std::ftell(f_);
        std::fseek(f_, 0, SEEK_SET);
        return static_cast<std::size_t>(s);
    }
    std::size_t read(Byte* dst, std::size_t n) { return std::fread(dst, 1, n, f_); }
#endif
    FileReader(const FileReader&) = delete;
    FileReader& operator=(const FileReader&) = delete;
};

// Chiến lược 1: nạp cả tệp vào RAM rồi tìm.
template <class M>
Matches search_whole(const M& m, const std::string& path, bool direct, const ParOptions& opt,
                     Timing& tm, std::uint64_t& bytes) {
    const double t0 = now();
    FileReader file(path, direct);
    const std::size_t cap = round_up(file.size());
    Buffer buf = make_buffer(cap + PAGE);
    const std::size_t n = file.read(buf.get(), cap);
    tm.io += now() - t0;
    bytes = n;
    Matches out;
    search_region(m, buf.get(), 0, 0, n, 0, opt, out, tm);
    return out;
}

// Chiến lược 2: đọc từng khối cỡ block, giữ lại phần đuôi của khối trước.
// Bố trí bộ đệm: [ ... phần đuôi giữ lại | dữ liệu mới ]
//                            lo          pad           pad + got
template <class M>
Matches search_blocks(const M& m, const std::string& path, bool direct, std::size_t block,
                      const ParOptions& opt, Timing& tm, std::uint64_t& bytes) {
    const std::size_t overlap = m.max_len() - 1, pad = round_up(overlap);
    block = round_up(std::max<std::size_t>(block, 1));
    FileReader file(path, direct);
    Buffer buf = make_buffer(pad + block);
    Byte* data = buf.get() + pad;
    Matches out;
    std::size_t keep = 0;
    bytes = 0;
    for (;;) {
        const double t0 = now();
        const std::size_t got = file.read(data, block);
        tm.io += now() - t0;
        const std::size_t lo = pad - keep;
        // buf[pad] ứng với byte thứ `bytes` của tệp nên base = bytes - pad.
        search_region(m, buf.get(), lo, pad, pad + got,
                      static_cast<std::int64_t>(bytes) - static_cast<std::int64_t>(pad), opt, out, tm);
        bytes += got;
        if (got < block) return out;
        const std::size_t end = pad + got;
        keep = std::min(overlap, end - lo);
        std::memmove(data - keep, buf.get() + end - keep, keep);
    }
}

// Chiến lược 3: hai bộ đệm. Trong khi các luồng OpenMP tìm trên bộ đệm này thì một
// luồng riêng đọc khối tiếp theo vào bộ đệm kia.
template <class M>
Matches search_double(const M& m, const std::string& path, bool direct, std::size_t block,
                      const ParOptions& opt, Timing& tm, std::uint64_t& bytes) {
    const std::size_t overlap = m.max_len() - 1, pad = round_up(overlap);
    block = round_up(std::max<std::size_t>(block, 1));
    FileReader file(path, direct);
    Buffer buf[2] = {make_buffer(pad + block), make_buffer(pad + block)};
    struct Read {
        std::size_t got;
        double time;
    };
    auto fetch = [&](int k) {
        const double t0 = now();
        const std::size_t got = file.read(buf[k].get() + pad, block);
        return Read{got, now() - t0};
    };
    Matches out;
    std::size_t keep = 0;
    bytes = 0;
    Read cur = fetch(0);
    tm.io += cur.time;
    for (int k = 0;; k ^= 1) {
        const std::size_t lo = pad - keep, end = pad + cur.got;
        const bool last = cur.got < block;
        std::future<Read> next;
        if (!last) {
            // Chép phần đuôi trước. Luồng đọc chỉ ghi từ pad trở đi nên không đụng vùng này.
            keep = std::min(overlap, end - lo);
            std::memcpy(buf[k ^ 1].get() + pad - keep, buf[k].get() + end - keep, keep);
            next = std::async(std::launch::async, fetch, k ^ 1);
        }
        search_region(m, buf[k].get(), lo, pad, end,
                      static_cast<std::int64_t>(bytes) - static_cast<std::int64_t>(pad), opt, out, tm);
        bytes += cur.got;
        if (last) return out;
        const double t0 = now();
        cur = next.get();
        tm.wait += now() - t0;
        tm.io += cur.time;
    }
}

template <class M>
Matches search_file(const M& m, const std::string& io, const std::string& path, bool direct,
                    std::size_t block, const ParOptions& opt, Timing& tm, std::uint64_t& bytes) {
    if (io == "whole") return search_whole(m, path, direct, opt, tm, bytes);
    if (io == "block") return search_blocks(m, path, direct, block, opt, tm, bytes);
    if (io == "double") return search_double(m, path, direct, block, opt, tm, bytes);
    throw std::runtime_error("io phai la whole, block hoac double");
}
