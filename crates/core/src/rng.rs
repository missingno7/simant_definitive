//! The two original random generators.
//!
//! The game draws from two independent streams. Both are reproduced exactly: a different
//! generator would change correlations, periods and modulo distributions, and a different
//! draw order would change every seeded trajectory.
//!
//! recon: src/simulation/random.c; evidence/semantic/execution-model/rng.json

/// S, the simulation stream: a 16-bit left-shifting LFSR.
///
/// Each draw shifts the state left by one and XORs [`SimRng::FEEDBACK`] in when the bit
/// shifted out was set. The new state is stored before the result is reduced. State zero
/// is absorbing. World generation installs the patch seed here.
#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub struct SimRng {
    state: u16,
}

impl SimRng {
    pub const FEEDBACK: u16 = 0x1BF5;

    // recon: SetSRandSeed
    pub const fn from_state(state: u16) -> Self {
        Self { state }
    }

    // recon: GetSRandSeed
    pub const fn state(&self) -> u16 {
        self.state
    }

    fn advance(&mut self) -> u16 {
        let carry = self.state & 0x8000 != 0;
        let mut next = self.state << 1;
        if carry {
            next ^= Self::FEEDBACK;
        }
        self.state = next;
        next
    }

    /// One draw reduced by unsigned remainder, returned as the original's signed `int`.
    ///
    /// `range` is taken as the original's signed argument and divided as unsigned.
    /// A zero range is a divide error in the original and panics here.
    // recon: SRand1
    pub fn below(&mut self, range: i16) -> i16 {
        (self.advance() % range as u16) as i16
    }

    fn masked(&mut self, mask: u16) -> i16 {
        (self.advance() & mask) as i16
    }

    // recon: SRand2
    pub fn rand2(&mut self) -> i16 {
        self.masked(0x01)
    }

    // recon: SRand4
    pub fn rand4(&mut self) -> i16 {
        self.masked(0x03)
    }

    // recon: SRand8
    pub fn rand8(&mut self) -> i16 {
        self.masked(0x07)
    }

    // recon: SRand16
    pub fn rand16(&mut self) -> i16 {
        self.masked(0x0F)
    }

    // recon: SRand32
    pub fn rand32(&mut self) -> i16 {
        self.masked(0x1F)
    }

    // recon: SRand64
    pub fn rand64(&mut self) -> i16 {
        self.masked(0x3F)
    }

    // recon: SRand128
    pub fn rand128(&mut self) -> i16 {
        self.masked(0x7F)
    }

    // recon: SRand256
    pub fn rand256(&mut self) -> i16 {
        self.masked(0xFF)
    }

    /// The larger of two consecutive draws (two advances).
    // recon: SGIRand
    pub fn max_of_two(&mut self, range: i16) -> i16 {
        let first = self.below(range);
        let second = self.below(range);
        if second < first {
            first
        } else {
            second
        }
    }

    /// The smaller of two consecutive draws (two advances).
    // recon: SGRand
    pub fn min_of_two(&mut self, range: i16) -> i16 {
        let first = self.below(range);
        let second = self.below(range);
        if second > first {
            first
        } else {
            second
        }
    }

    /// The smaller of two draws with a sign chosen by a third draw (always three
    /// advances, also for magnitude zero).
    // recon: SGSRand
    pub fn signed_min_of_two(&mut self, range: i16) -> i16 {
        let first = self.below(range);
        let mut second = self.below(range);
        if second > first {
            second = first;
        }
        if self.rand2() != 0 {
            second = second.wrapping_neg();
        }
        second
    }
}

/// R, the runtime stream: the Microsoft C 6 `rand` linear congruential generator.
///
/// `state = state * 214013 + 2531011 (mod 2^32)`; a draw exposes bits 16..30. The
/// initial state is 1. Yard generation draws the 192 patch seeds from this stream.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct RuntimeRng {
    state: u32,
}

impl Default for RuntimeRng {
    fn default() -> Self {
        Self { state: 1 }
    }
}

impl RuntimeRng {
    pub const MULTIPLIER: u32 = 214_013;
    pub const INCREMENT: u32 = 2_531_011;

    pub const fn from_state(state: u32) -> Self {
        Self { state }
    }

    pub const fn state(&self) -> u32 {
        self.state
    }

    /// Store a 16-bit seed in the low word and clear the high word.
    // recon: srand (MSC 6.00 runtime, called from SeedRRand)
    pub fn seed(&mut self, seed: u16) {
        self.state = u32::from(seed);
    }

    /// One raw draw in 0..=32767.
    // recon: rand (MSC 6.00 runtime)
    pub fn rand(&mut self) -> i16 {
        self.state = self
            .state
            .wrapping_mul(Self::MULTIPLIER)
            .wrapping_add(Self::INCREMENT);
        ((self.state >> 16) & 0x7FFF) as i16
    }

    /// One draw reduced by signed remainder. The original also negates a negative raw
    /// draw first, which cannot occur. A zero limit is a divide error in the original
    /// and panics here.
    // recon: RRand
    pub fn below(&mut self, limit: i16) -> i16 {
        self.rand() % limit
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    /// The recurrence is a bijection on 16-bit states with exactly four cycles, of
    /// lengths 1 (zero), 7, 8191 and 57337 (recon rng.json, implementation S).
    #[test]
    fn sim_rng_cycle_structure() {
        let mut seen = vec![false; 1 << 16];
        let mut lengths = Vec::new();
        for start in 0..=u16::MAX {
            if seen[start as usize] {
                continue;
            }
            let mut rng = SimRng::from_state(start);
            let mut length = 0u32;
            loop {
                seen[rng.state() as usize] = true;
                length += 1;
                rng.rand2();
                if rng.state() == start {
                    break;
                }
            }
            lengths.push(length);
        }
        lengths.sort_unstable();
        assert_eq!(lengths, [1, 7, 8191, 57337]);
    }

    #[test]
    fn sim_rng_step_and_reductions() {
        let mut rng = SimRng::from_state(0x8001);
        // 0x8001 << 1 = 0x0002 with carry, XOR 0x1BF5 = 0x1BF7.
        assert_eq!(rng.rand256(), 0xF7);
        assert_eq!(rng.state(), 0x1BF7);
        // 0x1BF7 << 1 = 0x37EE without carry; 0x37EE % 10 = 14318 % 10.
        assert_eq!(rng.below(10), 8);
        assert_eq!(rng.state(), 0x37EE);

        let mut zero = SimRng::default();
        assert_eq!(zero.below(7), 0);
        assert_eq!(zero.state(), 0);
    }

    #[test]
    fn sim_rng_two_draw_helpers_consume_fixed_counts() {
        let start = SimRng::from_state(0x3751);
        let mut plain = start;
        let a = plain.below(100);
        let b = plain.below(100);

        let mut rng = start;
        assert_eq!(rng.min_of_two(100), a.min(b));
        assert_eq!(rng, plain);

        let mut rng = start;
        assert_eq!(rng.max_of_two(100), a.max(b));
        assert_eq!(rng, plain);

        let mut rng = start;
        let sign = plain.rand2();
        let expected = if sign != 0 { -a.min(b) } else { a.min(b) };
        assert_eq!(rng.signed_min_of_two(100), expected);
        assert_eq!(rng, plain);
    }

    /// The published first outputs of the Microsoft C `rand` from its initial state.
    #[test]
    fn runtime_rng_matches_microsoft_c_sequence() {
        let mut rng = RuntimeRng::default();
        let draws: Vec<i16> = (0..5).map(|_| rng.rand()).collect();
        assert_eq!(draws, [41, 18467, 6334, 26500, 19169]);

        let mut seeded = RuntimeRng::from_state(0xDEAD_BEEF);
        seeded.seed(1);
        assert_eq!(seeded, RuntimeRng::default());
        assert_eq!(seeded.below(10), 41 % 10);
    }
}
