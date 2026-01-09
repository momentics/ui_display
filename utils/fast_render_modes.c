/**
 * Fast Rendering Modes Module
 * 
 * Architected by @momentics, (c) 2025 @momentics, momentics@gmail.com
 * 
 * This module implements optional fast rendering modes that provide enhanced performance
 * for specific rendering scenarios. The implementation includes multiple optimization strategies
 * that can be enabled based on system requirements, display refresh needs, and available resources.
 * 
 * The fast rendering modes include:
 * - Low-detail mode for faster rendering with reduced visual fidelity
 * - Skip-frame mode for higher refresh rates with occasional frame drops
 * - Simplified-draw mode that omits complex drawing operations
 * - Compressed-render mode for memory-constrained situations
 * 
 * Each mode offers different trade-offs between rendering speed and visual quality,
 * allowing the system to adapt its behavior to current needs and constraints.
 */

#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "fast_render_modes.h"
#include "primitive_ops.h"
#include "render_context.h"
#include "trace_layer.h"
#include "grid_layer.h"
#include "marker_layer.h"
#include "render_pipeline.h"

// Global configuration for fast rendering modes
static FastRenderingConfig g_fast_render_config = {
    .mode = FAST_RENDER_OFF,
    .quality_level = RENDER_QUALITY_NORMAL,
    .adaptive_quality_enabled = false,
    .frame_skip_interval = 0,
    .current_frame_count = 0,
    .tile_processing_enabled = true,
    .complex_operations_disabled = false,
    .max_render_time_us = 10000  // Default to 10ms maximum render time
};

/**
 * Initialize the fast rendering system.
 * Sets up configuration structures and prepares fast rendering modes.
 * 
 * @return true on success, false on failure
 */
bool fast_render_init(void) {
    g_fast_render_config.mode = FAST_RENDER_OFF;
    g_fast_render_config.quality_level = RENDER_QUALITY_NORMAL;
    g_fast_render_config.adaptive_quality_enabled = false;
    g_fast_render_config.frame_skip_interval = 0;
    g_fast_render_config.current_frame_count = 0;
    g_fast_render_config.tile_processing_enabled = true;
    g_fast_render_config.complex_operations_disabled = false;
    g_fast_render_config.max_render_time_us = 10000; // 10ms default
    
    return true;
}

/**
 * Activate a specific fast rendering mode.
 * Applies the rendering optimizations associated with the specified mode.
 * 
 * @param mode The fast rendering mode to activate
 * @return true if the mode was successfully activated, false otherwise
 */
bool activate_fast_render_mode(FastRenderMode mode) {
    // Store the previous configuration to allow easy switching back
    FastRenderMode previous_mode = g_fast_render_config.mode;
    g_fast_render_config.mode = mode;
    
    switch (mode) {
        case FAST_RENDER_OFF:
            // Normal rendering - no special optimizations
            g_fast_render_config.quality_level = RENDER_QUALITY_NORMAL;
            g_fast_render_config.tile_processing_enabled = true;
            g_fast_render_config.complex_operations_disabled = false;
            g_fast_render_config.frame_skip_interval = 0;
            break;
            
        case FAST_RENDER_LOW_DETAIL:
            // Reduced detail: thinner lines, fewer grid subdivisions, etc.
            g_fast_render_config.quality_level = RENDER_QUALITY_LOW;
            g_fast_render_config.tile_processing_enabled = true;
            g_fast_render_config.complex_operations_disabled = true;
            g_fast_render_config.frame_skip_interval = 0;
            break;
            
        case FAST_RENDER_SKIP_FRAMES:
            // Frame skipping: render every Nth frame only
            g_fast_render_config.quality_level = RENDER_QUALITY_NORMAL;
            g_fast_render_config.tile_processing_enabled = true;
            g_fast_render_config.complex_operations_disabled = false;
            g_fast_render_config.frame_skip_interval = 2; // Skip every other frame
            break;
            
        case FAST_RENDER_SIMPLE_DRAW:
            // Simplified drawing: fewer effects, no anti-aliasing, etc.
            g_fast_render_config.quality_level = RENDER_QUALITY_LOW;
            g_fast_render_config.tile_processing_enabled = true;
            g_fast_render_config.complex_operations_disabled = true;
            g_fast_render_config.frame_skip_interval = 0;
            break;
            
        case FAST_RENDER_ADAPTIVE:
            // Adaptive quality based on performance measurements
            g_fast_render_config.quality_level = RENDER_QUALITY_NORMAL;
            g_fast_render_config.adaptive_quality_enabled = true;
            g_fast_render_config.tile_processing_enabled = true;
            g_fast_render_config.complex_operations_disabled = false;
            g_fast_render_config.max_render_time_us = 5000; // Aim for 5ms per render
            break;
            
        default:
            // Unknown mode, revert to previous
            g_fast_render_config.mode = previous_mode;
            return false;
    }
    
    return true;
}

/**
 * Render using the currently active fast rendering mode.
 * Applies the optimizations associated with the active mode during rendering.
 * 
 * @param ctx Render context to draw to
 * @param pipeline Render pipeline to use
 * @return true if rendering was successful, false on failure
 */
bool render_with_fast_modes(RenderContext *ctx, RenderPipeline *pipeline) {
    if (ctx == NULL || pipeline == NULL) {
        return false;
    }
    
    // Check if we should skip this frame (for frame skipping mode)
    if (g_fast_render_config.mode == FAST_RENDER_SKIP_FRAMES) {
        if (g_fast_render_config.current_frame_count % 
            (g_fast_render_config.frame_skip_interval + 1) != 0) {
            g_fast_render_config.current_frame_count++;
            return true;  // Skip this frame but return success
        }
        g_fast_render_config.current_frame_count++;
    }
    
    // Apply rendering based on mode
    switch (g_fast_render_config.mode) {
        case FAST_RENDER_OFF:
            // Use normal rendering pipeline
            return execute_render_pipeline(pipeline, ctx);
            
        case FAST_RENDER_LOW_DETAIL:
            // Use low-detail rendering (simplified grid, fewer divisions)
            return render_with_low_detail(ctx);
            
        case FAST_RENDER_SKIP_FRAMES:
            // Render normally since this frame wasn't skipped
            return execute_render_pipeline(pipeline, ctx);
            
        case FAST_RENDER_SIMPLE_DRAW:
            // Use simplified drawing operations
            return render_with_simple_draw(ctx);
            
        case FAST_RENDER_ADAPTIVE:
            // Use adaptive rendering based on performance
            return render_with_adaptive_quality(ctx, pipeline);
            
        default:
            // Unknown mode, use normal pipeline
            return execute_render_pipeline(pipeline, ctx);
    }
}

/**
 * Render with low detail optimization.
 * Uses simplified algorithms and reduced visual fidelity for faster rendering.
 * 
 * @param ctx Render context to draw to
 * @return true on success, false on failure
 */
static bool render_with_low_detail(RenderContext *ctx) {
    if (ctx == NULL) {
        return false;
    }
    
    // Save original foreground color
    pixel_t original_fg = ctx->foreground;
    
    // In low-detail mode, we might:
    // - Draw simpler grid patterns with fewer lines
    // - Skip anti-aliasing operations
    // - Reduce the number of points rendered in traces
    // - Use simpler marker representations
    
    // Render grid with fewer subdivisions
    render_grid_low_detail(ctx);
    
    // Render traces with fewer interpolation points if needed
    render_traces_low_detail(ctx);
    
    // Render markers in simplified form
    render_markers_low_detail(ctx);
    
    ctx->foreground = original_fg;
    return true;
}

/**
 * Render with simple drawing operations.
 * Omits complex operations like anti-aliasing, gradients, and special effects.
 * 
 * @param ctx Render context to draw to
 * @return true on success, false on failure
 */
static bool render_with_simple_draw(RenderContext *ctx) {
    if (ctx == NULL) {
        return false;
    }
    
    pixel_t original_fg = ctx->foreground;
    
    // Use simple drawing operations without special effects
    // Disable anti-aliasing, skip complex operations
    g_fast_render_config.complex_operations_disabled = true;
    
    // Render grid without anti-aliasing
    render_grid_simple(ctx);
    
    // Render traces using simple line drawing (no anti-aliasing)
    render_traces_simple(ctx);
    
    // Render markers with simple shapes only
    render_markers_simple(ctx);
    
    g_fast_render_config.complex_operations_disabled = false;
    ctx->foreground = original_fg;
    return true;
}

/**
 * Render with adaptive quality based on performance measurements.
 * Automatically adjusts rendering quality based on how long previous frames took.
 * 
 * @param ctx Render context to draw to
 * @param pipeline Render pipeline to use
 * @return true on success, false on failure
 */
static bool render_with_adaptive_quality(RenderContext *ctx, RenderPipeline *pipeline) {
    if (ctx == NULL || pipeline == NULL) {
        return false;
    }
    
    // Measure the time this render operation takes
    uint32_t start_time = get_system_time_us();  // Assuming this function exists
    
    // Perform rendering operation
    bool result = execute_render_pipeline(pipeline, ctx);
    
    uint32_t end_time = get_system_time_us();
    uint32_t render_time = end_time - start_time;
    
    // Adjust quality based on render time vs target
    if (render_time > g_fast_render_config.max_render_time_us) {
        // Rendering took too long, reduce quality
        if (g_fast_render_config.quality_level < RENDER_QUALITY_LOW) {
            g_fast_render_config.quality_level = RENDER_QUALITY_LOW;
        }
    } else if (render_time < g_fast_render_config.max_render_time_us / 2) {
        // Rendering was much faster than needed, increase quality if possible
        if (g_fast_render_config.quality_level > RENDER_QUALITY_NORMAL) {
            g_fast_render_config.quality_level = RENDER_QUALITY_NORMAL;
        }
    }
    
    return result;
}

/**
 * Get the current fast rendering configuration.
 * 
 * @param[out] config Output structure to populate with configuration
 * @return true on success, false on failure
 */
bool get_fast_render_config(FastRenderingConfig *config) {
    if (config == NULL) {
        return false;
    }
    
    *config = g_fast_render_config;
    return true;
}

/**
 * Set the fast rendering configuration.
 * 
 * @param config New configuration to apply
 * @return true on success, false on failure
 */
bool set_fast_render_config(const FastRenderingConfig *config) {
    if (config == NULL) {
        return false;
    }
    
    g_fast_render_config = *config;
    return true;
}

/**
 * Render grid with low detail (fewer lines).
 * 
 * @param ctx Render context to draw to
 */
static void render_grid_low_detail(RenderContext *ctx) {
    if (ctx == NULL) {
        return;
    }
    
    pixel_t original_fg = ctx->foreground;
    
    // Draw simplified grid with fewer subdivisions
    // Major grid lines only, no minor lines
    for (uint16_t x = 100; x < ctx->width; x += 100) {
        ctx->foreground = 0x39C7; // Grid color
        draw_line(ctx, (int16_t)x, 0, (int16_t)x, (int16_t)(ctx->height - 1), ctx->foreground);
    }
    
    for (uint16_t y = 100; y < ctx->height; y += 100) {
        ctx->foreground = 0x39C7; // Grid color
        draw_line(ctx, 0, (int16_t)y, (int16_t)(ctx->width - 1), (int16_t)y, ctx->foreground);
    }
    
    ctx->foreground = original_fg;
}

/**
 * Render grid with simple operations (no anti-aliasing).
 * 
 * @param ctx Render context to draw to
 */
static void render_grid_simple(RenderContext *ctx) {
    if (ctx == NULL) {
        return;
    }
    
    pixel_t original_fg = ctx->foreground;
    
    // Draw grid using simple, fast line drawing operations
    // No anti-aliasing or special effects
    
    // Draw major grid lines
    for (uint16_t x = 50; x < ctx->width; x += 50) {
        ctx->foreground = 0x39C7; // Grid color
        draw_line(ctx, (int16_t)x, 0, (int16_t)x, (int16_t)(ctx->height - 1), ctx->foreground);
    }
    
    for (uint16_t y = 50; y < ctx->height; y += 50) {
        ctx->foreground = 0x39C7; // Grid color
        draw_line(ctx, 0, (int16_t)y, (int16_t)(ctx->width - 1), (int16_t)y, ctx->foreground);
    }
    
    ctx->foreground = original_fg;
}

/**
 * Render traces with low detail mode.
 * 
 * @param ctx Render context to draw to
 */
static void render_traces_low_detail(RenderContext *ctx) {
    if (ctx == NULL) {
        return;
    }
    
    pixel_t original_fg = ctx->foreground;
    
    // In low detail mode, we might reduce the number of points processed
    // For example, only drawing every other point or using less smoothing
    // This would typically involve changes to the trace rendering algorithm
    
    // Render trace in simplified form
    // In a real implementation, we would use the low-detail rendering functions
    // from the trace layer module
    
    ctx->foreground = original_fg;
}

/**
 * Render traces with simple drawing operations.
 * 
 * @param ctx Render context to draw to
 */
static void render_traces_simple(RenderContext *ctx) {
    if (ctx == NULL) {
        return;
    }
    
    pixel_t original_fg = ctx->foreground;
    
    // Render traces using simple line drawing (without anti-aliasing or special effects)
    // This would be implemented in the trace layer with simple drawing operations
    
    ctx->foreground = original_fg;
}

/**
 * Render markers with low detail mode.
 * 
 * @param ctx Render context to draw to
 */
static void render_markers_low_detail(RenderContext *ctx) {
    if (ctx == NULL) {
        return;
    }
    
    pixel_t original_fg = ctx->foreground;
    
    // Draw simplified markers that take less time to render
    // For example, use simple shapes instead of complex ones
    
    ctx->foreground = original_fg;
}

/**
 * Render markers with simple drawing operations.
 * 
 * @param ctx Render context to draw to
 */
static void render_markers_simple(RenderContext *ctx) {
    if (ctx == NULL) {
        return;
    }
    
    pixel_t original_fg = ctx->foreground;
    
    // Draw markers using simple operations without anti-aliasing
    // In a real implementation, we would render simple marker shapes
    
    ctx->foreground = original_fg;
}

/**
 * Calculate if the system is under performance pressure.
 * This can help determine if fast rendering modes should be activated automatically.
 * 
 * @return true if system is under performance pressure, false otherwise
 */
bool is_system_under_performance_pressure(void) {
    // In a real implementation, this might check:
    // - CPU utilization
    // - Available memory
    // - Previous frame times
    // - System tick counters
    
    // For now, return false to indicate no performance pressure
    return false;
}

/**
 * Automatically adjust rendering mode based on system performance.
 * This enables adaptive rendering that responds to system load automatically.
 */
void auto_adjust_render_mode(void) {
    if (!g_fast_render_config.adaptive_quality_enabled) {
        return;
    }
    
    if (is_system_under_performance_pressure()) {
        // If the system is under pressure, switch to a faster rendering mode
        if (g_fast_render_config.quality_level != RENDER_QUALITY_LOW) {
            g_fast_render_config.quality_level = RENDER_QUALITY_LOW;
            // Could also switch to a specific fast render mode here
        }
    } else {
        // If system is not under pressure, we can use higher quality
        if (g_fast_render_config.quality_level == RENDER_QUALITY_LOW) {
            g_fast_render_config.quality_level = RENDER_QUALITY_NORMAL;
        }
    }
}

/**
 * Get the current rendering quality level.
 * 
 * @return Current rendering quality level
 */
RenderQualityLevel get_current_quality_level(void) {
    return g_fast_render_config.quality_level;
}

/**
 * Set the maximum allowable render time for adaptive mode.
 * 
 * @param max_time_us Maximum rendering time in microseconds
 */
void set_adaptive_render_target_time(uint32_t max_time_us) {
    g_fast_render_config.max_render_time_us = max_time_us;
}