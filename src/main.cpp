#include <iostream>
#include "cryptohpc/cryptoint.hpp"

int main() {

  std::cout << "Hello, World! " << std::endl;

  using namespace CryptoHPC;

  const CryptoHPC::CryptoInt<256> a = 0xffffffffffffffff;

  const CryptoHPC::CryptoInt<256> b(1, false);

  std::array<bit_block_t,4> max_256{0xffffffffffffffff,0xffffffffffffffff,0xffffffffffffffff,0xffffffffffffffff};
  std::array<bit_block_t,4> alpha{0xffffffffffffffff,0xffffffffffffffff,0x7fffffffffffffff,0x0};
  std::array<bit_block_t,4> beta {0x00001fffffffffff,0x0000000000000000,0x0000000000000000,0x0000000000000000};
  const CryptoHPC::CryptoInt<256> c (max_256);

  // std::cout << a << std::endl;
  // std::cout << b << std::endl;
  // std::cout << a + b << std::endl;
  // std::cout << a - b - b  << std::endl;
  //
  // std::cout << c << std::endl;
  // std::cout << c - 1 << std::endl;
  // std::cout << c +1  << std::endl;
  std::cout << CryptoInt<256>(alpha) << std::endl;
  std::cout << CryptoInt<256>(alpha) << std::endl;
  std::cout << CryptoInt<256>(alpha) + CryptoInt<256>(alpha) << std::endl;
  return 0;
}
