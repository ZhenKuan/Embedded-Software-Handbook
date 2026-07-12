#ifndef HANDBOOK_CHAPTER10_INLINE_MATH_H
#define HANDBOOK_CHAPTER10_INLINE_MATH_H

#include <stdint.h>

static inline uint32_t minimum_u32(uint32_t left, uint32_t right)
{
    return (left < right) ? left : right;
}

#endif
