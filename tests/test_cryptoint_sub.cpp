// Unit Tests to check the correctness of operator-

#include <gtest/gtest.h>
#include <cryptohpc/cryptoint.hpp>

#include <array>
#include <stdexcept>

using namespace CryptoHPC;

namespace {
  constexpr bit_block_t kMax = 0xffffffffffffffff;
}  // namespace

/* Zeros */
// 1. Subtracting zero must leave positive, negative, and zero operands unchanged (no -0)
TEST(CryptoIntSub, SubtractingZero) {
  const CryptoInt<128> zero(0);
  const std::array<bit_block_t, 2> arr{5, 2};
  const CryptoInt<128> pos(arr, false);
  const CryptoInt<128> neg(arr, true);

  // - 0
  const CryptoInt<128> r1 = pos - zero;
  const CryptoInt<128> r2 = neg - zero;

  EXPECT_EQ(r1.digits, arr);
  EXPECT_FALSE(r1.negative);
  EXPECT_EQ(r1.top, 1);

  EXPECT_EQ(r2.digits, arr);
  EXPECT_TRUE(r2.negative);
  EXPECT_EQ(r2.top, 1);

  // 0 -
  const CryptoInt<128> r4 = zero - pos;
  const CryptoInt<128> r5 = zero - neg;

  EXPECT_EQ(r4.digits, arr);
  EXPECT_TRUE(r4.negative);
  EXPECT_EQ(r4.top, 1);

  EXPECT_EQ(r5.digits, arr);
  EXPECT_FALSE(r5.negative);
  EXPECT_EQ(r5.top, 1);

  // Any number minus itself must produce non-negative zero (+0).
  const CryptoInt<128> r3 = zero - zero;
  const CryptoInt<128> r6 = pos - pos;
  const CryptoInt<128> r7 = neg - neg;

  const std::array<bit_block_t, 2> zeros{0, 0};
  EXPECT_EQ(r3.digits, zeros);
  EXPECT_FALSE(r3.negative);
  EXPECT_EQ(r3.top, 0);

  EXPECT_EQ(r6.digits, zeros);
  EXPECT_FALSE(r6.negative);
  EXPECT_EQ(r6.top, 0);

  EXPECT_EQ(r7.digits, zeros);
  EXPECT_FALSE(r7.negative);
  EXPECT_EQ(r7.top, 0);
}


/* Positive numbers */
// 1. Subtraction without any borrow
TEST(CryptoIntSub, WithoutBorrow) {
  const CryptoInt<128> a(std::array<bit_block_t, 2>{9, 5});
  const CryptoInt<128> b(std::array<bit_block_t, 2>{4, 3});
  const CryptoInt<128> diff = a - b;

  const std::array<bit_block_t, 2> expected{5, 2};
  EXPECT_EQ(diff.digits, expected);
  EXPECT_FALSE(diff.negative);
  EXPECT_EQ(diff.top, 1);
}

// 2. Subtraction with borrow
TEST(CryptoIntSub, BorrowMovesToNextBlock) {
  // 2*2^64 - (2^64 + 1) = 2^64 - 1
  const CryptoInt<128> a(std::array<bit_block_t, 2>{0, 2}); // 2*2^64
  const CryptoInt<128> b(std::array<bit_block_t, 2>{1, 1}); // (2^64 + 1)
  const CryptoInt<128> diff = a - b;

  const std::array<bit_block_t, 2> expected{kMax, 0}; // kMax = 2^64 - 1
  EXPECT_EQ(diff.digits, expected);
  EXPECT_FALSE(diff.negative);
  EXPECT_EQ(diff.top, 0);

  // 2*2^192 - (2^192 + 1) = 2^192 - 1
  const CryptoInt<256> c(std::array<bit_block_t, 4>{0, 0, 0, 2}); // 2*2^192
  const CryptoInt<256> d(std::array<bit_block_t, 4>{1, 0, 0, 1}); // (2^192 + 1)
  const CryptoInt<256> sub = c - d;

  const std::array<bit_block_t, 4> res{kMax, kMax, kMax, 0};
  EXPECT_EQ(sub.digits, res);
  EXPECT_FALSE(sub.negative);
  EXPECT_EQ(sub.top, 2);

  // Borrow more blocks
  const CryptoInt<256> e(std::array<bit_block_t, 4>{0, 5, 5, 5}); //    5*2^64 + 5*2^128 + 5*2^192
  const CryptoInt<256> f(std::array<bit_block_t, 4>{1, 1, 1, 1}); // 1 + 2^64  +  2^128  + 2^192
  const CryptoInt<256> final = e - f; // (2^64 - 1) + 3*2^64 + 4*2^128 + 4*2^192

  const std::array<bit_block_t, 4> wanted{kMax, 3, 4, 4};
  EXPECT_EQ(final.digits, wanted);
  EXPECT_FALSE(final.negative);
  EXPECT_EQ(final.top, 3);
}


/* Signed subtraction */
// 1. Smaller positive - Larger positive = Negative result
TEST(CryptoIntSub, SmallerMinusLargerIsNegative) {
  const CryptoInt<128> a(std::array<bit_block_t, 2>{0, 1});
  const CryptoInt<128> b(std::array<bit_block_t, 2>{0, 3});
  const CryptoInt<128> diff = a - b;

  const std::array<bit_block_t, 2> expected{0, 2};
  EXPECT_EQ(diff.digits, expected);
  EXPECT_TRUE(diff.negative);
  EXPECT_EQ(diff.top, 1);
}

// 2. Opposite signs adds magnitude
//    Negative - Positive = adds magnitudes and stays negative (-5 - 3 = -8)
//    Positive - Negative = adds magnitudes and stays positive (5 - (-3) = +8)
TEST(CryptoIntSub, OppositeSign) {
  const CryptoInt<128> a(5, true);
  const CryptoInt<128> b(3, false);
  const CryptoInt<128> diff = a - b;

  const std::array<bit_block_t, 2> expected{8, 0};
  EXPECT_EQ(diff.digits, expected);
  EXPECT_TRUE(diff.negative);
  EXPECT_EQ(diff.top, 0);

  const CryptoInt<128> c(5, false);
  const CryptoInt<128> d(3, true);
  const CryptoInt<128> sub = c - d;

  const std::array<bit_block_t, 2> res{8, 0};
  EXPECT_EQ(sub.digits, res);
  EXPECT_FALSE(sub.negative);
  EXPECT_EQ(sub.top, 0);
}

// 3. Negative minus negative: -5 - (-3) = -2, and -3 - (-5) = +2.
TEST(CryptoIntSub, NegativeMinusNegative) {
  const CryptoInt<128> neg_five(5, true);
  const CryptoInt<128> neg_three(3, true);
  const std::array<bit_block_t, 2> expected{2, 0};

  const CryptoInt<128> neg = neg_five - neg_three;
  const CryptoInt<128> pos = neg_three - neg_five;

  EXPECT_EQ(neg.digits, expected);
  EXPECT_TRUE(neg.negative);
  EXPECT_EQ(neg.top, 0);

  EXPECT_EQ(pos.digits, expected);
  EXPECT_FALSE(pos.negative);
  EXPECT_EQ(pos.top, 0);
}

// 4. Overflow when subtracting opposite signs: max - (-1) and (-max) - 1.
TEST(CryptoIntSub, SignedOverflowThrows) {
  const CryptoInt<128> pos_max(std::array<bit_block_t, 2>{kMax, kMax}, false);
  const CryptoInt<128> neg_max(std::array<bit_block_t, 2>{kMax, kMax}, true);
  const CryptoInt<128> pos_one(1, false);
  const CryptoInt<128> neg_one(1, true);

  EXPECT_THROW((void)(pos_max - neg_one), std::overflow_error); // max + 1
  EXPECT_THROW((void)(neg_max - pos_one), std::overflow_error); // max - 1
}


/* Carry */
// Negative minus scalar (fast path) with carry
TEST(CryptoIntSubScalar, NegativeMinusScalarCarry) {
  const CryptoInt<256> a(std::array<bit_block_t, 4>{kMax, kMax, 0, 0}, true);
  const CryptoInt<256> diff = a - bit_block_t{1};

  const std::array<bit_block_t, 4> expected{0, 0, 1, 0};
  EXPECT_EQ(diff.digits, expected);
  EXPECT_TRUE(diff.negative);
  EXPECT_EQ(diff.top, 2);
}

// Negative minus scalar landing exactly on -max must succeed; -max - 1 must throw.
TEST(CryptoIntSubScalar, NegativeMinusScalarOverflow) {
  const CryptoInt<128> almost_min(std::array<bit_block_t, 2>{kMax - 1, kMax}, true);
  const CryptoInt<128> exact_min = almost_min - bit_block_t{1};

  const std::array<bit_block_t, 2> expected{kMax, kMax};
  EXPECT_EQ(exact_min.digits, expected);
  EXPECT_TRUE(exact_min.negative);
  EXPECT_EQ(exact_min.top, 1);

  // - ( (2^64 - 1) + (2^128 - 1) ) - 1 => overflow
  EXPECT_THROW((void)(exact_min - bit_block_t{1}), std::overflow_error);
}
