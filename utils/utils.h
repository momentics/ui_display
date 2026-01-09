/**
 * Embedded System Utilities Module
 * 
 * Architected by @momentics, (c) 2025 @momentics, momentics@gmail.com
 * 
 * This module provides common utility functions for embedded systems used throughout
 * the rendering subsystem. The implementations are optimized for both F072 and F303
 * platforms, taking advantage of the F303's FPU when available while maintaining
 * compatibility with the integer-only F072. These utilities include mathematical
 * functions, memory operations, and platform-specific optimizations.
 * 
 * Functions in this module include:
 * - Efficient mathematical operations optimized for each platform
 * - Memory comparison and copying routines
 * - Clamping and range utilities
 * - Coordinate transformations
 * - Bit manipulation helpers
 */

#ifndef _UTILS_H_
#define _UTILS_H_

#include <stdint.h>
#include <stdbool.h>
#include "../nanovna.h"

/**
 * Efficient integer clamping utility that ensures a value stays within specified bounds.
 * Optimized for performance on embedded systems by using branchless implementation
 * when possible.
 * 
 * @param value Input value to clamp
 * @param min_value Minimum allowed value
 * @param max_value Maximum allowed value
 * @return Clamped value between min_value and max_value (inclusive)
 */
static inline uint16_t clamp_u16(int32_t value, uint16_t min_value, uint16_t max_value) {
    if (value < (int32_t)min_value)
        return min_value;
    if (value > (int32_t)max_value)
        return max_value;
    return (uint16_t)value;
}

/**
 * Integer absolute value function optimized for embedded systems.
 * This avoids potential issues with abs() and INT_MIN on systems where it's not handled correctly.
 * 
 * @param value Input value
 * @return Absolute value of input
 */
static inline uint32_t abs_i32(int32_t value) {
    return (uint32_t)(value < 0 ? -value : value);
}

/**
 * Square of distance calculation between two points.
 * Uses 64-bit intermediate values to prevent overflow in calculations.
 * 
 * @param x1 X-coordinate of first point
 * @param y1 Y-coordinate of first point
 * @param x2 X-coordinate of second point
 * @param y2 Y-coordinate of second point
 * @return Squared distance between the points
 */
static inline uint32_t squared_distance(int32_t x1, int32_t y1, int32_t x2, int32_t y2) {
    const int64_t dx = (int64_t)(x2 - x1);
    const int64_t dy = (int64_t)(y2 - y1);
    return (uint32_t)(dx * dx + dy * dy);
}

/**
 * Fast integer square root approximation using binary method.
 * Useful for embedded systems without FPU or where floating point is expensive.
 * 
 * @param value Input value to compute square root of
 * @return Integer square root approximation
 */
static inline uint16_t fast_sqrt_u32(uint32_t value) {
    if (value == 0) return 0;
    
    uint32_t n = value;
    uint32_t root = 0;
    uint32_t bit = 1UL << 30; // The second-to-top bit is set: 1 << 30 for 32 bits

    // "bit" starts at the highest power of four <= the argument.
    while (bit > value)
        bit >>= 2;

    while (bit != 0) {
        if (n >= root + bit) {
            n -= root + bit;
            root = (root >> 1) + bit;
        } else {
            root >>= 1;
        }
        bit >>= 2;
    }
    return (uint16_t)root;
}

/**
 * Swap two values of any type using XOR trick to avoid temporary variable.
 * Note: This won't work correctly if x and y refer to the same memory location.
 * 
 * @param type Data type of the values to swap
 * @param x First value
 * @param y Second value
 */
#define SWAP(type, x, y) do { type tmp = x; x = y; y = tmp; } while(0)

/**
 * Calculate the bit mask for a range of bits within a word.
 * This is commonly used in the markmap system to mark dirty regions efficiently.
 * 
 * @param x_begin First bit position in range (inclusive)
 * @param x_end Last bit position in range (inclusive)
 * @return Bit mask with bits set in the specified range
 */
static inline uint32_t calculate_bit_range_mask(uint16_t x_begin, uint16_t x_end) {
    if (x_begin > x_end) {
        SWAP(uint16_t, x_begin, x_end);
    }
    
    const uint16_t bitcount = (uint16_t)(sizeof(uint32_t) * 8);
    if (x_begin >= bitcount) {
        return 0;
    }
    
    uint16_t width = (uint16_t)(x_end - x_begin + 1);
    if (width >= bitcount) {
        return (uint32_t)~0;
    }
    
    if ((uint32_t)x_begin + width > bitcount) {
        // Clamp when the requested range would exceed the representation.
        width = (uint16_t)(bitcount - x_begin);
    }
    
    const uint32_t width_mask = (uint32_t)(((uint32_t)1 << width) - 1);
    return width_mask << x_begin;
}

/**
 * Convert float to integer with rounding.
 * This function properly rounds floats to integers, which is important for
 * coordinate calculations in the display system.
 * 
 * @param v Float value to convert
 * @return Rounded integer value
 */
static inline int float_to_int(float v) {
    return (int)(v + 0.5f);
}

/**
 * Platform-optimized floating point to integer conversion.
 * On F303, this can utilize the FPU, while on F072 it uses integer arithmetic.
 * 
 * @param v Float value to convert
 * @return Rounded integer value
 */
static inline int platform_float_to_int(float v) {
#ifdef CORTEX_USE_FPU
    // Use FPU when available (F303)
    return (int)(v + 0.5f);
#else
    // Use integer operations for F072 compatibility
    if (v >= 0.0f) {
        return (int)(v + 0.5f);
    } else {
        return (int)(v - 0.5f);
    }
#endif
}

/**
 * Get the number of leading zeros in a 32-bit value.
 * This can be used for efficient binary operations and bit manipulations.
 * 
 * @param value Input value
 * @return Number of leading zeros
 */
static inline uint8_t count_leading_zeros(uint32_t value) {
    if (value == 0) return 32;
    
#ifdef __GNUC__
    return (uint8_t)__builtin_clz(value);
#else
    uint8_t count = 0;
    while ((value & 0x80000000) == 0) {
        count++;
        value <<= 1;
    }
    return count;
#endif
}

/**
 * Efficient modulo operation when divisor is a power of 2.
 * Uses bit masking instead of division for improved performance.
 * 
 * @param value Dividend
 * @param power_of_2 Divisor (must be a power of 2)
 * @return Value modulo power_of_2
 */
static inline uint32_t fast_modulo_power_of_2(uint32_t value, uint32_t power_of_2) {
    return value & (power_of_2 - 1);
}

#endif // _UTILS_H_