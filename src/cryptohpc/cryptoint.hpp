#ifndef CRYPTOHPC_CRYPTOBIT_H
#define CRYPTOHPC_CRYPTOBIT_H

#include <array>
#include <climits>
#include <cstdint>
#include <random>
#include <stdlib.h>
#include <cryptohpc/cryptohpc.hpp>

namespace CryptoHPC {
  template<size_t bits> class CryptoInt {
    assert_allowed_size(bits)

    public:

    static constexpr size_t blocks = bits/BIT_BLOCK_LEN;

    std::array<bit_block_t, blocks> digits;
    size_t top; // top non-zero block
    bool negative;
    // bool flag;

    CryptoInt(const std::array<bit_block_t, blocks>& arr, const bool negative = false)
    : digits(arr), negative(negative) {
      // compute top bit, start at maximum then
      // for each 64 bits that are 0 subtract 1, stop at the first non-zero block
      if (negative) { // don't compute top if negative
        this->top = 0;
        return;
      }
      this->top = blocks;
      while (digits[this->top-1] == 0 && this->top >= 1) {
        this->top -= 1;
      }
      this->top -= 1;
    }

    CryptoInt(const bit_block_t number = 0,const bool negative = false) {
      // cannot have negative 0
      this->negative = number == 0 ? false : negative;

      for (auto i = 1; i < blocks; i++) {
        this->digits[i] = 0 ;
      }
      this->digits[0] = number;

      this->top = 0;
    }

    // random constructor
    CryptoInt() {
      std::random_device rnd;
      std::mt19937_64 prng(rnd());
      this->negative = false;
      for (auto i = 0; i < blocks; i++) {
        this->digits[i] = prng();
      }

      // compute top, same way for constructor with array
      this->top = blocks;
      while (digits[this->top-1] == 0 && this->top >= 1) {
        this->top -= 1;
      }
      this->top -= 1;
    }

    // Default Copy/Move should work for std::array with uint64_t
    CryptoInt(const CryptoInt<bits>&) = default;
    CryptoInt(CryptoInt<bits>&&) = default;

    // copying from small to large
    CryptoInt(const CryptoInt<bits/2>& other) {
      negative = other.negative;
      top = other.top;
      for (auto i = 0; i < blocks; i++) {
        this->digits[i] = i<blocks/2 ? other.digits[i] : 0;
      }
    };

    ~CryptoInt() = default;

    std::strong_ordering operator<=>(const CryptoInt& other) const {

      // if only one is negative the negative one is smaller
      if (negative != other.negative) {
        return negative ? std::strong_ordering::less : std::strong_ordering::greater;
      }

      // if they are both positive and bot negative then just compare numbers
      // check if one has more non-zero bits on the left than the other
      if (top != other.top) {
        return (top < other.top ? std::strong_ordering::less : std::strong_ordering::greater);
      }
      // if that's not the case we must loot at the top block for both
      if (digits[top] == other.digits[other.top]) {
        return std::strong_ordering::equal;
      }
      return (digits[top] < other.digits[other.top] ? std::strong_ordering::greater : std::strong_ordering::less);
    }

    CryptoInt<bits> operator+(const bit_block_t& number) const {

      CryptoInt<bits> result(this);

      bit_block_t carry = number;
      for (auto i = 0; i < blocks; i++) {
        result.digits[i] = this->digits[i] + carry;
        if (this->digits[i] > result.digits[i]) {
          carry = 1;
        } else {
          return result;
        }
      }
      if (carry == 1) {
        throw std::overflow_error("Overflow has occurred");
      }
      return result;
    }

    CryptoInt<bits> operator+(const CryptoInt<bits>& other) const {

      // fast computation for base cases
      if (is_zero()) {
        return other;
      }
      if (other.is_zero()) {
        return this;
      }
      if (is_one()) {
        return other + 1;
      }
      if (other.is_one()) {
        return this + 1;
      }
      if (top == 0) {
        return other + digits[0];
      }
      if (other.top == 0) {
        return this + other.digits[0];
      }

      CryptoInt<bits> result(0);

      std::array<bit_block_t, blocks> left_digits = digits;
      std::array<bit_block_t, blocks> right_digits = other.digits;

      if (negative) convert_to_2s_complement(left_digits);
      if (other.negative) convert_to_2s_complement(right_digits);

      bit_block_t carry = 0;
      for (auto i = 0; i < blocks; i++) {
        result.digits[i] = left_digits[i] + right_digits[i] + carry;

        if (left_digits[i] > result.digits[i] || right_digits[i] > result.digits[i]) {
          carry = 1;
        }
      }

      carry = carry + (negative ? 1 : 0) + (other.negative ? 1 : 0);
      if (carry == 1 || carry == 2) {
        //if the two last carry bits are different a overflow must have happened (01 or 10)
        throw std::overflow_error("Overflow has occurred");
      }

      // the first bit of the last carry is 1 if the result is negative
      if (carry % 2 == 1) {
        convert_to_2s_complement(right_digits);
        result.negative = true;
      }

      return result;
    }

    CryptoInt<bits> operator-(const bit_block_t & number) const;

    CryptoInt<bits> operator-(const CryptoInt<bits> & other) const {

      // fast computation for base cases
      if (is_zero()) {
        CryptoInt<bits> result(other);
        result.negative = true;
        return result;
      }
      if (other.is_zero()) {
        return this;
      }
      if (is_one()) {
        return other - 1;
      }
      if (other.is_one()) {
        return this - 1;
      }
      if (top == 0) {
        return other - digits[0];
      }
      if (other.top == 0) {
        return this - other.digits[0];
      }

      CryptoInt<bits> result(0);

      std::array<bit_block_t, blocks> left_digits = digits;
      auto negative_bit_left = negative? 1 : 0;
      std::array<bit_block_t, blocks> right_digits = other.digits;
      auto negative_bit_right = !other.negative ? 1:0;

      if (negative_bit_left) convert_to_2s_complement(left_digits);
      if (negative_bit_right) convert_to_2s_complement(right_digits);

      bit_block_t carry = 0;
      for (auto i = 0; i < blocks; i++) {
        result.digits[i] = left_digits[i] + right_digits[i] + carry;

        if (left_digits[i] > result.digits[i] || right_digits[i] > result.digits[i]) {
          carry = 1;
        }
      }

      carry = carry + negative_bit_right + negative_bit_left;
      if (carry == 1 || carry == 2) {
        //if the two last carry bits are different a overflow must have happened (01 or 10)
        throw std::overflow_error("Overflow has occurred");
      }

      // the first bit of the last carry is 1 if the result is negative
      if (carry % 2 == 1) {
        convert_to_2s_complement(right_digits);
        result.negative = true;
      }

      return result;
    }

    // TODO MAYBE
    CryptoInt operator*(const CryptoInt &) const;
    CryptoInt operator/(const CryptoInt &) const;
    CryptoInt operator%(const CryptoInt &) const;

    // TODO: I DON'T THINK THESE CAN BE IMPLEMENTED BECAUSE BIT DISPARITY
    // CryptoInt operator+=(const CryptoInt &) const;
    // CryptoInt operator-=(const CryptoInt &) const;
    // CryptoInt operator*=(const CryptoInt &) const;
    // CryptoInt operator/=(const CryptoInt &) const;
    // CryptoInt operator%=(const CryptoInt &) const;

    private:
    CryptoInt<bits*2> square() const; // TODO
    CryptoInt<bits/2> low() const {

      std::array<bit_block_t, blocks/2> low_part;
      for (auto i = 0; i < blocks/2; i++) {
        low_part[i] = digits[i];
      }

      CryptoInt<bits/2> low(low_part,negative);
      return low;
    };
    CryptoInt<bits/2> high() const{

      std::array<bit_block_t, blocks/2> high_part;
      for (auto i = blocks/2; i < blocks; i++) {
        high_part[i] = digits[i];
      }

      CryptoInt<bits/2> high(high_part,negative);
      return high;
    };

    bool is_prime() const;
    bool is_odd() const {
      return (digits[0] % 2) == 1;
    }
    bool is_zero() const {
      return top == 0 && digits[0] == 0;
    }
    bool is_negative() const {
      return negative;
    }
    bool is_one() const {
      return top == 0 && digits[0] == 1 && !negative;
    }

    void sub_one_if_odd() {
      if (is_odd()) {
        this->digits[0] -= 1;
      }
    }

    void make_odd() {
      this->digits[0] = this->digits[0] | 1;
    }

    static bool convert_to_2s_complement(std::array<bit_block_t,blocks>& arr) {
      // NOT applied on all the bits
      for (auto i = 0; i < blocks; i++) {
        arr[i] = ~arr[i];
      }
      // add one
      bool carry = true;
      for (auto i = 0; i < blocks && carry; i++) {
        bit_block_t old = arr[i];
        arr[i] = arr[i] + (carry?1:0);
        if (old > arr[i]) { //overflow occured
          carry = true;
        } else {
          carry = false;
        }
      }
      return carry;
    }
  };
}

#endif //CRYPTOHPC_CRYPTOBIT_H