#include <gtest/gtest.h>
#include <cryptohpc/cryptoint.hpp>

#include <array>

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
