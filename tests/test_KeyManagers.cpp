#include <gtest/gtest.h>
#include <cryptohpc/keymanagers.hpp>

using namespace CryptoHPC;

// No exception is caught
TEST(KeyManagerTest, TemplateInstantiation) {
    EXPECT_NO_THROW((KeyManager<Symmetric,1024>::generate_key()));
    EXPECT_NO_THROW((KeyManager<Symmetric,2048>::generate_key()));
    EXPECT_NO_THROW((KeyManager<Asymmetric,1024>::generate_key()));
    EXPECT_NO_THROW((KeyManager<Asymmetric,4096>::generate_key()));
}