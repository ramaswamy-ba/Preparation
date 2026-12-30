#include <algorithm>
#include <bit>
#include <cstdint>
#include <optional>

namespace detail {

// Computes (a + b) % mod without overflow, assuming a < mod and b < mod
constexpr uint64_t add_mod(uint64_t a, uint64_t b, uint64_t mod) noexcept {
    const uint64_t space = mod - a;
    return (b >= space) ? (b - space) : (a + b);
}

// O(1) bitwise rotation for k = 2 (requires n >= 1)
constexpr uint64_t josephus_k2(uint64_t n) noexcept {
    const uint64_t highest_pow2 = std::bit_floor(n);
    return ((n ^ highest_pow2) << 1) | 1ULL; // <-- return 2 * (n - highestPower2) + 1; 
}

// O(k log n) batch-jump solver for large n, small k (requires n >= 1, k >= 3)
constexpr uint64_t josephus_jump(uint64_t n, uint64_t k) noexcept {
    uint64_t survivor = 0;
    uint64_t circle_size = 2;

    while (circle_size <= n) {
        const uint64_t safe_steps = (circle_size - survivor - 1) / (k - 1);
        const uint64_t jump = std::min(safe_steps, n - circle_size);

        survivor += jump * k;
        circle_size += jump;

        survivor = add_mod(survivor, k % circle_size, circle_size);
        ++circle_size;
    }

    return survivor + 1;
}

constexpr int findWinnerKLogN(const size_t n, const size_t step) noexcept
{
    size_t winner =0;
    size_t circularSize = 2;
    while (circularSize <= n)
    {
        size_t step_until_wrap = (circularSize - winner -1 ) % (step -1);
        size_t step_until_end = n - circularSize;
        size_t jump = std::min(step_until_wrap, step_until_end);

        // 1. Fast-forward through all non-wrapping steps
        winner = winner + jump * step;
        circularSize = circularSize + jump;

         // 2. Apply the single wrap-around (or final n-th) recurrence step
         winner = add_mod(winner, step % circularSize, circularSize);
          ++circularSize;
//• steps_until_wrap (safe_steps): Stops at the circle boundary (survivor >= circle_size).
//• steps_until_end (n - circle_size): Stops at the target problem size (circle_size == n).
//• jump: Takes whichever limit arrives first.
    }
    return winner + 1;
}

// O(n) linear DP solver for small n or large k (requires n >= 1, k >= 3)
constexpr uint64_t josephus_linear(uint64_t n, uint64_t k) noexcept {
    uint64_t survivor = 0;
    for (uint64_t circle_size = 2; circle_size <= n; ++circle_size) {
        survivor = add_mod(survivor, k % circle_size, circle_size);
    }
    return survivor + 1;
}

} // namespace detail

// Unified 1-based Josephus solver; returns std::nullopt if n == 0 or k == 0
constexpr std::optional<uint64_t> josephus(uint64_t n, uint64_t k) noexcept {
    if (n == 0 || k == 0) {
        return std::nullopt;
    }
    if (n == 1 || k == 1) {
        return n;
    }
    if (k == 2) {
        return detail::josephus_k2(n);
    }

    // Compare ~k * log2(n) against n without risking k * bit_width overflow
    const uint64_t log2_ceil = std::bit_width(n);
    if (k < n / log2_ceil) {
        return detail::josephus_jump(n, k);
    }

    return detail::josephus_linear(n, k);
}

// Compile-time verification across all dispatch paths and edge cases
static_assert(josephus(0, 5) == std::nullopt);
static_assert(josephus(5, 0) == std::nullopt);
static_assert(josephus(10, 1) == 10);
static_assert(josephus(13, 2) == 11);               // O(1) path
static_assert(josephus(1'000'000'000ULL, 3) == 833'736'191ULL); // O(k log n) path
static_assert(josephus(10, 1'000'000'000ULL) == 3); // O(n) path with huge k
