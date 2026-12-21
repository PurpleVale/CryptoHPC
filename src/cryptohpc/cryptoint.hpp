#ifndef CRYPTOHPC_CRYPTOBIT_H
#define CRYPTOHPC_CRYPTOBIT_H

#include <algorithm>
#include <array>
#include <climits>
#include <compare>
#include <cstdint>
#include <stdexcept>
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
    size_t top; // index of the highest non-zero block (0 if the number is 0)
    bool negative;
    // bool flag;

    CryptoInt(const std::array<bit_block_t, blocks>& arr, const bool negative = false)
    : digits(arr), negative(negative) {
      compute_top();
      if (is_zero()) {
        this->negative = false;
      }
    }

    CryptoInt(const bit_block_t number,const bool negative = false) {
      // cannot have negative 0
      this->negative = number == 0 ? false : negative;

      for (bit_block_t i = 1; i < blocks; i++) {
        this->digits[i] = 0;
      }
      this->digits[0] = number;
      this->top = 0;
    }

    // random constructor
    CryptoInt() {
      std::random_device rnd;
      std::mt19937_64 prng(rnd());
      this->negative = false;
      for (bit_block_t i = 0; i < blocks; i++) {
        this->digits[i] = prng();
      }

      top = 0;
      compute_top();

      make_odd();
    }

    CryptoInt(std::string base64) {

      negative = false;

      bit_block_t last_index = base64.length() - 1;

      for (bit_block_t i = 0; i < blocks; i++) {
        bit_block_t digit = 0;

        auto initial_shift = i%3 == 0 ? 0 :
                                i%3 == 1 ? 2 : 4;
        auto carried_bits_mask = i%3 == 0 ? 0x0000000000000000 :
                                    i%3 == 1 ? 0x0000000000000030 : 0x0000000000000003C;
        auto last_bits_mask = i%3 == 0 ? 0x000000000000000f :
                                 i%3 == 1 ? 0x0000000000000003 : 0x0000000000000000;
        auto shift_for_carry = i%3 == 0 ? 0 :
                                  i%3 == 1 ? 4 : 2;

        if (i%3 != 0) {
          digit = digit | ((from_base64(base64[last_index+1]) & carried_bits_mask) >> shift_for_carry);
        }

        bit_block_t j = 0;
        for (j = 0; j < (BIT_BLOCK_LEN/6); ++j) {
          digit = digit | ( from_base64(base64[last_index]) << (6*j + initial_shift) );
          last_index--;
        }

        if (i%3 != 2) {
          digit = digit | ( (from_base64(base64[last_index]) & last_bits_mask) << (6*j + initial_shift) );
          last_index--;
        }

        digits[i] = digit;

      }

      top = 0;
      compute_top();
    }

    CryptoInt(const CryptoInt<bits>&) = default;
    CryptoInt(CryptoInt<bits>&&) = default;

    // copying from bits/2 to this size
    // bits < 64 => bits/2 < 32, not an allowed size.
    CryptoInt(const CryptoInt<bits/2>& other) requires (bits > 64) {
      negative = other.negative;
      top = other.top;
      for (auto i = 0; i < blocks; i++) {
        this->digits[i] = i<blocks/2 ? other.digits[i] : 0;
      }
    };

    ~CryptoInt() = default;

    /**
    * @brief Three-way comparison operator with strong ordering.
    * @param other The CryptoInt to compare to.
    * @return std::strong_ordering::less if *this < other,
    *         std::strong_ordering::equal if *this == other, or
    *         std::strong_ordering::greater if *this > other.
    */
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

    bool operator==(const CryptoInt<bits>& other) const {
      if (negative != other.negative) return false;
      if (top != other.top) return false;
      for (bit_block_t i = 0; i < blocks; i++) {
        if (digits[i] != other.digits[i]) return false;
      }
       return true;
    }

    /**
    * @brief Adds a small integer to *this.
    * Shortcut for small additions.
    * @param number value to be added
    * @return Sum.
    * @throws std::overflow_error If overflow occurs.
    */
    CryptoInt<bits> operator+(const bit_block_t& number) const {

      if (!negative) {
        CryptoInt<bits> result(*this);

        bit_block_t carry = number;
        for (bit_block_t i = 0; i < blocks; i++) {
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

    /**
    * @brief Adds two CryptoInt.
    * Handles all sign combinations with 2's complement.
    *
    * @param other The right-hand operand
    * @return Sum
    * @throws std::overflow_error If overflow occurs.
    */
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
      for (bit_block_t i = 0; i < blocks; i++) {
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
        for (bit_block_t i = 0; i < blocks && is_all_zeros; i++) {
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

    /**
    * @brief Subtracts a small integer from *this.
    * Shortcut for subtracting. Used when *this is negative and no overflow.
    *
    * @param number value to subtract
    * @return Difference
    * @throws std::overflow_error If overflow occurs.
    */
    CryptoInt<bits> operator-(const bit_block_t& number) const {
      if (negative) {
        CryptoInt<bits> result(*this);

        bit_block_t carry = number;
        for (bit_block_t i = 0; i < blocks; i++) {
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

    /**
    * @brief Subtracts another CryptoInt from *this.
    *
    * @param other The subtrahend
    * @return Difference
    * @throws std::overflow_error If overflow occurs.
    */
    CryptoInt<bits> operator-(const CryptoInt<bits> & other) const {
      CryptoInt<bits> minus_other = other;
      if (!other.is_zero()) // To avoid having -0 when *this and other are both 0
        minus_other.negative = !other.negative;
      return *this + minus_other;
    }

    /**
    * @brief Bitwise negation.
    *
    * @return The bitwise negated integer
    */
    CryptoInt<bits> operator~() const {
      std::array<bit_block_t, blocks> negated_digits{};

      for (bit_block_t i = 0; i < blocks; i++) {
        negated_digits[i] = ~digits[i];
      }

      return CryptoInt<bits>(negated_digits);
    }

    /**
    * @brief Bitwise AND with another CryptoInt.
    *
    * @param other The rhs.
    * @return the two integers bitwise and-ed
    */
    CryptoInt<bits> operator&(const CryptoInt<bits> & other) const {
      std::array<bit_block_t, blocks> and_digits{};

      for (bit_block_t i = 0; i < blocks; i++) {
        and_digits[i] = digits[i] & other.digits[i];
      }

      return CryptoInt<bits>(and_digits);
    }

    /**
    * @brief Bitwise OR with another CryptoInt.
    *
    * @param other The rhs.
    * @return the two integers bitwise or-ed
    */
    CryptoInt<bits> operator|(const CryptoInt<bits> & other) const {
      std::array<bit_block_t, blocks> or_digits{};

      for (bit_block_t i = 0; i < blocks; i++) {
        or_digits[i] = digits[i] | other.digits[i];
      }

      return CryptoInt<bits>(or_digits);
    }

    /**
    * @brief Bitwise XOR with another CryptoInt.
    *
    * @param other The rhs.
    * @return the two integers bitwise xor-ed
    */
    CryptoInt<bits> operator^(const CryptoInt<bits> & other) const {
      std::array<bit_block_t, blocks> xor_digits{};

      for (bit_block_t i = 0; i < blocks; i++) {
        xor_digits[i] = digits[i] ^ other.digits[i];
      }

      return CryptoInt<bits>(xor_digits);
    }

    /**
    * @brief Right shift this integer.
    *
    * @param shift The number of bits to move to the right
    * @return *this shifted to the right
    */
    CryptoInt<bits> operator>>(const bit_block_t shift) const {
      if (shift == 0) return *this;
      if (shift >= bits || shift >= (top+1)*BIT_BLOCK_LEN) return CryptoInt<bits>(0);

      const auto shifted_blocks = shift / BIT_BLOCK_LEN;
      const auto real_shift = shift % BIT_BLOCK_LEN;

      bit_block_t shift_mask = ALL_ONES_BLOCK;
      shift_mask >>= real_shift;
      shift_mask <<= real_shift;
      shift_mask = ~shift_mask;

      CryptoInt<bits> result(0);

      for (bit_block_t i = shifted_blocks; i < blocks; i++) {
        result.digits[i-shifted_blocks] = digits[i] >> real_shift;
        if (i<blocks-1) {
          result.digits[i-shifted_blocks] |= ((digits[i+1] & shift_mask) << (BIT_BLOCK_LEN-real_shift));
        }
      }

      return result;
    }

    /**
    * @brief Left shift this integer.
    *
    * @param shift The number of bits to move to the left
    * @return *this shifted to the left
    */
    CryptoInt<bits> operator<<(const bit_block_t shift) const {
      if (shift == 0) return *this;
      if (shift >= bits) return CryptoInt<bits>(0);

      const auto shifted_blocks = shift / BIT_BLOCK_LEN;
      const auto real_shift = shift % BIT_BLOCK_LEN;

      bit_block_t shift_mask = ALL_ONES_BLOCK;
      shift_mask <<= real_shift;
      shift_mask >>= real_shift;
      shift_mask = ~shift_mask;

      CryptoInt<bits> result(0);

      for (bit_block_t i = 0; i < blocks-shifted_blocks; i++) {
        result.digits[i+shifted_blocks] = digits[i] << real_shift;
        if (i!=0) {
         result.digits[i+shifted_blocks] |= ((digits[i-1] & shift_mask) >> (BIT_BLOCK_LEN-real_shift));
        }
      }

      return result;
    }


    /**
     * @brief Computes product between this and another CryptoInt.
     *
     * @param other The rhs.
     * @return The Product without overflow.
     */
    CryptoInt<bits*2> multiply(const CryptoInt<bits>& other) const requires (bits < 4096){
      if (is_zero() || other.is_zero()) {
        return CryptoInt<bits*2>(0);
      }

      std::array<bit_block_t, 2 * blocks> res = multiply_blocks(other);

      return CryptoInt<bits*2>(res, negative != other.negative);
    }

    /**
    * @brief Multiplies two CryptoInts
    *
    * Computes the full product if no overflow occurs.
    *
    * @param other The rhs.
    * @return The product.
    * @throws std::overflow_error If an overflow occurs.
    */
    CryptoInt<bits> operator*(const CryptoInt<bits>& other) const {
      if (is_zero() || other.is_zero()) {
        return CryptoInt<bits>(0);
      }

      std::array<bit_block_t, 2 * blocks> res = multiply_blocks(other);

      // check if any block in the high part is non-zero
      for (size_t i = blocks; i < 2 * blocks; ++i) {
        if (res[i] != 0) {
          throw std::overflow_error("Overflow has occurred");
        }
      }

      // return the low part
      std::array<bit_block_t, blocks> low;
      for (size_t i = 0; i < blocks; i++) {
        low[i] = res[i];
      }

      return CryptoInt<bits>(low, negative != other.negative);
    }

    // TODO
    CryptoInt operator/(const CryptoInt &) const;
    CryptoInt operator%(const CryptoInt &) const;

    /**
    * @brief Nicely output the number in hexadecimal signed form.
    * @param os    Output stream
    * @param other The CryptoInt to print
    * @return Reference to the output stream
    */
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

    /**
    * @brief Nicely output the number in base64 form with possible prefix and suffix.
    * @param prefix The prefix
    * @param suffix The suffix
    * @return The string representation of the number.
    */
    [[nodiscard]] std::string to_base64(const std::string prefix = "", const std::string suffix = "") const {

      std::array<char,(bits/6)+1> base64_rep;
      auto last_char_index = 0;

      for (bit_block_t i = 0; i < blocks; ++i) {

        constexpr bit_block_t mask = 0x000000000000003f;
        auto initial_shift = i%3 == 0 ? 0 :
                                i%3 == 1 ? 2 : 4;
        auto carried_bits_mask = i%3 == 0 ? 0x0000000000000003 :
                                    i%3 == 1 ? 0x000000000000000f : 0x0000000000000000;
        auto carried_bits_shift = i%3 == 0 ? 4 :
                                     i%3 == 1 ? 2 : 0;


        auto digit = digits[i] >> initial_shift;

        for (bit_block_t j = 0; j < (BIT_BLOCK_LEN/6); ++j) {
          base64_rep[last_char_index] = to_base64(digit & mask);
          last_char_index++;
          digit = digit >> 6;
        }

        if (i == blocks-1) {
          base64_rep[last_char_index] = to_base64(digit & mask);
        } else {
          if (i%3 != 2) {
            digit = digit + ((digits[i+1] & carried_bits_mask) << carried_bits_shift);
            base64_rep[last_char_index] = to_base64(digit & mask);
            last_char_index++;
          }
        }
      }

      std::reverse(std::begin(base64_rep), std::end(base64_rep));

      std::string base64 = !prefix.empty() ? prefix + "\t" : "";
      for (auto digit : base64_rep) {
        base64 += digit;
      }
      base64 += !suffix.empty() ? "\t"+suffix : "";
      return base64;
    }


    /**
     * @brief The square.
     *
     * Computes the square efficiently by exploiting symmetries.
     * $A^2 = \sum_i a_i^2 B^{2i} + 2 \sum_{i<j} a_i a_j B^{i+j}$ with $B = 2^{BLOCK_SIZE}$,
     *
     * @return The square.
     * @note Uses unsigned __int128 (GCC/Clang). A portable 32-bit-halves fallback can be added for MSVC.
     */
    // TODO: check logic
    CryptoInt<bits*2> square() const requires (bits < 4096) {
      if (is_zero()) {
        return CryptoInt<bits * 2>(0);
      }

      std::array<bit_block_t, 2 * blocks> r{}; // zero-initialized result with double length (its blocks have 64-bit)

      // A single block-by-block product + carry is at most 2^128 - 1, which fits in __uint128_t
      // Max value: (2^64 - 1)^2 + (2^64 - 1) + (2^64 - 1) = 2^128 - 1 (no overflow)

      // 1. Products: a_i * a_j for i < j (each computed once)
      for (size_t i=0; i<top; i++) {
        bit_block_t carry = 0;
        for (size_t j = i + 1; j<=top; ++j) {
          //uint128_t since at most is 2^128-1
          const uint128_t prod = static_cast<uint128_t>(digits[i]) * digits[j]
                                              + r[i + j] // we need to consider what was already accumulated in this column by earlier rows
                                              + carry;
          r[i + j] = static_cast<bit_block_t>(prod); // lower 64 bits
          carry = static_cast<bit_block_t>(prod >> 64); // upper 64 bits
        }
        r[i+top+1] = carry; // to save the leftover carry that needs to go into the very next column: (i + top) + 1
      }

      // 2. Double the off-diagonal sum: 2 * sum_{i<j}(a_i * a_j * B^(i+j))
      bit_block_t shifted_out = 0;
      const size_t n = (top + 1); // number of blocks (because top is indexed from 0)
      // 1-bit left shift across all 2*n active blocks:
      for (size_t k = 0; k < 2 * n; k++) {
        const bit_block_t next = r[k] >> 63; // before shifting r[k], save its MSB as carry for the next block
        r[k] = (r[k] << 1) + shifted_out;
        shifted_out = next;
      }

      // 3. Add the diagonal squares (a_i^2) into positions 2*i and 2*i + 1, propagating any resulting carry.
      //    Each block a_i sits at place value B^i (where B = 2^64). Squaring it puts the result at place value B^{2i}.
      //    But since (a_i)^2 is a 128-bit number, it takes up two consecutive 64-bit slots: 2*i and 2*i + 1.
      uint128_t carry = 0;
      for (size_t i = 0; i<=top; ++i) {
        const uint128_t d = digits[i];
        const uint128_t sq = d*d; //(a_i^2) is 64x64 -> 128-bit square

        // Add full 128-bit sq + r[2*i] + carry (max: (2^64-1)^2 + (2^64-1) +1 = 2^128 - 2^64 + 1, fits in uint128_t)
        const uint128_t sum_lo = sq + r[2*i] + carry;
        r[2 * i] = static_cast<bit_block_t>(sum_lo); // lower 64 bits
        carry = sum_lo >> 64;                        // upper 64 bits + any carry

        // Add remaining upper half into r[2*i + 1]
        const uint128_t sum_hi = r[2*i+1] + carry;
        r[2*i+1] =  static_cast<bit_block_t>(sum_hi); // keeps lower 64 bits
        carry = sum_hi >> 64; // 0 or 1
      }

      return CryptoInt<bits * 2>(r, false); // always positive
    }

    /**
    * @brief Extracts the lower half of the integer.
    * @return The lower half with the sign of *this (unless zero)
    */
    CryptoInt<bits/2> low() const requires (bits > 64){
      std::array<bit_block_t, blocks/2> low_part;

      for (auto i = 0; i < blocks/2; i++) {
        low_part[i] = digits[i];
      }

      return CryptoInt<bits/2>(low_part, negative);
    };

    /**
    * @brief Extracts the upper half of the integer.
    * @return The upper half with the sign of *this (unless zero)
    */
    CryptoInt<bits/2> high() const requires (bits > 64) {
      std::array<bit_block_t, blocks/2> high_part;

      for (size_t i = blocks/2; i < blocks; ++i) {
        high_part[i - blocks/2] = digits[i];
      }

      return CryptoInt<bits/2>(high_part, negative);
    }


    private:
    /**
    * @brief Computes unsigned per-block product of *this and other
    *
    * Multiply the non-zero blocks using 128-bit intermediates to avoid overflow.
    *
    * @param other The rhs.
    * @return The unsigned product as a block array.
    */
    // TODO: check logic of this, it's weird
    std::array<bit_block_t, 2 * blocks> multiply_blocks(const CryptoInt<bits>& other) const {

      const size_t num_block_lhs = top + 1;
      const size_t num_block_rhs = other.top + 1;

      std::array<bit_block_t, 2*blocks> out{};

      for (size_t i = 0; i < num_block_lhs; i++) {
        bit_block_t carry = 0;

        // multiplies a[i] by every block b[j] of the second number, adding both the previous partial sum
        // already sitting in out[i + j] and the carry from the previous step
        for (size_t j = 0; j < num_block_rhs; j++) {

          // maximum value (2^64 -1)^2 + 2*(2^64 - 1) = 2^128 - 1
          const uint128_t t = static_cast<uint128_t>(digits[i]) * other.digits[j] + out[i + j] + carry;
          out[i + j] = static_cast<bit_block_t>(t);
          carry = static_cast<bit_block_t>(t >> 64);
        }
        out[i + num_block_rhs] = carry; // after finishing row i, we write the final carry in the last free slot
      }

      return out;
    }

    // TODO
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
      for (bit_block_t i = 0; i < blocks; i++) {
        arr[i] = ~arr[i];
      }
      // add one
      bool carry = true;
      for (bit_block_t i = 0; i < blocks && carry; i++) {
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

    static char to_base64(const uint8_t number) {
      switch (number) {
        case  0: return 'A'; case  1: return 'B'; case  2: return 'C'; case  3: return 'D';
        case  4: return 'E'; case  5: return 'F'; case  6: return 'G'; case  7: return 'H';
        case  8: return 'I'; case  9: return 'J'; case 10: return 'K'; case 11: return 'L';
        case 12: return 'M'; case 13: return 'N'; case 14: return 'O'; case 15: return 'P';
        case 16: return 'Q'; case 17: return 'R'; case 18: return 'S'; case 19: return 'T';
        case 20: return 'U'; case 21: return 'V'; case 22: return 'W'; case 23: return 'X';
        case 24: return 'Y'; case 25: return 'Z'; case 26: return 'a'; case 27: return 'b';
        case 28: return 'c'; case 29: return 'd'; case 30: return 'e'; case 31: return 'f';
        case 32: return 'g'; case 33: return 'h'; case 34: return 'i'; case 35: return 'j';
        case 36: return 'k'; case 37: return 'l'; case 38: return 'm'; case 39: return 'n';
        case 40: return 'o'; case 41: return 'p'; case 42: return 'q'; case 43: return 'r';
        case 44: return 's'; case 45: return 't'; case 46: return 'u'; case 47: return 'v';
        case 48: return 'w'; case 49: return 'x'; case 50: return 'y'; case 51: return 'z';
        case 52: return '0'; case 53: return '1'; case 54: return '2'; case 55: return '3';
        case 56: return '4'; case 57: return '5'; case 58: return '6'; case 59: return '7';
        case 60: return '8'; case 61: return '9'; case 62: return '+'; case 63: return '/';

        default: return '=';
      }
    }

    static bit_block_t from_base64(const char character) {
      switch (character) {
        case 'A': return  0; case 'B': return  1; case 'C': return  2; case 'D': return  3;
        case 'E': return  4; case 'F': return  5; case 'G': return  6; case 'H': return  7;
        case 'I': return  8; case 'J': return  9; case 'K': return 10; case 'L': return 11;
        case 'M': return 12; case 'N': return 13; case 'O': return 14; case 'P': return 15;
        case 'Q': return 16; case 'R': return 17; case 'S': return 18; case 'T': return 19;
        case 'U': return 20; case 'V': return 21; case 'W': return 22; case 'X': return 23;
        case 'Y': return 24; case 'Z': return 25; case 'a': return 26; case 'b': return 27;
        case 'c': return 28; case 'd': return 29; case 'e': return 30; case 'f': return 31;
        case 'g': return 32; case 'h': return 33; case 'i': return 34; case 'j': return 35;
        case 'k': return 36; case 'l': return 37; case 'm': return 38; case 'n': return 39;
        case 'o': return 40; case 'p': return 41; case 'q': return 42; case 'r': return 43;
        case 's': return 44; case 't': return 45; case 'u': return 46; case 'v': return 47;
        case 'w': return 48; case 'x': return 49; case 'y': return 50; case 'z': return 51;
        case '0': return 52; case '1': return 53; case '2': return 54; case '3': return 55;
        case '4': return 56; case '5': return 57; case '6': return 58; case '7': return 59;
        case '8': return 60; case '9': return 61; case '+': return 62; case '/': return 63;

        default: return 64;
      }
    }

  };
}


#endif //CRYPTOHPC_CRYPTOBIT_H