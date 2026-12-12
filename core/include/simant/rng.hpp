// The two original random generators.
//
// The game draws from two independent streams. Both are reproduced exactly: a different
// generator would change correlations, periods and modulo distributions, and a different
// draw order would change every seeded trajectory.
//
// recon: src/simulation/random.c; evidence/semantic/execution-model/rng.json
#pragma once

#include <string_view>

#include "simant/num.hpp"

namespace simant {

struct Draw {
    char stream;
    std::string_view primitive;
    bool masked;
    std::int32_t parameter;
    i16 result;
};

struct DrawSink {
    virtual ~DrawSink() = default;
    virtual void record(Draw draw) = 0;
};

/// S, the simulation stream: a 16-bit left-shifting LFSR.
///
/// Each draw shifts the state left by one and XORs the feedback in when the bit shifted
/// out was set. The new state is stored before the result is reduced. State zero is
/// absorbing. World generation installs the patch seed here.
class SimRng {
  public:
    static constexpr u16 feedback{0x1BF5};

    constexpr SimRng() = default;

    // recon: SetSRandSeed
    constexpr explicit SimRng(u16 state) : state_(state) {}

    // recon: SetSRandSeed (src/simulation/random.c)
    constexpr void seed(u16 state) { state_ = state; }
    constexpr void trace(DrawSink* sink) { sink_ = sink; }

    // recon: GetSRandSeed
    constexpr u16 state() const { return state_; }

    /// One draw reduced by unsigned remainder. A zero range is a divide error.
    // recon: SRand1
    constexpr i16 below(i16 range) {
        const i16 result = advance() % u16(range);
        if (sink_) sink_->record({'S', "SRand1", false, u16(range).raw(), result});
        return result;
    }

    // recon: SRand2
    constexpr i16 rand2() { return masked(0x01, "SRand2"); }
    // recon: SRand4
    constexpr i16 rand4() { return masked(0x03, "SRand4"); }
    // recon: SRand8
    constexpr i16 rand8() { return masked(0x07, "SRand8"); }
    // recon: SRand16
    constexpr i16 rand16() { return masked(0x0F, "SRand16"); }
    // recon: SRand32
    constexpr i16 rand32() { return masked(0x1F, "SRand32"); }
    // recon: SRand64
    constexpr i16 rand64() { return masked(0x3F, "SRand64"); }
    // recon: SRand128
    constexpr i16 rand128() { return masked(0x7F, "SRand128"); }
    // recon: SRand256
    constexpr i16 rand256() { return masked(0xFF, "SRand256"); }

    /// The larger of two consecutive draws (two advances).
    // recon: SGIRand
    constexpr i16 max_of_two(i16 range) {
        const i16 first = below(range);
        const i16 second = below(range);
        if (second < first) {
            return first;
        }
        return second;
    }

    /// The smaller of two consecutive draws (two advances).
    // recon: SGRand
    constexpr i16 min_of_two(i16 range) {
        const i16 first = below(range);
        const i16 second = below(range);
        if (second > first) {
            return first;
        }
        return second;
    }

    /// The smaller of two draws with a sign chosen by a third draw (always three
    /// advances, also for magnitude zero).
    // recon: SGSRand
    constexpr i16 signed_min_of_two(i16 range) {
        const i16 first = below(range);
        i16 second = below(range);
        if (second > first) {
            second = first;
        }
        if (rand2()) {
            second = -second;
        }
        return second;
    }

    friend constexpr bool operator==(const SimRng& a, const SimRng& b) {
        return a.state_ == b.state_;
    }

  private:
    constexpr u16 advance() {
        const bool carry = bool(state_ & u16{0x8000});
        state_ <<= 1;
        if (carry) {
            state_ ^= feedback;
        }
        return state_;
    }

    constexpr i16 masked(u16 mask, const char* primitive) {
        const i16 result = advance() & mask;
        if (sink_) sink_->record({'S', primitive, true, mask.raw(), result});
        return result;
    }

    DrawSink* sink_ = nullptr;

    u16 state_{0};
};

/// R, the runtime stream: the Microsoft C 6 `rand` linear congruential generator.
///
/// `state = state * 214013 + 2531011 (mod 2^32)`; a draw exposes bits 16..30. The
/// initial state is 1. Yard generation draws the 192 patch seeds from this stream.
class RuntimeRng {
  public:
    static constexpr u32 multiplier{214013};
    static constexpr u32 increment{2531011};

    constexpr RuntimeRng() = default;
    constexpr explicit RuntimeRng(u32 state) : state_(state) {}

    constexpr void trace(DrawSink* sink) { sink_ = sink; }
    constexpr u32 state() const { return state_; }

    /// Store a 16-bit seed in the low word and clear the high word.
    // recon: srand (MSC 6.00 runtime, called from SeedRRand)
    constexpr void seed(u16 seed) { state_ = seed; }

    /// One raw draw in 0..32767.
    // recon: rand (MSC 6.00 runtime)
    constexpr i16 rand() {
        const i16 result = advance();
        if (sink_) sink_->record({'R', "_rand", true, 0x7fff, result});
        return result;
    }

    /// One draw reduced by signed remainder. The original also negates a negative raw
    /// draw first, which cannot occur. A zero limit is a divide error.
    // recon: RRand
    constexpr i16 below(i16 limit) {
        const i16 result = advance() % limit;
        if (sink_) sink_->record({'R', "RRand", false, limit.raw(), result});
        return result;
    }

    friend constexpr bool operator==(const RuntimeRng& a, const RuntimeRng& b) {
        return a.state_ == b.state_;
    }

  private:
    constexpr i16 advance() {
        state_ = state_ * multiplier + increment;
        return (state_ >> 16) & u32{0x7FFF};
    }

    DrawSink* sink_ = nullptr;
    u32 state_{1};
};

}  // namespace simant
