/**
 * Hardware-Specific Backend for F072 Platform
 * 
 * Architected by @momentics, (c) 2025 @momentics, momentics@gmail.com
 * 
 * This module provides hardware-optimized rendering functions specifically for the 
 * STM32F072 platform. The F072 uses an ARM Cortex-M0 processor without FPU, so
 * this implementation focuses on efficient integer arithmetic and minimal resource
 * usage. The backend interfaces with the LCD controller and handles platform-specific
 * optimizations for the display system.
 * 
 * Key features:
 * - Optimized rendering functions for Cortex-M0 architecture
 * - Efficient memory access patterns for limited flash/RAM
 * - Integration with SPI/I2S display controller for tile-based updates
 * - Minimal dynamic allocation with static buffers
 * - Efficient DMA operations for LCD display updates
 */

#ifndef _BACKEND_F072_H_
#define _BACKEND_F072_H_

#include <stdint.h>
#include <stdbool.h>
#include "../core/render_context.h"

// Platform-specific definitions for F072
#define PLATFORM_NAME "STM32F072"
#define HAS_FLOATING_POINT_UNIT 0
#define PROCESSOR_ARCHITECTURE "ARM Cortex-M0"
#define OPTIMIZED_FOR_SPEED 0  // F072 has limited flash space

// Backend operations structure for F072 platform
typedef struct {
    /**
     * Initialize the F072-specific display backend.
     * Sets up SPI/I2S controller, DMA channels, and timing parameters.
     */
    bool (*init)(void);
    
    /**
     * Configure the display for F072 platform.
     * Optimizes settings based on F072's capabilities and limitations.
     */
    void (*configure_display)(uint16_t width, uint16_t height);
    
    /**
     * Render a cell/tile to the F072 display using optimized methods.
     * Uses platform-specific DMA operations for efficient updates.
     */
    void (*render_cell)(RenderContext *ctx, uint16_t x, uint16_t y);
    
    /**
     * Flush pending display operations for F072.
     * Ensures all buffered operations are completed.
     */
    void (*flush_display)(void);
    
    /**
     * Handle platform-specific pixel format conversions.
     * F072 might have specific pixel format requirements.
     */
    pixel_t (*convert_pixel_format)(uint32_t color);
    
    /**
     * Optimize drawing operations for the F072's limited processing power.
     * May use simplified algorithms compared to F303 implementation.
     */
    void (*optimize_for_performance)(void);
} F072BackendOps;

/**
 * Get the backend operations structure for F072 platform.
 * Provides access to all F072-specific rendering functions.
 * 
 * @return Pointer to F072 backend operations structure
 */
const F072BackendOps* get_f072_backend_ops(void);

/**
 * Initialize the F072-specific backend.
 * Performs platform-specific initialization and optimization.
 * 
 * @return true on success, false on failure
 */
bool f072_backend_init(void);

/**
 * Render a tile to the F072 display with hardware-optimized operations.
 * This function performs platform-specific optimizations for tile rendering.
 * 
 * @param ctx Render context containing the tile data
 * @param x Absolute X position in display coordinates
 * @param y Absolute Y position in display coordinates
 */
void f072_render_tile(const RenderContext *ctx, uint16_t x, uint16_t y);

/**
 * Configure the display system based on F072 capabilities.
 * Sets up optimal timing and configuration settings for this platform.
 * 
 * @param width Display width in pixels
 * @param height Display height in pixels
 * @param refresh_rate Target refresh rate in Hz
 */
void f072_configure_display(uint16_t width, uint16_t height, uint16_t refresh_rate);

/**
 * Handle low-power considerations specific to F072.
 * Optimizes display operations to reduce power consumption on battery-powered device.
 */
void f072_handle_power_optimization(void);

/**
 * Get platform-specific limits and capabilities.
 * Returns information about what this platform can handle efficiently.
 * 
 * @param[out] max_buffer_size Maximum recommended buffer size
 * @param[out] has_acceleration Whether hardware acceleration is available
 * @param[out] pixel_formats Supported pixel formats
 */
void f072_get_capabilities(uint16_t *max_buffer_size, bool *has_acceleration, uint8_t *pixel_formats);

#endif // _BACKEND_F072_H_