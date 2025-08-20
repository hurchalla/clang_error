
#include "include/REDC.h"

#include <limits>
#include <type_traits>
#include <cstdint>
#include <cassert>
#include <iostream>

#ifdef NDEBUG
#  error "NDEBUG must not defined for this test"
#endif


// can run to verify that UBSan is working correctly
void verify_ubsan()
{
    int a = 2000000000;
    int b = 2000000000;
    int sum = a + b;    // This will cause signed integer overflow
    if (sum == 0)
        std::cout << "\n";
    std::cout << "finished verify_ubsan\n";  
}


uint32_t multiplicative_inverse(uint32_t a)
{
    assert(a%2 == 1);  // the inverse (mod 2<<32) only exists for odd values
    uint32_t x0 = (3*a)^2;
    uint32_t y = 1 - a*x0;
    uint32_t x1 = x0*(1 + y);
    y *= y;
    uint32_t x2 = x1*(1 + y);
    y *= y;
    uint32_t x3 = x2*(1 + y);
    return x3;
}


int main()
{
    // to produce the error you can use  uint8_t, uint16_t, or uint32_t
    using U = std::uint16_t;

#if 0
    verify_ubsan();
#endif

    static_assert(!(std::numeric_limits<U>::is_signed), "");
    static_assert(std::numeric_limits<U>::digits <= 32, "");

    U modulus = std::numeric_limits<U>::max();
    assert(modulus > 1);
    assert(modulus % 2 == 1);

    U mont_one = static_cast<U>(static_cast<U>(static_cast<U>(0) - modulus) % modulus);
    U mont_neg_one = static_cast<U>(modulus - mont_one);
    U inv = static_cast<U>(multiplicative_inverse(modulus));

    U u_lo;
    U u_hi = ::hurchalla::unsigned_multiply_to_hilo_product(u_lo, mont_neg_one, mont_neg_one);
    assert(u_hi < modulus);

    bool isNegative;
    U product = ::hurchalla::REDC_incomplete(isNegative, u_hi, u_lo, modulus, inv);
    if (isNegative)
        product = static_cast<U>(product + modulus);

    if (product == mont_one)
        std::cout << "test passed\n";
    else
        std::cout << "test failed\n";

    return 0;
}


