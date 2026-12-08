// Unit Tests to check the correctness of operator+

#include <gtest/gtest.h>
#include <cryptohpc/cryptoint.hpp>

#include <array>

using namespace CryptoHPC;

namespace {
constexpr bit_block_t kMax = 0xffffffffffffffff;
}  // namespace

/* Base cases */
// 1. Sum two small positive numbers
TEST(CryptoIntAdd, TwoSmallPositiveNumbers) {
  const CryptoInt<64> a(5, false);
  const CryptoInt<64> b(6, false);
  const CryptoInt<64> c(2, false);

  const CryptoInt<128> r1 = a + b; // 5 + 6 = 11
  const CryptoInt<128> r2 = a + c; // 5 + 2 = 7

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

  const CryptoInt<128> r1 = a + b_neg; // 5 + (-6) = -1
  const CryptoInt<128> r2 = a_neg + b; // -5 + 6 = +1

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

  const CryptoInt<128> r1 = a_neg + b_neg; // -5 + (-6) = -11
  const CryptoInt<128> r2 = a_neg + c_neg; // -5 + (-2) = -7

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

//TODO
/* Positive multi-block addition */
/* Signed addition */
/* Overflow */
/* Algebraic laws (commutative and associative) */
