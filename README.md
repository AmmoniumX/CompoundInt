# CompoundInteger

This project introduces a `Compound_int<T>` class in C++. The primary purpose of this class is to facilitate the creation of compoundable integer types, allowing for arbitrary-precision integers by combining smaller integer types. For instance, it can be used to form a 128-bit integer from two 64-bit integers (`uint64_t`).

## Features

- **Compoundable:** Combine smaller integer types to represent larger values, including nested `Compound_int<...Compound_int<T>>`.
- **Generic:** Works with any underlying integer type `T`.

## Using it in your project

CompoundInt is a header-only library: simply copy the header file to your project and include it

```cpp
#include "CompoundInt.hpp"
#include <iostream>
#include <cstdint>

int main() {
    // Example: Creating a 256-bit integer using signed int128_t and unsigned uint128_t
    using int128_t = CompoundInt::CompoundInt<int64_t, uint64_t>;
    using uint128_t = CompoundInt::CompoundInt<uint64_t, int64_t>;
    using int256_t = CompoundInt::CompoundInt<int128_t, uint128_t>;
    
    // create nested large int by setting low and high pairs
    int256_t very_large_int{int128_t{123, 456}, uint128_t{789, 012}};

    /* you can perform any arithmetic operation you want with these types... */
}
```

## Compiling tests

This project uses CMake for its build system.

```bash
git clone https://github.com/AmmoniumX/CompoundInt.git
cd CompoundInteger
mkdir build && cd build
cmake ..
cmake --build .
```

After building, the unit test executable `CompoundInt` will be located in the `build/` directory.
