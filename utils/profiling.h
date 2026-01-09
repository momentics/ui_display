/**
 * Performance Profiling Hooks Module
 * 
 * Architected by @momentics, (c) 2025 @momentics, momentics@gmail.com
 * 
 * This module provides performance profiling capabilities for the embedded display system.
 * It allows developers to measure execution times for various rendering operations and
 * pipeline stages, which is critical for optimizing performance on resource-constrained
 * microcontroller platforms.
 * 
 * The profiling system is designed to have minimal impact on performance when disabled,
 * while providing detailed insights when enabled. It supports profiling on both F072
 * (Cortex-M0) and F303 (Cortex-M4 with FPU) platforms, taking advantage of hardware
 * timers where available.
 * 
 * Key features:
 * - Low-overhead profiling with compile-time disable option
 * - Support for profiling individual rendering stages
 * - Detailed timing information for pipeline operations
 * - Memory usage tracking
 * - Platform-specific timer implementations
 */

#ifndef _PROFILING_H_
#define _PROFILING_H_

#include <stdint.h>
#include <stdbool.h>

// Enable/disable profiling globally - define PROFILING_ENABLED to enable
#ifdef PROFILING_ENABLED

/**
 * Profiling metric structure to hold timing information for a specific operation.
 */
typedef struct {
    const char *name;           // Name of the profiled operation
    uint32_t min_time_us;       // Minimum execution time in microseconds
    uint32_t max_time_us;       // Maximum execution time in microseconds
    uint64_t total_time_us;     // Total accumulated time in microseconds
    uint32_t call_count;        // Number of times the operation was called
    uint32_t last_time_us;      // Time taken during the last execution
    bool active;                // Whether this profiler is currently active
} ProfileMetric;

/**
 * Enumeration of different profiled system components.
 */
typedef enum {
    PROFILE_RENDER_CONTEXT_CREATE = 0,      // Creating render contexts
    PROFILE_RENDER_CONTEXT_DESTROY,         // Destroying render contexts
    PROFILE_LINE_DRAWING,                   // Line drawing operations
    PROFILE_RECTANGLE_DRAWING,              // Rectangle drawing operations
    PROFILE_BITMAP_BLITTING,                // Bitmap blitting operations
    PROFILE_GRID_RENDERING,                 // Grid rendering operations
    PROFILE_TRACE_RENDERING,                // Trace rendering operations
    PROFILE_MARKER_RENDERING,               // Marker rendering operations
    PROFILE_OVERLAY_RENDERING,              // Overlay rendering operations
    PROFILE_PIPELINE_SETUP,                 // Pipeline setup stage
    PROFILE_PIPELINE_BACKGROUND,            // Pipeline background stage
    PROFILE_PIPELINE_GRID,                  // Pipeline grid stage
    PROFILE_PIPELINE_TRACES,                // Pipeline traces stage
    PROFILE_PIPELINE_MARKERS,               // Pipeline markers stage
    PROFILE_PIPELINE_OVERLAYS,              // Pipeline overlays stage
    PROFILE_PIPELINE_FINISH,                // Pipeline finish stage
    PROFILE_BACKEND_INIT,                   // Backend initialization
    PROFILE_DISPLAY_FLUSH,                  // Display flushing operations
    PROFILE_PIXEL_FORMAT_CONVERSION,        // Pixel format conversions
    PROFILE_MEMORY_ALLOCATION,              // Memory allocation/deallocation
    PROFILE_TOTAL_METRICS,                  // Total number of available profiling metrics
} ProfileMetricId;

/**
 * Maximum number of profile metrics we can track simultaneously.
 * This is a reasonable number for embedded systems with limited memory.
 */
#define PROFILE_MAX_METRICS PROFILE_TOTAL_METRICS

/**
 * Initializes the profiling system.
 * This should be called once during system initialization to set up
 * all the profiling metrics and timer infrastructure.
 * 
 * @return true on success, false on failure
 */
bool profiling_init(void);

/**
 * Deinitializes the profiling system.
 * Cleans up any resources allocated by the profiling system.
 */
void profiling_deinit(void);

/**
 * Starts measuring execution time for a specific metric.
 * Call this before the operation you want to profile.
 * 
 * @param metric_id ID of the metric to start profiling
 */
void profile_start(ProfileMetricId metric_id);

/**
 * Stops measuring execution time for a specific metric.
 * Call this after the operation you want to profile.
 * The timing information will be automatically recorded.
 * 
 * @param metric_id ID of the metric to stop profiling
 */
void profile_stop(ProfileMetricId metric_id);

/**
 * Gets the current statistics for a specific profiling metric.
 * 
 * @param metric_id ID of the metric to get stats for
 * @param[out] metric Output structure to receive the metric data
 * @return true on success, false if metric_id is invalid
 */
bool get_profile_metric(ProfileMetricId metric_id, ProfileMetric *metric);

/**
 * Resets all statistics for a specific profiling metric.
 * 
 * @param metric_id ID of the metric to reset
 * @return true on success, false if metric_id is invalid
 */
bool reset_profile_metric(ProfileMetricId metric_id);

/**
 * Resets all profiling statistics.
 * Sets all counters and timing values back to zero.
 */
void reset_all_profiles(void);

/**
 * Dumps all profiling statistics to a human-readable format.
 * This is useful for debugging and performance analysis.
 * 
 * @param output_buffer Buffer to write the output to (can be NULL to get required size)
 * @param buffer_size Size of the output buffer in bytes
 * @return Number of bytes needed/written, or 0 on error
 */
uint32_t dump_profile_statistics(char *output_buffer, uint32_t buffer_size);

/**
 * Gets the average execution time for a specific metric.
 * 
 * @param metric_id ID of the metric to get average for
 * @return Average execution time in microseconds, or 0 if no calls recorded
 */
uint32_t get_average_time(ProfileMetricId metric_id);

/**
 * Gets the execution count for a specific metric.
 * 
 * @param metric_id ID of the metric to get count for
 * @return Number of times the operation was executed
 */
uint32_t get_execution_count(ProfileMetricId metric_id);

/**
 * Macro for profiling code blocks with minimal impact when profiling is disabled.
 * Usage: PROFILE_START(PROFILE_LINE_DRAWING); ... code to profile ...; PROFILE_STOP(PROFILE_LINE_DRAWING);
 */
#define PROFILE_START(metric_id) profile_start(metric_id)
#define PROFILE_STOP(metric_id)  profile_stop(metric_id)

#else  // PROFILING_ENABLED is not defined

// When profiling is disabled, provide empty macros that compile to nothing
#define profiling_init() (true)
#define profiling_deinit()
#define profile_start(metric_id)
#define profile_stop(metric_id)
#define get_profile_metric(metric_id, metric) (false)
#define reset_profile_metric(metric_id) (false)
#define reset_all_profiles()
#define dump_profile_statistics(buf, size) (0)
#define get_average_time(metric_id) (0)
#define get_execution_count(metric_id) (0)
#define PROFILE_START(metric_id)
#define PROFILE_STOP(metric_id)

#endif  // PROFILING_ENABLED

/**
 * Platform-specific timer initialization.
 * Initializes the hardware timer used for profiling on the current platform.
 * This function is implemented separately for F072 and F303 platforms.
 * 
 * @return true on success, false on failure
 */
bool platform_timer_init(void);

/**
 * Gets the current time in microseconds.
 * This provides a platform-independent way to measure execution time.
 * 
 * @return Current time in microseconds since timer initialization
 */
uint32_t get_current_time_us(void);

/**
 * Calculates the elapsed time between two time points in microseconds.
 * 
 * @param start_time Start time in microseconds
 * @param end_time End time in microseconds
 * @return Elapsed time in microseconds (handles overflow)
 */
uint32_t calculate_elapsed_time_us(uint32_t start_time, uint32_t end_time);

/**
 * Gets the timestamp with highest available resolution.
 * On F303, this uses the DWT cycle counter for high-resolution timing.
 * On F072, this uses the SysTick timer.
 * 
 * @return Timestamp value (units vary by platform)
 */
uint32_t get_high_res_timestamp(void);

/**
 * Converts a timestamp difference to microseconds.
 * 
 * @param start_timestamp Starting timestamp
 * @param end_timestamp Ending timestamp
 * @return Time difference in microseconds
 */
uint32_t timestamp_diff_to_us(uint32_t start_timestamp, uint32_t end_timestamp);

#endif // _PROFILING_H_