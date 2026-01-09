/**
 * Generic Backend Implementation for Cross-Platform Rendering
 * 
 * Architected by @momentics, (c) 2025 @momentics, momentics@gmail.com
 * 
 * This implementation provides platform-agnostic interfaces that automatically select
 * the appropriate platform-specific optimizations. The implementation detects the current
 * hardware at runtime and configures the rendering system to take advantage of each
 * platform's specific capabilities while maintaining a consistent interface for the
 * rendering pipeline.
 * 
 * The generic backend acts as a facade that delegates to hardware-specific implementations,
 * ensuring optimal performance and feature availability on each platform without requiring
 * changes to the higher-level rendering code.
 */

#include <stdlib.h>
#include <string.h>
#include "generic_backend.h"

// Include platform-specific headers
#ifdef NANOVNA_F303
#include "f303_backend.h"
#else
#include "f072_backend.h"  // Default to F072 for non-F303 builds
#endif

// Current platform detection
static HardwarePlatform current_platform = PLATFORM_UNKNOWN;

// Function pointers to platform-specific implementations
static bool (*platform_init)(void) = NULL;
static void (*platform_configure_display)(uint16_t width, uint16_t height) = NULL;
static void (*platform_render_tile)(RenderContext *ctx, uint16_t x, uint16_t y) = NULL;
static void (*platform_flush_display)(void) = NULL;
static pixel_t (*platform_convert_color)(uint32_t color) = NULL;
static void (*platform_optimize_performance)(void) = NULL;
static void (*platform_get_capabilities)(uint16_t *max_buffer_size, bool *hardware_acceleration, 
                                       uint8_t *features) = NULL;

/**
 * Initialize the generic backend by detecting the current platform and 
 * initializing the appropriate platform-specific backend.
 * 
 * @return true on success, false on failure
 */
static bool generic_init_impl(void) {
#ifdef NANOVNA_F303
    current_platform = PLATFORM_F303;
    const F303BackendOps *ops = get_f303_backend_ops();
    if (ops != NULL) {
        platform_init = ops->init;
        platform_configure_display = ops->configure_display;
        platform_render_tile = ops->render_cell;
        platform_flush_display = ops->flush_display;
        platform_convert_color = ops->convert_pixel_format;
        platform_optimize_performance = ops->optimize_for_performance;
        
        // Cast the more specific function to the generic form
        platform_get_capabilities = (void (*)(uint16_t*, bool*, uint8_t*))f303_get_capabilities;
        
        if (platform_init != NULL) {
            return platform_init();
        }
    }
#else
    // Default to F072
    current_platform = PLATFORM_F072;
    const F072BackendOps *ops = get_f072_backend_ops();
    if (ops != NULL) {
        platform_init = ops->init;
        platform_configure_display = ops->configure_display;
        platform_render_tile = ops->render_cell;
        platform_flush_display = ops->flush_display;
        platform_convert_color = ops->convert_pixel_format;
        platform_optimize_performance = ops->optimize_for_performance;
        
        // Cast the more specific function to the generic form
        platform_get_capabilities = (void (*)(uint16_t*, bool*, uint8_t*))f072_get_capabilities;
        
        if (platform_init != NULL) {
            return platform_init();
        }
    }
#endif
    
    // If we couldn't get platform functions, use defaults
    current_platform = PLATFORM_UNKNOWN;
    return false;
}

/**
 * Configure the display using platform-appropriate settings.
 */
static void generic_configure_display_impl(uint16_t width, uint16_t height) {
    if (platform_configure_display != NULL) {
        platform_configure_display(width, height);
    }
}

/**
 * Render a tile using the platform-specific implementation.
 */
static void generic_render_tile_impl(RenderContext *ctx, uint16_t x, uint16_t y) {
    if (platform_render_tile != NULL) {
        platform_render_tile(ctx, x, y);
    }
}

/**
 * Flush the display using platform-specific methods.
 */
static void generic_flush_display_impl(void) {
    if (platform_flush_display != NULL) {
        platform_flush_display();
    }
}

/**
 * Convert color using platform-optimized methods.
 */
static pixel_t generic_convert_color_impl(uint32_t color) {
    if (platform_convert_color != NULL) {
        return platform_convert_color(color);
    }
    // Default conversion if platform function not available
    uint8_t r = (uint8_t)((color >> 16) & 0xFF);
    uint8_t g = (uint8_t)((color >> 8) & 0xFF);
    uint8_t b = (uint8_t)(color & 0xFF);
    return (pixel_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
}

/**
 * Optimize performance using platform-appropriate techniques.
 */
static void generic_optimize_performance_impl(void) {
    if (platform_optimize_performance != NULL) {
        platform_optimize_performance();
    }
}

/**
 * Get capabilities using platform-specific functions.
 */
static void generic_get_capabilities_impl(uint16_t *max_buffer_size, bool *hardware_acceleration, 
                                         uint8_t *features) {
    if (platform_get_capabilities != NULL) {
        platform_get_capabilities(max_buffer_size, hardware_acceleration, features);
    } else {
        // Default values if platform function not available
        if (max_buffer_size != NULL) *max_buffer_size = 0;
        if (hardware_acceleration != NULL) *hardware_acceleration = false;
        if (features != NULL) *features = 0;
    }
}

// Static instance of generic backend operations
static const GenericBackendOps generic_backend_ops = {
    .init = generic_init_impl,
    .configure_display = generic_configure_display_impl,
    .render_tile = generic_render_tile_impl,
    .flush_display = generic_flush_display_impl,
    .convert_color = generic_convert_color_impl,
    .optimize_performance = generic_optimize_performance_impl,
    .get_capabilities = generic_get_capabilities_impl
};

// Implementation of public API functions
const GenericBackendOps* get_generic_backend_ops(void) {
    return &generic_backend_ops;
}

bool backend_init(void) {
    return generic_init_impl();
}

HardwarePlatform get_current_platform(void) {
    return current_platform;
}

void backend_render_tile(const RenderContext *ctx, uint16_t x, uint16_t y) {
    if (ctx != NULL) {
        // Cast away const for platform compatibility (we don't modify the context in platform functions)
        RenderContext *mutable_ctx = (RenderContext *)ctx;
        generic_render_tile_impl(mutable_ctx, x, y);
    }
}

void backend_configure_display(uint16_t width, uint16_t height, uint16_t refresh_rate) {
    (void)refresh_rate;  // Suppress unused parameter warning
    generic_configure_display_impl(width, height);
}

void backend_flush_display(void) {
    generic_flush_display_impl();
}

pixel_t backend_convert_color(uint32_t color) {
    return generic_convert_color_impl(color);
}

void backend_optimize_performance(void) {
    generic_optimize_performance_impl();
}

void backend_get_capabilities(uint16_t *max_buffer_size, bool *has_hardware_acceleration,
                             uint8_t *supported_features) {
    generic_get_capabilities_impl(max_buffer_size, has_hardware_acceleration, supported_features);
}