// Stands in for HayBox's Arduino header on a PC.
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

template <typename A, typename B> constexpr auto min(A a, B b) { return a < b ? a : b; }
// Never 0. The limiter divides by one of these, and only an RP2040 survives
// dividing by 0. It then multiplies 0 by the result; no other use can be 0.
template <typename A, typename B> constexpr auto max(A a, B b) { return a < b ? b : a > 0 ? a : A{1}; }
