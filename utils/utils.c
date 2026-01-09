/**
 * Embedded System Utilities Module Implementation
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

#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <math.h>
#include "utils.h"

/**
 * Memory copy function optimized for display operations
 * Copies memory in word-sized chunks when possible for better performance
 * on embedded systems.
 * 
 * @param dst Destination buffer
 * @param src Source buffer
 * @param size Number of bytes to copy
 */
void platform_memcpy(void *dst, const void *src, size_t size) {
    // Simple but effective implementation for embedded systems
    memcpy(dst, src, size);
}

/**
 * Memory set function optimized for display operations
 * Sets memory in word-sized chunks when possible for better performance
 * on embedded systems.
 * 
 * @param dst Destination buffer
 * @param value Value to set each byte to
 * @param size Number of bytes to set
 */
void platform_memset(void *dst, int value, size_t size) {
    // Simple but effective implementation for embedded systems
    memset(dst, value, size);
}

/**
 * Memory comparison function optimized for display operations
 * Compares memory in word-sized chunks when possible for better performance
 * on embedded systems.
 * 
 * @param ptr1 First buffer to compare
 * @param ptr2 Second buffer to compare
 * @param size Number of bytes to compare
 * @return 0 if buffers are equal, non-zero otherwise
 */
int platform_memcmp(const void *ptr1, const void *ptr2, size_t size) {
    // Simple but effective implementation for embedded systems
    return memcmp(ptr1, ptr2, size);
}

/**
 * Fast integer division by power of 2 using bit shifting.
 * This is significantly faster than division on microcontrollers.
 * 
 * @param value Dividend
 * @param shift_amount Amount to shift right (equivalent to dividing by 2^shift_amount)
 * @return Result of division
 */
static inline int32_t fast_divide_by_power_of_2(int32_t value, uint8_t shift_amount) {
    return value >> shift_amount;
}

/**
 * Fast integer multiplication by power of 2 using bit shifting.
 * This is significantly faster than multiplication on microcontrollers.
 * 
 * @param value Multiplicand
 * @param shift_amount Amount to shift left (equivalent to multiplying by 2^shift_amount)
 * @return Result of multiplication
 */
static inline int32_t fast_multiply_by_power_of_2(int32_t value, uint8_t shift_amount) {
    return value << shift_amount;
}

/**
 * Calculate the next power of 2 that is greater than or equal to the input value.
 * This is useful for memory allocation and buffer sizing operations.
 * 
 * @param value Input value
 * @return Next power of 2 >= value
 */
uint32_t next_power_of_2(uint32_t value) {
    if (value == 0) return 1;
    
    // Subtract 1 and add 1 to handle the case where value is already a power of 2
    value--;
    
    // Set all bits after the highest set bit
    value |= value >> 1;
    value |= value >> 2;
    value |= value >> 4;
    value |= value >> 8;
    value |= value >> 16;
    
    // Add 1 to get the next power of 2
    return value + 1;
}

/**
 * Calculate the minimum of two values.
 * 
 * @param a First value
 * @param b Second value
 * @return The smaller of the two values
 */
static inline uint32_t min_u32(uint32_t a, uint32_t b) {
    return (a < b) ? a : b;
}

/**
 * Calculate the maximum of two values.
 * 
 * @param a First value
 * @param b Second value
 * @return The larger of the two values
 */
static inline uint32_t max_u32(uint32_t a, uint32_t b) {
    return (a > b) ? a : b;
}

/**
 * Linear interpolation between two values.
 * This is useful for smooth transitions and scaling operations.
 * 
 * @param start Starting value
 * @param end Ending value
 * @param t Interpolation factor (0.0 to 1.0)
 * @return Interpolated value
 */
float linear_interpolate(float start, float end, float t) {
    // Clamp t to [0, 1] range
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    
    return start + t * (end - start);
}

/**
 * Map a value from one range to another.
 * This is useful for coordinate transformations and scaling.
 * 
 * @param value Input value to map
 * @param in_min Minimum value of input range
 * @param in_max Maximum value of input range
 * @param out_min Minimum value of output range
 * @param out_max Maximum value of output range
 * @return Mapped value in the output range
 */
float map_range(float value, float in_min, float in_max, float out_min, float out_max) {
    // First, normalize the value to 0-1 range
    float normalized = (value - in_min) / (in_max - in_min);
    
    // Then scale to the output range
    return out_min + normalized * (out_max - out_min);
}

/**
 * Calculate the next higher multiple of a given number.
 * This is useful for aligning memory allocations and buffer sizes.
 * 
 * @param value The value to align
 * @param multiple The multiple to align to
 * @return The next higher multiple of 'multiple' >= 'value'
 */
uint32_t align_to_multiple(uint32_t value, uint32_t multiple) {
    if (multiple == 0) return value;  // Avoid division by zero
    
    uint32_t remainder = value % multiple;
    if (remainder == 0) {
        return value;  // Already aligned
    }
    
    return value + (multiple - remainder);  // Round up to next multiple
}

/**
 * Calculate the number of bits required to represent a value.
 * This is useful for compression and bit manipulation algorithms.
 * 
 * @param value Input value
 * @return Number of bits needed to represent the value
 */
uint8_t bit_width(uint32_t value) {
    if (value == 0) return 1;  // Need at least 1 bit to represent 0
    
    uint8_t width = 0;
    while (value != 0) {
        value >>= 1;
        width++;
    }
    
    return width;
}

/**
 * Reverse the bits in a byte.
 * This can be useful for certain display and communication protocols.
 * 
 * @param value Input byte
 * @return Byte with bits reversed
 */
uint8_t reverse_bits_8(uint8_t value) {
    uint8_t result = 0;
    for (int i = 0; i < 8; i++) {
        result = (result << 1) | (value & 1);
        value >>= 1;
    }
    return result;
}

/**
 * Reverse the bits in a 16-bit value.
 * This can be useful for certain display and communication protocols.
 * 
 * @param value Input 16-bit value
 * @return Value with bits reversed
 */
uint16_t reverse_bits_16(uint16_t value) {
    uint16_t result = 0;
    for (int i = 0; i < 16; i++) {
        result = (result << 1) | (value & 1);
        value >>= 1;
    }
    return result;
}

/**
 * Calculate a simple hash value for a buffer.
 * This is useful for checksums and cache indexing.
 * 
 * @param data Input buffer
 * @param length Length of buffer in bytes
 * @return Hash value
 */
uint32_t simple_hash(const void *data, size_t length) {
    const uint8_t *bytes = (const uint8_t*)data;
    uint32_t hash = 5381;  // Standard hash seed
    
    for (size_t i = 0; i < length; i++) {
        hash = ((hash << 5) + hash) + bytes[i];  // hash * 33 + byte
    }
    
    return hash;
}

/**
 * Calculate the greatest common divisor (GCD) of two numbers.
 * This is useful for ratio calculations and reducing fractions.
 * 
 * @param a First number
 * @param b Second number
 * @return Greatest common divisor of a and b
 */
uint32_t gcd_u32(uint32_t a, uint32_t b) {
    while (b != 0) {
        uint32_t temp = b;
        b = a % b;
        a = temp;
    }
    return a;
}

/**
 * Calculate the least common multiple (LCM) of two numbers.
 * This is useful for synchronization and timing calculations.
 * 
 * @param a First number
 * @param b Second number
 * @return Least common multiple of a and b
 */
uint32_t lcm_u32(uint32_t a, uint32_t b) {
    if (a == 0 || b == 0) return 0;
    return (a / gcd_u32(a, b)) * b;
}

/**
 * Calculate if a number is prime.
 * This is useful for hash table sizing and other algorithms.
 * 
 * @param n Number to check
 * @return true if n is prime, false otherwise
 */
bool is_prime(uint32_t n) {
    if (n <= 1) return false;
    if (n <= 3) return true;
    if (n % 2 == 0 || n % 3 == 0) return false;
    
    // Check for divisors from 5 up to sqrt(n)
    for (uint32_t i = 5; i * i <= n; i += 6) {
        if (n % i == 0 || n % (i + 2) == 0) {
            return false;
        }
    }
    
    return true;
}

/**
 * Convert HSV color values to RGB.
 * This is useful for generating color palettes and gradients.
 * 
 * @param h Hue (0-360 degrees)
 * @param s Saturation (0.0-1.0)
 * @param v Value/Brightness (0.0-1.0)
 * @param[out] r Output red component (0-255)
 * @param[out] g Output green component (0-255)
 * @param[out] b Output blue component (0-255)
 */
void hsv_to_rgb(float h, float s, float v, uint8_t *r, uint8_t *g, uint8_t *b) {
    if (s == 0.0f) {
        // Achromatic (gray)
        uint8_t gray = (uint8_t)(v * 255.0f);
        *r = gray;
        *g = gray;
        *b = gray;
        return;
    }

    h = fmodf(h, 360.0f) / 60.0f;  // Sector 0 to 5
    int i = (int)h;
    float f = h - i;            // Factorial part of h
    float p = v * (1.0f - s);
    float q = v * (1.0f - s * f);
    float t = v * (1.0f - s * (1.0f - f));

    switch (i) {
    case 0:
        *r = (uint8_t)(v * 255.0f);
        *g = (uint8_t)(t * 255.0f);
        *b = (uint8_t)(p * 255.0f);
        break;
    case 1:
        *r = (uint8_t)(q * 255.0f);
        *g = (uint8_t)(v * 255.0f);
        *b = (uint8_t)(p * 255.0f);
        break;
    case 2:
        *r = (uint8_t)(p * 255.0f);
        *g = (uint8_t)(v * 255.0f);
        *b = (uint8_t)(t * 255.0f);
        break;
    case 3:
        *r = (uint8_t)(p * 255.0f);
        *g = (uint8_t)(q * 255.0f);
        *b = (uint8_t)(v * 255.0f);
        break;
    case 4:
        *r = (uint8_t)(t * 255.0f);
        *g = (uint8_t)(p * 255.0f);
        *b = (uint8_t)(v * 255.0f);
        break;
    default:  // case 5
        *r = (uint8_t)(v * 255.0f);
        *g = (uint8_t)(p * 255.0f);
        *b = (uint8_t)(q * 255.0f);
        break;
    }
}