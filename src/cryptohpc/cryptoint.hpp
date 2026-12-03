#ifndef CRYPTOHPC_CRYPTOBIT_H
#define CRYPTOHPC_CRYPTOBIT_H

#include <array>
#include <climits>
#include <cstdint>
#include <iomanip>
#include <ostream>
#include <random>
#include <sstream>
#include <cryptohpc/cryptohpc.hpp>

namespace CryptoHPC {
  template<size_t bits>
  class CryptoInt {
    assert_allowed_size(bits)

    public:

    static constexpr size_t blocks = bits/BIT_BLOCK_LEN;

    std::array<bit_block_t, blocks> digits;
    size_t top; // top non-zero block
    bool negative;
    // bool flag;

    // TODO: REMOVE AMBIGUITY
    CryptoInt(const std::array<bit_block_t, blocks>& arr, const bool negative = false)
    : digits(arr), negative(negative) {
      compute_top();
      if (is_zero()) {
        this->negative = false;
      }
    }

    CryptoInt(const bit_block_t number = 0,const bool negative = false) {
      // cannot have negative 0
      this->negative = number == 0 ? false : negative;

      for (auto i = 1; i < blocks; i++) {
        this->digits[i] = 0;
      }
      this->digits[0] = number;

      this->top = 0;
    }

    // random constructor
    explicit CryptoInt(const bool odd = false) {
      std::random_device rnd;
      std::mt19937_64 prng(rnd());
      this->negative = false;
      for (auto i = 0; i < blocks; i++) {
        this->digits[i] = prng();
      }

      compute_top();

      if (odd) {
        make_odd();
      }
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
        if (negative) {
          return (top < other.top ? std::strong_ordering::greater : std::strong_ordering::less);
        }
        return (top < other.top ? std::strong_ordering::less : std::strong_ordering::greater);
      }
      // if that's not the case we must loot at the top block for both
      auto last_equal_block = top;
      while (digits[last_equal_block] == other.digits[last_equal_block] && last_equal_block != 0) {
        last_equal_block -= 1;
      }

      if (digits[last_equal_block] != other.digits[last_equal_block]) {
        if (negative) {
          return digits[0] < other.digits[0] ? std::strong_ordering::greater : std::strong_ordering::less;
        }
        return digits[0] < other.digits[0] ? std::strong_ordering::less : std::strong_ordering::greater;
      }

      /* if (last_equal_block == 0) */ return std::strong_ordering::equal;
    }

    CryptoInt<bits> operator+(const bit_block_t& number) const {

      if (!negative) {
        CryptoInt<bits> result(*this);

        bit_block_t carry = number;
        for (auto i = 0; i < blocks; i++) {
          result.digits[i] = this->digits[i] + carry;
          if (this->digits[i] > result.digits[i]) {
            carry = 1;
          } else {
            result.compute_top();
            return result;
          }
        }
        if (carry == 1) {
          throw std::overflow_error("Overflow has occurred");
        }
        result.compute_top();
        return result;
      }

      return *this +  CryptoInt<bits>(number);

    }

    CryptoInt<bits> operator+(const CryptoInt<bits>& other) const {

      // fast computation for base cases
      if (is_zero()) {
        return other;
      }
      if (other.is_zero()) {
        return *this;
      }
      if (is_one() && !other.negative) {
        return other + 1;
      }
      if (other.is_one() && !negative) {
        return *this + 1;
      }
      bit_block_t zero = 0;
      CryptoInt<bits> result(zero);

      std::array<bit_block_t, blocks> left_digits = digits;
      std::array<bit_block_t, blocks> right_digits = other.digits;

      if (negative) convert_to_2s_complement(left_digits);
      if (other.negative) convert_to_2s_complement(right_digits);

      bit_block_t carry = 0;
      for (auto i = 0; i < blocks; i++) {
        result.digits[i] = left_digits[i] + right_digits[i] + carry;

        if (
          left_digits[i] > result.digits[i]
          || right_digits[i] > result.digits[i]
          || (left_digits[i] == result.digits[i] && right_digits[i] != 0)
          || (right_digits[i] == result.digits[i] && left_digits[i] != 0)) {
          carry = 1;
        } else {
          carry = 0;
        }
      }

      // carry:          01 00      carry:           00 00
      // + 5 -> 0 101 ->  0 101      + 5 -> 0 101 ->  0 101
      // + 6 -> 0 110 ->  0 110      + 2 -> 0 010 ->  0 010
      // 11  overflow    01 011      + 7             00 111

      // carry:          00 00
      // + 5 -> 0 101 ->  0 101
      // - 6 -> 0 110 ->  1 010
      // - 1             01 111

      // carry:          11 10
      // - 5 -> 0 101 ->  1 011
      // + 6 -> 0 110 ->  0 110
      // 1               10 001

      // carry:          10 10      carry:           11 10
      // - 5 -> 0 101 ->  1 011      - 5 -> 0 101 ->  1 011
      // - 6 -> 0 110 ->  1 010      - 2 -> 0 010 ->  1 110
      // -11  overflow   10 101      - 7             11 001

      auto last_left_bits = carry + (negative ? 1 : 0) + (other.negative ? 1 : 0);
      auto last_two_carries = (last_left_bits & 2) + carry;

      if (last_two_carries == 1 || last_two_carries == 2) {
        //if the two last carry bits are different a overflow must have happened (01 or 10)
        throw std::overflow_error("Overflow has occurred");
      }

      // the first bit of the last carry is 1 if the result is negative
      if (last_left_bits % 2 == 1) {
        auto is_all_zeros = true;
        for (auto i = 0; i < blocks && is_all_zeros; i++) {
          if (result.digits[i] != 0) is_all_zeros = false;
        }
        if (is_all_zeros) {
          throw std::overflow_error("Overflow has occurred");
        }
        convert_to_2s_complement(result.digits);
        result.negative = true;
      }

      result.compute_top();
      return result;
    }

    CryptoInt<bits> operator-(const bit_block_t& number) const {
      if (negative) {
        CryptoInt<bits> result(*this);

        bit_block_t carry = number;
        for (auto i = 0; i < blocks; i++) {
          result.digits[i] = this->digits[i] + carry;
          if (this->digits[i] > result.digits[i]) {
            carry = 1;
          } else {
            result.compute_top();
            return result;
          }
        }
        if (carry == 1) {
          throw std::overflow_error("Overflow has occurred");
        }
        result.compute_top();
        return result;
      }

      return *this - CryptoInt<bits>(number);
    }

    CryptoInt<bits> operator-(const CryptoInt<bits> & other) const {
      CryptoInt<bits> minus_other = other;
      minus_other.negative = !other.negative;
      return *this + minus_other;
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

    friend std::ostream& operator<< (std::ostream& os, const CryptoInt<bits>& other) {
      std::stringstream stream;

      if (other.negative) {
        stream << "-";
      } else {
        stream << "+";
      }

      for (auto i = blocks; i != 0; --i) {
        stream << std::setfill('0') << std::setw(BIT_BLOCK_LEN/4) << std::hex << other.digits[i-1];
        if (i != 1) stream << " ";
      }

      return os << stream.str();
    }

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

    void compute_top() {
      this->top = blocks;
      do {
        this->top -= 1;
      } while (digits[this->top] == 0 && this->top != 0);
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