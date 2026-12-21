#ifndef CRYPTOHPC_CRYPTOBIT_H
#define CRYPTOHPC_CRYPTOBIT_H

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

    // Default constructor (initializes to 0) and single-block integer constructor
    CryptoInt(const bit_block_t number = 0,const bool negative = false) {
      // cannot have negative 0
      this->negative = number == 0 ? false : negative;

      for (auto i = 1; i < blocks; i++) {
        this->digits[i] = 0;
      }
      this->digits[0] = number;
      this->top = 0;
    }

    // Static factory for generating a random CryptoInt
    static CryptoInt random(const bool odd = false) {
      std::random_device rnd;
      std::mt19937_64 prng(rnd());

      std::array<bit_block_t, blocks> arr;
      for (size_t i = 0; i < blocks; ++i) {
        arr[i] = prng();
      }

      CryptoInt<bits> result(arr, false);
      if (odd) {
        result.make_odd();
      }
      return result;
    }

    // Default Copy/Move should work for std::array with uint64_t
    CryptoInt(const CryptoInt<bits>&) = default;
    CryptoInt(CryptoInt<bits>&&) = default;

    // Widening constructor: copying from bits/2 to bits
    // Note: For bits = 64, bits / 2 evaluates to 32, forcing the compiler to reference CryptoInt<32>. But 32 is not an allowed size, so CryptoInt<32> fails to compile. That's why there is the required!
    CryptoInt(const CryptoInt<bits/2>& other) requires (bits > 64) {
      negative = other.negative;
      top = other.top;
      for (auto i = 0; i < blocks; i++) {
        this->digits[i] = i<blocks/2 ? other.digits[i] : 0;
      }
    };

    ~CryptoInt() = default;

    /**
    * @brief Three-way comparison operator providing strong ordering
    * This custom `operator<=>` automatically synthesizes `<`, `<=`, `>`, and `>=`
    * @param other The `CryptoInt` to compare against.
    * @return `std::strong_ordering::less` if `*this < other`,
    *         `std::strong_ordering::equal` if `*this == other`, or
    *         `std::strong_ordering::greater` if `*this > other`.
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
          return digits[last_equal_block] < other.digits[last_equal_block] ? std::strong_ordering::greater : std::strong_ordering::less;
        }
        return digits[last_equal_block] < other.digits[last_equal_block] ? std::strong_ordering::less : std::strong_ordering::greater;
      }

      /* if (last_equal_block == 0) */ return std::strong_ordering::equal;
    }

    // TODO: Define operator==
    //       (A <=> B) == 0 does compile and work with your custom operator<=>.
    //       But A == B and A != B will not compile for performance reasons (unless you define operator==)

    /**
    * @brief Adds a single unsigned 64-bit block (`bit_block_t`) to this `CryptoInt<bits>`.
    * Fast path for adding a small non-negative scalar. If `*this` is negative,
    * falls back to `operator+(const CryptoInt<bits>&)`.
    *
    * @param number Unsigned 64-bit value to be added
    * @return Sum as a `CryptoInt<bits>`.
    * @throws std::overflow_error If the result exceeds the representable range of `bits`.
    */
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

    /**
    * @brief Adds two full-width `CryptoInt<bits>` values using two's-complement block arithmetic.
    * Handles all sign combinations (positive, negative, and zero).
    *
    * @param other The right-hand operand
    * @return Sum as a `CryptoInt<bits>`
    * @throws std::overflow_error If the result overflows `bits` bits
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

    /**
    * @brief Subtracts a single 64-bit unsigned block (`bit_block_t`) from this `CryptoInt<bits>`.
    * Fast path for subtracting a small non-negative scalar. It is used when `*this` is negative and
    * we can sum their modulus and then consider sign -. When `*this` is non-negative, falls back
    * to `operator-(const CryptoInt<bits>&)`.
    *
    * @param number Unsigned 64-bit value to subtract
    * @return Difference as a `CryptoInt<bits>`
    * @throws std::overflow_error If the result overflows `bits` bits
    */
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

    /**
    * @brief Subtracts another `CryptoInt<bits>` from this integer.
    * Negates `other` (preserving non-negative zero) and delegates to
    * `operator+(const CryptoInt<bits>&)`.
    *
    * @param other The subtrahend
    * @return Difference as a `CryptoInt<bits>`
    * @throws std::overflow_error If the result overflows `bits` bits
    */
    CryptoInt<bits> operator-(const CryptoInt<bits> & other) const {
      CryptoInt<bits> minus_other = other;
      if (!other.is_zero()) minus_other.negative = !other.negative; // To avoid having -0 when *this and other are both 0
      return *this + minus_other;
    }


    /**
     * @brief Computes the exact double-width product between this CryptoInt and another of the same bit-width
     *
     * Computes the exact product using block-by-block multiplication with 128-bit
     * intermediates and returns a double-width result so that multiplication never
     * overflows. Only non-zero blocks are processed.
     *
     * @param other The right-hand operand (must have the same bit-width).
     * @return CryptoInt<bits * 2> The exact signed product of `*this` and `other`.
     */
    CryptoInt<bits*2> mul_wide(const CryptoInt<bits>& other) const requires (bits < 4096){
      if (is_zero() || other.is_zero()) {
        return CryptoInt<bits*2>(0);
      }

      std::array<bit_block_t, 2 * blocks> res = mul_raw(other);

      // result is negative if and only if the two operands have different signs
      return CryptoInt<bits*2>(res, negative != other.negative);
    }

    /**
    * @brief Multiplies two CryptoInts and returns a same-width result
    *
    * Computes the full product and truncates it to bits if it fits.
    * It works for all allowed bit-widths including bits == 4096.
    *
    * @param other The right-hand operand.
    * @return CryptoInt<bits> The signed product of `*this` and `other`.
    * @throws std::overflow_error If the product requires more than bits
    *         (i.e., any block in the upper half of the raw product is non-zero).
    */
    CryptoInt<bits> operator*(const CryptoInt<bits>& other) const {
      if (is_zero() || other.is_zero()) {
        return CryptoInt<bits>(0);
      }

      // temporary buffer to store the long result
      std::array<bit_block_t, 2 * blocks> res = mul_raw(other);

      // check if any block in the upper half is non-zero
      for (size_t i = blocks; i < 2 * blocks; i++) {
        if (res[i] != 0) {
          throw std::overflow_error("Overflow has occurred");
        }
      }

      // return a value with the same-width
      std::array<bit_block_t, blocks> low_half;
      for (size_t i = 0; i < blocks; i++) {
        low_half[i] = res[i];
      }

      return CryptoInt<bits>(low_half, negative != other.negative);
    }

    // TODO
    CryptoInt operator/(const CryptoInt &) const;
    CryptoInt operator%(const CryptoInt &) const;

    // TODO: I DON'T THINK THESE CAN BE IMPLEMENTED BECAUSE BIT DISPARITY
    // CryptoInt operator+=(const CryptoInt &) const;
    // CryptoInt operator-=(const CryptoInt &) const;
    // CryptoInt operator*=(const CryptoInt &) const;
    // CryptoInt operator/=(const CryptoInt &) const;
    // CryptoInt operator%=(const CryptoInt &) const;

    /**
    * @brief Stream insertion operator outputting the sign and space-separated hexadecimal blocks (MSB first).
    * @param os    Output stream
    * @param other The `CryptoInt` to print
    * @return Reference to the output stream `os`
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

    private:

    /**
     * @brief Computes `(*this)^2` using 128-bit intermediate arithmetic.
     *
     * Exploits symmetry: $A^2 = \sum_i a_i^2 B^{2i} + 2 \sum_{i<j} a_i a_j B^{i+j}$ with $B = 2^{64}$,
     * cutting block multiplications nearly in half compared to general multiplication.
     *
     * @return Double-width, non-negative `CryptoInt<bits * 2>`.
     * @note Uses `unsigned __int128` (GCC/Clang). A portable 32-bit-halves fallback can be added for MSVC.
     */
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
          //u128 since at most is 2^128-1
          const u128 prod = static_cast<u128>(digits[i]) * digits[j]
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
      u128 carry = 0;
      for (size_t i = 0; i<=top; ++i) {
        const u128 d = digits[i];
        const u128 sq = d*d; //(a_i^2) is 64x64 -> 128-bit square

        // Add full 128-bit sq + r[2*i] + carry (max: (2^64-1)^2 + (2^64-1) +1 = 2^128 - 2^64 + 1, fits in u128)
        const u128 sum_lo = sq + r[2*i] + carry;
        r[2 * i] = static_cast<bit_block_t>(sum_lo); // lower 64 bits
        carry = sum_lo >> 64;                        // upper 64 bits + any carry

        // Add remaining upper half into r[2*i + 1]
        const u128 sum_hi = r[2*i+1] + carry;
        r[2*i+1] =  static_cast<bit_block_t>(sum_hi); // keeps lower 64 bits
        carry = sum_hi >> 64; // 0 or 1
      }

      return CryptoInt<bits * 2>(r, false); // always positive
    }

    /**
    * @brief Extracts the lower half of the integer (the least significant blocks `[0, blocks/2 - 1]`).
    * @return Half-width `CryptoInt<bits/2>` preserving the sign of `*this` (unless zero)
    */
    CryptoInt<bits/2> low() const requires (bits > 64){
      std::array<bit_block_t, blocks/2> low_part;

      for (auto i = 0; i < blocks/2; i++) {
        low_part[i] = digits[i];
      }

      return CryptoInt<bits/2>(low_part, negative);
    };

    /**
    * @brief Extracts the upper half of the integer (most significant blocks `[blocks/2, blocks - 1]`).
    * @return Half-width `CryptoInt<bits/2>` preserving the sign of `*this` (unless zero)
    */
    CryptoInt<bits/2> high() const requires (bits > 64) {
      std::array<bit_block_t, blocks/2> high_part;

      // Read from the upper half of digits [blocks/2 ... blocks-1]
      // and shift the write index by -blocks/2 so it maps to [0 ... blocks/2-1] in high_part
      for (size_t i = blocks/2; i < blocks; ++i) {
        high_part[i - blocks/2] = digits[i];
      }

      return CryptoInt<bits/2>(high_part, negative);
    }

    /**
    * @brief Computes the raw unsigned block-by-block product of `*this` and `other`
    *
    * Performs multiplication over the non-zero blocks using 128-bit intermediates to avoid per-block carry overflow.
    * Signs are ignored; callers are responsible for computing the resulting sign and handling zero operands.
    *
    * @param other The right-hand operand (same bit-width).
    * @return std::array<bit_block_t, 2 * blocks> Double-width block array holding |`*this`| * |`other`|.
    */
    std::array<bit_block_t, 2 * blocks> mul_raw(const CryptoInt<bits>& other) const {
      // number of non-zero blocks for the two factors
      const size_t num_block_a = top + 1;
      const size_t num_block_b = other.top + 1;

      // compute the full product into a double-width (at most 2 * blocks)
      std::array<bit_block_t, 2*blocks> out{};

      for (size_t i = 0; i < num_block_a; i++) {
        bit_block_t carry = 0;

        // multiplies a[i] by every block b[j] of the second number, adding both the previous partial sum
        // already sitting in out[i + j] and the carry from the previous step
        for (size_t j = 0; j < num_block_b; j++) {

          // maximum value (2^64 -1)^2 + 2*(2^64 - 1) = 2^128 - 1
          const u128 t = static_cast<u128>(digits[i]) * other.digits[j] + out[i + j] + carry;
          out[i + j] = static_cast<bit_block_t>(t);
          carry = static_cast<bit_block_t>(t >> 64);
        }
        out[i + num_block_b] = carry; // after finishing row i, we write the final carry in the last free slot
      }

      return out;
    }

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
        ++arr[i];
        if (old > arr[i]) { //overflow occurred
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