#include <iostream>
#include "cryptohpc/cryptoint.hpp"

int main() {
  using namespace CryptoHPC;

  const CryptoInt<256> a = 0xffffffffffffffff;

  const CryptoInt<256> b(1, false);


  std::array<bit_block_t,4> max_256{0xffffffffffffffff,0xffffffffffffffff,0xffffffffffffffff,0xffffffffffffffff};
  std::array<bit_block_t,4> alpha{0xffffffffffffffff,0xffffffffffffffff,0x7fffffffffffffff,0x0000000000000000};
  std::array<bit_block_t,4> beta_arr{0x9303132333435363, 0x1222324252627282, 0x3141516171819202 ,0x1234567891011121};
  std::array<bit_block_t,4> gamma_arr{0xffffffffffffffff,0x0000000000000000,0xffffffffffffffff,0x0000000000000000};
  std::array<bit_block_t,4> delta_arr{0x5555555555555555,0x5555555555555555,0x5555555555555555,0x5555555555555555};
  std::array<bit_block_t,4> WAWA_arr{0x580580580580580,0x8058058058058058,0x5805805805805805,0x580580580580580};
  const CryptoInt<256> c (max_256);
  const CryptoInt<256> gamma (gamma_arr);
  const CryptoInt<256> delta (delta_arr);
  const CryptoInt<256> WAWA (WAWA_arr);

  std::cout << "a:            " << a << std::endl;
  std::cout << "b:            " << b << std::endl;
  std::cout << "a+b:          " << a + b << std::endl;
  std::cout << "a-b-b:        " << a - b - b  << std::endl << std::endl;

  std::cout << "c:            " << c << std::endl;
  std::cout << "c-1:          " << c - 1 << std::endl;
  try {
    std::cout << "c+1:          " << c +1  << std::endl << std::endl;
  } catch (std::overflow_error &e) {
    std::cout << "c+1:          " << "overflow correctly detected"  << std::endl << std::endl;
  }

  std::cout << "α:            " << CryptoInt<256>(alpha) << std::endl;
  std::cout << "α:            " << CryptoInt<256>(alpha) << std::endl;
  std::cout << "α+α:          " << CryptoInt<256>(alpha) + CryptoInt<256>(alpha) << std::endl << std::endl;

  const CryptoInt<256> beta(beta_arr);
  const CryptoInt<256> from_b64(WAWA.to_base64());

  std::cout << "WAWA:         " << WAWA << std::endl;
  std::cout << "WAWA*:        " << from_b64 << std::endl;
  std::cout << "64xWAWA:      " << WAWA.to_base64() << std::endl;
  std::cout << "64xWAWA*:     " << from_b64.to_base64() << std::endl << std::endl;

  std::cout << "β:            " << beta << std::endl;
  std::cout << "~β:           " << ~beta << std::endl;
  std::cout << "~β & β:       " << ((~beta) & beta) << std::endl;
  std::cout << "~β | β:       " << ((~beta) | beta) << std::endl << std::endl;

  std::cout << "β:            " << beta << std::endl;
  std::cout << "γ:            " << gamma << std::endl;
  std::cout << "γ | β:        " << (gamma | beta) << std::endl << std::endl;

  std::cout << "β:            " << beta << std::endl;
  std::cout << "δ:            " << delta << std::endl;
  std::cout << "β ⊕ δ:        " << (beta ^ delta) << std::endl;
  std::cout << "β ⊕ δ ⊕ δ:    " << ((beta ^ delta) ^ delta) << std::endl << std::endl;

  std::cout << "β:            " << beta << std::endl;
  std::cout << "β<<4:         " << (beta<<4) << std::endl;
  std::cout << "β<<3:         " << (beta<<3) << std::endl;
  std::cout << "β<<3<<1:      " << ((beta<<3)<<1) << std::endl;
  std::cout << "δ:            " << delta << std::endl;
  std::cout << "δ<<129:       " << (delta<<129) << std::endl << std::endl;

  std::cout << "β:            " << beta << std::endl;
  std::cout << "β>>4:         " << (beta>>4) << std::endl;
  std::cout << "β>>3:         " << (beta>>3) << std::endl;
  std::cout << "β>>3>>1:      " << ((beta>>3)>>1) << std::endl;
  std::cout << "δ:            " << delta << std::endl;
  std::cout << "δ>>129:       " << (delta>>129) << std::endl << std::endl;


  std::cout << "random:          " << CryptoInt<256>().to_base64("rsa-key","test@prova") << std::endl;
  
  return 0;
}
