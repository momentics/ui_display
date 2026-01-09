/**
 * Debugging and Visualization Utilities Implementation
 * 
 * Architected by @momentics, (c) 2025 @momentics, momentics@gmail.com
 * 
 * This module provides debugging and visualization utilities for the embedded display system.
 * The implementation includes tools to help developers visualize the state of the rendering
 * system, debug rendering issues, and analyze performance. These utilities are designed
 * to be compiled in only when debugging is enabled, minimizing impact on production builds.
 * 
 * The module includes:
 * - Visual grid and tile boundary overlays for debugging layout issues
 * - Performance visualization tools to show bottlenecks
 * - Memory usage visualization
 * - Debug information rendering for development and testing
 * 
 * All debugging features can be toggled at compile-time to avoid impacting production builds.
 */

#include <stdio.h>
#include <string.h>
#include "debug_visualization.h"
#include "primitive_ops.h"
#include "resource_monitor.h"

#ifdef DEBUG_VISUALIZATION_ENABLED

// Static debug configuration
static DebugVisualizationConfig g_debug_config = {
    .show_tile_boundaries = false,
    .show_performance_overlay = false,
    .show_memory_usage = false,
    .show_coordinate_axes = false,
    .grid_overlay_enabled = false,
    .perf_counter_display = false,
    .log_level = DEBUG_LOG_INFO
};

// Performance visualization variables
static volatile uint32_t g_frame_times[MAX_FRAME_TIMES];
static volatile uint16_t g_frame_time_index = 0;
static volatile uint16_t g_frame_count = 0;

/**
 * Initialize the debugging and visualization system.
 * Sets up any necessary data structures for debugging visualization tools.
 * 
 * @return true on success, false on failure
 */
bool debug_visualization_init(void) {
    // Initialize frame time tracking
    for (int i = 0; i < MAX_FRAME_TIMES; i++) {
        g_frame_times[i] = 0;
    }
    
    g_frame_time_index = 0;
    g_frame_count = 0;
    
    // Initialize the debug configuration
    g_debug_config.show_tile_boundaries = false;
    g_debug_config.show_performance_overlay = false;
    g_debug_config.show_memory_usage = false;
    g_debug_config.show_coordinate_axes = false;
    g_debug_config.grid_overlay_enabled = false;
    g_debug_config.perf_counter_display = false;
    g_debug_config.log_level = DEBUG_LOG_INFO;
    
    return true;
}

/**
 * Render debug visualization overlays to the provided context.
 * This function adds visual debugging elements to the context based on the current debug configuration.
 * 
 * @param ctx Render context to draw debug overlays to
 */
void render_debug_overlays(RenderContext *ctx) {
    if (ctx == NULL || !g_debug_config.enabled) {
        return;
    }
    
    pixel_t original_fg = ctx->foreground;
    
    // Draw tile boundaries if enabled
    if (g_debug_config.show_tile_boundaries) {
        render_tile_boundaries_debug(ctx);
    }
    
    // Draw coordinate axes if enabled
    if (g_debug_config.show_coordinate_axes) {
        render_coordinate_axes_debug(ctx);
    }
    
    // Draw grid overlay if enabled
    if (g_debug_config.grid_overlay_enabled) {
        render_grid_overlay_debug(ctx);
    }
    
    // Draw performance overlay if enabled
    if (g_debug_config.show_performance_overlay) {
        render_performance_overlay_debug(ctx);
    }
    
    // Draw memory usage if enabled
    if (g_debug_config.show_memory_usage) {
        render_memory_usage_debug(ctx);
    }
    
    // Draw FPS counter if enabled
    if (g_debug_config.perf_counter_display) {
        render_fps_counter_debug(ctx);
    }
    
    ctx->foreground = original_fg;
}

/**
 * Render tile boundary visualization for debugging layout issues.
 * Draws visual boundaries around tiles to help debug tile-based rendering problems.
 * 
 * @param ctx Render context to draw to
 */
void render_tile_boundaries_debug(RenderContext *ctx) {
    if (ctx == NULL) {
        return;
    }
    
    ctx->foreground = 0xF800; // Red color for tile boundaries
    
    // Draw borders around the context area to visualize tile boundaries
    draw_rect(ctx, 0, 0, ctx->width, ctx->height, ctx->foreground);
    
    // If tile size is defined, draw internal grid lines
#ifdef TILE_SIZE_DEBUG
    for (uint16_t x = TILE_SIZE_DEBUG; x < ctx->width; x += TILE_SIZE_DEBUG) {
        draw_line(ctx, (int16_t)x, 0, (int16_t)x, (int16_t)(ctx->height - 1), ctx->foreground);
    }
    
    for (uint16_t y = TILE_SIZE_DEBUG; y < ctx->height; y += TILE_SIZE_DEBUG) {
        draw_line(ctx, 0, (int16_t)y, (int16_t)(ctx->width - 1), (int16_t)y, ctx->foreground);
    }
#endif
}

/**
 * Render coordinate axis visualization for debugging positioning issues.
 * Draws X and Y axes with labeled coordinates to help debug positioning.
 * 
 * @param ctx Render context to draw to
 */
void render_coordinate_axes_debug(RenderContext *ctx) {
    if (ctx == NULL) {
        return;
    }
    
    ctx->foreground = 0x07E0; // Green color for axes
    
    // Draw X-axis (horizontal line at top)
    draw_line(ctx, 0, 0, (int16_t)(ctx->width - 1), 0, ctx->foreground);
    
    // Draw Y-axis (vertical line at left)
    draw_line(ctx, 0, 0, 0, (int16_t)(ctx->height - 1), ctx->foreground);
    
    // Draw coordinate labels at intervals
    for (uint16_t x = 32; x < ctx->width; x += 32) {
        if (x < ctx->width) {
            // Draw small tick mark
            if (x < ctx->width && 2 < ctx->height) {
                draw_pixel(ctx, x, 0);
                draw_pixel(ctx, x, 1);
            }
        }
    }
    
    for (uint16_t y = 32; y < ctx->height; y += 32) {
        if (y < ctx->height) {
            // Draw small tick mark
            if (2 < ctx->width && y < ctx->height) {
                draw_pixel(ctx, 0, y);
                draw_pixel(ctx, 1, y);
            }
        }
    }
}

/**
 * Render grid overlay for debugging alignment issues.
 * Draws a fine grid to assist with visual alignment and positioning.
 * 
 * @param ctx Render context to draw to
 */
void render_grid_overlay_debug(RenderContext *ctx) {
    if (ctx == NULL) {
        return;
    }
    
    ctx->foreground = 0x8410; // Dim yellow for grid overlay
    
    // Draw grid lines at 16-pixel intervals
    for (uint16_t x = 16; x < ctx->width; x += 16) {
        if (x < ctx->width) {
            draw_line(ctx, (int16_t)x, 0, (int16_t)x, (int16_t)(ctx->height - 1), ctx->foreground);
        }
    }
    
    for (uint16_t y = 16; y < ctx->height; y += 16) {
        if (y < ctx->height) {
            draw_line(ctx, 0, (int16_t)y, (int16_t)(ctx->width - 1), (int16_t)y, ctx->foreground);
        }
    }
}

/**
 * Render performance statistics overlay showing timing and resource usage.
 * Displays critical performance metrics directly on the screen for real-time monitoring.
 * 
 * @param ctx Render context to draw to
 */
void render_performance_overlay_debug(RenderContext *ctx) {
    if (ctx == NULL) {
        return;
    }
    
    // We don't have font rendering capabilities in this simplified implementation,
    // so we'll draw simple visual indicators
    
    ctx->foreground = 0xFFE0; // Yellow for performance indicators
    
    // Draw a simple frame time visualization
    // Each column represents a frame time (scaled to context height)
    uint16_t num_cols = (ctx->width < MAX_FRAME_TIMES) ? ctx->width : MAX_FRAME_TIMES;
    uint16_t col_width = (num_cols > 0) ? ctx->width / num_cols : 1;
    
    // Draw frame time bars from the history
    for (uint16_t i = 0; i < num_cols && i < MAX_FRAME_TIMES; i++) {
        uint16_t hist_index = (g_frame_time_index + i) % MAX_FRAME_TIMES;
        uint32_t frame_time = g_frame_times[hist_index];
        
        // Scale frame time to fit in context height (with some scaling factor)
        uint16_t bar_height = (frame_time > 0) ? 
                             (uint16_t)((frame_time * ctx->height) / 20000) : 0; // Assuming max 20ms as 100% of height
        if (bar_height > ctx->height) bar_height = ctx->height;  // Cap at context height
        
        // Draw bar with scaled height
        uint16_t col_start = (uint16_t)(i * col_width);
        uint16_t bar_width = (col_start + col_width <= ctx->width) ? col_width : (ctx->width - col_start);
        
        for (uint16_t h = 0; h < bar_height && (ctx->height - 1 - h) >= 0; h++) {
            for (uint16_t w = 0; w < bar_width; w++) {
                if ((col_start + w) < ctx->width && (ctx->height - 1 - h) < ctx->height) {
                    draw_pixel(ctx, (uint16_t)(col_start + w), (uint16_t)(ctx->height - 1 - h));
                }
            }
        }
    }
}

/**
 * Render memory usage visualization showing resource consumption graphically.
 * Provides a visual indication of memory consumption for debugging memory pressure issues.
 * 
 * @param ctx Render context to draw to
 */
void render_memory_usage_debug(RenderContext *ctx) {
    if (ctx == NULL) {
        return;
    }
    
    ResourceStats stats;
    if (!get_resource_stats(&stats)) {
        return;
    }
    
    ctx->foreground = 0x1F00; // Red tones for memory usage
    
    // Draw a memory usage indicator at the bottom of the context
    uint16_t usage_percent = stats.ram_utilization_percent;
    uint16_t meter_width = (uint16_t)((usage_percent * ctx->width) / 100);
    
    // Draw background (unused memory) in blue
    pixel_t bg_color = 0x001F; // Blue
    for (uint16_t y = ctx->height - 5; y < ctx->height; y++) {
        for (uint16_t x = 0; x < ctx->width; x++) {
            draw_pixel(ctx, x, y, bg_color);
        }
    }
    
    // Draw used memory portion in red tones
    ctx->foreground = 0x1F00; // Red
    for (uint16_t y = ctx->height - 5; y < ctx->height; y++) {
        for (uint16_t x = 0; x < meter_width; x++) {
            draw_pixel(ctx, x, y);
        }
    }
    
    // Draw a border around the memory meter
    ctx->foreground = 0xFFFF; // White border
    draw_rect(ctx, 0, (uint16_t)(ctx->height - 5), ctx->width, 5, ctx->foreground);
}

/**
 * Render FPS counter on the display for performance monitoring.
 * Shows the current frames per second in a corner of the display.
 * 
 * @param ctx Render context to draw to
 */
void render_fps_counter_debug(RenderContext *ctx) {
    if (ctx == NULL) {
        return;
    }
    
    // Calculate current FPS based on recent frame times
    uint32_t avg_frame_time = 0;
    uint16_t valid_count = 0;
    
    for (int i = 0; i < MAX_FRAME_TIMES; i++) {
        if (g_frame_times[i] > 0) {
            avg_frame_time += g_frame_times[i];
            valid_count++;
        }
    }
    
    if (valid_count > 0) {
        avg_frame_time /= valid_count;
        
        // Calculate FPS (assuming frame_time is in microseconds)
        uint16_t fps = (avg_frame_time > 0) ? (uint16_t)(1000000 / avg_frame_time) : 0;
        
        // Draw a simple FPS visualization using pixels
        ctx->foreground = (fps > 30) ? 0x07E0 : (fps > 15) ? 0xFFE0 : 0xF800; // Green if >30, yellow if >15, red otherwise
        
        // Visualize FPS as pixels in top-left corner
        uint16_t fps_display = (fps > ctx->width) ? ctx->width : fps;
        
        for (uint16_t i = 0; i < fps_display && i < ctx->width && i < 5; i++) {
            for (uint16_t j = 0; j < 5 && j < ctx->height; j++) {
                draw_pixel(ctx, i, j);
            }
        }
    }
}

/**
 * Log debug information with the specified log level.
 * Outputs debug information to the configured logging destination.
 * 
 * @param level Log level for the message
 * @param fmt Format string for the message
 * @param ... Additional arguments for the format string
 */
void debug_log(DebugLogLevel level, const char *fmt, ...) {
    if (level > g_debug_config.log_level) {
        return;  // Don't log if below configured level
    }
    
    // This would normally output to a debug console/log file
    // For embedded systems without printf, this could write to a debug buffer
    (void)level;  // Suppress unused parameter warning in this simplified implementation
    (void)fmt;    // Suppress unused parameter warning in this simplified implementation
    // In a real implementation, this would format and output the message
}

/**
 * Enable or disable tile boundary visualization.
 * 
 * @param enable true to enable tile boundary visualization, false to disable
 */
void enable_tile_boundary_debug(bool enable) {
    g_debug_config.show_tile_boundaries = enable;
}

/**
 * Enable or disable coordinate axis visualization.
 * 
 * @param enable true to enable coordinate axis visualization, false to disable
 */
void enable_coordinate_axis_debug(bool enable) {
    g_debug_config.show_coordinate_axes = enable;
}

/**
 * Enable or disable grid overlay visualization.
 * 
 * @param enable true to enable grid overlay visualization, false to disable
 */
void enable_grid_overlay_debug(bool enable) {
    g_debug_config.grid_overlay_enabled = enable;
}

/**
 * Enable or disable performance overlay visualization.
 * 
 * @param enable true to enable performance overlay, false to disable
 */
void enable_performance_overlay_debug(bool enable) {
    g_debug_config.show_performance_overlay = enable;
}

/**
 * Enable or disable memory usage visualization.
 * 
 * @param enable true to enable memory usage visualization, false to disable
 */
void enable_memory_usage_debug(bool enable) {
    g_debug_config.show_memory_usage = enable;
}

/**
 * Enable or disable FPS counter display.
 * 
 * @param enable true to enable FPS counter display, false to disable
 */
void enable_fps_counter_debug(bool enable) {
    g_debug_config.perf_counter_display = enable;
}

/**
 * Set the debug logging level.
 * 
 * @param level New log level to set
 */
void set_debug_log_level(DebugLogLevel level) {
    g_debug_config.log_level = level;
}

/**
 * Update frame timing for performance visualization.
 * This should be called at the end of each frame rendering to track frame times.
 * 
 * @param frame_time_us Time taken to render the frame in microseconds
 */
void update_frame_timing(uint32_t frame_time_us) {
    g_frame_times[g_frame_time_index] = frame_time_us;
    g_frame_time_index = (g_frame_time_index + 1) % MAX_FRAME_TIMES;
    g_frame_count++;
}

/**
 * Get the current debugging configuration.
 * 
 * @param[out] config Output structure to populate with current debug configuration
 */
void get_debug_config(DebugVisualizationConfig *config) {
    if (config != NULL) {
        *config = g_debug_config;
    }
}

/**
 * Set the debugging configuration.
 * 
 * @param config New debug configuration to apply
 */
void set_debug_config(const DebugVisualizationConfig *config) {
    if (config != NULL) {
        g_debug_config = *config;
    }
}

/**
 * Toggle tile boundary visualization.
 */
void toggle_tile_boundary_debug(void) {
    g_debug_config.show_tile_boundaries = !g_debug_config.show_tile_boundaries;
}

/**
 * Toggle coordinate axis visualization.
 */
void toggle_coordinate_axis_debug(void) {
    g_debug_config.show_coordinate_axes = !g_debug_config.show_coordinate_axes;
}

/**
 * Toggle grid overlay visualization.
 */
void toggle_grid_overlay_debug(void) {
    g_debug_config.grid_overlay_enabled = !g_debug_config.grid_overlay_enabled;
}

/**
 * Toggle performance overlay visualization.
 */
void toggle_performance_overlay_debug(void) {
    g_debug_config.show_performance_overlay = !g_debug_config.show_performance_overlay;
}

/**
 * Toggle memory usage visualization.
 */
void toggle_memory_usage_debug(void) {
    g_debug_config.show_memory_usage = !g_debug_config.show_memory_usage;
}

/**
 * Toggle FPS counter display.
 */
void toggle_fps_counter_debug(void) {
    g_debug_config.perf_counter_display = !g_debug_config.perf_counter_display;
}

#else  // DEBUG_VISUALIZATION_ENABLED is not defined

// Empty implementations when debug visualization is disabled
bool debug_visualization_init(void) {
    return true;  // Always succeed when disabled
}

void render_debug_overlays(RenderContext *ctx) {
    (void)ctx;  // Suppress unused parameter warning
    // No operation when debug visualization is disabled
}

void render_tile_boundaries_debug(RenderContext *ctx) {
    (void)ctx;  // Suppress unused parameter warning
}

void render_coordinate_axes_debug(RenderContext *ctx) {
    (void)ctx;  // Suppress unused parameter warning
}

void render_grid_overlay_debug(RenderContext *ctx) {
    (void)ctx;  // Suppress unused parameter warning
}

void render_performance_overlay_debug(RenderContext *ctx) {
    (void)ctx;  // Suppress unused parameter warning
}

void render_memory_usage_debug(RenderContext *ctx) {
    (void)ctx;  // Suppress unused parameter warning
}

void render_fps_counter_debug(RenderContext *ctx) {
    (void)ctx;  // Suppress unused parameter warning
}

void debug_log(DebugLogLevel level, const char *fmt, ...) {
    (void)level;  // Suppress unused parameter warning
    (void)fmt;    // Suppress unused parameter warning
    // No operation when debug is disabled
}

void enable_tile_boundary_debug(bool enable) {
    (void)enable;  // Suppress unused parameter warning
}

void enable_coordinate_axis_debug(bool enable) {
    (void)enable;  // Suppress unused parameter warning
}

void enable_grid_overlay_debug(bool enable) {
    (void)enable;  // Suppress unused parameter warning
}

void enable_performance_overlay_debug(bool enable) {
    (void)enable;  // Suppress unused parameter warning
}

void enable_memory_usage_debug(bool enable) {
    (void)enable;  // Suppress unused parameter warning
}

void enable_fps_counter_debug(bool enable) {
    (void)enable;  // Suppress unused parameter warning
}

void set_debug_log_level(DebugLogLevel level) {
    (void)level;  // Suppress unused parameter warning
}

void update_frame_timing(uint32_t frame_time_us) {
    (void)frame_time_us;  // Suppress unused parameter warning
}

void get_debug_config(DebugVisualizationConfig *config) {
    if (config != NULL) {
        memset(config, 0, sizeof(DebugVisualizationConfig));  // Initialize to disabled state
    }
}

void set_debug_config(const DebugVisualizationConfig *config) {
    (void)config;  // Suppress unused parameter warning
}

void toggle_tile_boundary_debug(void) {
    // No operation when disabled
}

void toggle_coordinate_axis_debug(void) {
    // No operation when disabled
}

void toggle_grid_overlay_debug(void) {
    // No operation when disabled
}

void toggle_performance_overlay_debug(void) {
    // No operation when disabled
}

void toggle_memory_usage_debug(void) {
    // No operation when disabled
}

void toggle_fps_counter_debug(void) {
    // No operation when disabled
}

#endif // DEBUG_VISUALIZATION_ENABLED