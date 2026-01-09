/**
 * Fast Rendering Modes Module Header
 * 
 * Architected by @momentics, (c) 2025 @momentics, momentics@gmail.com
 * 
 * This module provides optional fast rendering modes that offer enhanced performance
 * at the cost of visual fidelity. Different modes are available to suit various
 * performance requirements and resource constraints. The implementation is designed
 * to work seamlessly with the existing rendering pipeline while enabling significant
 * performance gains in scenarios where maximum speed is required over maximum quality.
 * 
 * Key features include:
 * - Multiple quality/performance trade-off modes
 * - Automatic adaptation based on performance metrics
 * - Manual control over rendering quality settings
 * - Frame skipping for higher apparent refresh rates
 * - Simplified drawing operations for better performance
 * - Resource-conscious operation for constrained systems
 */

#ifndef _FAST_RENDERING_MODES_H_
#define _FAST_RENDERING_MODES_H_

#include <stdint.h>
#include <stdbool.h>
#include "render_context.h"
#include "render_pipeline.h"

// Fast rendering mode options
typedef enum {
    FAST_RENDER_OFF = 0,        // Normal rendering without optimizations
    FAST_RENDER_LOW_DETAIL,     // Reduced detail rendering (thinner lines, fewer elements)
    FAST_RENDER_SKIP_FRAMES,    // Skip rendering of some frames to achieve higher refresh
    FAST_RENDER_SIMPLE_DRAW,    // Use simple drawing operations (no anti-aliasing, etc.)
    FAST_RENDER_ADAPTIVE        // Adaptive quality based on performance measurements
} FastRenderMode;

// Rendering quality level options
typedef enum {
    RENDER_QUALITY_HIGH = 0,   // Highest quality, lowest performance
    RENDER_QUALITY_NORMAL,     // Balanced quality and performance
    RENDER_QUALITY_LOW         // Lower quality, highest performance
} RenderQualityLevel;

// Configuration structure for fast rendering
typedef struct {
    FastRenderMode mode;                   // Current fast rendering mode
    RenderQualityLevel quality_level;       // Rendering quality level
    bool adaptive_quality_enabled;         // Whether adaptive quality adjustment is enabled
    uint8_t frame_skip_interval;           // Interval for frame skipping mode
    uint32_t current_frame_count;          // Counter for frame skipping
    bool tile_processing_enabled;          // Whether tile-based processing is enabled
    bool complex_operations_disabled;      // Whether complex operations are disabled
    uint32_t max_render_time_us;           // Maximum time per render operation in microseconds
} FastRenderingConfig;

/**
 * Initialize the fast rendering system.
 * Sets up configuration structures and prepares fast rendering modes.
 * 
 * @return true on success, false on failure
 */
bool fast_render_init(void);

/**
 * Activate a specific fast rendering mode.
 * Applies the optimizations associated with the specified mode.
 * 
 * @param mode The fast rendering mode to activate
 * @return true if the mode was successfully activated, false otherwise
 */
bool activate_fast_render_mode(FastRenderMode mode);

/**
 * Render using the currently active fast rendering mode.
 * Applies the optimizations associated with the active mode during rendering.
 * 
 * @param ctx Render context to draw to
 * @param pipeline Render pipeline to use
 * @return true if rendering was successful, false on failure
 */
bool render_with_fast_modes(RenderContext *ctx, RenderPipeline *pipeline);

/**
 * Get the current fast rendering configuration.
 * 
 * @param[out] config Output structure to populate with configuration
 * @return true on success, false on failure
 */
bool get_fast_render_config(FastRenderingConfig *config);

/**
 * Set the fast rendering configuration.
 * 
 * @param config New configuration to apply
 * @return true on success, false on failure
 */
bool set_fast_render_config(const FastRenderingConfig *config);

/**
 * Calculate whether the system is under performance pressure.
 * This helps determine if fast rendering modes should be activated automatically.
 * 
 * @return true if system is under performance pressure, false otherwise
 */
bool is_system_under_performance_pressure(void);

/**
 * Automatically adjust rendering mode based on system performance.
 * This enables adaptive rendering that responds to system load automatically.
 */
void auto_adjust_render_mode(void);

/**
 * Get the current rendering quality level.
 * 
 * @return Current rendering quality level
 */
RenderQualityLevel get_current_quality_level(void);

/**
 * Set the maximum allowable render time for adaptive mode.
 * 
 * @param max_time_us Maximum rendering time in microseconds
 */
void set_adaptive_render_target_time(uint32_t max_time_us);

/**
 * Render grid with low detail (fewer lines).
 * 
 * @param ctx Render context to draw to
 */
void render_grid_low_detail(RenderContext *ctx);

/**
 * Render grid with simple operations (no anti-aliasing).
 * 
 * @param ctx Render context to draw to
 */
void render_grid_simple(RenderContext *ctx);

/**
 * Render traces with low detail mode.
 * 
 * @param ctx Render context to draw to
 */
void render_traces_low_detail(RenderContext *ctx);

/**
 * Render traces with simple drawing operations.
 * 
 * @param ctx Render context to draw to
 */
void render_traces_simple(RenderContext *ctx);

/**
 * Render markers with low detail mode.
 * 
 * @param ctx Render context to draw to
 */
void render_markers_low_detail(RenderContext *ctx);

/**
 * Render markers with simple drawing operations.
 * 
 * @param ctx Render context to draw to
 */
void render_markers_simple(RenderContext *ctx);

/**
 * Render with adaptive quality based on performance measurements.
 * Automatically adjusts rendering quality based on how long previous frames took.
 * 
 * @param ctx Render context to draw to
 * @param pipeline Render pipeline to use
 * @return true on success, false on failure
 */
bool render_with_adaptive_quality(RenderContext *ctx, RenderPipeline *pipeline);

#endif // _FAST_RENDERING_MODES_H_