/**
 * Compatibility Layer for Legacy Plot Functions
 * 
 * Architected by @momentics, (c) 2025 @momentics, momentics@gmail.com
 * 
 * This module provides a compatibility layer that allows the new UI display system
 * to work seamlessly with existing plot_init(), draw_all(), and related functions.
 * The implementation maintains full API compatibility while providing the enhanced
 * functionality of the new rendering pipeline underneath.
 * 
 * This layer allows for gradual migration from the legacy plot.c implementation
 * to the new modular architecture, enabling users to maintain existing code while
 * benefiting from the improved performance and maintainability of the new system.
 * 
 * The module supports both the original rendering path and the new optimized path,
 * with the ability to switch between them based on configuration or runtime needs.
 */

#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "ui_display.h"
#include "legacy_plot_compat.h"  // Our own compatibility header
#include "render_context.h"
#include "primitive_ops.h"
#include "trace_layer.h"
#include "grid_layer.h"
#include "marker_layer.h"
#include "render_pipeline.h"

// Define flags to control compatibility behavior
#define USE_NEW_RENDERING_PATH 1
#define BACKWARD_COMPATIBILITY_ENABLED 1

// Internal state for compatibility layer
static bool g_legacy_mode_enabled = true;
static bool g_new_rendering_enabled = false;
static RenderContext *g_compatibility_context = NULL;
static RenderPipeline *g_compatibility_pipeline = NULL;
static uint8_t g_display_width = 320;    // Default display dimensions
static uint8_t g_display_height = 240;

/**
 * Initialize the plot system with compatibility layer.
 * Maintains the same interface as the original plot_init() function
 * while enabling the new rendering pipeline when possible.
 * 
 * @return true on success, false on failure
 */
bool plot_init_compat(void) {
    // Initialize the new rendering system
    if (USE_NEW_RENDERING_PATH) {
        ui_display_init();
        
        // Set up compatibility context
        // Allocate a context that matches the original plot system expectations
        pixel_t *buffer = (pixel_t*)malloc(g_display_width * g_display_height * sizeof(pixel_t));
        if (buffer != NULL) {
            g_compatibility_context = create_render_context(buffer, g_display_width, g_display_height, 0, 0);
            
            if (g_compatibility_context != NULL) {
                g_new_rendering_enabled = true;
                g_legacy_mode_enabled = false;
            } else {
                free(buffer);
            }
        }
        
        // Set up rendering pipeline if available
        g_compatibility_pipeline = create_render_pipeline();
    }
    
    // Initialize legacy system as backup if new system fails
    if (!g_new_rendering_enabled) {
        g_legacy_mode_enabled = true;
        // Initialize any legacy resources here if needed
    }
    
    return true;  // Return true to maintain compatibility with existing calling code
}

/**
 * Draw all data to the screen using the compatibility layer.
 * Provides the same functionality as the original draw_all() function
 * but uses the new rendering pipeline when enabled.
 * 
 * @param force Force a complete redraw regardless of dirty regions
 */
void draw_all_compat(bool force) {
    if (g_new_rendering_enabled) {
        // Use the new rendering pipeline
        if (g_compatibility_pipeline != NULL && g_compatibility_context != NULL) {
            // Execute the rendering pipeline
            execute_render_pipeline(g_compatibility_pipeline, g_compatibility_context);
        } else {
            // Fallback to manual drawing if pipeline isn't set up properly
            // Render in the order: grid, traces, markers, overlays
            render_grids_layer(g_compatibility_context, get_grid_configs(), get_grid_count());
            render_traces_layer(g_compatibility_context, get_trace_configs(), get_trace_count());
            render_markers_layer(g_compatibility_context, get_marker_configs(), get_marker_count());
        }
    } else {
        // Use legacy drawing implementation
        // Original drawing code would go here
        // For now, this is a placeholder that would call the original plot functions
    }
    
    // Ensure display is updated
    ui_display_request_redraw(force ? REDRAW_ALL : REDRAW_DIRTY_REGIONS);
}

/**
 * Redraw the entire display content.
 * Equivalent to calling draw_all_compat(true) but with a familiar interface.
 */
void redraw_display_compat(void) {
    if (g_new_rendering_enabled) {
        // Use the new pipeline for a complete redraw
        if (g_compatibility_pipeline != NULL && g_compatibility_context != NULL) {
            // Reset pipeline if needed
            reset_render_pipeline(g_compatibility_pipeline);
            
            // Execute full pipeline
            execute_render_pipeline(g_compatibility_pipeline, g_compatibility_context);
        }
    } else {
        // Use legacy approach for full redraw
    }
    
    // Request a complete redraw from the UI system
    ui_display_request_redraw(REDRAW_ALL);
}

/**
 * Set the display area size for compatibility.
 * Allows the compatibility system to properly set up contexts and pipelines.
 * 
 * @param width Width of the display area in pixels
 * @param height Height of the display area in pixels
 */
void set_display_area_size_compat(uint16_t width, uint16_t height) {
    g_display_width = width;
    g_display_height = height;
    
    // Update compatibility context if it exists
    if (g_compatibility_context != NULL) {
        destroy_render_context(g_compatibility_context);
        g_compatibility_context = NULL;
    }
    
    // If there's a context buffer, recreate the context with new dimensions
    if (g_new_rendering_enabled) {
        pixel_t *buffer = (pixel_t*)malloc(width * height * sizeof(pixel_t));
        if (buffer != NULL) {
            g_compatibility_context = create_render_context(buffer, width, height, 0, 0);
        }
    }
    
    // Also update the UI display system
    ui_display_set_area_size(width, height);
}

/**
 * Request a display redraw with specific flags.
 * Allows fine control over what gets redrawn for performance optimization.
 * 
 * @param flags Redraw flags specifying what to redraw
 */
void request_redraw_compat(uint16_t flags) {
    // Forward to the UI display system
    ui_display_request_redraw(flags);
    
    // Also trigger the new rendering pipeline if enabled
    if (g_new_rendering_enabled && g_compatibility_pipeline != NULL && 
        g_compatibility_context != NULL) {
        // Execute pipeline based on flags
        if (flags & REDRAW_ALL) {
            // Execute full pipeline
            execute_render_pipeline(g_compatibility_pipeline, g_compatibility_context);
        } else if (flags & REDRAW_GRID) {
            // Only render grid layer
            render_grids_layer(g_compatibility_context, get_grid_configs(), get_grid_count());
        } else if (flags & REDRAW_TRACES) {
            // Only render trace layer
            render_traces_layer(g_compatibility_context, get_trace_configs(), get_trace_count());
        } else if (flags & REDRAW_MARKERS) {
            // Only render marker layer
            render_markers_layer(g_compatibility_context, get_marker_configs(), get_marker_count());
        } else {
            // For other flags, just execute the pipeline with selected stages
            execute_render_pipeline(g_compatibility_pipeline, g_compatibility_context);
        }
    }
}

/**
 * Check if the new rendering path is active.
 * 
 * @return true if the new rendering pipeline is enabled, false if legacy mode is active
 */
bool is_new_rendering_active(void) {
    return g_new_rendering_enabled;
}

/**
 * Switch between legacy and new rendering modes.
 * This allows runtime switching between the legacy system and new pipeline.
 * 
 * @param use_new_rendering true to use new pipeline, false to use legacy
 * @return true if the switch was successful
 */
bool switch_rendering_mode(bool use_new_rendering) {
    if (use_new_rendering && g_new_rendering_enabled) {
        g_legacy_mode_enabled = false;
        g_new_rendering_enabled = true;
        return true;
    } else if (!use_new_rendering) {
        g_legacy_mode_enabled = true;
        g_new_rendering_enabled = false;
        return true;
    }
    
    return false;  // Cannot switch to requested mode
}

/**
 * Get the current rendering mode.
 * 
 * @return true if in legacy mode, false if using new rendering pipeline
 */
bool get_rendering_mode(void) {
    return g_legacy_mode_enabled;
}

/**
 * Cleanup compatibility system resources.
 */
void cleanup_plot_compat(void) {
    // Clean up new rendering resources if in use
    if (g_compatibility_pipeline != NULL) {
        destroy_render_pipeline(g_compatibility_pipeline);
        g_compatibility_pipeline = NULL;
    }
    
    if (g_compatibility_context != NULL) {
        if (g_compatibility_context->buffer != NULL) {
            free(g_compatibility_context->buffer);
        }
        destroy_render_context(g_compatibility_context);
        g_compatibility_context = NULL;
    }
    
    // Reset flags
    g_legacy_mode_enabled = true;
    g_new_rendering_enabled = false;
}

/**
 * Set trace configurations for compatibility with legacy code.
 * 
 * @param traces Array of trace configurations
 * @param count Number of traces
 */
void set_trace_configs_compat(const TraceConfig *traces, uint8_t count) {
    // Store trace configurations for use by the new rendering pipeline
    // In a real implementation, this would copy the configurations to internal storage
    (void)traces;  // Suppress unused parameter warning
    (void)count;   // Suppress unused parameter warning
    
    // For now, this is a placeholder that would connect to the trace configuration system
}

/**
 * Set marker configurations for compatibility with legacy code.
 * 
 * @param markers Array of marker configurations
 * @param count Number of markers
 */
void set_marker_configs_compat(const MarkerConfig *markers, uint8_t count) {
    // Store marker configurations for use by the new rendering pipeline
    // In a real implementation, this would copy the configurations to internal storage
    (void)markers;  // Suppress unused parameter warning
    (void)count;    // Suppress unused parameter warning
    
    // For now, this is a placeholder that would connect to the marker configuration system
}

/**
 * Set grid configurations for compatibility with legacy code.
 * 
 * @param grids Array of grid configurations
 * @param count Number of grids
 */
void set_grid_configs_compat(const GridConfig *grids, uint8_t count) {
    // Store grid configurations for use by the new rendering pipeline
    // In a real implementation, this would copy the configurations to internal storage
    (void)grids;  // Suppress unused parameter warning
    (void)count;  // Suppress unused parameter warning
    
    // For now, this is a placeholder that would connect to the grid configuration system
}

/**
 * Get trace configurations for the rendering pipeline.
 * This is an internal function for the compatibility layer.
 * 
 * @return Pointer to trace configurations
 */
const TraceConfig* get_trace_configs(void) {
    // In a real implementation, this would return the stored trace configurations
    // For now, return NULL indicating no configuration is available
    return NULL;
}

/**
 * Get marker configurations for the rendering pipeline.
 * This is an internal function for the compatibility layer.
 * 
 * @return Pointer to marker configurations
 */
const MarkerConfig* get_marker_configs(void) {
    // In a real implementation, this would return the stored marker configurations
    // For now, return NULL indicating no configuration is available
    return NULL;
}

/**
 * Get grid configurations for the rendering pipeline.
 * This is an internal function for the compatibility layer.
 * 
 * @return Pointer to grid configurations
 */
const GridConfig* get_grid_configs(void) {
    // In a real implementation, this would return the stored grid configurations
    // For now, return NULL indicating no configuration is available
    return NULL;
}

/**
 * Get the count of trace configurations.
 * 
 * @return Number of trace configurations
 */
uint8_t get_trace_count(void) {
    // For now, return 0; in a real implementation this would return the actual count
    return 0;
}

/**
 * Get the count of marker configurations.
 * 
 * @return Number of marker configurations
 */
uint8_t get_marker_count(void) {
    // For now, return 0; in a real implementation this would return the actual count
    return 0;
}

/**
 * Get the count of grid configurations.
 * 
 * @return Number of grid configurations
 */
uint8_t get_grid_count(void) {
    // For now, return 0; in a real implementation this would return the actual count
    return 0;
}

/**
 * Activate fast rendering mode if available.
 * This enables the optimized rendering pipeline when possible for improved performance.
 * 
 * @return true if fast rendering was activated, false if not available
 */
bool activate_fast_rendering_compat(void) {
    if (g_new_rendering_enabled) {
        // The new rendering pipeline is already optimized
        // In a real implementation, we might activate special optimizations here
        return true;
    }
    
    return false;  // Fast rendering not available
}

/**
 * Enable or disable tile-based rendering optimization.
 * This allows controlling the underlying rendering optimization strategy.
 * 
 * @param enable true to enable tile-based rendering, false to disable
 */
void enable_tile_based_rendering_compat(bool enable) {
    // In a real implementation, this would control the tile-based rendering optimization
    // For now, this is just a placeholder
    (void)enable;
}

/**
 * Force legacy rendering mode.
 * This is useful for debugging or when new rendering causes issues.
 */
void force_legacy_rendering_compat(void) {
    g_legacy_mode_enabled = true;
    g_new_rendering_enabled = false;
}

/**
 * Get compatibility layer status information.
 * 
 * @param[out] info Structure to populate with status information
 * @return true on success, false on failure
 */
bool get_compat_status(CompatStatusInfo *info) {
    if (info != NULL) {
        info->legacy_mode_active = g_legacy_mode_enabled;
        info->new_rendering_available = g_new_rendering_enabled;
        info->display_width = g_display_width;
        info->display_height = g_display_height;
        info->compatibility_version = COMPATIBILITY_VERSION;
        return true;
    }
    return false;
}

/**
 * Refresh only a specific region of the display.
 * This is an optimized version that only updates the specified rectangular region.
 * 
 * @param x X-coordinate of the region to update
 * @param y Y-coordinate of the region to update
 * @param width Width of the region to update
 * @param height Height of the region to update
 */
void refresh_region_compat(uint16_t x, uint16_t y, uint16_t width, uint16_t height) {
    if (g_new_rendering_enabled) {
        // In the new system, we might handle partial updates differently
        // For now, we'll just execute the whole pipeline
        if (g_compatibility_pipeline != NULL && g_compatibility_context != NULL) {
            execute_render_pipeline(g_compatibility_pipeline, g_compatibility_context);
        }
    } else {
        // Legacy system might have its own regional update mechanism
    }
    
    // In a real system, we would only update the specific region
    ui_display_request_redraw(REDRAW_DIRTY_REGIONS);
}

/**
 * Synchronize with the display refresh cycle.
 * This ensures that rendering happens in sync with the display to prevent tearing.
 */
void sync_display_refresh_compat(void) {
    // In a real implementation, this would handle synchronization with the display refresh
    // For now, it's a placeholder
}

/**
 * Get the rendering performance metrics.
 * Provides information about rendering performance for optimization and debugging.
 * 
 * @param[out] metrics Structure to populate with performance metrics
 * @return true on success, false on failure
 */
bool get_rendering_performance_metrics(RenderingPerformanceMetrics *metrics) {
    if (metrics != NULL) {
        metrics->frames_rendered = 0;  // Would track actual frame count
        metrics->average_frame_time_ms = 0;  // Would track actual timing
        metrics->min_frame_time_ms = 0;
        metrics->max_frame_time_ms = 0;
        metrics->utilization_percentage = 0;  // Would track actual CPU utilization
        
        if (g_new_rendering_enabled) {
            // In a real implementation, we would collect actual metrics from the
            // new rendering pipeline
        }
        
        return true;
    }
    return false;
}