/**
 * Debugging and Visualization Utilities Module Header
 * 
 * Architected by @momentics, (c) 2025 @momentics, momentics@gmail.com
 * 
 * This module provides debugging and visualization tools for the embedded display system.
 * It includes functions for rendering diagnostic overlays, performance visualization,
 * memory usage indicators, and other tools that aid in developing and debugging
 * the display rendering system. All functionality can be completely compiled out
 * in production builds to minimize memory and performance impact.
 * 
 * The implementation is optimized for both F072 and F303 platforms, with appropriate
 * feature sets enabled based on available resources. The module provides valuable
 * insights into system behavior without significantly impacting performance
 * when enabled.
 * 
 * Features include:
 * - Visual tile boundary indicators for layout debugging
 * - Grid overlays for alignment verification
 * - Performance visualization with timing graphs
 * - Memory utilization displays
 * - FPS counters and other metrics
 * - Configurable logging system
 */

#ifndef _DEBUG_VISUALIZATION_H_
#define _DEBUG_VISUALIZATION_H_

#include <stdint.h>
#include <stdbool.h>
#include <stdarg.h>
#include "render_context.h"

// Enable or disable debug visualization (comment out to disable)
#define DEBUG_VISUALIZATION_ENABLED 1

// Define constants for debugging features
#define MAX_FRAME_TIMES 60       // Number of frame times to keep in history
#define MAX_DEBUG_LOG_LENGTH 256 // Maximum length for debug log messages
#define DEBUG_TILE_SIZE 32       // Default tile size for boundary visualization

// Debug log level definitions
typedef enum {
    DEBUG_LOG_NONE = 0,    // No logging
    DEBUG_LOG_ERROR,       // Error messages only
    DEBUG_LOG_WARN,        // Warnings and errors
    DEBUG_LOG_INFO,        // Info, warnings and errors
    DEBUG_LOG_DEBUG,       // All messages including debug
    DEBUG_LOG_VERBOSE      // All messages including verbose detail
} DebugLogLevel;

// Configuration structure for debug visualization features
typedef struct {
    bool tile_boundaries_visible;     // Show tile boundary outlines
    bool coordinate_axes_visible;     // Show coordinate system axes
    bool grid_overlay_enabled;        // Show fine grid for alignment
    bool performance_overlay_visible; // Show performance metrics overlay
    bool memory_usage_visible;        // Show memory usage indicator
    bool fps_counter_visible;         // Show frames per second counter
    bool resource_graphs_visible;     // Show resource usage graphs
    DebugLogLevel log_level;          // Minimum level for debug output
    uint16_t overlay_x_offset;        // X offset for debug overlays
    uint16_t overlay_y_offset;        // Y offset for debug overlays
    bool enabled;                     // Whether debug visualization is enabled
} DebugVisualizationConfig;

/**
 * Initialize the debugging and visualization system.
 * Sets up data structures needed for debug visualization features.
 * 
 * @return true on success, false on failure
 */
bool debug_visualization_init(void);

/**
 * Render debug visualization overlays to the provided context.
 * Adds visual debugging elements based on the current configuration.
 * 
 * @param ctx Render context to draw debug visualizations to
 */
void render_debug_overlays(RenderContext *ctx);

/**
 * Render tile boundary visualization for debugging layout issues.
 * Draws visual boundaries around tiles to help debug rendering problems.
 * 
 * @param ctx Render context to draw to
 */
void render_tile_boundaries_debug(RenderContext *ctx);

/**
 * Render coordinate axis visualization for debugging positioning issues.
 * Draws X and Y axes with labels to help debug positioning problems.
 * 
 * @param ctx Render context to draw to
 */
void render_coordinate_axes_debug(RenderContext *ctx);

/**
 * Render grid overlay for debugging alignment issues.
 * Draws a fine grid to assist with visual alignment and positioning.
 * 
 * @param ctx Render context to draw to
 */
void render_grid_overlay_debug(RenderContext *ctx);

/**
 * Render performance statistics overlay showing timing and resource usage.
 * Displays performance metrics directly on the screen for real-time monitoring.
 * 
 * @param ctx Render context to draw to
 */
void render_performance_overlay_debug(RenderContext *ctx);

/**
 * Render memory usage visualization showing resource consumption.
 * Provides a visual indication of memory consumption for debugging memory issues.
 * 
 * @param ctx Render context to draw to
 */
void render_memory_usage_debug(RenderContext *ctx);

/**
 * Render FPS counter on the display for performance monitoring.
 * Shows the current frames per second in a corner of the display.
 * 
 * @param ctx Render context to draw to
 */
void render_fps_counter_debug(RenderContext *ctx);

/**
 * Log debug information with the specified log level.
 * Outputs debug information to the configured logging destination.
 * 
 * @param level Log level for the message
 * @param fmt Format string for the message
 * @param ... Additional arguments for the format string
 */
void debug_log(DebugLogLevel level, const char *fmt, ...);

/**
 * Enable or disable tile boundary visualization.
 * 
 * @param enable true to enable tile boundary visualization, false to disable
 */
void enable_tile_boundary_debug(bool enable);

/**
 * Enable or disable coordinate axis visualization.
 * 
 * @param enable true to enable coordinate axis visualization, false to disable
 */
void enable_coordinate_axis_debug(bool enable);

/**
 * Enable or disable grid overlay visualization.
 * 
 * @param enable true to enable grid overlay visualization, false to disable
 */
void enable_grid_overlay_debug(bool enable);

/**
 * Enable or disable performance overlay visualization.
 * 
 * @param enable true to enable performance overlay visualization, false to disable
 */
void enable_performance_overlay_debug(bool enable);

/**
 * Enable or disable memory usage visualization.
 * 
 * @param enable true to enable memory usage visualization, false to disable
 */
void enable_memory_usage_debug(bool enable);

/**
 * Enable or disable FPS counter display.
 * 
 * @param enable true to enable FPS counter display, false to disable
 */
void enable_fps_counter_debug(bool enable);

/**
 * Set the debug logging level.
 * Controls which types of debug messages are output.
 * 
 * @param level New log level to set
 */
void set_debug_log_level(DebugLogLevel level);

/**
 * Update frame timing information for performance visualization.
 * This should be called at the end of each frame rendering operation.
 * 
 * @param frame_time_us Time taken to render the frame in microseconds
 */
void update_frame_timing(uint32_t frame_time_us);

/**
 * Get the current debug visualization configuration.
 * 
 * @param[out] config Output structure to populate with current configuration
 */
void get_debug_config(DebugVisualizationConfig *config);

/**
 * Set the debug visualization configuration.
 * 
 * @param config New debug configuration to apply
 */
void set_debug_config(const DebugVisualizationConfig *config);

/**
 * Toggle tile boundary visualization on/off.
 */
void toggle_tile_boundary_debug(void);

/**
 * Toggle coordinate axis visualization on/off.
 */
void toggle_coordinate_axis_debug(void);

/**
 * Toggle grid overlay visualization on/off.
 */
void toggle_grid_overlay_debug(void);

/**
 * Toggle performance overlay visualization on/off.
 */
void toggle_performance_overlay_debug(void);

/**
 * Toggle memory usage visualization on/off.
 */
void toggle_memory_usage_debug(void);

/**
 * Toggle FPS counter display on/off.
 */
void toggle_fps_counter_debug(void);

/**
 * Capture and store a snapshot of the current resource utilization.
 * This is useful for debugging and performance analysis.
 * 
 * @return true on success, false on failure
 */
bool capture_resource_snapshot(void);

/**
 * Output the resource snapshot to the debug console/output.
 * Formats and displays the collected resource utilization information.
 * 
 * @param output_buffer Buffer to write output to (may be NULL to get required size)
 * @param buffer_size Size of the output buffer
 * @return Number of characters that would be written or 0 on error
 */
uint32_t output_resource_snapshot(char *output_buffer, uint32_t buffer_size);

/**
 * Reset all performance metrics to zero.
 * Useful for taking clean measurements after changing system configuration.
 */
void reset_performance_metrics(void);

/**
 * Enable or disable resource graph visualization.
 * Shows real-time graphs of resource utilization over time.
 * 
 * @param enable true to enable resource graphs, false to disable
 */
void enable_resource_graphs_debug(bool enable);

/**
 * Get the current debug visualization state.
 * 
 * @return true if debug visualization is enabled, false otherwise
 */
bool is_debug_visualization_enabled(void);

#endif // _DEBUG_VISUALIZATION_H_