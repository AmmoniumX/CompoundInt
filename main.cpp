#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <cstdint>
#include <doctest/doctest.h>

#include <CompoundInt.hpp>
using namespace CompoundInt;

TEST_CASE("Constructors") {
  SUBCASE("Default constructor") {
    int128_t val;
    CHECK(val.lo == 0);
    CHECK(val.hi == 0);
  }

  SUBCASE("Two-part constructor") {
    int128_t val(0x123456789ABCDEF0, 0xFEDCBA9876543210);
    CHECK(val.lo == 0x123456789ABCDEF0);
    CHECK(val.hi == 0xFEDCBA9876543210);
  }

  SUBCASE("Single value constructor - positive") {
    int128_t val(42);
    CHECK(val.lo == 42);
    CHECK(val.hi == 0);
  }

  SUBCASE("Single value constructor - negative") {
    int128_t val(-42);
    CHECK(val.lo == -42);
    CHECK(val.hi == -1);
  }

  SUBCASE("Single value constructor - zero") {
    int128_t val(0);
    CHECK(val.lo == 0);
    CHECK(val.hi == 0);
  }
}

TEST_CASE("Unary operators") {
  SUBCASE("Unary plus") {
    int128_t val(100, 200);
    int128_t result = +val;
    CHECK(result.lo == 100);
    CHECK(result.hi == 200);
  }

  SUBCASE("Unary minus - positive value") {
    int128_t val(100, 0);
    int128_t result = -val;
    CHECK(result.lo == -100);
    CHECK(result.hi == -1);
  }

  SUBCASE("Unary minus - negative value") {
    int128_t val(-100, -1);
    int128_t result = -val;
    CHECK(result.lo == 100);
    CHECK(result.hi == 0);
  }

  SUBCASE("Unary minus - zero") {
    int128_t val(0, 0);
    int128_t result = -val;
    CHECK(result.lo == 0);
    CHECK(result.hi == 0);
  }

  SUBCASE("Unary minus - lo is zero") {
    int128_t val(0, 5);
    int128_t result = -val;
    CHECK(result.lo == 0);
    CHECK(result.hi == -5);
  }

  SUBCASE("Bitwise NOT") {
    int128_t val(0x0F0F0F0F0F0F0F0F, 0xF0F0F0F0F0F0F0F0);
    int128_t result = ~val;
    CHECK(result.lo == static_cast<int64_t>(0xF0F0F0F0F0F0F0F0));
    CHECK(result.hi == static_cast<int64_t>(0x0F0F0F0F0F0F0F0F));
  }
}

TEST_CASE("Increment and decrement") {
  SUBCASE("Pre-increment") {
    int128_t val(10, 0);
    int128_t &result = ++val;
    CHECK(val.lo == 11);
    CHECK(val.hi == 0);
    CHECK(&result == &val);
  }

  SUBCASE("Pre-increment with carry") {
    int128_t val(-1, 0);
    ++val;
    CHECK(val.lo == 0);
    CHECK(val.hi == 1);
  }

  SUBCASE("Post-increment") {
    int128_t val(10, 0);
    int128_t result = val++;
    CHECK(result.lo == 10);
    CHECK(result.hi == 0);
    CHECK(val.lo == 11);
    CHECK(val.hi == 0);
  }

  SUBCASE("Pre-decrement") {
    int128_t val(10, 0);
    int128_t &result = --val;
    CHECK(val.lo == 9);
    CHECK(val.hi == 0);
    CHECK(&result == &val);
  }

  SUBCASE("Pre-decrement with borrow") {
    int128_t val(0, 1);
    --val;
    CHECK(val.lo == -1);
    CHECK(val.hi == 0);
  }

  SUBCASE("Post-decrement") {
    int128_t val(10, 0);
    int128_t result = val--;
    CHECK(result.lo == 10);
    CHECK(result.hi == 0);
    CHECK(val.lo == 9);
    CHECK(val.hi == 0);
  }
}

TEST_CASE("Addition") {
  SUBCASE("Simple addition - no carry") {
    int128_t a(100, 0);
    int128_t b(200, 0);
    int128_t result = a + b;
    CHECK(result.lo == 300);
    CHECK(result.hi == 0);
  }

  SUBCASE("Addition with carry") {
    int128_t a(UINT64_MAX, 0);
    int128_t b(1, 0);
    int128_t result = a + b;
    CHECK(result.lo == 0);
    CHECK(result.hi == 1);
  }

  SUBCASE("Addition of negative numbers") {
    int128_t a(-100);
    int128_t b(-200);
    int128_t result = a + b;
    CHECK(result.lo == -300);
    CHECK(result.hi == -1);
  }

  SUBCASE("Addition with high parts") {
    int128_t a(100, 1000);
    int128_t b(200, 2000);
    int128_t result = a + b;
    CHECK(result.lo == 300);
    CHECK(result.hi == 3000);
  }

  SUBCASE("Compound addition") {
    int128_t a(100, 0);
    a += int128_t(50, 0);
    CHECK(a.lo == 150);
    CHECK(a.hi == 0);
  }
}

TEST_CASE("Subtraction") {
  SUBCASE("Simple subtraction - no borrow") {
    int128_t a(300, 0);
    int128_t b(100, 0);
    int128_t result = a - b;
    CHECK(result.lo == 200);
    CHECK(result.hi == 0);
  }

  SUBCASE("Subtraction with borrow") {
    int128_t a(0, 1);
    int128_t b(1, 0);
    int128_t result = a - b;
    CHECK(result.lo == -1);
    CHECK(result.hi == 0);
  }

  SUBCASE("Subtraction of negative numbers") {
    int128_t a(-100);
    int128_t b(-200);
    int128_t result = a - b;
    CHECK(result.lo == 100);
    CHECK(result.hi == 0);
  }

  SUBCASE("Subtraction with high parts") {
    int128_t a(100, 3000);
    int128_t b(200, 1000);
    int128_t result = a - b;
    CHECK(result.lo == -100);
    CHECK(result.hi == 1999);
  }

  SUBCASE("Compound subtraction") {
    int128_t a(100, 0);
    a -= int128_t(50, 0);
    CHECK(a.lo == 50);
    CHECK(a.hi == 0);
  }
}

TEST_CASE("Multiplication") {
  SUBCASE("Simple multiplication") {
    int128_t a(10);
    int128_t b(20);
    int128_t result = a * b;
    CHECK(result.lo == 200);
    CHECK(result.hi == 0);
  }

  SUBCASE("Multiplication with overflow to high part") {
    int128_t a(1LL << 32);
    int128_t b(1LL << 32);
    int128_t result = a * b;
    CHECK(result.lo == 0);
    CHECK(result.hi == 1);
  }

  SUBCASE("Multiplication by zero") {
    int128_t a(12345, 67890);
    int128_t b(0);
    int128_t result = a * b;
    CHECK(result.lo == 0);
    CHECK(result.hi == 0);
  }

  SUBCASE("Multiplication by one") {
    int128_t a(12345, 67890);
    int128_t b(1);
    int128_t result = a * b;
    CHECK(result.lo == 12345);
    CHECK(result.hi == 67890);
  }

  SUBCASE("Multiplication of negative numbers") {
    int128_t a(-10);
    int128_t b(-20);
    int128_t result = a * b;
    CHECK(result.lo == 200);
    CHECK(result.hi == 0);
  }

  SUBCASE("Multiplication positive by negative") {
    int128_t a(10);
    int128_t b(-20);
    int128_t result = a * b;
    CHECK(result.lo == -200);
    CHECK(result.hi == -1);
  }

  SUBCASE("Large multiplication") {
    int128_t a(1000000000LL);
    int128_t b(1000000000LL);
    int128_t result = a * b;
    CHECK(result.lo == 1000000000000000000LL);
    CHECK(result.hi == 0);
  }

  SUBCASE("Compound multiplication") {
    int128_t a(10);
    a *= int128_t(5);
    CHECK(a.lo == 50);
    CHECK(a.hi == 0);
  }
}

TEST_CASE("Division") {
  SUBCASE("Simple division") {
    int128_t a(100);
    int128_t b(10);
    int128_t result = a / b;
    CHECK(result.lo == 10);
    CHECK(result.hi == 0);
  }

  SUBCASE("Division with remainder") {
    int128_t a(105);
    int128_t b(10);
    int128_t result = a / b;
    CHECK(result.lo == 10);
    CHECK(result.hi == 0);
  }

  SUBCASE("Division by one") {
    int128_t a(12345, 67890);
    int128_t b(1);
    int128_t result = a / b;
    CHECK(result.lo == 12345);
    CHECK(result.hi == 67890);
  }

  SUBCASE("Division of equal numbers") {
    int128_t a(12345);
    int128_t b(12345);
    int128_t result = a / b;
    CHECK(result.lo == 1);
    CHECK(result.hi == 0);
  }

  SUBCASE("Division of negative by positive") {
    int128_t a(-100);
    int128_t b(10);
    int128_t result = a / b;
    CHECK(result.lo == -10);
    CHECK(result.hi == -1);
  }

  SUBCASE("Division of positive by negative") {
    int128_t a(100);
    int128_t b(-10);
    int128_t result = a / b;
    CHECK(result.lo == -10);
    CHECK(result.hi == -1);
  }

  SUBCASE("Division of negative by negative") {
    int128_t a(-100);
    int128_t b(-10);
    int128_t result = a / b;
    CHECK(result.lo == 10);
    CHECK(result.hi == 0);
  }

  SUBCASE("Compound division") {
    int128_t a(100);
    a /= int128_t(5);
    CHECK(a.lo == 20);
    CHECK(a.hi == 0);
  }
}

TEST_CASE("Modulo") {
  SUBCASE("Simple modulo") {
    int128_t a(105);
    int128_t b(10);
    int128_t result = a % b;
    CHECK(result.lo == 5);
    CHECK(result.hi == 0);
  }

  SUBCASE("Modulo with no remainder") {
    int128_t a(100);
    int128_t b(10);
    int128_t result = a % b;
    CHECK(result.lo == 0);
    CHECK(result.hi == 0);
  }

  SUBCASE("Modulo of smaller by larger") {
    int128_t a(5);
    int128_t b(10);
    int128_t result = a % b;
    CHECK(result.lo == 5);
    CHECK(result.hi == 0);
  }

  SUBCASE("Modulo with negative dividend") {
    int128_t a(-105);
    int128_t b(10);
    int128_t result = a % b;
    CHECK(result.lo == -5);
    CHECK(result.hi == -1);
  }

  SUBCASE("Modulo with negative divisor") {
    int128_t a(105);
    int128_t b(-10);
    int128_t result = a % b;
    CHECK(result.lo == 5);
    CHECK(result.hi == 0);
  }

  SUBCASE("Compound modulo") {
    int128_t a(105);
    a %= int128_t(10);
    CHECK(a.lo == 5);
    CHECK(a.hi == 0);
  }
}

TEST_CASE("Bitwise AND") {
  SUBCASE("Simple AND") {
    int128_t a(0xFF, 0xFF);
    int128_t b(0x0F, 0x0F);
    int128_t result = a & b;
    CHECK(result.lo == 0x0F);
    CHECK(result.hi == 0x0F);
  }

  SUBCASE("AND with zero") {
    int128_t a(0xFFFFFFFF, 0xFFFFFFFF);
    int128_t b(0, 0);
    int128_t result = a & b;
    CHECK(result.lo == 0);
    CHECK(result.hi == 0);
  }

  SUBCASE("AND with all ones") {
    int128_t a(0x12345678, 0x9ABCDEF0);
    int128_t b(-1, -1);
    int128_t result = a & b;
    CHECK(result.lo == 0x12345678);
    CHECK(result.hi == 0x9ABCDEF0);
  }

  SUBCASE("Compound AND") {
    int128_t a(0xFF, 0xFF);
    a &= int128_t(0x0F, 0x0F);
    CHECK(a.lo == 0x0F);
    CHECK(a.hi == 0x0F);
  }
}

TEST_CASE("Bitwise OR") {
  SUBCASE("Simple OR") {
    int128_t a(0xF0, 0xF0);
    int128_t b(0x0F, 0x0F);
    int128_t result = a | b;
    CHECK(result.lo == 0xFF);
    CHECK(result.hi == 0xFF);
  }

  SUBCASE("OR with zero") {
    int128_t a(0x12345678, 0x9ABCDEF0);
    int128_t b(0, 0);
    int128_t result = a | b;
    CHECK(result.lo == 0x12345678);
    CHECK(result.hi == 0x9ABCDEF0);
  }

  SUBCASE("Compound OR") {
    int128_t a(0xF0, 0xF0);
    a |= int128_t(0x0F, 0x0F);
    CHECK(a.lo == 0xFF);
    CHECK(a.hi == 0xFF);
  }
}

TEST_CASE("Bitwise XOR") {
  SUBCASE("Simple XOR") {
    int128_t a(0xFF, 0xFF);
    int128_t b(0x0F, 0x0F);
    int128_t result = a ^ b;
    CHECK(result.lo == 0xF0);
    CHECK(result.hi == 0xF0);
  }

  SUBCASE("XOR with self") {
    int128_t a(0x12345678, 0x9ABCDEF0);
    int128_t result = a ^ a;
    CHECK(result.lo == 0);
    CHECK(result.hi == 0);
  }

  SUBCASE("XOR with zero") {
    int128_t a(0x12345678, 0x9ABCDEF0);
    int128_t b(0, 0);
    int128_t result = a ^ b;
    CHECK(result.lo == 0x12345678);
    CHECK(result.hi == 0x9ABCDEF0);
  }

  SUBCASE("Compound XOR") {
    int128_t a(0xFF, 0xFF);
    a ^= int128_t(0x0F, 0x0F);
    CHECK(a.lo == 0xF0);
    CHECK(a.hi == 0xF0);
  }
}

TEST_CASE("Left shift") {
  SUBCASE("Shift by zero") {
    int128_t a(0x123, 0x456);
    int128_t result = a << 0;
    CHECK(result.lo == 0x123);
    CHECK(result.hi == 0x456);
  }

  SUBCASE("Shift within lo part") {
    int128_t a(0xFF, 0);
    int128_t result = a << 8;
    CHECK(result.lo == 0xFF00);
    CHECK(result.hi == 0);
  }

  SUBCASE("Shift from lo to hi") {
    int128_t a(1, 0);
    int128_t result = a << 64;
    CHECK(result.lo == 0);
    CHECK(result.hi == 1);
  }

  SUBCASE("Shift with overflow from lo to hi") {
    int128_t a(0xFFFFFFFFFFFFFFFF, 0);
    int128_t result = a << 8;
    CHECK(result.lo == 0xFFFFFFFFFFFFFF00);
    CHECK(result.hi == 0xFF);
  }

  SUBCASE("Shift beyond 128 bits") {
    int128_t a(0x123, 0x456);
    int128_t result = a << 128;
    CHECK(result.lo == 0);
    CHECK(result.hi == 0);
  }

  SUBCASE("Compound left shift") {
    int128_t a(0xFF, 0);
    a <<= 8;
    CHECK(a.lo == 0xFF00);
    CHECK(a.hi == 0);
  }
}

TEST_CASE("Right shift") {
  SUBCASE("Shift by zero") {
    int128_t a(0x123, 0x456);
    int128_t result = a >> 0;
    CHECK(result.lo == 0x123);
    CHECK(result.hi == 0x456);
  }

  SUBCASE("Shift within lo part") {
    int128_t a(0xFF00, 0);
    int128_t result = a >> 8;
    CHECK(result.lo == 0xFF);
    CHECK(result.hi == 0);
  }

  SUBCASE("Shift from hi to lo") {
    int128_t a(0, 1);
    int128_t result = a >> 64;
    CHECK(result.lo == 1);
    CHECK(result.hi == 0);
  }

  SUBCASE("Shift with bits from hi to lo") {
    int128_t a(0, 0xFF);
    int128_t result = a >> 8;
    CHECK(result.lo == static_cast<int64_t>(0xFF00000000000000ULL));
    CHECK(result.hi == 0);
  }

  SUBCASE("Arithmetic shift of negative number") {
    int128_t a(0, -1);
    int128_t result = a >> 8;
    CHECK(result.lo == static_cast<int64_t>(0xFF00000000000000ULL));
    CHECK(result.hi == -1);
  }

  SUBCASE("Shift beyond 128 bits - positive") {
    int128_t a(0x123, 0x456);
    int128_t result = a >> 128;
    CHECK(result.lo == 0);
    CHECK(result.hi == 0);
  }

  SUBCASE("Shift beyond 128 bits - negative") {
    int128_t a(0x123, -1);
    int128_t result = a >> 128;
    CHECK(result.lo == -1);
    CHECK(result.hi == -1);
  }

  SUBCASE("Compound right shift") {
    int128_t a(0xFF00, 0);
    a >>= 8;
    CHECK(a.lo == 0xFF);
    CHECK(a.hi == 0);
  }
}

TEST_CASE("Comparison operators") {
  SUBCASE("Equality - equal values") {
    int128_t a(100, 200);
    int128_t b(100, 200);
    CHECK(a == b);
  }

  SUBCASE("Equality - unequal values") {
    int128_t a(100, 200);
    int128_t b(100, 201);
    CHECK(!(a == b));
  }

  SUBCASE("Inequality") {
    int128_t a(100, 200);
    int128_t b(100, 201);
    CHECK(a != b);
  }

  SUBCASE("Less than - different hi parts") {
    int128_t a(100, 200);
    int128_t b(100, 300);
    CHECK(a < b);
  }

  SUBCASE("Less than - same hi, different lo") {
    int128_t a(100, 200);
    int128_t b(150, 200);
    CHECK(a < b);
  }

  SUBCASE("Less than - negative vs positive") {
    int128_t a(-100);
    int128_t b(100);
    CHECK(a < b);
  }

  SUBCASE("Less than or equal") {
    int128_t a(100, 200);
    int128_t b(100, 200);
    CHECK(a <= b);

    int128_t c(100, 199);
    CHECK(c <= b);
  }

  SUBCASE("Greater than") {
    int128_t a(100, 300);
    int128_t b(100, 200);
    CHECK(a > b);
  }

  SUBCASE("Greater than or equal") {
    int128_t a(100, 200);
    int128_t b(100, 200);
    CHECK(a >= b);

    int128_t c(100, 201);
    CHECK(c >= b);
  }

  SUBCASE("Comparison with unsigned semantics for lo part") {
    int128_t a(static_cast<int64_t>(0xFFFFFFFFFFFFFFFF), 0);
    int128_t b(1, 1);
    CHECK(a < b); // 0 < 1 in hi part

    // Test unsigned lo semantics when hi parts are equal
    int128_t c(static_cast<int64_t>(0xFFFFFFFFFFFFFFFF), 0);
    int128_t d(0, 0);
    CHECK(d < c); // lo: 0 < 0xFFFFFFFFFFFFFFFF (unsigned)
  }
}

TEST_CASE("Conversion operators") {
  SUBCASE("Bool conversion - true") {
    int128_t a(100, 0);
    CHECK(static_cast<bool>(a) == true);
  }

  SUBCASE("Bool conversion - true from hi") {
    int128_t a(0, 100);
    CHECK(static_cast<bool>(a) == true);
  }

  SUBCASE("Bool conversion - false") {
    int128_t a(0, 0);
    CHECK(static_cast<bool>(a) == false);
  }

  SUBCASE("Base type conversion") {
    int128_t a(12345, 67890);
    CHECK(static_cast<int64_t>(a) == 12345);
  }
}

TEST_CASE("Edge cases") {
  SUBCASE("128-bit Maximum positive value") {
    // The true max signed 128-bit is hi: INT64_MAX, lo: UINT64_MAX
    int128_t max_val(static_cast<int64_t>(0xFFFFFFFFFFFFFFFFULL), INT64_MAX);
    CHECK(max_val.lo == -1); // -1 in signed int64 is all 1s
    CHECK(max_val.hi == INT64_MAX);
  }

  SUBCASE("Overflow in addition (128-bit)") {
    // Start at the very top: (hi: 7FFF..., lo: FFFF...)
    int128_t a(static_cast<int64_t>(0xFFFFFFFFFFFFFFFFULL), INT64_MAX);
    int128_t b(1);
    int128_t result = a + b;

    // Should wrap to the most negative 128-bit number: (hi: 8000..., lo:
    // 0000...)
    CHECK(result.lo == 0);
    CHECK(result.hi == INT64_MIN);
  }

  SUBCASE("Underflow in subtraction (128-bit)") {
    // Start at the very bottom: (hi: 8000..., lo: 0000...)
    int128_t a(0, INT64_MIN);
    int128_t b(1);
    int128_t result = a - b;

    // Should wrap to the most positive 128-bit number: (hi: 7FFF..., lo:
    // FFFF...)
    CHECK(result.lo == -1); // All 1s
    CHECK(result.hi == INT64_MAX);
  }
}

TEST_CASE("Complex operations") {
  SUBCASE("Chained operations") {
    int128_t a(10);
    int128_t b(20);
    int128_t c(5);
    int128_t result = (a + b) * c - int128_t(50);
    CHECK(result.lo == 100);
    CHECK(result.hi == 0);
  }

  SUBCASE("Mixed bitwise and arithmetic") {
    int128_t a(0xFF);
    int128_t result = (a << 8) | int128_t(0x0F);
    CHECK(result.lo == 0xFF0F);
    CHECK(result.hi == 0);
  }

  SUBCASE("Power of 2 multiplication via shift") {
    int128_t a(100);
    int128_t via_mul = a * int128_t(256);
    int128_t via_shift = a << 8;
    CHECK(via_mul == via_shift);
  }
}
