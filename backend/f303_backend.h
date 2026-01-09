/**
 * Hardware-Specific Backend for F303 Platform
 * 
 * Architected by @momentics, (c) 2025 @momentics, momentics@gmail.com
 * 
 * This module provides hardware-optimized rendering functions specifically for the 
 * STM32F303 platform. The F303 uses an ARM Cortex-M4 processor with FPU, allowing
 * for more sophisticated rendering algorithms and floating-point operations where
 * beneficial. This implementation takes advantage of the F303's enhanced capabilities
 * while maintaining compatibility with the tile-based rendering approach.
 * 
 * Key features:
 * - FPU-accelerated rendering operations for complex transformations
 * - More sophisticated anti-aliasing and smoothing algorithms
 * - Higher throughput DMA operations
 * - Better support for complex mathematical operations
 * - Optimized for higher performance while maintaining memory efficiency
 */

#ifndef _BACKEND_F303_H_
#define _BACKEND_F303_H_

#include <stdint.h>
#include <stdbool.h>
#include <arm_math.h>  // Include CMSIS DSP library for FPU operations
#include "../core/render_context.h"

// Platform-specific definitions for F303
#define PLATFORM_NAME "STM32F303"
#define HAS_FLOATING_POINT_UNIT 1
#define PROCESSOR_ARCHITECTURE "ARM Cortex-M4 with FPU"
#define OPTIMIZED_FOR_SPEED 1  // F303 has more flash space, can afford speed optimizations

// Backend operations structure for F303 platform
typedef struct {
    /**
     * Initialize the F303-specific display backend.
     * Sets up SPI/I2S controller, DMA channels, and timing parameters with F303 optimizations.
     */
    bool (*init)(void);
    
    /**
     * Configure the display for F303 platform.
     * Optimizes settings based on F303's enhanced capabilities.
     */
    void (*configure_display)(uint16_t width, uint16_t height);
    
    /**
     * Render a cell/tile to the F303 display using FPU-optimized methods.
     * Leverages floating-point operations for more accurate rendering.
     */
    void (*render_cell)(RenderContext *ctx, uint16_t x, uint16_t y);
    
    /**
     * Flush pending display operations for F303 with potential hardware acceleration.
     */
    void (*flush_display)(void);
    
    /**
     * Handle platform-specific pixel format conversions with potential FPU optimization.
     */
    pixel_t (*convert_pixel_format)(uint32_t color);
    
    /**
     * Optimize drawing operations leveraging F303's FPU and enhanced instruction set.
     * May use more sophisticated algorithms compared to F072 implementation.
     */
    void (*optimize_for_performance)(void);
} F303BackendOps;

/**
 * Get the backend operations structure for F303 platform.
 * Provides access to all F303-specific rendering functions.
 * 
 * @return Pointer to F303 backend operations structure
 */
const F303BackendOps* get_f303_backend_ops(void);

#endif // _BACKEND_F303_H_

/**
 * Initialize the F303-specific backend.
 * Performs platform-specific initialization and optimization using FPU capabilities.
 * 
 * @return true on success, false on failure
 */
bool f303_backend_init(void);

/**
 * Render a tile to the F303 display with hardware-optimized FPU operations.
 * This function performs platform-specific optimizations leveraging the F303's FPU.
 * 
 * @param ctx Render context containing the tile data
 * @param x Absolute X position in display coordinates
 * @param y Absolute Y position in display coordinates
 */
void f303_render_tile(const RenderContext *ctx, uint16_t x, uint16_t y);

/**
 * Configure the display system based on F303 capabilities.
 * Sets up optimal timing and configuration settings for this platform, leveraging extra resources.
 * 
 * @param width Display width in pixels
 * @param height Display height in pixels
 * @param refresh_rate Target refresh rate in Hz
 */
void f303_configure_display(uint16_t width, uint16_t height, uint16_t refresh_rate);

/**
 * Handle advanced rendering operations using F303's FPU.
 * Implements more sophisticated algorithms where floating-point precision is beneficial.
 */
void f303_advanced_rendering_ops(void);

/**
 * Get platform-specific limits and enhanced capabilities.
 * Returns information about what the F303 platform can handle with its superior capabilities.
 * 
 * @param[out] max_buffer_size Maximum recommended buffer size for optimal performance
 * @param[out] has_fpu_acceleration Whether FPU acceleration is available and utilized
 * @param[out] enhanced_features Available enhanced rendering features
 */
void f303_get_capabilities(uint16_t *max_buffer_size, bool *has_fpu_acceleration, uint8_t *enhanced_features);

/**
 * Perform FPU-accelerated mathematical operations for complex rendering tasks.
 * Useful for Smith charts, polar plots, and other math-intensive graphical elements.
 * 
 * @param[in] input Input data for computation
 * @param[out] output Output buffer for results
 * @param count Number of elements to process
 */
void f303_fpu_math_operations(const float *input, float *output, uint16_t count);

#endif // _BACKEND_F303_H_