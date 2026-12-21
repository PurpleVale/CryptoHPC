#ifndef CRYPTOHPC_CRYPTOHPC_HPP
#define CRYPTOHPC_CRYPTOHPC_HPP

#include <climits>
#include <cstddef>
#include <cstdint>

using bit_block_t = uint64_t;
inline constexpr size_t BIT_BLOCK_LEN = sizeof(bit_block_t) * CHAR_BIT;
static_assert(BIT_BLOCK_LEN == 64, "64 bits long integers are needed");

#define ALL_ONES_BLOCK 0xFFFFFFFFFFFFFFFF

#define assert_allowed_size(bits) static_assert( \
                bits ==   64 || bits ==  128 || bits ==  256 || \
bits ==  512 || bits == 1024 || bits == 2048 || bits == 4096, \
"bits must be a power of two between 64 and 4096" \
);

namespace CryptoHPC {

  __extension__ using uint128_t = unsigned __int128;

  enum CipherType {
    RSA,
    XOR,
  };

  enum KeyType {
    Symmetric,
    Asymmetric,
  };

}
#endif //CRYPTOHPC_CRYPTOHPC_HPP