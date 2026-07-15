#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <string>
#include <thread>
#include <vector>

using i128 = __int128_t;
using u128 = __uint128_t;

static unsigned configured_threads() {
    const char* env = std::getenv("MOBIUS_THREADS");
    if (env && *env) {
        try {
            const unsigned long v = std::stoul(env);
            if (v > 0) return static_cast<unsigned>(v);
        } catch (...) {}
    }
    const unsigned hc = std::thread::hardware_concurrency();
    return hc ? hc : 1U;
}

static unsigned choose_threads(uint64_t units) {
    if (units == 0) return 1;
    return static_cast<unsigned>(std::min<uint64_t>(configured_threads(), units));
}

template <class F>
static void run_parallel(uint64_t units, unsigned nt, F&& fn) {
    if (nt <= 1) {
        fn(0U, 1U, 0ULL, units);
        return;
    }
    std::vector<std::thread> workers;
    workers.reserve(nt);
    for (unsigned t = 0; t < nt; ++t) {
        const uint64_t a = units * static_cast<uint64_t>(t) / nt;
        const uint64_t b = units * static_cast<uint64_t>(t + 1) / nt;
        workers.emplace_back([&, t, nt, a, b]() { fn(t, nt, a, b); });
    }
    for (auto& w : workers) w.join();
}

static std::string s128(i128 x) {
    if (x == 0) return "0";
    const bool neg = x < 0;
    u128 y = neg ? static_cast<u128>(-x) : static_cast<u128>(x);
    std::string s;
    while (y) {
        s.push_back(static_cast<char>('0' + y % 10));
        y /= 10;
    }
    if (neg) s.push_back('-');
    std::reverse(s.begin(), s.end());
    return s;
}

static i128 p128(const std::string& s) {
    if (s.empty()) throw std::runtime_error("empty 128-bit integer");
    const bool neg = s[0] == '-';
    i128 x = 0;
    for (std::size_t i = neg ? 1 : 0; i < s.size(); ++i) {
        if (s[i] < '0' || s[i] > '9') throw std::runtime_error("invalid integer: " + s);
        x = x * 10 + (s[i] - '0');
    }
    return neg ? -x : x;
}

struct State {
    uint64_t n = 10000000000ULL;
    uint64_t p = 252097800623ULL;
    int64_t M = -33722;
    i128 S = p128("-8386944779649525");
    i128 Q = p128("206076219788796447007218742841043");
    i128 E = p128("125279314460949110506411028665521");
};

static bool load_state(const std::string& path, State& st) {
    std::ifstream f(path);
    if (!f) return false;
    std::map<std::string, std::string> kv;
    std::string line;
    while (std::getline(f, line)) {
        const auto pos = line.find('=');
        if (pos != std::string::npos) kv[line.substr(0, pos)] = line.substr(pos + 1);
    }
    try {
        st.n = std::stoull(kv.at("N"));
        st.p = std::stoull(kv.at("p_N"));
        st.M = std::stoll(kv.at("M_N"));
        st.S = p128(kv.at("S_N"));
        st.Q = p128(kv.at("Q_N"));
        st.E = p128(kv.at("E_N"));
    } catch (const std::exception& e) {
        throw std::runtime_error("cannot parse checkpoint " + path + ": " + e.what());
    }
    return true;
}

static void save_state_atomic(const std::string& path, const State& st) {
    const std::string tmp = path + ".tmp";
    {
        std::ofstream f(tmp, std::ios::trunc);
        if (!f) throw std::runtime_error("cannot write checkpoint: " + tmp);
        f << "N=" << st.n << '\n'
          << "p_N=" << st.p << '\n'
          << "M_N=" << st.M << '\n'
          << "S_N=" << s128(st.S) << '\n'
          << "Q_N=" << s128(st.Q) << '\n'
          << "E_N=" << s128(st.E) << '\n';
    }
    std::remove(path.c_str());
    if (std::rename(tmp.c_str(), path.c_str()) != 0)
        throw std::runtime_error("cannot replace checkpoint: " + path);
}

static std::vector<uint32_t> simple_sieve(uint64_t limit) {
    std::vector<bool> composite(limit + 1, false);
    std::vector<uint32_t> primes;
    for (uint64_t i = 2; i <= limit; ++i) {
        if (!composite[i]) {
            primes.push_back(static_cast<uint32_t>(i));
            if (i * i <= limit)
                for (uint64_t j = i * i; j <= limit; j += i) composite[j] = true;
        }
    }
    return primes;
}

static void mobius_block(uint64_t L, uint64_t count,
                         const std::vector<uint32_t>& base,
                         std::vector<int8_t>& mu,
                         std::vector<uint64_t>& radical) {
    mu.resize(count);
    radical.resize(count);
    const uint64_t R = L + count - 1;
    const unsigned nt = choose_threads(count);
    run_parallel(count, nt, [&](unsigned, unsigned, uint64_t i0, uint64_t i1) {
        if (i0 >= i1) return;
        const uint64_t A = L + i0;
        const uint64_t B = L + i1 - 1;
        std::fill(mu.begin() + static_cast<std::ptrdiff_t>(i0),
                  mu.begin() + static_cast<std::ptrdiff_t>(i1), static_cast<int8_t>(1));
        std::fill(radical.begin() + static_cast<std::ptrdiff_t>(i0),
                  radical.begin() + static_cast<std::ptrdiff_t>(i1), 1ULL);
        for (uint32_t pp : base) {
            const uint64_t p = pp;
            if (p * p > R) break;
            uint64_t x = ((A + p - 1) / p) * p;
            for (; x <= B; x += p) {
                const uint64_t k = x - L;
                radical[k] *= p;
                mu[k] = -mu[k];
            }
            const uint64_t p2 = p * p;
            uint64_t y = ((A + p2 - 1) / p2) * p2;
            for (; y <= B; y += p2) mu[y - L] = 0;
        }
        for (uint64_t i = i0; i < i1; ++i)
            if (mu[i] != 0 && radical[i] != L + i) mu[i] = -mu[i];
    });
}

class PrimeStream {
    const std::vector<uint32_t>& base_;
    uint64_t low_;
    uint64_t segment_odds_ = 0;
    uint64_t scan_ = 0;
    static constexpr uint64_t SEGMENT_ODDS = (1ULL << 28);
    std::vector<uint64_t> bits_;
    bool have_segment_ = false;
    bool emitted_two_ = false;

    void build() {
        segment_odds_ = SEGMENT_ODDS;
        const std::size_t words = static_cast<std::size_t>((segment_odds_ + 63) / 64);
        bits_.assign(words, 0);
        const unsigned nt = choose_threads(words);
        run_parallel(words, nt, [&](unsigned, unsigned, uint64_t w0u, uint64_t w1u) {
            const std::size_t w0 = static_cast<std::size_t>(w0u);
            const std::size_t w1 = static_cast<std::size_t>(w1u);
            const uint64_t i0 = static_cast<uint64_t>(w0) * 64;
            const uint64_t i1 = std::min<uint64_t>(segment_odds_, static_cast<uint64_t>(w1) * 64);
            if (i0 >= i1) return;
            const uint64_t A = low_ + 2 * i0;
            const uint64_t B = low_ + 2 * (i1 - 1);
            for (uint32_t pp : base_) {
                const uint64_t p = pp;
                if (p == 2) continue;
                if (p * p > B) break;
                uint64_t start = p * p;
                if (start < A) start = ((A + p - 1) / p) * p;
                if ((start & 1ULL) == 0) start += p;
                if (start > B) continue;
                for (uint64_t idx = (start - low_) / 2; idx < i1; idx += p)
                    bits_[static_cast<std::size_t>(idx >> 6)] |= 1ULL << (idx & 63);
            }
        });
        scan_ = 0;
        have_segment_ = true;
    }

public:
    PrimeStream(const std::vector<uint32_t>& base, uint64_t previous_prime)
        : base_(base),
          low_(previous_prime >= 2 ? previous_prime + 2 : 3),
          emitted_two_(previous_prime >= 2) {
        if ((low_ & 1ULL) == 0) ++low_;
    }

    void next(uint64_t count, std::vector<uint64_t>& out) {
        out.resize(count);
        uint64_t k = 0;
        if (!emitted_two_ && count) {
            out[k++] = 2;
            emitted_two_ = true;
        }
        while (k < count) {
            if (!have_segment_ || scan_ >= segment_odds_) {
                if (have_segment_) low_ += 2 * segment_odds_;
                build();
            }
            uint64_t word = scan_ >> 6;
            uint64_t bit = scan_ & 63;
            while (word < bits_.size() && k < count) {
                uint64_t candidates = ~bits_[static_cast<std::size_t>(word)];
                if (bit) candidates &= (~0ULL << bit);
                if (word + 1 == bits_.size() && (segment_odds_ & 63))
                    candidates &= ((1ULL << (segment_odds_ & 63)) - 1);
                while (candidates && k < count) {
#if defined(_MSC_VER)
                    unsigned long b;
                    _BitScanForward64(&b, candidates);
                    const unsigned pos = static_cast<unsigned>(b);
#else
                    const unsigned pos = static_cast<unsigned>(__builtin_ctzll(candidates));
#endif
                    const uint64_t idx = (word << 6) + pos;
                    out[k++] = low_ + 2 * idx;
                    scan_ = idx + 1;
                    candidates &= candidates - 1;
                }
                if (k == count) break;
                ++word;
                bit = 0;
                scan_ = word << 6;
            }
            if (scan_ >= segment_odds_) {
                low_ += 2 * segment_odds_;
                have_segment_ = false;
            }
        }
    }
};

struct Partial {
    int64_t M = 0;
    i128 S = 0;
    i128 Q = 0;
    i128 E = 0;
    i128 gap_times_local_M = 0;
    u128 gap_sum = 0;
};

static void write_summary(const std::string& prefix, const State& st,
                          double wall_seconds, uint64_t blocks_verified) {
    const long double pi = acosl(-1.0L);
    const long double c0 = 6.0L / (pi * pi);
    const long double q = static_cast<long double>(st.Q);
    const long double e = static_cast<long double>(st.E);
    const long double s = static_cast<long double>(st.S);
    const long double r_model = s / sqrtl(c0 * q);
    const long double r_empirical = s / sqrtl(e);
    long double lil_ratio = 0;
    const long double variance = c0 * q;
    if (variance > expl(1.0L)) {
        const long double ll = logl(logl(variance));
        if (ll > 0) lil_ratio = r_model / sqrtl(2.0L * ll);
    }
    std::ofstream f(prefix + "_summary.txt", std::ios::trunc);
    if (!f) throw std::runtime_error("cannot write summary");
    f << "N=" << st.n << '\n'
      << "p_N=" << st.p << '\n'
      << "M_N=" << st.M << '\n'
      << "S_N=" << s128(st.S) << '\n'
      << "Q_N=" << s128(st.Q) << '\n'
      << "E_N=" << s128(st.E) << '\n'
      << std::setprecision(18)
      << "R_model=" << static_cast<double>(r_model) << '\n'
      << "R_empirical=" << static_cast<double>(r_empirical) << '\n'
      << "LIL_ratio=" << static_cast<double>(lil_ratio) << '\n'
      << "verified_blocks=" << blocks_verified << '\n'
      << "wall_seconds_this_run=" << wall_seconds << '\n';
}

int main(int argc, char** argv) {
    try {
        const uint64_t target = argc > 1 ? std::stoull(argv[1]) : 100000000000ULL;
        const std::string prefix = argc > 2 ? argv[2] : "mobius_prime_100b";
        const uint64_t block_size = argc > 3 ? std::stoull(argv[3]) : 20000000ULL;
        const std::string checkpoint = argc > 4 ? argv[4] : prefix + "_checkpoint.txt";

        State st;
        const bool resumed = load_state(checkpoint, st);
        if (st.n < 10000000000ULL)
            throw std::runtime_error("checkpoint predates the verified N=10^10 base state");
        if (st.n > target)
            throw std::runtime_error("checkpoint is beyond requested target");

        const unsigned threads = configured_threads();
        std::cout << (resumed ? "Resuming" : "Starting")
                  << " at N=" << st.n << ", p_N=" << st.p
                  << ", target=" << target
                  << ", block=" << block_size
                  << ", threads=" << threads << "\n";

        if (st.n == target) {
            write_summary(prefix, st, 0.0, 0);
            std::cout << "Target already complete.\n";
            return 0;
        }

        const long double nn = std::max<long double>(target, 6);
        const long double upper_prime = ceill(nn * (logl(nn) + logl(logl(nn)))) + 1000;
        const uint64_t root = static_cast<uint64_t>(sqrtl(upper_prime)) + 2;
        const auto base = simple_sieve(root);
        PrimeStream prime_stream(base, st.p);
        std::vector<int8_t> mu;
        std::vector<uint64_t> radical;
        std::vector<uint64_t> primes;

        const uint64_t starting_n = st.n;
        uint64_t verified_blocks = 0;
        const auto t0 = std::chrono::steady_clock::now();

        for (uint64_t L = st.n + 1; L <= target; L += block_size) {
            const uint64_t count = std::min<uint64_t>(block_size, target - L + 1);
            mobius_block(L, count, base, mu, radical);
            prime_stream.next(count, primes);

            const unsigned nt = choose_threads(count);
            std::vector<Partial> parts(nt);
            run_parallel(count, nt, [&](unsigned tid, unsigned, uint64_t a, uint64_t b) {
                Partial z;
                int64_t local_M = 0;
                for (uint64_t i = a; i < b; ++i) {
                    const uint64_t p = primes[i];
                    const int8_t u = mu[i];
                    const uint64_t gap = p - (i == 0 ? st.p : primes[i - 1]);
                    z.gap_times_local_M += static_cast<i128>(gap) * local_M;
                    z.gap_sum += static_cast<u128>(gap);
                    local_M += u;
                    z.M += u;
                    z.S += static_cast<i128>(u) * p;
                    z.Q += static_cast<i128>(p) * p;
                    if (u != 0) z.E += static_cast<i128>(p) * p;
                }
                parts[tid] = z;
            });

            const int64_t M_start = st.M;
            const uint64_t p_start = st.p;
            int64_t prefix_M = M_start;
            i128 delta_S = 0;
            i128 C = 0;
            for (const auto& z : parts) {
                C += z.gap_times_local_M + static_cast<i128>(prefix_M) * static_cast<i128>(z.gap_sum);
                prefix_M += z.M;
                delta_S += z.S;
                st.Q += z.Q;
                st.E += z.E;
            }

            const i128 identity = static_cast<i128>(prefix_M) * primes.back()
                                - static_cast<i128>(M_start) * p_start - C;
            if (identity != delta_S) {
                std::cout << "FATAL: exact prime-gap/Abel identity mismatch at N="
                          << (L + count - 1) << '\n';
                return 3;
            }

            st.M = prefix_M;
            st.S += delta_S;
            st.p = primes.back();
            st.n = L + count - 1;
            ++verified_blocks;
            save_state_atomic(checkpoint, st);

            const auto now = std::chrono::steady_clock::now();
            const double elapsed = std::chrono::duration<double>(now - t0).count();
            const uint64_t completed = st.n - starting_n;
            const uint64_t remaining = target - st.n;
            const double rate = elapsed > 0 ? completed / elapsed : 0;
            const double eta_hours = rate > 0 ? remaining / rate / 3600.0 : 0;
            std::cout << "N=" << st.n
                      << " p=" << st.p
                      << " identity=ok"
                      << " elapsed=" << std::fixed << std::setprecision(1) << elapsed / 3600.0 << "h"
                      << " ETA=" << eta_hours << "h\n";
        }

        const auto t1 = std::chrono::steady_clock::now();
        const double wall = std::chrono::duration<double>(t1 - t0).count();
        write_summary(prefix, st, wall, verified_blocks);
        std::cout << "COMPLETE: N=" << st.n << " S_N=" << s128(st.S)
                  << " wall=" << wall / 3600.0 << "h\n";
        return 0;
    } catch (const std::exception& e) {
        std::cout << "FATAL: " << e.what() << '\n';
        return 2;
    }
}
