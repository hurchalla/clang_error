#!/bin/bash

exit_on_failure () {
  if [ $? -ne 0 ]; then
    exit 1
  fi
}


cppcompiler=clang++

optimization_level=O2
#optimization_level=O3

cpp_standard=c++17


# -stdlib=libstdc++
# -stdlib=libc++


$cppcompiler  -g  -$optimization_level  -std=$cpp_standard   \
        -Werror -Wall -Wextra -Wpedantic -pedantic-errors \
        -fsanitize=undefined -fsanitize=nullability -fsanitize=bounds \
        -fsanitize=float-divide-by-zero -fsanitize=implicit-conversion \
        -fsanitize=address  -fno-omit-frame-pointer  \
        -c test.cpp

$cppcompiler  -$optimization_level  -std=$cpp_standard  \
        -fsanitize=undefined -fsanitize=nullability -fsanitize=bounds \
        -fsanitize=float-divide-by-zero -fsanitize=implicit-conversion \
        -fsanitize=address  -fno-omit-frame-pointer  \
        -o test  test.o -lm

exit_on_failure

echo "compilation finished, now executing:"
./test


# more testing possibilities:
# 1. Asan + UBsan + LeakSanitizer(LSan)
# 2. ThreadSanitizer (TSan)
# 3. MemorySanitizer (MSan)
# 4. Valgrind (can't be used with other sanitizers)
#
# cpplint
# include what you use (iwyu), and lwyu (link what you use)
# Clang-Tidy
# fuzz testing
# valgrind/purity
# code coverage tools - gcov
