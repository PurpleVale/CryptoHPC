#include <gtest/gtest.h>
#include <cryptohpc/ciphers.hpp>

using namespace CryptoHPC;

// No exception is caught
TEST(CipherTest, TemplateInstantiation) {
    EXPECT_NO_THROW((Cipher<RSA, 1024>::encrypt()));
    EXPECT_NO_THROW((Cipher<RSA, 2048>::decrypt()));
    EXPECT_NO_THROW((Cipher<XOR, 2048>::encrypt()));
    EXPECT_NO_THROW((Cipher<XOR, 4096>::decrypt()));
}