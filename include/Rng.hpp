#pragma once

#include <array>
#include <cstdint>
#include <type_traits>

namespace pokesim {

class BattleRng {
public:
    constexpr explicit BattleRng(uint64_t seed = 0x9E3779B97F4A7C15ULL) noexcept : s_{} {
        reseed(seed);
    }

    constexpr void reseed(uint64_t seed) noexcept {
        uint64_t z = seed;
        for (auto& word : s_) {
            z += 0x9E3779B97F4A7C15ULL;
            uint64_t x = z;
            x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ULL;
            x = (x ^ (x >> 27)) * 0x94D049BB133111EBULL;
            word = x ^ (x >> 31);
        }
    }

    constexpr uint64_t nextU64() noexcept {
        const uint64_t result = rotl(s_[1] * 5ULL, 7) * 9ULL;
        const uint64_t t = s_[1] << 17;

        s_[2] ^= s_[0];
        s_[3] ^= s_[1];
        s_[1] ^= s_[2];
        s_[0] ^= s_[3];

        s_[2] ^= t;
        s_[3] = rotl(s_[3], 45);
        return result;
    }

    constexpr int nextInt(int lo, int hi) noexcept {
        if (lo >= hi) {
            return lo;
        }
        const uint64_t span = static_cast<uint64_t>(hi - lo) + 1ULL;
        const uint64_t limit = UINT64_MAX - (UINT64_MAX % span);
        uint64_t r = nextU64();
        while (r >= limit) {
            r = nextU64();
        }
        return lo + static_cast<int>(r % span);
    }

    constexpr bool rollPercent(int percentChance) noexcept {
        if (percentChance <= 0) return false;
        if (percentChance >= 100) return true;
        return nextInt(1, 100) <= percentChance;
    }

    constexpr const std::array<uint64_t, 4>& state() const noexcept { return s_; }

private:
    static constexpr uint64_t rotl(uint64_t x, int k) noexcept {
        return (x << k) | (x >> (64 - k));
    }

    std::array<uint64_t, 4> s_;
};

static_assert(std::is_trivially_copyable_v<BattleRng>, "BattleRng must be trivially copyable");
static_assert(sizeof(BattleRng) == 32, "BattleRng must remain compact (32 bytes)");

}
