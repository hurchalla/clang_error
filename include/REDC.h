// Copyright (c) 2020-2025 Jeffrey Hurchalla.
/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#ifndef HURCHALLA_MONTGOMERY_ARITHMETIC_LLAPI_REDC_H_INCLUDED
#define HURCHALLA_MONTGOMERY_ARITHMETIC_LLAPI_REDC_H_INCLUDED


#include "safely_promote_unsigned.h"
#include <cstdint>
#include <type_traits>
#include <iostream>
#include <cassert>
#include <limits>


#ifndef HURCHALLA_FORCE_INLINE
# ifdef _MSC_VER
#  define HURCHALLA_FORCE_INLINE __forceinline
# elif defined(__GNUC__) || defined(__clang__) || defined(__INTEL_COMPILER)
#  define HURCHALLA_FORCE_INLINE inline __attribute__((always_inline))
# else
#  define HURCHALLA_FORCE_INLINE inline
# endif
#endif


namespace hurchalla {


template <typename T>
T unsigned_multiply_to_hilo_product(T& lowProduct, T u, T v)
{
    static_assert(std::numeric_limits<T>::is_integer, "");
    static_assert(!(std::numeric_limits<T>::is_signed), "");
    static_assert(std::numeric_limits<T>::digits <= 32, "");

    uint64_t product = static_cast<uint64_t>(u) * v;

    lowProduct = static_cast<T>(product);
    T high = static_cast<T>(product >> std::numeric_limits<T>::digits);
    return high;
}



struct RedcIncomplete {
  template <typename T>
  static T call(bool& ovf, T u_hi, T u_lo, T n, T inv_n)
  {
    static_assert(std::numeric_limits<T>::is_integer, "");
    static_assert(!(std::numeric_limits<T>::is_signed), "");
    static_assert(std::numeric_limits<T>::is_modulo, "");

    using P = typename safely_promote_unsigned<T>::type;
    static_assert(std::numeric_limits<P>::is_integer, "");
    static_assert(!(std::numeric_limits<P>::is_signed), "");
    static_assert(std::numeric_limits<P>::is_modulo, "");

    assert(u_hi < n);
    assert(static_cast<T>(static_cast<P>(n) * static_cast<P>(inv_n)) == 1);
    assert(n % 2 == 1);
    assert(n > 1);

    T m = static_cast<T>(static_cast<P>(u_lo) * static_cast<P>(inv_n));

    T mn_lo;
    T mn_hi = ::hurchalla::unsigned_multiply_to_hilo_product(mn_lo, m, n);
    assert(mn_hi < n);

    T t_hi = static_cast<T>(u_hi - mn_hi);   // t_hi = (u_hi - mn_hi) mod R
    ovf = (u_hi < mn_hi);    // tells us if the subtraction wrapped/overflowed

    assert(u_lo == mn_lo);

    T finalized_result = (ovf) ? static_cast<T>(t_hi + n) : t_hi;
    assert(finalized_result < n);

    T Rdiv2 = static_cast<T>(1) << (std::numeric_limits<T>::digits - 1);
    assert((n < Rdiv2) ? (0 < static_cast<T>(t_hi + n)) &&
                                   (static_cast<T>(t_hi + n) < 2*n) : true);
    return t_hi;
  }
};


struct IR_default_modsub_unsigned {
  template <typename T>
  HURCHALLA_FORCE_INLINE static T call(T a, T b, T modulus)
  {
    static_assert(std::numeric_limits<T>::is_integer, "");
    static_assert(!(std::numeric_limits<T>::is_signed), "");
    assert(modulus > 0);
    assert(a < modulus);
    assert(b < modulus);

    T diff = static_cast<T>(a - b);
    T result = static_cast<T>(diff + modulus);
    result = (a >= b) ? diff : result;

    assert(0<=result && result<modulus);
    return result;
  }
};

// primary template
template <typename T>
struct IR_impl_modular_subtraction_unsigned {
  HURCHALLA_FORCE_INLINE static T call(T a, T b, T modulus)
  {
    return IR_default_modsub_unsigned::call(a, b, modulus);
  }
};


template <>
struct IR_impl_modular_subtraction_unsigned<std::uint32_t> {
  using U = std::uint32_t;
  HURCHALLA_FORCE_INLINE static U call(U a, U b, U modulus)
  {
    std::uint64_t result = IR_default_modsub_unsigned::call(
        static_cast<std::uint64_t>(a), static_cast<std::uint64_t>(b), static_cast<std::uint64_t>(modulus));
    return static_cast<U>(result);
  }
};

template <>
struct IR_impl_modular_subtraction_unsigned<std::uint16_t> {
  using U = std::uint16_t;
  HURCHALLA_FORCE_INLINE static U call(U a, U b, U modulus)
  {
    std::uint32_t result = IR_default_modsub_unsigned::call(
        static_cast<std::uint32_t>(a), static_cast<std::uint32_t>(b), static_cast<std::uint32_t>(modulus));
    return static_cast<U>(result);
  }
};

template <>
struct IR_impl_modular_subtraction_unsigned<std::uint8_t> {
  using U = std::uint8_t;
  HURCHALLA_FORCE_INLINE static U call(U a, U b, U modulus)
  {
    std::uint32_t result = IR_default_modsub_unsigned::call(
        static_cast<std::uint32_t>(a), static_cast<std::uint32_t>(b), static_cast<std::uint32_t>(modulus));
    return static_cast<U>(result);
  }
};



template <typename T>
struct DefaultRedcStandard
{
  static_assert(std::numeric_limits<T>::is_integer, "");
  static_assert(!(std::numeric_limits<T>::is_signed), "");
  static_assert(std::numeric_limits<T>::is_modulo, "");

  static HURCHALLA_FORCE_INLINE
  T call(T u_hi, T u_lo, T n, T inv_n)
  {
    assert(n > 0);
    assert(0<=u_hi && u_hi<n);

    using P = typename safely_promote_unsigned<T>::type;
    T m = static_cast<T>(static_cast<P>(u_lo) * static_cast<P>(inv_n));
    T mn_lo;
    T mn_hi = ::hurchalla::unsigned_multiply_to_hilo_product(mn_lo, m, n);
    assert(0<=mn_hi && mn_hi<n);

#if 1
    T final_result = IR_impl_modular_subtraction_unsigned<T>::call(u_hi, mn_hi, n);
#else
    T final_result = IR_default_modsub_unsigned::call(u_hi, mn_hi, n);
#endif

    assert(final_result < n);
    return final_result;
  }
};



// primary template
template <typename T>
struct RedcStandard
{
  static_assert(std::numeric_limits<T>::is_integer, "");
  static_assert(!(std::numeric_limits<T>::is_signed), "");
  static_assert(std::numeric_limits<T>::is_modulo, "");

  static HURCHALLA_FORCE_INLINE T call(T u_hi, T u_lo, T n, T inv_n)
  {
    T result = DefaultRedcStandard<T>::call(u_hi, u_lo, n, inv_n);
    assert(result < n);
    return result;
  }
};





template <typename T> HURCHALLA_FORCE_INLINE
T REDC_standard(T u_hi, T u_lo, T n, T inv_n)
{
    static_assert(std::numeric_limits<T>::is_integer, "");
    static_assert(!(std::numeric_limits<T>::is_signed), "");
    static_assert(std::numeric_limits<T>::is_modulo, "");

    assert(n % 2 == 1);  // REDC requires an odd modulus.
    assert(n > 1);
    using P = typename safely_promote_unsigned<T>::type;
    // verify that  n * inv_n ≡ 1 (mod R)
    assert(static_cast<T>(static_cast<P>(n) * static_cast<P>(inv_n)) == 1);
    assert(u_hi < n);  // verify that (u_hi*R + u_lo) < n*R

    T result = RedcStandard<T>::call(u_hi, u_lo, n, inv_n);

    assert(result < n);
    return result;
}


// MontyHalfrange.h.
template <typename T>
T REDC_incomplete(bool& isNegative, T u_hi, T u_lo, T n, T inv_n)
{
    static_assert(std::numeric_limits<T>::is_integer, "");
    static_assert(!(std::numeric_limits<T>::is_signed), "");
    static_assert(std::numeric_limits<T>::is_modulo, "");

    assert(n % 2 == 1);  // REDC requires an odd modulus.
    assert(n > 1);
    using P = typename safely_promote_unsigned<T>::type;
    // verify that  n * inv_n ≡ 1 (mod R)
    assert(static_cast<T>(static_cast<P>(n) * static_cast<P>(inv_n)) == 1);
    assert(u_hi < n);  // verify that (u_hi*R + u_lo) < n*R

    T result = RedcIncomplete::call(isNegative, u_hi, u_lo, n, inv_n);
#if 1
    T finalized_result = (isNegative) ? static_cast<T>(result + n) : result;
    assert(finalized_result == ::hurchalla::REDC_standard(u_hi, u_lo, n, inv_n));
    assert(0 <= finalized_result && finalized_result < n);
#endif
    // If  n < R/2,  then  0 < result + n < 2*n
    T Rdiv2 = static_cast<T>(1) << (std::numeric_limits<T>::digits - 1);
    if (n < Rdiv2) {
        if constexpr (std::numeric_limits<T>::digits <= 64) {
            std::cout << "T is_integer == " << std::numeric_limits<T>::is_integer << "\n";
            std::cout << "T is_signed == " << std::numeric_limits<T>::is_signed << "\n";
            std::cout << "T digits == " << std::numeric_limits<T>::digits << "\n";
            std::cout << "Rdiv2 == " << static_cast<uint64_t>(Rdiv2) << "\n";
            std::cout << "result == " << static_cast<uint64_t>(result) << "\n";
            std::cout << "n == " << static_cast<uint64_t>(n) << "\n";
        }
    }
    assert((n < Rdiv2) ? (0 < static_cast<T>(result + n)) &&
                            (static_cast<T>(result + n) < 2*n) : true);
    return result;
}


} // end namespace


#endif
