// Kiểm thử A2: mọi phiên bản phải cho đúng danh sách vị trí như bản vét cạn.
#include <cstdio>
#include <fstream>
#include <random>
#include <set>

#include "../src/search/aho_corasick.hpp"
#include "../src/search/file_io.hpp"
#include "../src/search/kmp.hpp"
#include "../src/search/naive.hpp"

static long long checks = 0, fails = 0;
static void expect(bool ok, const std::string& what) {
    ++checks;
    if (!ok && ++fails <= 20) std::printf("SAI: %s\n", what.c_str());
}
static const Byte* bytes_of(const std::string& s) { return reinterpret_cast<const Byte*>(s.data()); }

static Matches oracle(const std::string& text, const Patterns& ps) {
    Matches r;
    Naive(ps).scan(bytes_of(text), 0, 0, text.size(), 0, r);
    return r;
}
static Matches by_pos(Matches v) {
    std::sort(v.begin(), v.end(), [](auto& x, auto& y) {
        return x.pos != y.pos ? x.pos < y.pos : x.pat < y.pat;
    });
    return v;
}

template <class M>
static void check_memory(const std::string& text, const Patterns& ps, const std::string& tag) {
    const Matches want = oracle(text, ps);
    const M m(ps);
    for (int p : {0, 1, 2, 3, 4, 8, 13})
        for (std::size_t chunk : {0, 1, 2, 5, 64})
            for (const char* sched : {"static", "dynamic"})
                for (const char* gather : {"local", "critical"}) {
                    ParOptions o;
                    o.threads = p, o.chunk = chunk, o.sched = sched, o.gather = gather;
                    Matches got;
                    Timing tm;
                    search_region(m, bytes_of(text), 0, 0, text.size(), 0, o, got, tm);
                    const bool sorted = p > 0 && o.gather == "critical";
                    expect(got == (sorted ? by_pos(want) : want),
                           tag + " p=" + std::to_string(p) + " chunk=" + std::to_string(chunk) + " " +
                               sched + " " + gather);
                }
}

template <class M>
static void check_file(const std::string& text, const Patterns& ps, const std::string& tag) {
    const std::string path = "build/test_tmp.bin";
    std::ofstream(path, std::ios::binary).write(text.data(), (std::streamsize)text.size());
    const Matches want = oracle(text, ps);
    const M m(ps);
    for (const char* io : {"whole", "block", "double"})
        for (std::size_t block : {4096, 8192, 65536})
            for (int p : {0, 1, 3, 4})
                for (bool direct : {false, true}) {
#ifndef _WIN32
                    if (direct) continue;
#endif
                    ParOptions o;
                    o.threads = p;
                    Timing tm;
                    std::uint64_t n = 0;
                    const Matches got = search_file(m, io, path, direct, block, o, tm, n);
                    expect(got == want && n == text.size(),
                           tag + " " + io + " block=" + std::to_string(block) + " p=" + std::to_string(p));
                }
    std::remove(path.c_str());
}

static std::string rand_str(std::mt19937& g, std::size_t n, int sigma) {
    std::string s(n, 'a');
    for (char& c : s) c = static_cast<char>('a' + g() % sigma);
    return s;
}

int main() {
    // 1. Ví dụ biết trước đáp án
    expect(oracle("aaaa", {"aaa"}) == Matches{{0, 0}, {1, 0}}, "chong lan");
    expect(Kmp({"ababaca"}).fail() == std::vector<std::uint32_t>{0, 0, 1, 2, 3, 0, 1}, "bang fail");
    {
        Matches r;
        AhoCorasick({"he", "she", "his", "hers"}).scan(bytes_of("ushers"), 0, 0, 6, 0, r);
        expect(r == Matches{{1, 1}, {2, 0}, {2, 3}}, "vi du ushers");
    }
    // 2. Ca biên
    struct Case { const char* name; std::string text; Patterns ps; };
    const std::vector<Case> cases = {
        {"rong", "", {"abc"}},
        {"ngan hon mau", "ab", {"abc"}},
        {"dau va cuoi", "abcxxabc", {"abc"}},
        {"chong lan", std::string(50, 'a'), {"aaa"}},
        {"khong co", "xyzxyzxyz", {"abc"}},
        {"mot byte", "abacada", {"a"}},
        {"tieng Viet", "tính toán song song, tính toán", {"toán"}},
        {"byte cao va 0", std::string("\xff\x00\xff\x00\xff", 5), {std::string("\xff\x00\xff", 3)}},
    };
    for (auto& c : cases) {
        check_memory<Kmp>(c.text, c.ps, std::string("kmp ") + c.name);
        check_memory<AhoCorasick>(c.text, c.ps, std::string("ac ") + c.name);
        check_file<Kmp>(c.text, c.ps, std::string("kmp tep ") + c.name);
    }
    check_memory<AhoCorasick>("abcabcabcd", {"abcabc", "bcabc", "c", "abcd", "bc"}, "ac hau to long nhau");
    // 3. Ngẫu nhiên, bảng chữ nhỏ để có nhiều lần khớp
    std::mt19937 g(174399);
    for (int it = 0; it < 300; ++it) {
        const int sigma = 1 + g() % 4;
        const std::string text = rand_str(g, g() % 400, sigma);
        std::set<std::string> set;
        for (int k = 1 + g() % 8; k--;) set.insert(rand_str(g, 1 + g() % 12, sigma));
        const Patterns ps(set.begin(), set.end());
        check_memory<Kmp>(text, {ps[0]}, "kmp ngau nhien " + std::to_string(it));
        check_memory<AhoCorasick>(text, ps, "ac ngau nhien " + std::to_string(it));
    }
    // 4. Tệp: cỡ quanh bội của khối, mẫu cố ý vắt qua ranh giới 4096
    for (std::size_t n : {4095, 4096, 4097, 8192, 12289, 200000}) {
        std::string text = rand_str(g, n, 3);
        const std::string key = "MAUVATQUARANHGIOI";
        for (std::size_t b = 4096; b + key.size() < n; b += 4096)
            text.replace(b - 1 - g() % (key.size() - 1), key.size(), key);
        check_file<AhoCorasick>(text, {key, "abc", "GIOI", "cab"}, "ac tep " + std::to_string(n));
        check_file<Kmp>(text, {key}, "kmp tep " + std::to_string(n));
    }
    // 5. Mẫu dài hơn cả khối đọc
    {
        const std::string longp = rand_str(g, 10000, 2);
        const std::string text = rand_str(g, 3000, 2) + longp + rand_str(g, 5000, 2) + longp;
        check_file<Kmp>(text, {longp}, "kmp mau dai");
        check_file<AhoCorasick>(text, {longp, longp.substr(9990)}, "ac mau dai");
    }
    // 6. Lặp lại nhiều lần với lịch động: kết quả không được phụ thuộc thứ tự chạy
    {
        const std::string text = rand_str(g, 20000, 2);
        const Patterns ps = {"abba", "bb", "ababab"};
        const Matches want = oracle(text, ps);
        const AhoCorasick m(ps);
        ParOptions o;
        o.threads = 8, o.chunk = 37, o.sched = "dynamic";
        for (int r = 0; r < 500; ++r) {
            Matches got;
            Timing tm;
            search_region(m, bytes_of(text), 0, 0, text.size(), 0, o, got, tm);
            expect(got == want, "lap lai");
        }
    }
    std::printf("test_search: %lld kiem tra, %lld loi\n", checks, fails);
    return fails != 0;
}
