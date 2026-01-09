/**
 * Compatibility Layer for Legacy Plot Functions
 * 
 * Architected by @momentics, (c) 2025 @momentics, momentics@gmail.com
 * 
 * This header provides the interface for the compatibility layer that allows the new UI display system
 * to work seamlessly with existing plot_init(), draw_all(), and related functions. The API maintains
 * full compatibility with existing code while providing the enhanced functionality of the new
 * rendering pipeline underneath.
 * 
 * The module supports both the original rendering path and the new optimized path, with the ability
 * to switch between them based on configuration or runtime needs. This enables gradual migration
 * from the legacy system while maintaining all existing functionality.
 */

#ifndef _LEGACY_PLOT_COMPAT_H_
#define _LEGACY_PLOT_COMPAT_H_

#include <stdint.h>
#include <stdbool.h>
#include "render_context.h"

// Compatibility version for tracking compatibility layer updates
#define COMPATIBILITY_VERSION 1.0

// Define flags for different compatibility behaviors
#define USE_NEW_RENDERING_PATH 1
#define BACKWARD_COMPATIBILITY_ENABLED 1

// Redraw flags for request_redraw_compat function
#define REDRAW_ALL 0x01
#define REDRAW_GRID 0x02
#define REDRAW_TRACES 0x04
#define REDRAW_MARKERS 0x08
#define REDRAW_DIRTY_REGIONS 0x10
#define REDRAW_OVERLAYS 0x20

// Structure to hold compatibility status information
typedef struct {
    bool legacy_mode_active;           // True if legacy rendering is active
    bool new_rendering_available;      // True if new rendering system is available
    uint16_t display_width;            // Current display width
    uint16_t display_height;           // Current display height
    float compatibility_version;       // Version of the compatibility layer
} CompatStatusInfo;

// Structure for rendering performance metrics
typedef struct {
    uint32_t frames_rendered;           // Total frames rendered
    uint16_t average_frame_time_ms;     // Average time per frame in milliseconds
    uint16_t min_frame_time_ms;         // Minimum frame render time
    uint16_t max_frame_time_ms;         // Maximum frame render time
    uint8_t utilization_percentage;      // CPU utilization percentage for rendering
} RenderingPerformanceMetrics;

/**
 * Initialize the plot system with compatibility layer.
 * Maintains the same interface as the original plot_init() function
 * while enabling the new rendering pipeline when possible.
 * 
 * @return true on success, false on failure
 */
bool plot_init_compat(void);

/**
 * Draw all data to the screen using the compatibility layer.
 * Provides the same functionality as the original draw_all() function
 * but uses the new rendering pipeline when enabled.
 * 
 * @param force Force a complete redraw regardless of dirty regions
 */
void draw_all_compat(bool force);

/**
 * Redraw the entire display content.
 * Equivalent to calling draw_all_compat(true) but with a familiar interface.
 */
void redraw_display_compat(void);

/**
 * Set the display area size for compatibility.
 * Allows the compatibility system to properly set up contexts and pipelines.
 * 
 * @param width Width of the display area in pixels
 * @param height Height of the display area in pixels
 */
void set_display_area_size_compat(uint16_t width, uint16_t height);

/**
 * Request a display redraw with specific flags.
 * Allows fine control over what gets redrawn for performance optimization.
 * 
 * @param flags Redraw flags specifying what to redraw
 */
void request_redraw_compat(uint16_t flags);

/**
 * Check if the new rendering path is active.
 * 
 * @return true if the new rendering pipeline is enabled, false if legacy mode is active
 */
bool is_new_rendering_active(void);

/**
 * Switch between legacy and new rendering modes.
 * This allows runtime switching between the legacy system and new pipeline.
 * 
 * @param use_new_rendering true to use new pipeline, false to use legacy
 * @return true if the switch was successful
 */
bool switch_rendering_mode(bool use_new_rendering);

/**
 * Get the current rendering mode.
 * 
 * @return true if in legacy mode, false if using new rendering pipeline
 */
bool get_rendering_mode(void);

/**
 * Cleanup compatibility system resources.
 */
void cleanup_plot_compat(void);

/**
 * Set trace configurations for compatibility with legacy code.
 * 
 * @param traces Array of trace configurations
 * @param count Number of traces
 */
void set_trace_configs_compat(const TraceConfig *traces, uint8_t count);

/**
 * Set marker configurations for compatibility with legacy code.
 * 
 * @param markers Array of marker configurations
 * @param count Number of markers
 */
void set_marker_configs_compat(const MarkerConfig *markers, uint8_t count);

/**
 * Set grid configurations for compatibility with legacy code.
 * 
 * @param grids Array of grid configurations
 * @param count Number of grids
 */
void set_grid_configs_compat(const GridConfig *grids, uint8_t count);

/**
 * Get trace configurations for the rendering pipeline.
 * This is an internal function for the compatibility layer.
 * 
 * @return Pointer to trace configurations
 */
const TraceConfig* get_trace_configs(void);

/**
 * Get marker configurations for the rendering pipeline.
 * This is an internal function for the compatibility layer.
 * 
 * @return Pointer to marker configurations
 */
const MarkerConfig* get_marker_configs(void);

/**
 * Get grid configurations for the rendering pipeline.
 * This is an internal function for the compatibility layer.
 * 
 * @return Pointer to grid configurations
 */
const GridConfig* get_grid_configs(void);

/**
 * Get the count of trace configurations.
 * 
 * @return Number of trace configurations
 */
uint8_t get_trace_count(void);

/**
 * Get the count of marker configurations.
 * 
 * @return Number of marker configurations
 */
uint8_t get_marker_count(void);

/**
 * Get the count of grid configurations.
 * 
 * @return Number of grid configurations
 */
uint8_t get_grid_count(void);

/**
 * Activate fast rendering mode if available.
 * This enables the optimized rendering pipeline when possible for improved performance.
 * 
 * @return true if fast rendering was activated, false if not available
 */
bool activate_fast_rendering_compat(void);

/**
 * Enable or disable tile-based rendering optimization.
 * This allows controlling the underlying rendering optimization strategy.
 * 
 * @param enable true to enable tile-based rendering, false to disable
 */
void enable_tile_based_rendering_compat(bool enable);

/**
 * Force legacy rendering mode.
 * This is useful for debugging or when new rendering causes issues.
 */
void force_legacy_rendering_compat(void);

/**
 * Get compatibility layer status information.
 * 
 * @param[out] info Structure to populate with status information
 * @return true on success, false on failure
 */
bool get_compat_status(CompatStatusInfo *info);

/**
 * Refresh only a specific region of the display.
 * This is an optimized version that only updates the specified rectangular region.
 * 
 * @param x X-coordinate of the region to update
 * @param y Y-coordinate of the region to update
 * @param width Width of the region to update
 * @param height Height of the region to update
 */
void refresh_region_compat(uint16_t x, uint16_t y, uint16_t width, uint16_t height);

/**
 * Synchronize with the display refresh cycle.
 * This ensures that rendering happens in sync with the display to prevent tearing.
 */
void sync_display_refresh_compat(void);

/**
 * Get the rendering performance metrics.
 * Provides information about rendering performance for optimization and debugging.
 * 
 * @param[out] metrics Structure to populate with performance metrics
 * @return true on success, false on failure
 */
bool get_rendering_performance_metrics(RenderingPerformanceMetrics *metrics);

#endif // _LEGACY_PLOT_COMPAT_H_