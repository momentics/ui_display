/**
 * Performance Profiling Hooks Implementation
 * 
 * Architected by @momentics, (c) 2025 @momentics, momentics@gmail.com
 * 
 * This implementation provides performance profiling capabilities for the embedded display system.
 * The system measures execution times for various rendering operations and pipeline stages,
 * which is essential for optimizing performance on resource-constrained microcontroller platforms.
 * 
 * The implementation is designed to have minimal performance impact when profiling is disabled
 * through the use of conditional compilation and optimized when enabled to provide accurate
 * timing information without significantly affecting system performance.
 */

#include <string.h>
#include <stdio.h>
#include "profiling.h"

#ifdef PROFILING_ENABLED

// Global profiling metrics array to store timing information
static ProfileMetric g_profile_metrics[PROFILE_MAX_METRICS];

// Flag to indicate if profiling system is initialized
static bool g_profiling_initialized = false;

// Storage for start timestamps during profiling
static uint32_t g_start_timestamps[PROFILE_MAX_METRICS];

/**
 * Initialize the profiling system by resetting all metrics to their default state.
 * 
 * @return true on success, false on failure
 */
bool profiling_init(void) {
    // Initialize all profiling metrics to default values
    for (int i = 0; i < PROFILE_MAX_METRICS; i++) {
        g_profile_metrics[i].min_time_us = UINT32_MAX;
        g_profile_metrics[i].max_time_us = 0;
        g_profile_metrics[i].total_time_us = 0;
        g_profile_metrics[i].call_count = 0;
        g_profile_metrics[i].last_time_us = 0;
        g_profile_metrics[i].active = false;
        
        // Set meaningful names for each metric
        switch ((ProfileMetricId)i) {
            case PROFILE_RENDER_CONTEXT_CREATE:
                g_profile_metrics[i].name = "Render Context Create";
                break;
            case PROFILE_RENDER_CONTEXT_DESTROY:
                g_profile_metrics[i].name = "Render Context Destroy";
                break;
            case PROFILE_LINE_DRAWING:
                g_profile_metrics[i].name = "Line Drawing";
                break;
            case PROFILE_RECTANGLE_DRAWING:
                g_profile_metrics[i].name = "Rectangle Drawing";
                break;
            case PROFILE_BITMAP_BLITTING:
                g_profile_metrics[i].name = "Bitmap Blitting";
                break;
            case PROFILE_GRID_RENDERING:
                g_profile_metrics[i].name = "Grid Rendering";
                break;
            case PROFILE_TRACE_RENDERING:
                g_profile_metrics[i].name = "Trace Rendering";
                break;
            case PROFILE_MARKER_RENDERING:
                g_profile_metrics[i].name = "Marker Rendering";
                break;
            case PROFILE_OVERLAY_RENDERING:
                g_profile_metrics[i].name = "Overlay Rendering";
                break;
            case PROFILE_PIPELINE_SETUP:
                g_profile_metrics[i].name = "Pipeline Setup";
                break;
            case PROFILE_PIPELINE_BACKGROUND:
                g_profile_metrics[i].name = "Pipeline Background";
                break;
            case PROFILE_PIPELINE_GRID:
                g_profile_metrics[i].name = "Pipeline Grid";
                break;
            case PROFILE_PIPELINE_TRACES:
                g_profile_metrics[i].name = "Pipeline Traces";
                break;
            case PROFILE_PIPELINE_MARKERS:
                g_profile_metrics[i].name = "Pipeline Markers";
                break;
            case PROFILE_PIPELINE_OVERLAYS:
                g_profile_metrics[i].name = "Pipeline Overlays";
                break;
            case PROFILE_PIPELINE_FINISH:
                g_profile_metrics[i].name = "Pipeline Finish";
                break;
            case PROFILE_BACKEND_INIT:
                g_profile_metrics[i].name = "Backend Init";
                break;
            case PROFILE_DISPLAY_FLUSH:
                g_profile_metrics[i].name = "Display Flush";
                break;
            case PROFILE_PIXEL_FORMAT_CONVERSION:
                g_profile_metrics[i].name = "Pixel Format Conversion";
                break;
            case PROFILE_MEMORY_ALLOCATION:
                g_profile_metrics[i].name = "Memory Allocation";
                break;
            default:
                g_profile_metrics[i].name = "Unknown Metric";
                break;
        }
    }
    
    // Initialize platform-specific timer
    if (!platform_timer_init()) {
        return false;
    }
    
    g_profiling_initialized = true;
    return true;
}

/**
 * Deinitialize the profiling system and clean up resources.
 */
void profiling_deinit(void) {
    g_profiling_initialized = false;
    // Reset all metrics
    for (int i = 0; i < PROFILE_MAX_METRICS; i++) {
        g_profile_metrics[i].active = false;
        g_profile_metrics[i].call_count = 0;
        g_profile_metrics[i].total_time_us = 0;
        g_profile_metrics[i].min_time_us = UINT32_MAX;
        g_profile_metrics[i].max_time_us = 0;
        g_profile_metrics[i].last_time_us = 0;
    }
}

/**
 * Start profiling a specific metric.
 * Records the start time for the specified metric.
 * 
 * @param metric_id ID of the metric to start profiling
 */
void profile_start(ProfileMetricId metric_id) {
    if (!g_profiling_initialized || metric_id >= PROFILE_MAX_METRICS) {
        return;
    }
    
    // Record start timestamp
    g_start_timestamps[metric_id] = get_current_time_us();
}

/**
 * Stop profiling a specific metric.
 * Calculates the elapsed time and updates the metric statistics.
 * 
 * @param metric_id ID of the metric to stop profiling
 */
void profile_stop(ProfileMetricId metric_id) {
    if (!g_profiling_initialized || metric_id >= PROFILE_MAX_METRICS) {
        return;
    }
    
    // Get end timestamp
    uint32_t end_time = get_current_time_us();
    uint32_t start_time = g_start_timestamps[metric_id];
    uint32_t elapsed_time = calculate_elapsed_time_us(start_time, end_time);
    
    // Update metric statistics
    ProfileMetric *metric = &g_profile_metrics[metric_id];
    
    // Update minimum time (avoiding spurious 0 values)
    if (elapsed_time > 0 && elapsed_time < metric->min_time_us) {
        metric->min_time_us = elapsed_time;
    }
    
    // Update maximum time
    if (elapsed_time > metric->max_time_us) {
        metric->max_time_us = elapsed_time;
    }
    
    // Update total time and call count
    metric->total_time_us += elapsed_time;
    metric->call_count++;
    metric->last_time_us = elapsed_time;
}

/**
 * Get the current statistics for a specific profiling metric.
 * 
 * @param metric_id ID of the metric to get stats for
 * @param[out] metric Output structure to receive the metric data
 * @return true on success, false if metric_id is invalid
 */
bool get_profile_metric(ProfileMetricId metric_id, ProfileMetric *metric) {
    if (!g_profiling_initialized || metric_id >= PROFILE_MAX_METRICS || metric == NULL) {
        return false;
    }
    
    // Copy the metric data to the output structure
    *metric = g_profile_metrics[metric_id];
    return true;
}

/**
 * Reset all statistics for a specific profiling metric.
 * 
 * @param metric_id ID of the metric to reset
 * @return true on success, false if metric_id is invalid
 */
bool reset_profile_metric(ProfileMetricId metric_id) {
    if (!g_profiling_initialized || metric_id >= PROFILE_MAX_METRICS) {
        return false;
    }
    
    ProfileMetric *metric = &g_profile_metrics[metric_id];
    
    metric->min_time_us = UINT32_MAX;
    metric->max_time_us = 0;
    metric->total_time_us = 0;
    metric->call_count = 0;
    metric->last_time_us = 0;
    
    return true;
}

/**
 * Reset all profiling statistics to their initial state.
 */
void reset_all_profiles(void) {
    if (!g_profiling_initialized) {
        return;
    }
    
    // Reset all metrics to initial values
    for (int i = 0; i < PROFILE_MAX_METRICS; i++) {
        g_profile_metrics[i].min_time_us = UINT32_MAX;
        g_profile_metrics[i].max_time_us = 0;
        g_profile_metrics[i].total_time_us = 0;
        g_profile_metrics[i].call_count = 0;
        g_profile_metrics[i].last_time_us = 0;
    }
}

/**
 * Dump all profiling statistics to a human-readable format.
 * 
 * @param output_buffer Buffer to write the output to (can be NULL to get required size)
 * @param buffer_size Size of the output buffer in bytes
 * @return Number of bytes needed/written, or 0 on error
 */
uint32_t dump_profile_statistics(char *output_buffer, uint32_t buffer_size) {
    if (!g_profiling_initialized) {
        return 0;
    }
    
    // Calculate the required size
    uint32_t required_size = 0;
    for (int i = 0; i < PROFILE_MAX_METRICS; i++) {
        if (g_profile_metrics[i].call_count > 0) {
            required_size += snprintf(NULL, 0, 
                                     "%s: calls=%u, total=%luus, avg=%luus, min=%luus, max=%luus\n",
                                     g_profile_metrics[i].name,
                                     g_profile_metrics[i].call_count,
                                     (unsigned long)g_profile_metrics[i].total_time_us,
                                     get_average_time((ProfileMetricId)i),
                                     g_profile_metrics[i].min_time_us,
                                     g_profile_metrics[i].max_time_us);
        }
    }
    
    // If buffer is NULL, return required size
    if (output_buffer == NULL) {
        return required_size;
    }
    
    // If buffer is too small, return required size
    if (buffer_size < required_size + 1) {  // +1 for null terminator
        return required_size + 1;
    }
    
    // Write the statistics to the buffer
    char *buf_ptr = output_buffer;
    uint32_t written = 0;
    
    for (int i = 0; i < PROFILE_MAX_METRICS; i++) {
        if (g_profile_metrics[i].call_count > 0) {
            int printed = snprintf(buf_ptr, buffer_size - written,
                                  "%s: calls=%u, total=%luus, avg=%luus, min=%luus, max=%luus\n",
                                  g_profile_metrics[i].name,
                                  g_profile_metrics[i].call_count,
                                  (unsigned long)g_profile_metrics[i].total_time_us,
                                  get_average_time((ProfileMetricId)i),
                                  g_profile_metrics[i].min_time_us,
                                  g_profile_metrics[i].max_time_us);
            
            if (printed > 0) {
                buf_ptr += printed;
                written += printed;
            }
        }
    }
    
    return written;
}

/**
 * Get the average execution time for a specific metric.
 * 
 * @param metric_id ID of the metric to get average for
 * @return Average execution time in microseconds, or 0 if no calls recorded
 */
uint32_t get_average_time(ProfileMetricId metric_id) {
    if (!g_profiling_initialized || metric_id >= PROFILE_MAX_METRICS) {
        return 0;
    }
    
    ProfileMetric *metric = &g_profile_metrics[metric_id];
    if (metric->call_count == 0) {
        return 0;
    }
    
    return (uint32_t)(metric->total_time_us / metric->call_count);
}

/**
 * Get the execution count for a specific metric.
 * 
 * @param metric_id ID of the metric to get count for
 * @return Number of times the operation was executed
 */
uint32_t get_execution_count(ProfileMetricId metric_id) {
    if (!g_profiling_initialized || metric_id >= PROFILE_MAX_METRICS) {
        return 0;
    }
    
    return g_profile_metrics[metric_id].call_count;
}

/**
 * Calculate the average from multiple measurements.
 * This function can be used to calculate weighted averages when multiple measurements
 * of the same operation are taken.
 * 
 * @param values Array of timing values
 * @param count Number of values in the array
 * @return Average of the values
 */
uint32_t calculate_average(const uint32_t *values, uint32_t count) {
    if (values == NULL || count == 0) {
        return 0;
    }
    
    uint64_t sum = 0;
    for (uint32_t i = 0; i < count; i++) {
        sum += values[i];
    }
    
    return (uint32_t)(sum / count);
}

#endif // PROFILING_ENABLED

/**
 * Platform-specific timing implementation for F072 (ARM Cortex-M0).
 * Uses SysTick timer for timing measurements since F072 lacks DWT cycle counter.
 * 
 * @return true on success, false on failure
 */
#if defined(NANOVNA_F072)
bool platform_timer_init(void) {
    // On F072, configure SysTick for timing measurements
    // This is a conceptual implementation - actual implementation would depend on system setup
    // The SysTick is typically configured as part of the system initialization
    
    // For now, return true to indicate initialization succeeded
    return true;
}

uint32_t get_current_time_us(void) {
    // On F072, implement timing using SysTick or other available timer
    // This would typically involve converting from system clock ticks to microseconds
    // For now, return a simulated value
    return 0;  // This would be implemented with actual hardware timer code
}

#elif defined(NANOVNA_F303)
/**
 * Platform-specific timing implementation for F303 (ARM Cortex-M4 with FPU).
 * Uses DWT cycle counter for high-resolution timing measurements.
 * 
 * @return true on success, false on failure
 */
bool platform_timer_init(void) {
    // Enable DWT (Data Watchpoint and Trace) unit for cycle counting
    // This is available on Cortex-M4 and above
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    
    // Reset the cycle counter to zero
    DWT->CYCCNT = 0;
    
    // Enable the cycle counter
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
    
    return true;
}

uint32_t get_current_time_us(void) {
    // Get current cycle count
    uint32_t cycles = DWT->CYCCNT;
    
    // Convert cycles to microseconds
    // Assuming a system clock frequency, divide by clock frequency in MHz
    // For example, if system clock is 72MHz: cycles / 72
    // This value would be configured based on actual system clock
    extern uint32_t SystemCoreClock;  // Defined in system header
    uint32_t clock_freq_mhz = SystemCoreClock / 1000000;
    return cycles / clock_freq_mhz;
}

#else  // Generic implementation for other platforms
bool platform_timer_init(void) {
    // For other platforms, implement as appropriate
    return true;
}

uint32_t get_current_time_us(void) {
    // For other platforms, implement timing as appropriate
    return 0;
}
#endif

/**
 * Calculate the elapsed time between two time points in microseconds.
 * Handles timer wraparound if necessary.
 * 
 * @param start_time Start time in microseconds
 * @param end_time End time in microseconds
 * @return Elapsed time in microseconds
 */
uint32_t calculate_elapsed_time_us(uint32_t start_time, uint32_t end_time) {
    if (end_time >= start_time) {
        return end_time - start_time;
    } else {
        // Handle wraparound - this is a simplified approach
        // A real implementation would need to handle the actual timer range
        return (UINT32_MAX - start_time) + end_time;
    }
}

/**
 * Get high-resolution timestamp from platform timer.
 * On F303, this uses the DWT cycle counter for maximum precision.
 * On F072, this uses SysTick if available.
 * 
 * @return Timestamp value (implementation-dependent units)
 */
uint32_t get_high_res_timestamp(void) {
#ifdef NANOVNA_F303
    // For F303, use DWT cycle counter for high resolution
    return DWT->CYCCNT;
#else
    // For F072, use whatever high-resolution timer is available
    // This might be SysTick or another timer depending on system configuration
    return get_current_time_us();
#endif
}

/**
 * Convert a timestamp difference to microseconds based on platform.
 * 
 * @param start_timestamp Starting timestamp
 * @param end_timestamp Ending timestamp
 * @return Time difference in microseconds
 */
uint32_t timestamp_diff_to_us(uint32_t start_timestamp, uint32_t end_timestamp) {
#ifdef NANOVNA_F303
    // For F303, convert cycle counter difference to microseconds
    extern uint32_t SystemCoreClock;
    uint32_t clock_freq_mhz = SystemCoreClock / 1000000;
    
    if (end_timestamp >= start_timestamp) {
        return (end_timestamp - start_timestamp) / clock_freq_mhz;
    } else {
        // Handle cycle counter wraparound
        uint32_t diff = (UINT32_MAX - start_timestamp) + end_timestamp;
        return diff / clock_freq_mhz;
    }
#else
    // For other platforms, the timestamps might already be in microseconds
    if (end_timestamp >= start_timestamp) {
        return end_timestamp - start_timestamp;
    } else {
        // Handle potential wraparound
        return (UINT32_MAX - start_timestamp) + end_timestamp;
    }
#endif
}

/**
 * Report profiling summary for a specific rendering operation.
 * This function provides a convenient way to get and print profiling results
 * for a specific operation.
 * 
 * @param metric_id ID of the metric to report
 * @param output_buffer Buffer to write the report to
 * @param buffer_size Size of the output buffer
 * @return Number of bytes written or 0 on error
 */
uint32_t report_profiling_for_metric(ProfileMetricId metric_id, char *output_buffer, uint32_t buffer_size) {
    if (output_buffer == NULL || buffer_size == 0) {
        return 0;
    }
    
#ifdef PROFILING_ENABLED
    if (!g_profiling_initialized || metric_id >= PROFILE_MAX_METRICS) {
        return 0;
    }
    
    ProfileMetric metric;
    if (!get_profile_metric(metric_id, &metric)) {
        return 0;
    }
    
    if (metric.call_count == 0) {
        return snprintf(output_buffer, buffer_size, "%s: No samples recorded.\n", metric.name);
    }
    
    return snprintf(output_buffer, buffer_size, 
                   "%s performance:\n  Calls: %u\n  Total: %lu us\n  Average: %lu us\n  Min: %lu us\n  Max: %lu us\n",
                   metric.name, metric.call_count, 
                   (unsigned long)metric.total_time_us,
                   get_average_time(metric_id),
                   metric.min_time_us, metric.max_time_us);
#else
    return snprintf(output_buffer, buffer_size, 
                   "Profiling not enabled for: %s\n", 
                   metric_id < PROFILE_TOTAL_METRICS ? 
                   g_profile_metrics[metric_id].name : "Unknown metric");
#endif
}

/**
 * Enable profiling for a specific metric.
 * This allows selective profiling of operations.
 * 
 * @param metric_id ID of the metric to enable
 * @return true on success, false on failure
 */
bool enable_profiling_for_metric(ProfileMetricId metric_id) {
#ifdef PROFILING_ENABLED
    if (!g_profiling_initialized || metric_id >= PROFILE_MAX_METRICS) {
        return false;
    }
    
    g_profile_metrics[metric_id].active = true;
    return true;
#else
    return false;
#endif
}

/**
 * Disable profiling for a specific metric.
 * This allows selective deactivation of profiling.
 * 
 * @param metric_id ID of the metric to disable
 * @return true on success, false on failure
 */
bool disable_profiling_for_metric(ProfileMetricId metric_id) {
#ifdef PROFILING_ENABLED
    if (!g_profiling_initialized || metric_id >= PROFILE_MAX_METRICS) {
        return false;
    }
    
    g_profile_metrics[metric_id].active = false;
    return true;
#else
    return false;
#endif
}