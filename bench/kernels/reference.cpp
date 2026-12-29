#include <stdint.h>
#include <stddef.h>
#include <math.h>
#include <string.h>
// The same scalar source compiled as C++20, with distinct ABI names.
#define restrict __restrict
#define c_grid cpp_grid
#define c_cpu cpp_cpu
extern "C" {
#include "reference.c"
}
