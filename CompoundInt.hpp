#include <climits>
#include <cstdint>
#include <limits>
#include <type_traits>
#include <utility>

namespace CompoundInt {

template <typename T> struct is_unsigned {
  static constexpr bool value = std::is_unsigned_v<T>;
};

template <typename T>
static constexpr bool is_unsigned_v = is_unsigned<T>::value;

template <typename T> struct is_signed {
  static constexpr bool value = std::is_signed_v<T>;
};

template <typename T> static constexpr bool is_signed_v = is_signed<T>::value;

template <typename T> struct make_unsigned {
  using type = std::make_unsigned_t<T>;
};

template <typename T> using make_unsigned_t = typename make_unsigned<T>::type;
template <typename T> struct make_signed {
  using type = std::make_signed_t<T>;
};

template <typename T> using make_signed_t = typename make_signed<T>::type;

template <typename T> struct is_arithmetic {
  static constexpr bool value = std::is_arithmetic_v<T>;
};

template <typename T>
static constexpr bool is_arithmetic_v = is_arithmetic<T>::value;

template <typename High, typename Low>
  requires(sizeof(High) == sizeof(Low) && is_arithmetic_v<High> &&
           is_arithmetic_v<Low> && is_unsigned_v<Low> &&
           (is_signed_v<High> || is_unsigned_v<High>))
struct CompoundInt {
  High hi;
  Low lo;

  // Constructors
  constexpr CompoundInt() : hi(0), lo(0) {}
  constexpr CompoundInt(High hi, Low lo) : hi(hi), lo(lo) {}

  // Unary operators
  constexpr CompoundInt operator+() const { return *this; }
  constexpr CompoundInt operator-() const {
    if (lo == 0)
      return {static_cast<High>(-hi), 0};
    return {static_cast<High>(~hi), static_cast<Low>(-static_cast<High>(lo))};
  }
  constexpr CompoundInt operator~() const { return {~hi, ~lo}; }

  // Pre/post increment/decrement
  constexpr CompoundInt &operator++() {
    if (++lo == 0)
      ++hi;
    return *this;
  }
  constexpr CompoundInt operator++(int) {
    auto tmp = *this;
    ++(*this);
    return tmp;
  }
  constexpr CompoundInt &operator--() {
    if (lo-- == 0)
      --hi;
    return *this;
  }
  constexpr CompoundInt operator--(int) {
    auto tmp = *this;
    --(*this);
    return tmp;
  }

  // Addition
  constexpr CompoundInt &operator+=(const CompoundInt &rhs) {
    Low old_lo = lo;
    lo = static_cast<Low>(old_lo + rhs.lo);
    hi = static_cast<High>(hi + rhs.hi + (lo < old_lo ? 1 : 0));
    return *this;
  }
  constexpr friend CompoundInt operator+(CompoundInt lhs,
                                         const CompoundInt &rhs) {
    return lhs += rhs;
  }

  // Subtraction
  constexpr CompoundInt &operator-=(const CompoundInt &rhs) {
    Low old_lo = static_cast<Low>(lo);
    lo = static_cast<Low>(old_lo - rhs.lo);
    hi = static_cast<High>(hi - rhs.hi - (lo > old_lo ? 1 : 0));
    return *this;
  }
  constexpr friend CompoundInt operator-(CompoundInt lhs,
                                         const CompoundInt &rhs) {
    return lhs -= rhs;
  }

  // Multiplication
  constexpr CompoundInt &operator*=(const CompoundInt &rhs) {
    *this = *this * rhs;
    return *this;
  }

  constexpr friend CompoundInt operator*(const CompoundInt &lhs,
                                         const CompoundInt &rhs) {
    using ubase = Low;

    ubase a_lo = static_cast<ubase>(lhs.lo);
    ubase a_hi = static_cast<ubase>(lhs.hi);
    ubase b_lo = static_cast<ubase>(rhs.lo);
    ubase b_hi = static_cast<ubase>(rhs.hi);

    // Calculate bit widths dynamically
    constexpr int total_bits = sizeof(Low) * 8;
    constexpr int half_bits = total_bits / 2;

    // Create a mask for the lower half of the bits
    // Note: (~ubase(0)) creates all 1s, then we shift to keep only the lower
    // half
    constexpr ubase lo_mask = ~(ubase(0)) >> (total_bits - half_bits);

    // Split base into two halves (e.g., 32-bit halves for a 64-bit base)
    ubase a0 = a_lo & lo_mask, a1 = a_lo >> half_bits;
    ubase b0 = b_lo & lo_mask, b1 = b_lo >> half_bits;

    // Partial products
    ubase p00 = a0 * b0;
    ubase p01 = a0 * b1;
    ubase p10 = a1 * b0;
    ubase p11 = a1 * b1;

    // The "Middle" sum: p10 + p01 + high_bits(p00)
    // We must track the carry that goes into the hi limb
    ubase p00_hi = p00 >> half_bits;
    ubase middle = p10 + p00_hi;
    ubase carry = (middle < p10) ? (ubase(1) << half_bits) : ubase(0);

    middle += p01;
    if (middle < p01) {
      carry += (ubase(1) << half_bits);
    }

    // Assemble the low and high limbs of the product
    ubase res_lo = (p00 & lo_mask) | (middle << half_bits);

    // res_hi is the top half of the L*l multiplication + cross products
    ubase res_hi = p11 + (middle >> half_bits) + carry;
    res_hi += (a_hi * b_lo) + (a_lo * b_hi);

    return {static_cast<High>(res_hi), static_cast<Low>(res_lo)};
  }

  // Division and modulo
  constexpr CompoundInt &operator/=(const CompoundInt &rhs) {
    *this = *this / rhs;
    return *this;
  }
  constexpr friend CompoundInt operator/(const CompoundInt &lhs,
                                         const CompoundInt &rhs) {
    if (rhs.lo == 0 && rhs.hi == 0)
      return {0, 0}; // Undefined behavior
    bool neg_result = (lhs.hi < 0) != (rhs.hi < 0);
    auto a = lhs.hi < 0 ? -lhs : lhs;
    auto b = rhs.hi < 0 ? -rhs : rhs;
    auto q = divmod_unsigned(a, b).first;
    return neg_result ? -q : q;
  }

  constexpr CompoundInt &operator%=(const CompoundInt &rhs) {
    *this = *this % rhs;
    return *this;
  }
  constexpr friend CompoundInt operator%(const CompoundInt &lhs,
                                         const CompoundInt &rhs) {
    if (rhs.lo == 0 && rhs.hi == 0)
      return {0, 0}; // Undefined behavior
    bool neg_result = lhs.hi < 0;
    auto a = lhs.hi < 0 ? -lhs : lhs;
    auto b = rhs.hi < 0 ? -rhs : rhs;
    auto r = divmod_unsigned(a, b).second;
    return neg_result ? -r : r;
  }

  // Bitwise operations
  constexpr CompoundInt &operator&=(const CompoundInt &rhs) {
    lo &= rhs.lo;
    hi &= rhs.hi;
    return *this;
  }
  constexpr friend CompoundInt operator&(CompoundInt lhs,
                                         const CompoundInt &rhs) {
    return lhs &= rhs;
  }

  constexpr CompoundInt &operator|=(const CompoundInt &rhs) {
    lo |= rhs.lo;
    hi |= rhs.hi;
    return *this;
  }
  constexpr friend CompoundInt operator|(CompoundInt lhs,
                                         const CompoundInt &rhs) {
    return lhs |= rhs;
  }

  constexpr CompoundInt &operator^=(const CompoundInt &rhs) {
    lo ^= rhs.lo;
    hi ^= rhs.hi;
    return *this;
  }
  constexpr friend CompoundInt operator^(CompoundInt lhs,
                                         const CompoundInt &rhs) {
    return lhs ^= rhs;
  }

  // Shift operations
  constexpr CompoundInt &operator<<=(int shift) {
    if (shift == 0)
      return *this;
    constexpr int bits = sizeof(Low) * 8;
    using ubase = Low;

    if (shift >= bits * 2) {
      lo = hi = 0;
    } else if (shift >= bits) {
      hi = static_cast<High>(static_cast<ubase>(lo) << (shift - bits));
      lo = 0;
    } else {
      hi = static_cast<High>((static_cast<ubase>(hi) << shift) |
                             (static_cast<ubase>(lo) >> (bits - shift)));
      lo = static_cast<Low>(static_cast<ubase>(lo) << shift);
    }
    return *this;
  }
  constexpr friend CompoundInt operator<<(CompoundInt lhs, int shift) {
    return lhs <<= shift;
  }

  constexpr CompoundInt &operator>>=(int shift) {
    if (shift == 0)
      return *this;
    constexpr int bits = sizeof(Low) * 8;
    using ubase = Low;

    if (shift >= bits * 2) {
      lo = hi = (hi < 0) ? -1 : 0;
    } else if (shift >= bits) {
      lo = hi >> (shift - bits);
      hi = (hi < 0) ? -1 : 0;
    } else {
      lo = static_cast<Low>((static_cast<ubase>(lo) >> shift) |
                            (static_cast<ubase>(hi) << (bits - shift)));
      hi >>= shift;
    }
    return *this;
  }
  constexpr friend CompoundInt operator>>(CompoundInt lhs, int shift) {
    return lhs >>= shift;
  }

  // Comparison operators
  constexpr auto operator<=>(const CompoundInt &rhs) const {
    if (hi != rhs.hi)
      return hi <=> rhs.hi;
    using ubase = Low;
    return static_cast<ubase>(lo) <=> static_cast<ubase>(rhs.lo);
  }
  constexpr bool operator==(const CompoundInt &rhs) const = default;

  // Conversion operators
  explicit constexpr operator bool() const { return lo != 0 || hi != 0; }
  explicit constexpr operator Low() const { return lo; }

private:
  static constexpr std::pair<CompoundInt, CompoundInt>
  divmod_unsigned(const CompoundInt &dividend, const CompoundInt &divisor) {
    using ubase = Low;

    if (divisor.hi == 0 && divisor.lo == 0)
      return {{0, 0}, {0, 0}}; // Undefined behavior

    // Fast path for divisor fitting in base type
    if (divisor.hi == 0) {
      ubase div_lo = static_cast<ubase>(divisor.lo);

      if (dividend.hi == 0) {
        // Both fit in base type
        ubase dvd_lo = static_cast<ubase>(dividend.lo);
        return {{0, static_cast<Low>(dvd_lo /
                                     div_lo)}, // Quotient: {hi=0, lo=quotient}
                {0, static_cast<Low>(dvd_lo % div_lo)}};
      }

      // Dividend is larger - do proper division
      ubase dvd_hi = static_cast<ubase>(dividend.hi);
      ubase dvd_lo = static_cast<ubase>(dividend.lo);

      ubase q_hi = dvd_hi / div_lo;
      ubase r_hi = dvd_hi % div_lo;

      // Manual long division for the remainder
      ubase q_lo = 0, r_lo = r_hi;
      for (int i = 63; i >= 0; --i) {
        r_lo = (r_lo << 1) | ((dvd_lo >> i) & 1);
        if (r_lo >= div_lo) {
          r_lo -= div_lo;
          q_lo |= (ubase(1) << i);
        }
      }

      return {{static_cast<High>(q_hi), static_cast<Low>(q_lo)},
              {0, static_cast<Low>(r_lo)}};
    }

    // General case - full 128-bit division
    CompoundInt quotient{0, 0};
    CompoundInt remainder{0, 0};

    constexpr int bits = sizeof(Low) * 8;
    for (int i = bits * 2 - 1; i >= 0; --i) {
      remainder <<= 1;

      // Get bit i from dividend
      if (i >= bits) {
        ubase dvd_hi = static_cast<ubase>(dividend.hi);
        remainder.lo |= (dvd_hi >> (i - bits)) & 1;
      } else {
        ubase dvd_lo = static_cast<ubase>(dividend.lo);
        remainder.lo |= (dvd_lo >> i) & 1;
      }

      // Compare unsigned
      bool do_subtract = false;
      if (static_cast<ubase>(remainder.hi) > static_cast<ubase>(divisor.hi)) {
        do_subtract = true;
      } else if (remainder.hi == divisor.hi &&
                 static_cast<ubase>(remainder.lo) >=
                     static_cast<ubase>(divisor.lo)) {
        do_subtract = true;
      }

      if (do_subtract) {
        remainder -= divisor;
        if (i >= bits) {
          quotient.hi |= Low(1) << (i - bits);
        } else {
          quotient.lo |= Low(1) << i;
        }
      }
    }

    return {quotient, remainder};
  }
};

template <typename High, typename Low>
struct is_arithmetic<CompoundInt<High, Low>> {
  static constexpr bool value = true;
};

template <typename High, typename Low>
struct is_unsigned<CompoundInt<High, Low>> {
  static constexpr bool value = is_unsigned_v<High>;
};

template <typename High, typename Low>
struct is_signed<CompoundInt<High, Low>> {
  static constexpr bool value = is_signed_v<High>;
};

template <typename High, typename Low>
struct make_unsigned<CompoundInt<High, Low>> {
  using type = CompoundInt<typename make_unsigned<High>::type, Low>;
};

template <typename High, typename Low>
struct make_signed<CompoundInt<High, Low>> {
  using type = CompoundInt<typename make_signed<High>::type, Low>;
};

// Type alias for common usage
using int128_t = CompoundInt<int64_t, uint64_t>;
using int_least128_t = CompoundInt<int_least64_t, uint_least64_t>;
using uint128_t = CompoundInt<uint64_t, uint64_t>;
using uint_least128_t = CompoundInt<uint_least64_t, uint_least64_t>;

} // namespace CompoundInt

// std::numeric_limits specialization
namespace std {

template <typename High, typename Low>
class numeric_limits<CompoundInt::CompoundInt<High, Low>> {
private:
  using Num = CompoundInt::CompoundInt<High, Low>;
  using HighLimits = std::numeric_limits<High>;
  using LowLimits = std::numeric_limits<Low>;

public:
  static constexpr bool is_specialized = true;
  static constexpr bool is_signed = HighLimits::is_signed;
  static constexpr bool is_integer = true;
  static constexpr bool is_exact = true;
  static constexpr bool is_bounded = true;
  static constexpr int radix = 2;

  static constexpr Num min() noexcept {
    // Smallest value: Min of high part, 0 in low part (e.g., 0x8000...0000)
    return Num(HighLimits::min(), Low(0));
  }

  static constexpr Num max() noexcept {
    // Largest value: Max of high part, Max of low part (e.g., 0x7FFF...FFFF)
    return Num(HighLimits::max(), LowLimits::max());
  }

  // Total bits minus sign bit
  static constexpr int digits = (sizeof(Num) * CHAR_BIT) - (is_signed ? 1 : 0);

  static constexpr int digits10 = (digits * 301) / 1000;

  static constexpr bool is_modulo = true; // Typical for custom big-ints
  static constexpr bool traps = false;    // Safer default for custom types

  // Floating point related - all 0/false for integers
  static constexpr Num epsilon() noexcept { return Num(0); }
  static constexpr Num round_error() noexcept { return Num(0); }
  static constexpr int min_exponent = 0;
  static constexpr int min_exponent10 = 0;
  static constexpr int max_exponent = 0;
  static constexpr int max_exponent10 = 0;
  static constexpr bool has_infinity = false;
  static constexpr bool has_quiet_NaN = false;
  static constexpr bool has_signaling_NaN = false;
  static constexpr bool is_iec559 = false;
  static constexpr bool tinyness_before = false;
  static constexpr float_round_style round_style = round_toward_zero;

  static constexpr Num infinity() noexcept { return Num(0); }
  static constexpr Num quiet_NaN() noexcept { return Num(0); }
  static constexpr Num signaling_NaN() noexcept { return Num(0); }
};
} // namespace std
