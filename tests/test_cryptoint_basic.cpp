// Unit Tests to check the correctness of constructors (scalar and array), number of bits, top pointer, random
//            to check operator<< which prints strings

#include <gtest/gtest.h>
#include <cryptohpc/cryptoint.hpp>

#include <array>
#include <utility>

using namespace CryptoHPC;

/* CryptoInt Layout of blocks and digits  */
// 1. Block number is given the number of bits / 64
TEST(CryptoIntLayout, BlockCountMatchesBitWidth) {
    size_t num_blocks = 1;
    EXPECT_EQ(CryptoInt<64>::blocks, num_blocks);

    num_blocks = 2;
    EXPECT_EQ(CryptoInt<128>::blocks, num_blocks);

    num_blocks = 16;
    EXPECT_EQ(CryptoInt<1024>::blocks, num_blocks);

    num_blocks = 64;
    EXPECT_EQ(CryptoInt<4096>::blocks, num_blocks);
}

// 2. Checks that `digits` has the expected number of blocks (bits / 64)
// and total byte size (bits / 8, since sizeof() returns bytes and 1 byte = 8 bits).
TEST(CryptoIntLayout, DigitsSizeMatchesBitWidth) {
    constexpr size_t a_bits = 64;
    const CryptoInt<a_bits> a;

    constexpr size_t b_bits = 256;
    const CryptoInt<b_bits> b;

    constexpr size_t c_bits = 1024;
    const CryptoInt<c_bits> c;

    constexpr size_t bits_per_block = 64;
    constexpr size_t bytes_per_block = 8; // 64 bits = 8 bytes
    EXPECT_EQ(a.digits.size(), a_bits / bits_per_block); // number of blocks 64/64=1
    EXPECT_EQ(sizeof(a.digits), a_bits / bytes_per_block); // number of bytes 64/8
    EXPECT_EQ(a.digits.size(), a_bits / bits_per_block); // number of blocks 256/64=4
    EXPECT_EQ(sizeof(b.digits), b_bits/ bytes_per_block); // number of bytes 256/8
    EXPECT_EQ(a.digits.size(), a_bits / bits_per_block); // number of blocks 1024/64=16
    EXPECT_EQ(sizeof(c.digits), c_bits / bytes_per_block); // number of bytes 1024/8
}


/* CryptoInt Scalar Constructor */
// 1. Default constructor must produce +0 with all blocks with zeros and top == 0.
TEST(CryptoIntScalarCtor, DefaultConstructorIsZero) {
    const CryptoInt<256> z;
    const std::array<bit_block_t, 4> expected{0, 0, 0, 0}; // 4 blocks since 256/64=4

    EXPECT_EQ(z.digits, expected);
    EXPECT_FALSE(z.negative);
    EXPECT_EQ(z.top, 0);
}

// 2. Scalar constructor must place the value in digits[0] and clear all upper blocks.
TEST(CryptoIntScalarCtor, StoresLowestBlockAndClearsUpperBlocks) {
    const CryptoInt<256> a = 0xffffffffffffffff;
    const std::array<bit_block_t, 4> expected{0xffffffffffffffff, 0, 0, 0};

    EXPECT_EQ(a.digits, expected);
    EXPECT_FALSE(a.negative);
    EXPECT_EQ(a.top, 0);
}

// 3. Scalar constructor must keep negative = true when the value is non-zero.
TEST(CryptoIntScalarCtor, KeepsNegativeSignForNonZero) {
    const CryptoInt<256> a(42, true);
    const std::array<bit_block_t, 4> expected_a{42, 0, 0, 0};

    EXPECT_EQ(a.digits, expected_a);
    EXPECT_TRUE(a.negative); // should be true
    EXPECT_EQ(a.top, 0);
}

// 4. Passing 0 with negative = true must still produce non-negative zero (no -0).
TEST(CryptoIntScalarCtor, ZeroIsNeverNegative) {
    const CryptoInt<128> z(0, true);
    const std::array<bit_block_t, 2> expected{0, 0}; // 2 blocks since 128/64=2

    EXPECT_EQ(z.digits, expected);
    EXPECT_FALSE(z.negative); // should be false, even if z is defined as negative
    EXPECT_EQ(z.top, 0);
}


/* CryptoInt Array Constractor */
// 1. Array constructor must copy all blocks in order (digits[0] = least significant)
TEST(CryptoIntArrayCtor, KeepsAllLimbsInOrder) {
    const std::array<bit_block_t, 4> arr{ 0x00001fffffffffff, 0x1111111111111111, 0x2222222222222222, 0x3333333333333333};
    const CryptoInt<256> x(arr);

    EXPECT_EQ(x.digits, arr);
    EXPECT_FALSE(x.negative);
    EXPECT_EQ(x.top, 3);
}

// 2. Array constructor must preserve negative = true for non-zero arrays
TEST(CryptoIntArrayCtor, KeepsNegativeSign) {
    const std::array<bit_block_t, 8> arr{1, 2, 3, 4, 5, 6, 7, 8};
    const CryptoInt<512> x(arr, true);

    EXPECT_EQ(x.digits, arr);
    EXPECT_TRUE(x.negative); // negative
    EXPECT_EQ(x.top, 7); // since top is the index of the highest non-zero block (from 0 to 7)
}

// 3. An all-zero array with negative = true must be normalized to negative = false
TEST(CryptoIntArrayCtor, AllZeroArrayIsNeverNegative) {
    const std::array<bit_block_t, 16> zeros{0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    const CryptoInt<1024> z(zeros, true);

    EXPECT_EQ(z.digits, zeros);
    EXPECT_FALSE(z.negative); // positive even if negative=true
    EXPECT_EQ(z.top, 0);
}

// 4. Boundary check for the smallest allowed size (64 bits = 1 block)
TEST(CryptoIntArrayCtor, SingleBlock64Bit) {
    const std::array<bit_block_t, 1> max_64{0xffffffffffffffff};
    const CryptoInt<64> x(max_64);

    EXPECT_EQ(x.digits, max_64);
    EXPECT_FALSE(x.negative);
    EXPECT_EQ(x.top, 0); // 0 since it has just one block indexed 0
}

// 5. Top should point to the first block starting from the right that is not zero.
// It can point to a middle block. It should work even if a less significant block is zero
TEST(CryptoIntArrayCtor, TopInTheMiddleAndRiskOfEarlyStop) {
    const std::array<bit_block_t, 8> arr{1, 2, 3, 4, 0, 6, 0, 0};
    const CryptoInt<512> x(arr, true);

    EXPECT_EQ(x.digits, arr);
    EXPECT_TRUE(x.negative); // negative
    EXPECT_EQ(x.top, 5); // since top is the index of the highest non-zero block (from 0 to 7)
}


/* CryptoInt Top */
// 1. `top` must always equal the index of the highest non-zero block (0 if zero)
TEST(CryptoIntTop, TracksHighestNonZeroLimb) {
    const std::array<bit_block_t, 4> arr0{9, 0, 0, 0};
    const std::array<bit_block_t, 4> arr1{0, 9, 0, 0};
    const std::array<bit_block_t, 4> arr2{0xffffffffffffffff, 0xffffffffffffffff, 0x7fffffffffffffff, 0};
    const std::array<bit_block_t, 4> arr3{0, 0, 0, 1};

    EXPECT_EQ(CryptoInt<256>(arr0).top, 0);
    EXPECT_EQ(CryptoInt<256>(arr1).top, 1);
    EXPECT_EQ(CryptoInt<256>(arr2).top, 2);
    EXPECT_EQ(CryptoInt<256>(arr3).top, 3);
}

// 2. `top` depends only on magnitude, not on sign or lower blocks
TEST(CryptoIntTop, IndependentOfSignAndLowerLimbs) {
    const std::array<bit_block_t, 4> sparse{0, 0, 5, 0};
    const std::array<bit_block_t, 4> dense{1, 2, 5, 0};

    EXPECT_EQ(CryptoInt<256>(sparse, false).top, CryptoInt<256>(sparse, true).top);
    EXPECT_EQ(CryptoInt<256>(sparse).top, CryptoInt<256>(dense).top);
}


/* CryptoIntCopyMove */
// 1. Copy constructor must duplicate digits, top, and sign independently
TEST(CryptoIntCopyMove, CopyConstructorDuplicatesValue) {
    const std::array<bit_block_t, 4> arr{10, 20, 30, 0};
    const CryptoInt<256> original(arr, true);
    CryptoInt<256> copy(original);

    EXPECT_EQ(copy.digits, original.digits);
    EXPECT_EQ(copy.top, original.top);
    EXPECT_EQ(copy.negative, original.negative);

    // Modifying the copy must not affect the original
    copy.digits[0] = 999;
    EXPECT_EQ(original.digits[0], 10);
}

// 2. Move constructor must transfer digits, top, and sign to the new object
TEST(CryptoIntCopyMove, MoveConstructorTransfersValue) {
  const std::array<bit_block_t, 4> arr{10, 20, 30, 40};
  CryptoInt<256> source(arr, true);
  const CryptoInt<256> moved(std::move(source));

  EXPECT_EQ(moved.digits, arr);
  EXPECT_EQ(moved.top, 3); // top is 0-indexed
  EXPECT_TRUE(moved.negative);
}


/* CryptoInt Widening from bits/2 to bits */
// Widening from 128 to 256 bits must copy the lower half and zero the upper half
TEST(CryptoIntWidening, CopiesLowerHalfAndZeroesUpperHalf) {
  const std::array<bit_block_t, 2> small_arr{0x1111, 0x2222};
  const CryptoInt<128> small(small_arr);
  const CryptoInt<256> big(small);

  const std::array<bit_block_t, 4> expected{0x1111, 0x2222, 0, 0};
  EXPECT_EQ(big.digits, expected);
  EXPECT_FALSE(big.negative);
  EXPECT_EQ(big.top, small.top);
}

// 2. Widening must preserve the negative sign, except for zero
TEST(CryptoIntWidening, KeepsNegativeSign) {
    const std::array<bit_block_t, 2> small_arr{5, 6};
    const CryptoInt<128> small(small_arr, true);
    const CryptoInt<256> big(small);

    const std::array<bit_block_t, 4> expected{5, 6, 0, 0};
    EXPECT_EQ(big.digits, expected);
    EXPECT_TRUE(big.negative); // must be preserved negative
    EXPECT_EQ(big.top, 1);

    const std::array<bit_block_t, 2> small_arr_zero{0, 0};
    const CryptoInt<128> small_zero(small_arr_zero, true);
    const CryptoInt<256> big_zero(small_zero);

    const std::array<bit_block_t, 4> expected_zero{0, 0, 0, 0};
    EXPECT_EQ(big_zero.digits, expected_zero);
    EXPECT_FALSE(big_zero.negative); // non-negative
    EXPECT_EQ(big_zero.top, 0);
}


/* CryptoInt Random */
// 1. random() must always produce non-negative numbers
TEST(CryptoIntRandom, AlwaysNonNegative) {
  for (int i = 0; i < 32; ++i) {
    EXPECT_FALSE(CryptoInt<256>::random().negative);
    EXPECT_FALSE(CryptoInt<256>::random(true).negative);
  }
}

// 2. random(true) must always set the least significant bit to 1 (odd).
TEST(CryptoIntRandom, OddFlagSetsLeastSignificantBit) {
    for (int i = 0; i < 32; ++i) {
        const CryptoInt<256> r = CryptoInt<256>::random(true);
        EXPECT_EQ(r.digits[0] % 2, 1); //LSB of the least significant block is 1
    }
}


/* Print strings */
// 1. Zero must print with a '+' prefix
TEST(CryptoIntStream, FormatsZero) {
    std::ostringstream os;
    os << CryptoInt<64>(0);
    EXPECT_EQ(os.str(), "+0000000000000000");

    // Negative zero is normalized to +0
    os.str(""); // to clear os buffer (otherwise it prints +0000000000000000+0000000000000000)
    os << CryptoInt<64>(0, true);
    EXPECT_EQ(os.str(), "+0000000000000000");

    os.str(""); // to clear os buffer
    os << CryptoInt<128>(0);
    EXPECT_EQ(os.str(), "+0000000000000000 0000000000000000");
}

// 2. Blocks must be printed most-significant first (digits[blocks-1] down to digits[0]) in lowercase hex.
TEST(CryptoIntStream, FormatOrder) {
    const std::array<bit_block_t, 2> arr{0x1, 0xdeadbeef};
    const CryptoInt<128> x(arr, false);
    const CryptoInt<128> y(arr, true);

    std::ostringstream os;
    os << x;
    EXPECT_EQ(os.str(), "+00000000deadbeef 0000000000000001");

    os.str("");
    os << y;
    EXPECT_EQ(os.str(), "-00000000deadbeef 0000000000000001");
}

// 3. Printing supports chaining and stream flags are not modified
TEST(CryptoIntStream, OutputBehaviour) {
    const CryptoInt<64> x(0x10);
    const CryptoInt<64> y(2, true);

    std::ostringstream os;
    os << x << " " << 16;  // 16 should still print in decimal ("16"), not hex ("10")
    EXPECT_EQ(os.str(), "+0000000000000010 16");

    os.str("");

    os << x << " | " << y;
    EXPECT_EQ(os.str(), "+0000000000000010 | -0000000000000002");
}
