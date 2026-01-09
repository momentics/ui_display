/**
 * Performance Counters and Timers Module Header
 * 
 * Architected by @momentics, (c) 2025 @momentics, momentics@gmail.com
 * 
 * This module provides performance measurement and timing utilities specifically designed
 * for resource-constrained embedded systems. The implementation includes both high-level
 * performance counters for measuring system performance and precise timing functions
 * for measuring execution times of critical operations.
 * 
 * The system is optimized for both F072 (ARM Cortex-M0) and F303 (ARM Cortex-M4 with FPU) 
 * platforms, with appropriate implementations for each while maintaining a consistent
 * interface. On the F303, the implementation can leverage FPU capabilities for more
 * sophisticated analysis, while maintaining efficiency on the F072.
 * 
 * Key features include:
 * - Frame rate measurement and reporting
 * - Operation counters for different rendering tasks
 * - High-resolution timing with platform-optimized implementations
 * - Component-level performance monitoring
 * - Efficient implementation suitable for embedded systems
 */

#ifndef _PERF_COUNTERS_H_
#define _PERF_COUNTERS_H_

#include <stdint.h>
#include <stdbool.h>

// Enable or disable performance counters (define to enable)
#define PERF_COUNTERS_ENABLED 1

/**
 * Component identifiers for performance monitoring
 */
typedef enum {
    PERF_COMPONENT_RENDERER = 0,
    PERF_COMPONENT_GRID,
    PERF_COMPONENT_TRACES,
    PERF_COMPONENT_MARKERS,
    PERF_COMPONENT_PIPELINE,
    PERF_COMPONENT_DISPLAY,
    PERF_COMPONENT_COUNT  // Total number of components
} PerfComponent;

/**
 * Timer IDs for different timing measurements
 */
typedef enum {
    PERF_TIMER_RENDER_OP = 0,
    PERF_TIMER_GRID_OP,
    PERF_TIMER_TRACE_OP,
    PERF_TIMER_MARKER_OP,
    PERF_TIMER_PIPELINE,
    PERF_TIMER_DISPLAY_UPDATE,
    PERF_TIMER_COUNT  // Total number of timers
} PerfTimerId;

/**
 * Structure to hold overall performance counter data
 */
typedef struct {
    // Operation counters
    uint32_t frame_count;              // Total frames rendered
    uint32_t render_operations;        // Render operations performed
    uint32_t grid_operations;          // Grid rendering operations
    uint32_t trace_operations;         // Trace rendering operations
    uint32_t marker_operations;        // Marker rendering operations
    uint32_t pipeline_executions;      // Pipeline executions
    uint32_t display_updates;          // Display update events
    
    // Timing information
    uint32_t last_frame_time;          // Time for last frame in microseconds
    uint32_t avg_frame_time;           // Average frame time in microseconds
    uint32_t min_frame_time;           // Minimum observed frame time in microseconds
    uint32_t max_frame_time;           // Maximum observed frame time in microseconds
    uint16_t current_fps;             // Current frames per second
    
    // FPS calculation helpers
    uint32_t fps_accumulated_time;     // Accumulated time for FPS calculation
    uint16_t fps_counter;             // Frame counter for FPS calculation
    
    // Component timing statistics
    uint32_t renderer_total_time;
    uint32_t renderer_call_count;
    uint32_t grid_total_time;
    uint32_t grid_call_count;
    uint32_t traces_total_time;
    uint32_t traces_call_count;
    uint32_t markers_total_time;
    uint32_t markers_call_count;
    uint32_t pipeline_total_time;
    uint32_t pipeline_call_count;
    uint32_t display_total_time;
    uint32_t display_call_count;
    
    // Start times for ongoing measurements
    uint32_t renderer_start_time;
    uint32_t grid_start_time;
    uint32_t traces_start_time;
    uint32_t markers_start_time;
    uint32_t pipeline_start_time;
    uint32_t display_start_time;
} PerfCounters;

/**
 * Structure to hold timing statistics for a specific component
 */
typedef struct {
    uint32_t total_time;               // Total time spent in component in microseconds
    uint32_t call_count;              // Number of calls to the component
    uint32_t avg_time;                // Average time per call in microseconds
} ComponentTimingStats;

/**
 * Initialize the performance counters system.
 * Sets up hardware timer resources and initializes all performance counters.
 * 
 * @return true on success, false on failure
 */
bool perf_counters_init(void);

/**
 * Deinitialize the performance counters system.
 * Cleans up any resources allocated by the performance counters.
 */
void perf_counters_deinit(void);

/**
 * Get the current system tick count for timing measurements.
 * This provides a high-resolution time value suitable for measuring execution time.
 * 
 * @return Current tick count in system time units
 */
uint32_t get_system_ticks(void);

/**
 * Convert tick count to microseconds based on system clock.
 * 
 * @param ticks Tick count to convert
 * @return Equivalent time in microseconds
 */
uint32_t ticks_to_microseconds(uint32_t ticks);

/**
 * Increment the frame counter and calculate frame timing information.
 * This function should be called at the end of each frame rendering operation.
 */
void frame_counter_increment(void);

/**
 * Increment the render operation counter.
 */
void render_operation_increment(void);

/**
 * Increment the grid operation counter.
 */
void grid_operation_increment(void);

/**
 * Increment the trace operation counter.
 */
void trace_operation_increment(void);

/**
 * Increment the marker operation counter.
 */
void marker_operation_increment(void);

/**
 * Increment the pipeline execution counter.
 */
void pipeline_execution_increment(void);

/**
 * Increment the display update counter.
 */
void display_update_increment(void);

/**
 * Get current performance counter values.
 * 
 * @param[out] counters Structure to populate with current counter values
 */
void get_perf_counters(PerfCounters *counters);

/**
 * Reset all performance counters to zero.
 */
void reset_perf_counters(void);

/**
 * Get current frames per second (FPS) value.
 * 
 * @return Current FPS value
 */
uint16_t get_current_fps(void);

/**
 * Get average frame time in microseconds.
 * 
 * @return Average time per frame in microseconds
 */
uint32_t get_avg_frame_time_us(void);

/**
 * Get minimum observed frame time in microseconds.
 * 
 * @return Minimum time per frame in microseconds
 */
uint32_t get_min_frame_time_us(void);

/**
 * Get maximum observed frame time in microseconds.
 * 
 * @return Maximum time per frame in microseconds
 */
uint32_t get_max_frame_time_us(void);

/**
 * Start a timing measurement for a specific operation.
 * 
 * @param timer_id ID of the timer to use for this measurement
 * @return Start time in system ticks
 */
uint32_t start_timing(PerfTimerId timer_id);

/**
 * Stop a timing measurement and record the duration.
 * 
 * @param timer_id ID of the timer that was started
 * @param start_time Start time returned by start_timing
 * @return Duration in microseconds
 */
uint32_t stop_timing(PerfTimerId timer_id, uint32_t start_time);

/**
 * Measure execution time of a function with a parameter.
 * This is a convenience function that wraps a function call with timing measurement.
 * 
 * @param func Function to measure (returning bool, accepting void*)
 * @param param Parameter to pass to the function
 * @param[out] exec_time Output parameter to store execution time in microseconds
 * @return Result of the function call
 */
bool measure_function_time(bool (*func)(void*), void *param, uint32_t *exec_time);

/**
 * Start performance monitoring for a specific component.
 * 
 * @param comp Component identifier to start monitoring
 */
void start_component_monitoring(PerfComponent comp);

/**
 * Stop performance monitoring for a specific component and record statistics.
 * 
 * @param comp Component identifier to stop monitoring
 * @return Duration in microseconds
 */
uint32_t stop_component_monitoring(PerfComponent comp);

/**
 * Get timing statistics for a specific component.
 * 
 * @param comp Component identifier
 * @param[out] stats Structure to populate with statistics
 */
void get_component_timing_stats(PerfComponent comp, ComponentTimingStats *stats);

/**
 * System tick update function.
 * This should be called periodically by a system timer interrupt to update the tick counter.
 */
void system_tick_update(void);

/**
 * Get the system clock frequency in Hz.
 * This is needed to convert timer ticks to real time measurements.
 * 
 * @return System clock frequency in Hz
 */
uint32_t get_system_clock_frequency(void);

/**
 * Get the timer resolution in nanoseconds.
 * This indicates the minimum measurable time interval.
 * 
 * @return Timer resolution in nanoseconds
 */
uint16_t get_timer_resolution_ns(void);

/**
 * Calculate performance metrics and return them in a formatted string.
 * 
 * @param buffer Buffer to write formatted metrics to
 * @param buffer_size Size of buffer in bytes
 * @return Number of bytes written to buffer
 */
uint32_t format_performance_metrics(char *buffer, uint32_t buffer_size);

/**
 * Check if performance is within expected parameters.
 * 
 * @param threshold_fps Minimum acceptable FPS
 * @return true if performance is acceptable, false if below threshold
 */
bool is_performance_acceptable(uint16_t threshold_fps);

/**
 * Get the slowest component based on timing statistics.
 * 
 * @param[out] comp Output component identifier that's slowest
 * @param[out] avg_time Output average time for the slowest component
 * @return true on success, false if no valid component found
 */
bool get_slowest_component(PerfComponent *comp, uint32_t *avg_time);

#endif // _PERF_COUNTERS_H_