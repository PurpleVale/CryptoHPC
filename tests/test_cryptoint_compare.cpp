// Unit Tests to check the correctness of operator<=>

#include <gtest/gtest.h>
#include <cryptohpc/cryptoint.hpp>

#include <array>
#include <compare>

using namespace CryptoHPC;

/* Equality & zero */
// 1. Two identical multi-block numbers must compare equal
TEST(CryptoIntCompare, EqualNumbersCompareEqual) {
    const std::array<bit_block_t, 2> arr{5, 3}; // 128/64=2 blocks
    const CryptoInt<128> a(arr);
    const CryptoInt<128> b(arr);

    EXPECT_EQ(a <=> b, std::strong_ordering::equal);
    EXPECT_TRUE(a >= b);
    EXPECT_TRUE(a <= b);
    //EXPECT_TRUE(pos_zero == neg_zero); Doesn't work without defining operator==
    //EXPECT_EQ(a, b); Doesn't work without defining operator==
}

// 2. Zero built with the default, scalar, or array constructor must compare equal
TEST(CryptoIntCompare, ZeroBuiltDifferentWaysIsEqual) {
    const CryptoInt<128> z_default;
    const CryptoInt<128> z_scalar(0);
    const std::array<bit_block_t, 2> zeros{0, 0};
    const CryptoInt<128> z_array(zeros);

    EXPECT_EQ(z_default <=> z_scalar, std::strong_ordering::equal);
    EXPECT_EQ(z_scalar <=> z_array, std::strong_ordering::equal);
    EXPECT_EQ(z_array <=> z_default, std::strong_ordering::equal);
}

// 3. Negative zero is normalized to +0, so it must equal positive zero
TEST(CryptoIntCompare, NegativeZeroEqualsZero) {
    const CryptoInt<64> neg_zero(0, true);
    const CryptoInt<64> pos_zero(0, false);

    EXPECT_EQ(neg_zero <=> pos_zero, std::strong_ordering::equal);
}


/* Single Block Non-negative */
// 1. Basic ordering of small 64-bit numbers
TEST(CryptoIntCompare, SingleBlockSmallValues) {
    const CryptoInt<64> a(7);
    const CryptoInt<64> b(90);

    // Different ways to write the same thing
    EXPECT_EQ(a <=> b, std::strong_ordering::less);
    EXPECT_EQ(b <=> a, std::strong_ordering::greater);

    EXPECT_TRUE(a < b);
    EXPECT_TRUE(a <= b);
    EXPECT_TRUE(a <= a);
    EXPECT_TRUE(b > a);
    EXPECT_TRUE(b >= a);
    EXPECT_TRUE(b >= b);

    EXPECT_LT(a, b);
    EXPECT_GT(b, a);

    EXPECT_FALSE(a > b);
    EXPECT_FALSE(b < a);
}


// 2. Ordering at the top of the 64-bit unsigned range
TEST(CryptoIntCompare, SingleBlockFullRange) {
    const CryptoInt<64> a(0xfffffffffffffffe);
    const CryptoInt<64> b(0xffffffffffffffff);

    EXPECT_LT(a, b);
    EXPECT_TRUE(a <= b);
    EXPECT_GT(b, a);
    EXPECT_TRUE(b > a);

    const CryptoInt<64> c(0x0000000000000001);
    const CryptoInt<64> d(0x0000000000000003);

    EXPECT_TRUE(c < d);
    EXPECT_TRUE(d > c);
}


/* Multi-block (non-negative) */
// 1. A number with a higher `top` block is always larger than one with a lower `top`.
TEST(CryptoIntCompare, HigherTopBlockIsLarger) {
    const std::array<bit_block_t, 4> smaller_arr{0xffffffffffffffff, 0xffffffffffffffff, 0, 0};
    const std::array<bit_block_t, 4> larger_arr{0, 0, 1, 0};
    const CryptoInt<256> smaller(smaller_arr);
    const CryptoInt<256> larger(larger_arr);

    EXPECT_TRUE(smaller < larger);
    EXPECT_FALSE(larger < smaller);
}

// 2. When `top` is the same, the most significant block decides the result.
TEST(CryptoIntCompare, HigherBlockDominatesLowerBlocks) {
    const std::array<bit_block_t, 2> a_arr{0xffffffffffffffffull, 1}; // smaller
    const std::array<bit_block_t, 2> b_arr{0, 2}; // larger
    const CryptoInt<128> a(a_arr);
    const CryptoInt<128> b(b_arr);

    EXPECT_GT(b, a);
    EXPECT_LE(a, b);
}

// 3. When the top block is equal, comparison must fall through to the lower block.
TEST(CryptoIntCompare, SameTopBlockDecidedByLowerBlock) {
    const std::array<bit_block_t, 2> a_arr{1, 7}; // smaller
    const std::array<bit_block_t, 2> b_arr{2, 7}; // larger
    const CryptoInt<128> a(a_arr);
    const CryptoInt<128> b(b_arr);

    EXPECT_LT(a, b);
    EXPECT_GT(b, a);
}

// 4. Comparison must find a difference in a middle block when upper blocks match.
TEST(CryptoIntCompare, DifferenceInMiddleBlock) {
    const std::array<bit_block_t, 4> a_arr{5, 1, 0, 9};
    const std::array<bit_block_t, 4> b_arr{5, 2, 0, 9};
    const CryptoInt<256> a(a_arr);
    const CryptoInt<256> b(b_arr);

    EXPECT_LT(a, b);
    EXPECT_GT(b, a);
}

// 5. Comparison must scan all the way down to digits[0] when all upper blocks match.
TEST(CryptoIntCompare, DifferenceOnlyInLowestBlock) {
    const std::array<bit_block_t, 4> a_arr{1, 8, 8, 8};
    const std::array<bit_block_t, 4> b_arr{2, 8, 8, 8};
    const CryptoInt<256> a(a_arr);
    const CryptoInt<256> b(b_arr);

    EXPECT_LT(a, b);
}


/* Sign comparisons */
// 1. Any negative number must be smaller than zero and any positive number
TEST(CryptoIntCompare, NegativeIsSmallerThanZeroAndPositive) {
    const CryptoInt<64> neg(5, true); // -5
    const CryptoInt<64> zero(0, false); // +0
    const CryptoInt<64> pos(3, false); // +3

    EXPECT_LT(neg, zero); // neg < zero
    EXPECT_TRUE(zero < pos);
    EXPECT_TRUE(neg < pos);
    EXPECT_FALSE(pos < neg); // pos > neg
}

// 2. Same magnitude with opposite signs: -5 < +5
    TEST(CryptoIntCompare, SameMagnitudeDifferentSign) {
    const CryptoInt<64> neg(5, true); //-5
    const CryptoInt<64> pos(5, false); //+5

    EXPECT_TRUE(neg < pos);
    EXPECT_TRUE(pos > neg);
}

// 3. Negative numbers are ordered in reverse of their magnitudes (-5 < -3)
TEST(CryptoIntCompare, NegativeNumbersOrderedInReverse) {
    const CryptoInt<64> minus_five(5, true); // -5
    const CryptoInt<64> minus_three(3, true); // -3

    EXPECT_EQ(minus_five <=> minus_three, std::strong_ordering::less); // -5 < -3
    EXPECT_EQ(minus_three <=> minus_five, std::strong_ordering::greater); // -3 > -5
}

// 4. Multi-block negative numbers with different `top`: -2^64 < -5
TEST(CryptoIntCompare, MultiBlockNegativeDifferentTop) {
    const std::array<bit_block_t, 2> big_mag{0, 1}; // -2^64 = [digits[0] * (2^{64})^0] + [digits[1] * (2^{64})^1] = 0*1 + 1*2^{64}
    const std::array<bit_block_t, 2> small_mag{5, 0};
    const CryptoInt<128> neg_big(big_mag, true); // -2^64
    const CryptoInt<128> neg_small(small_mag, true); // -5

    EXPECT_LT(neg_big, neg_small); // -2^64 < -5
    EXPECT_GT(neg_small, neg_big); // -5 > -2^64
}

// 5. Multi-block negative numbers with the same `top`: -(7*2^64 + 2) < -(7*2^64 + 1)
TEST(CryptoIntCompare, MultiBlockNegativeSameTop) {
    const std::array<bit_block_t, 2> a_arr{1, 7};
    const std::array<bit_block_t, 2> b_arr{2, 7};
    const CryptoInt<128> a(a_arr, true); // -(7*2^64 + 1)
    const CryptoInt<128> b(b_arr, true); // -(7*2^64 + 2)

    EXPECT_FALSE(a < b); // because b<a
    EXPECT_TRUE(b < a); // -(7*2^64 + 2) < -(7*2^64 + 1)
    EXPECT_TRUE(a > b); // -(7*2^64 + 1) > -(7*2^64 + 2)
}

// 6. Two equal negative multi-block numbers must compare equal
TEST(CryptoIntCompare, EqualNegativeNumbers) {
    const std::array<bit_block_t, 2> arr{4, 9};
    const CryptoInt<128> a(arr, true);
    const CryptoInt<128> b(arr, true);

    EXPECT_EQ(a <=> b, std::strong_ordering::equal);
    EXPECT_TRUE(a <= b);
    EXPECT_TRUE(b <= a);
}


/* General Total Ordering between negative, zero, and positive multi-block values */
// 1. Checks strict total ordering across negative, zero, and positive multi-block values.
TEST(CryptoIntCompare, AscendingListIsStrictlyOrdered) {
    constexpr bit_block_t kMax = 0xffffffffffffffff;

    // Define a vector v of CryptoInt<128>
    const std::vector<CryptoInt<128>> v = {
        CryptoInt<128>(std::array<bit_block_t, 2>{kMax, kMax}, true), // -(2^128 - 1) since:
                                                                              //  (2^128 - 1) = [digits[0] * (2^{64})^0] + [digits[1] * (2^{64})^1]
                                                                              //              = [ (2^{64} - 1) * 1     ] + [ (2^{64} - 1) * 2^{64}]
                                                                              //              = (2^{64} - 1) * (2^{64} + 1) = (2^{128} - 1)
        CryptoInt<128>(std::array<bit_block_t, 2>{0, 1}, true), // -2^64
        CryptoInt<128>(1, true), // -1
        CryptoInt<128>(0, false), // 0
        CryptoInt<128>(1, false), // +1
        CryptoInt<128>(std::array<bit_block_t, 2>{kMax, 0}, false), // +(2^{64} - 1)
        CryptoInt<128>(std::array<bit_block_t, 2>{0, 1}, false), // +2^{64}
        CryptoInt<128>(std::array<bit_block_t, 2>{1, 1}, false), // +2^{64} + 1
        CryptoInt<128>(std::array<bit_block_t, 2>{kMax, kMax}, false), // +(2^128 - 1)
    };

    for (std::size_t i = 0; i < v.size(); ++i) {
        EXPECT_EQ(v[i] <=> v[i], std::strong_ordering::equal) << "i=" << i; // every number must equal itself

        // Every earlier element in v must be strictly less than every later element: v[0] < v[1], v[0] < v[2], ecc.
        for (std::size_t j = i + 1; j < v.size(); ++j) {
            EXPECT_TRUE(v[i] < v[j]) << "i=" << i << " j=" << j;
            EXPECT_FALSE(v[j] < v[i]) << "i=" << i << " j=" << j;
        }
    }
}
