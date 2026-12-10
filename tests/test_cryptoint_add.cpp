// Unit Tests to check the correctness of operator+

#include <gtest/gtest.h>
#include <cryptohpc/cryptoint.hpp>

#include <array>
#include <stdexcept>
#include <cstdint>
#include <random>

using namespace CryptoHPC;

namespace {
  constexpr bit_block_t kMax = 0xffffffffffffffff;

  // Helper to build a deterministic random CryptoInt<512> with 2 bits of headroom to avoid overflow.
  CryptoInt<512> make_random_512(std::uint64_t seed) {
    std::mt19937_64 gen(seed);
    std::array<bit_block_t, CryptoInt<512>::blocks> arr{};

    // generates a random 64-bit unsigned integer for each block
    for (auto& block : arr) {
      block = gen();
    }
    arr.back() = arr.back()>>2; // 2 MSB are imposed as zero

    return CryptoInt<512>(arr, false);
  }
}  // namespace

/* Base cases */
// 1. Sum two small positive numbers
TEST(CryptoIntAdd, TwoSmallPositiveNumbers) {
  const CryptoInt<64> a(5, false);
  const CryptoInt<64> b(6, false);
  const CryptoInt<64> c(2, false);

  const CryptoInt<64> r1 = a + b; // 5 + 6 = 11
  const CryptoInt<64> r2 = a + c; // 5 + 2 = 7

  // carry:          01 00      carry:           00 00
  // + 5 -> 0 101 ->  0 101      + 5 -> 0 101 ->  0 101
  // + 6 -> 0 110 ->  0 110      + 2 -> 0 010 ->  0 010
  // 11  overflow    01 011      + 7             00 111

  EXPECT_EQ(r1.digits[0], 11);
  EXPECT_FALSE(r1.negative);

  EXPECT_EQ(r2.digits[0], 7);
  EXPECT_FALSE(r2.negative);
}

// 2. Sum two small opposite numbers
TEST(CryptoIntAdd, TwoSmallOppositeNumbers) {
  const CryptoInt<64> a(5, false);
  const CryptoInt<64> b(6, false);

  const CryptoInt<64> a_neg(5, true);
  const CryptoInt<64> b_neg(6, true);

  const CryptoInt<64> r1 = a + b_neg; // 5 + (-6) = -1
  const CryptoInt<64> r2 = a_neg + b; // -5 + 6 = +1

  // carry:          00 00
  // + 5 -> 0 101 ->  0 101
  // - 6 -> 0 110 ->  1 010
  // - 1             01 111
  EXPECT_EQ(r1.digits[0], 1);
  EXPECT_TRUE(r1.negative);

  // carry:          11 10
  // - 5 -> 0 101 ->  1 011
  // + 6 -> 0 110 ->  0 110
  // 1               10 001
  EXPECT_EQ(r2.digits[0], 1);
  EXPECT_FALSE(r2.negative);
}

// 3. Adding two small negative numbers
TEST(CryptoIntAdd, TwoSmallNegativeNumbers) {
  const CryptoInt<64> a_neg(5, true);
  const CryptoInt<64> b_neg(6, true);
  const CryptoInt<64> c_neg(2, true);

  const CryptoInt<64> r1 = a_neg + b_neg; // -5 + (-6) = -11
  const CryptoInt<64> r2 = a_neg + c_neg; // -5 + (-2) = -7

  // carry:          10 10      carry:           11 10
  // - 5 -> 0 101 ->  1 011      - 5 -> 0 101 ->  1 011
  // - 6 -> 0 110 ->  1 010      - 2 -> 0 010 ->  1 110
  // -11  overflow   10 101      - 7             11 001

  EXPECT_EQ(r1.digits[0], 11);
  EXPECT_TRUE(r1.negative);

  EXPECT_EQ(r2.digits[0], 7);
  EXPECT_TRUE(r2.negative);
}

// 4. Adding zero on either side must return the other operand unchanged
TEST(CryptoIntAdd, ZeroIsIdentity) {
  const CryptoInt<128> zero(0);
  const std::array<bit_block_t, 2> arr{5, 2};
  const CryptoInt<128> pos(arr, false);
  const CryptoInt<128> neg(arr, true);

  const CryptoInt<128> r1 = pos + zero;
  const CryptoInt<128> r2 = zero + pos;
  const CryptoInt<128> r3 = neg + zero;
  const CryptoInt<128> r4 = zero + neg;

  EXPECT_EQ(r1.digits, arr);
  EXPECT_FALSE(r1.negative); // is positive
  EXPECT_EQ(r1.top, 1);

  EXPECT_EQ(r2.digits, arr);
  EXPECT_FALSE(r2.negative); // is positive

  EXPECT_EQ(r3.digits, arr);
  EXPECT_TRUE(r3.negative); // is negative

  EXPECT_EQ(r4.digits, arr);
  EXPECT_TRUE(r4.negative); // is negative
}

// 5. Multi-block numbers + 1, including carry into the next block.
TEST(CryptoIntAdd, OnePlusPositiveMultiBlock) {
  const CryptoInt<128> one(1);
  const CryptoInt<128> x(std::array<bit_block_t, 2>{kMax, 3});
  const std::array<bit_block_t, 2> expected{0, 4};

  const CryptoInt<128> r1 = one + x;
  const CryptoInt<128> r2 = x + one;

  EXPECT_EQ(r1.digits, expected);
  EXPECT_FALSE(r1.negative);
  EXPECT_EQ(r1.top, 1);

  EXPECT_EQ(r2.digits, expected);
  EXPECT_FALSE(r2.negative);
  EXPECT_EQ(r2.top, 1);
}

// 6. +1 with a negative number must NOT take the unsigned fast path.
TEST(CryptoIntAdd, OnePlusNegative) {
  const CryptoInt<128> one(1);
  const CryptoInt<128> neg_five(5, true); //-5
  const std::array<bit_block_t, 2> expected{4, 0}; // -5+1 = -4

  const CryptoInt<128> r1 = one + neg_five;
  const CryptoInt<128> r2 = neg_five + one;

  EXPECT_EQ(r1.digits, expected);
  EXPECT_TRUE(r1.negative);
  EXPECT_EQ(r1.top, 0);

  EXPECT_EQ(r2.digits, expected);
  EXPECT_TRUE(r2.negative);
  EXPECT_EQ(r2.top, 0);
}


/* Positive multi-block addition */
// 1. Carry from block 0 must propagate into block 1 and update `top`
TEST(CryptoIntAdd, CarryIntoNextBlock) {
  const CryptoInt<128> a(std::array<bit_block_t, 2>{kMax, 1});
  const CryptoInt<128> b(std::array<bit_block_t, 2>{1, 1});
  const CryptoInt<128> sum = a + b;

  const std::array<bit_block_t, 2> expected{0, 3};
  EXPECT_EQ(sum.digits, expected);
  EXPECT_FALSE(sum.negative);
  EXPECT_EQ(sum.top, 1);

  // Carry out of block 0 must stop at block 1 and not leak into blocks 2 and 3
  const CryptoInt<256> c(std::array<bit_block_t, 4>{kMax, 1, 1, 0});
  const CryptoInt<256> d(std::array<bit_block_t, 4>{1, 1, 1, 1});
  const CryptoInt<256> add = c + d;

  const std::array<bit_block_t, 4> result{0, 3, 2, 1};
  EXPECT_EQ(add.digits, result);
  EXPECT_FALSE(add.negative);
  EXPECT_EQ(add.top, 3);
}

// 2. Carry must ripple across multiple consecutive kMax blocks
TEST(CryptoIntAdd, CarryRipplesThroughSeveralBlocks) {
  const CryptoInt<256> a(std::array<bit_block_t, 4>{kMax, kMax, kMax, 1});
  const CryptoInt<256> b(std::array<bit_block_t, 4>{1, 0, 0, 1});
  const CryptoInt<256> sum = a + b;

  const std::array<bit_block_t, 4> expected{0, 0, 0, 3};
  EXPECT_EQ(sum.digits, expected);
  EXPECT_FALSE(sum.negative);
  EXPECT_EQ(sum.top, 3);
}

// 5. Exercises kMax + kMax + carry_in(1) == kMax with carry_out(1)
TEST(CryptoIntAdd, CarryOutOfEveryBlockInTurn) {
  const CryptoInt<256> a(std::array<bit_block_t, 4>{kMax, kMax, 1, 1});
  const CryptoInt<256> b(std::array<bit_block_t, 4>{kMax, kMax, 1, 1});
  const CryptoInt<256> sum = a + b;

  const std::array<bit_block_t, 4> expected{kMax - 1, kMax, 3, 2};
  EXPECT_EQ(sum.digits, expected);
  EXPECT_FALSE(sum.negative);
  EXPECT_EQ(sum.top, 3u);
}

// 6. Positive overflow expect a message
TEST(CryptoIntAdd, CarryOutMax) {
  const CryptoInt<256> a(std::array<bit_block_t, 4>{kMax, kMax, kMax, kMax});
  const CryptoInt<256> b(std::array<bit_block_t, 4>{kMax, kMax, kMax, kMax});
  const CryptoInt<256> c(std::array<bit_block_t, 4>{1, 0, 0, 0});

  EXPECT_THROW( (a+b), std::overflow_error);
  EXPECT_THROW( (a+c), std::overflow_error);
}

// 7. Positive sum landing exactly on {kMax, kMax} must succeed without throwing.
TEST(CryptoIntAdd, PositiveExactMaximumDoesNotThrow) {
  const CryptoInt<128> a(std::array<bit_block_t, 2>{1, 5});
  const CryptoInt<128> b(std::array<bit_block_t, 2>{kMax - 1, kMax - 5});
  const CryptoInt<128> sum = a + b;

  const std::array<bit_block_t, 2> expected{kMax, kMax};
  EXPECT_EQ(sum.digits, expected);
  EXPECT_FALSE(sum.negative);
  EXPECT_EQ(sum.top, 1);
}


/* Signed addition using also negative numbers */
// 1. Mixed signs with big numbers
TEST(CryptoIntAdd, MixedSignsBig) {
  const std::array<bit_block_t, 2> pos{5, 3}; // -(3 * 2^{64} + 5)
  const std::array<bit_block_t, 2> neg{7, 2}; // 2 * 2^{64} + 7
  const CryptoInt<128> neg_three(pos, false);
  const CryptoInt<128> pos_five(neg, true);
  const std::array<bit_block_t, 2> expected{kMax - 1, 0}; // 2^{64} - 2

  const CryptoInt<128> r1 = neg_three + pos_five;
  const CryptoInt<128> r2 = pos_five + neg_three;

  EXPECT_EQ(r1.digits, expected);
  EXPECT_FALSE(r1.negative);
  EXPECT_EQ(r1.top, 0);

  EXPECT_EQ(r2.digits, expected);
  EXPECT_FALSE(r2.negative);
  EXPECT_EQ(r2.top, 0);
}

// 2. Negative + Negative must add magnitudes and stay negative.
TEST(CryptoIntAdd, NegativePlusNegative) {
  const CryptoInt<128> a(std::array<bit_block_t, 2>{kMax, 1}, true);
  const CryptoInt<128> b(std::array<bit_block_t, 2>{2, 3}, true);
  const CryptoInt<128> sum = a + b;

  const std::array<bit_block_t, 2> expected{1, 5};
  EXPECT_EQ(sum.digits, expected);
  EXPECT_TRUE(sum.negative);
  EXPECT_EQ(sum.top, 1);
}

// 3. Opposites must cancel to non-negative zero (+0) with top == 0
TEST(CryptoIntAdd, OppositesCancelToNonNegativeZero) {
  const std::array<bit_block_t, 2> arr{7, 3};
  const CryptoInt<128> pos(arr, false);
  const CryptoInt<128> neg(arr, true);
  const std::array<bit_block_t, 2> zeros{0, 0};

  const CryptoInt<128> r1 = pos + neg;
  const CryptoInt<128> r2 = neg + pos;

  EXPECT_EQ(r1.digits, zeros);
  EXPECT_FALSE(r1.negative);
  EXPECT_EQ(r1.top, 0);

  EXPECT_EQ(r2.digits, zeros);
  EXPECT_FALSE(r2.negative);
  EXPECT_EQ(r2.top, 0);
}

// 4. Multi-block mixed signs where the upper block cancels out and `top` must decrease
TEST(CryptoIntAdd, MultiBlockMixedSigns) {
  // -(2^64) + (2^64 + 1) = +1
  const CryptoInt<128> a(std::array<bit_block_t, 2>{0, 1}, true);
  const CryptoInt<128> b(std::array<bit_block_t, 2>{1, 1}, false);
  const CryptoInt<128> sum = a + b;

  const std::array<bit_block_t, 2> expected{1, 0};
  EXPECT_EQ(sum.digits, expected);
  EXPECT_FALSE(sum.negative);
  EXPECT_EQ(sum.top, 0);
}

// 5. Negative + Negative exceeding -max must throw std::overflow_error.
// (-max) + (-1) specifically exercises the `is_all_zeros` guard in operator+.
TEST(CryptoIntAdd, NegativeOverflowThrows) {
  const CryptoInt<128> neg_max(std::array<bit_block_t, 2>{kMax, kMax}, true);
  const CryptoInt<128> neg_one(1, true);

  EXPECT_THROW((void)(neg_max + neg_one), std::overflow_error);
  EXPECT_THROW((void)(neg_max + neg_max), std::overflow_error);
}

// 6. Negative sum landing exactly on -{kMax, kMax} must succeed without throwing.
TEST(CryptoIntAdd, NegativeExactMaximumDoesNotThrow) {
  const CryptoInt<128> a(std::array<bit_block_t, 2>{kMax - 1, kMax}, true);
  const CryptoInt<128> b(1, true);
  const CryptoInt<128> sum = a + b;

  const std::array<bit_block_t, 2> expected{kMax, kMax};
  EXPECT_EQ(sum.digits, expected);
  EXPECT_TRUE(sum.negative);
  EXPECT_EQ(sum.top, 1);
}


/* Algebraic laws (commutative and associative) */
// 1. Commutative a+b == b+a on random 512-bit numbers
TEST(CryptoIntAdd, CommutativeOnRandomNumbers) {
  for (std::uint64_t seed = 1; seed <= 15; seed++) {
    const CryptoInt<512> a = make_random_512(seed);
    const CryptoInt<512> b = make_random_512(1000 + seed);

    const CryptoInt<512> ab = a+b;
    const CryptoInt<512> ba = b+a;

    EXPECT_EQ(ab.digits, ba.digits);
    EXPECT_EQ(ab.negative, ba.negative);
    EXPECT_EQ(ab.top, ba.top);
  }
}

// Associative: (a + b) + c == a + (b + c) on random 512-bit numbers.
TEST(CryptoIntAdd, AssociativeOnRandomNumbers) {
  for (std::uint64_t seed = 1; seed <= 7; seed++) {
    SCOPED_TRACE(seed);
    const CryptoInt<512> a = make_random_512(seed);
    const CryptoInt<512> b = make_random_512(1000 + seed);
    const CryptoInt<512> c = make_random_512(21 + seed);

    const CryptoInt<512> left = (a+b)+c;
    const CryptoInt<512> right = a+(b+c);

    EXPECT_EQ(left.digits, right.digits);
    EXPECT_EQ(left.negative, right.negative);
    EXPECT_EQ(left.top, right.top);
  }
}
