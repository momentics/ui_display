/**
 * Performance Counters and Timers Module
 * 
 * Architected by @momentics, (c) 2025 @momentics, momentics@gmail.com
 * 
 * This module provides performance measurement and timing utilities specifically designed
 * for embedded systems with limited resources. The implementation includes both high-level
 * performance counters for measuring system performance and precise timing functions
 * for measuring execution times of critical operations.
 * 
 * On the F072 (ARM Cortex-M0), the implementation focuses on efficient use of the available
 * hardware timers and system clock without using floating point operations. On the F303
 * (ARM Cortex-M4 with FPU), the implementation can leverage additional capabilities
 * for more precise measurements while maintaining efficiency.
 * 
 * Key components include:
 * - High-resolution tick counter for precise timing
 * - Performance counters for tracking operations
 * - Frame rate measurement and reporting
 * - Memory usage tracking
 * - Event-based profiling
 */

#include <stdint.h>
#include <stdbool.h>
#include "perf_counters.h"

#ifdef PERF_COUNTERS_ENABLED

// System tick counter for timing measurements
static volatile uint32_t system_tick_counter = 0;
static volatile uint32_t overflow_count = 0;

// Performance counters structure
static PerfCounters g_perf_counters;

/**
 * Timer-related variables for different platform capabilities
 */
#ifdef NANOVNA_F303
// F303 can use the DWT (Data Watchpoint and Trace) cycle counter for high-resolution timing
volatile uint32_t *dwt_cycle_counter = (volatile uint32_t*)0xE0001004;
volatile uint32_t *dwt_control = (volatile uint32_t*)0xE0001000;
#else
// F072 will use the SysTick or other available timer
static volatile uint32_t systick_overflow_count = 0;
#endif

/**
 * Initialize the performance counters and timer system.
 * Sets up hardware timer resources and initializes counter values.
 * 
 * @return true on success, false on failure
 */
bool perf_counters_init(void) {
    // Initialize the performance counters structure to zero
    g_perf_counters.frame_count = 0;
    g_perf_counters.render_operations = 0;
    g_perf_counters.grid_operations = 0;
    g_perf_counters.trace_operations = 0;
    g_perf_counters.marker_operations = 0;
    g_perf_counters.pipeline_executions = 0;
    g_perf_counters.display_updates = 0;
    
    // Initialize timing
    g_perf_counters.last_frame_time = 0;
    g_perf_counters.avg_frame_time = 0;
    g_perf_counters.min_frame_time = 0xFFFFFFFF;  // Largest possible value
    g_perf_counters.max_frame_time = 0;
    g_perf_counters.fps_counter = 0;
    g_perf_counters.fps_accumulated_time = 0;
    
    // Set up platform-specific timer
#ifdef NANOVNA_F303
    // Enable the DWT trace system for cycle counting
    // This requires the debug monitor to be enabled
    volatile uint32_t *demcr = (volatile uint32_t*)0xE000EDFC;  // Debug Exception and Monitor Control Register
    *demcr |= (1UL << 24);  // Enable the trace and debug block
    *dwt_control |= 1;      // Enable the cycle counter
    *dwt_cycle_counter = 0; // Reset the counter to zero
#else
    // For F072, initialize systick-based timing or similar
    // Use the SysTick timer if available
    // SysTick is typically configured as part of the system initialization
#endif
    
    return true;
}

/**
 * Deinitialize the performance counters system.
 * Cleans up any resources allocated by the performance counters.
 */
void perf_counters_deinit(void) {
    // Reset all counter values
    g_perf_counters.frame_count = 0;
    g_perf_counters.render_operations = 0;
    g_perf_counters.grid_operations = 0;
    g_perf_counters.trace_operations = 0;
    g_perf_counters.marker_operations = 0;
    g_perf_counters.pipeline_executions = 0;
    g_perf_counters.display_updates = 0;
    
    g_perf_counters.last_frame_time = 0;
    g_perf_counters.avg_frame_time = 0;
    g_perf_counters.min_frame_time = 0;
    g_perf_counters.max_frame_time = 0;
    g_perf_counters.fps_counter = 0;
    g_perf_counters.fps_accumulated_time = 0;
}

/**
 * Get the current system tick count for timing measurements.
 * This provides a high-resolution time value suitable for measuring execution time.
 * 
 * @return Current tick count in microseconds or appropriate time units
 */
uint32_t get_system_ticks(void) {
#ifdef NANOVNA_F303
    // Use the DWT cycle counter for high-resolution timing on F303
    return *dwt_cycle_counter;
#else
    // On F072, return a simulated tick count based on system clock
    // In a real implementation, this would interface with SysTick or a timer
    return system_tick_counter;  // This should be updated by a timer interrupt
#endif
}

/**
 * Convert ticks to microseconds based on system clock.
 * This function converts tick values to real time units (microseconds).
 * 
 * @param ticks Tick count to convert
 * @return Equivalent time in microseconds
 */
uint32_t ticks_to_microseconds(uint32_t ticks) {
    // This would normally convert based on the actual system clock speed
    // For example, at 72MHz: ticks / 72 = microseconds (approximately)
    // For a more accurate conversion, we'd need to know the exact system clock frequency
    
    // For this implementation, we'll return the ticks directly but in a real system:
    // return (ticks * 1000000) / system_clock_frequency_hz;
    (void)ticks;  // Suppress unused parameter warning
    return 0;     // Placeholder implementation
}

/**
 * Increment the frame counter and calculate frame timing information.
 * This function should be called at the end of each frame rendering operation.
 */
void frame_counter_increment(void) {
    g_perf_counters.frame_count++;
    
    uint32_t current_time = get_system_ticks();
    
    // Calculate frame time
    if (g_perf_counters.last_frame_time != 0) {
        uint32_t frame_time = current_time - g_perf_counters.last_frame_time;
        
        // Update frame time statistics
        if (frame_time < g_perf_counters.min_frame_time) {
            g_perf_counters.min_frame_time = frame_time;
        }
        if (frame_time > g_perf_counters.max_frame_time) {
            g_perf_counters.max_frame_time = frame_time;
        }
        
        // Calculate rolling average of the last few frames
        g_perf_counters.avg_frame_time = 
            (g_perf_counters.avg_frame_time * 7 + frame_time) / 8;  // Smoothed average
    }
    
    g_perf_counters.last_frame_time = current_time;
    
    // Update FPS statistics
    g_perf_counters.fps_accumulated_time += current_time - g_perf_counters.last_frame_time;
    g_perf_counters.fps_counter++;
    
    // Calculate FPS every second (1000ms) or so
    if (g_perf_counters.fps_accumulated_time > 1000000) {  // 1 second in microseconds
        g_perf_counters.current_fps = (g_perf_counters.fps_counter * 1000000) / g_perf_counters.fps_accumulated_time;
        g_perf_counters.fps_accumulated_time = 0;
        g_perf_counters.fps_counter = 0;
    }
}

/**
 * Increment the render operation counter.
 * Tracks the number of render operations performed.
 */
void render_operation_increment(void) {
    g_perf_counters.render_operations++;
}

/**
 * Increment the grid operation counter.
 * Tracks the number of grid rendering operations performed.
 */
void grid_operation_increment(void) {
    g_perf_counters.grid_operations++;
}

/**
 * Increment the trace operation counter.
 * Tracks the number of trace rendering operations performed.
 */
void trace_operation_increment(void) {
    g_perf_counters.trace_operations++;
}

/**
 * Increment the marker operation counter.
 * Tracks the number of marker rendering operations performed.
 */
void marker_operation_increment(void) {
    g_perf_counters.marker_operations++;
}

/**
 * Increment the pipeline execution counter.
 * Tracks the number of pipeline executions performed.
 */
void pipeline_execution_increment(void) {
    g_perf_counters.pipeline_executions++;
}

/**
 * Increment the display update counter.
 * Tracks the number of display update operations performed.
 */
void display_update_increment(void) {
    g_perf_counters.display_updates++;
}

/**
 * Get current performance counter values.
 * 
 * @param[out] counters Structure to populate with current counter values
 */
void get_perf_counters(PerfCounters *counters) {
    if (counters != NULL) {
        *counters = g_perf_counters;
    }
}

/**
 * Reset all performance counters to zero.
 */
void reset_perf_counters(void) {
    g_perf_counters.frame_count = 0;
    g_perf_counters.render_operations = 0;
    g_perf_counters.grid_operations = 0;
    g_perf_counters.trace_operations = 0;
    g_perf_counters.marker_operations = 0;
    g_perf_counters.pipeline_executions = 0;
    g_perf_counters.display_updates = 0;
    
    g_perf_counters.last_frame_time = 0;
    g_perf_counters.avg_frame_time = 0;
    g_perf_counters.min_frame_time = 0xFFFFFFFF;  // Largest possible value
    g_perf_counters.max_frame_time = 0;
    g_perf_counters.current_fps = 0;
    g_perf_counters.fps_counter = 0;
    g_perf_counters.fps_accumulated_time = 0;
}

/**
 * Calculate and return the current frames per second (FPS).
 * 
 * @return Current FPS value
 */
uint16_t get_current_fps(void) {
    return g_perf_counters.current_fps;
}

/**
 * Get the average frame time in microseconds.
 * 
 * @return Average time per frame in microseconds
 */
uint32_t get_avg_frame_time_us(void) {
    return g_perf_counters.avg_frame_time;
}

/**
 * Get the minimum observed frame time in microseconds.
 * 
 * @return Minimum time per frame in microseconds
 */
uint32_t get_min_frame_time_us(void) {
    return g_perf_counters.min_frame_time;
}

/**
 * Get the maximum observed frame time in microseconds.
 * 
 * @return Maximum time per frame in microseconds
 */
uint32_t get_max_frame_time_us(void) {
    return g_perf_counters.max_frame_time;
}

/**
 * Start a timing measurement for a specific operation.
 * 
 * @param timer_id ID of the timer to use for this measurement
 * @return Start time in ticks
 */
uint32_t start_timing(PerfTimerId timer_id) {
    return get_system_ticks();
}

/**
 * Stop a timing measurement and record the duration.
 * 
 * @param timer_id ID of the timer that was started
 * @param start_time Start time returned by start_timing
 * @return Duration in microseconds
 */
uint32_t stop_timing(PerfTimerId timer_id, uint32_t start_time) {
    uint32_t end_time = get_system_ticks();
    uint32_t duration = end_time - start_time;
    
    // Update appropriate statistics based on timer ID
    switch (timer_id) {
        case PERF_TIMER_RENDER_OP:
            g_perf_counters.render_operations++; // This is also incremented in render_operation_increment
            break;
        case PERF_TIMER_GRID_OP:
            g_perf_counters.grid_operations++;
            break;
        case PERF_TIMER_TRACE_OP:
            g_perf_counters.trace_operations++;
            break;
        case PERF_TIMER_MARKER_OP:
            g_perf_counters.marker_operations++;
            break;
        case PERF_TIMER_PIPELINE:
            g_perf_counters.pipeline_executions++;
            break;
        case PERF_TIMER_DISPLAY_UPDATE:
            g_perf_counters.display_updates++;
            break;
        default:
            break;
    }
    
    return ticks_to_microseconds(duration);
}

/**
 * Measure execution time of a function.
 * This is a convenience function that wraps a function call with timing.
 * 
 * @param func Function to measure
 * @param param Parameter to pass to the function
 * @param[out] exec_time Output parameter to store execution time
 * @return Result of the function call
 */
bool measure_function_time(bool (*func)(void*), void *param, uint32_t *exec_time) {
    uint32_t start = get_system_ticks();
    bool result = func(param);
    uint32_t end = get_system_ticks();
    
    if (exec_time != NULL) {
        *exec_time = ticks_to_microseconds(end - start);
    }
    
    return result;
}

/**
 * Start performance monitoring for a specific component.
 * 
 * @param comp Component identifier to start monitoring
 */
void start_component_monitoring(PerfComponent comp) {
    uint32_t start_time = get_system_ticks();
    
    switch (comp) {
        case PERF_COMPONENT_RENDERER:
            g_perf_counters.renderer_start_time = start_time;
            break;
        case PERF_COMPONENT_GRID:
            g_perf_counters.grid_start_time = start_time;
            break;
        case PERF_COMPONENT_TRACES:
            g_perf_counters.traces_start_time = start_time;
            break;
        case PERF_COMPONENT_MARKERS:
            g_perf_counters.markers_start_time = start_time;
            break;
        case PERF_COMPONENT_PIPELINE:
            g_perf_counters.pipeline_start_time = start_time;
            break;
        case PERF_COMPONENT_DISPLAY:
            g_perf_counters.display_start_time = start_time;
            break;
        default:
            break;
    }
}

/**
 * Stop performance monitoring for a specific component and record statistics.
 * 
 * @param comp Component identifier to stop monitoring
 * @return Duration in microseconds
 */
uint32_t stop_component_monitoring(PerfComponent comp) {
    uint32_t end_time = get_system_ticks();
    uint32_t start_time = 0;
    uint32_t duration = 0;
    
    switch (comp) {
        case PERF_COMPONENT_RENDERER:
            start_time = g_perf_counters.renderer_start_time;
            break;
        case PERF_COMPONENT_GRID:
            start_time = g_perf_counters.grid_start_time;
            break;
        case PERF_COMPONENT_TRACES:
            start_time = g_perf_counters.traces_start_time;
            break;
        case PERF_COMPONENT_MARKERS:
            start_time = g_perf_counters.markers_start_time;
            break;
        case PERF_COMPONENT_PIPELINE:
            start_time = g_perf_counters.pipeline_start_time;
            break;
        case PERF_COMPONENT_DISPLAY:
            start_time = g_perf_counters.display_start_time;
            break;
        default:
            return 0;
    }
    
    if (start_time != 0) {
        duration = end_time - start_time;
        
        // Update cumulative statistics
        switch (comp) {
            case PERF_COMPONENT_RENDERER:
                g_perf_counters.renderer_total_time += duration;
                g_perf_counters.renderer_call_count++;
                break;
            case PERF_COMPONENT_GRID:
                g_perf_counters.grid_total_time += duration;
                g_perf_counters.grid_call_count++;
                break;
            case PERF_COMPONENT_TRACES:
                g_perf_counters.traces_total_time += duration;
                g_perf_counters.traces_call_count++;
                break;
            case PERF_COMPONENT_MARKERS:
                g_perf_counters.markers_total_time += duration;
                g_perf_counters.markers_call_count++;
                break;
            case PERF_COMPONENT_PIPELINE:
                g_perf_counters.pipeline_total_time += duration;
                g_perf_counters.pipeline_call_count++;
                break;
            case PERF_COMPONENT_DISPLAY:
                g_perf_counters.display_total_time += duration;
                g_perf_counters.display_call_count++;
                break;
            default:
                break;
        }
    }
    
    return ticks_to_microseconds(duration);
}

/**
 * Get timing statistics for a specific component.
 * 
 * @param comp Component identifier
 * @param[out] stats Structure to populate with statistics
 */
void get_component_timing_stats(PerfComponent comp, ComponentTimingStats *stats) {
    if (stats == NULL) {
        return;
    }
    
    switch (comp) {
        case PERF_COMPONENT_RENDERER:
            stats->total_time = g_perf_counters.renderer_total_time;
            stats->call_count = g_perf_counters.renderer_call_count;
            stats->avg_time = g_perf_counters.renderer_call_count > 0 ? 
                             g_perf_counters.renderer_total_time / g_perf_counters.renderer_call_count : 0;
            break;
        case PERF_COMPONENT_GRID:
            stats->total_time = g_perf_counters.grid_total_time;
            stats->call_count = g_perf_counters.grid_call_count;
            stats->avg_time = g_perf_counters.grid_call_count > 0 ? 
                             g_perf_counters.grid_total_time / g_perf_counters.grid_call_count : 0;
            break;
        case PERF_COMPONENT_TRACES:
            stats->total_time = g_perf_counters.traces_total_time;
            stats->call_count = g_perf_counters.traces_call_count;
            stats->avg_time = g_perf_counters.traces_call_count > 0 ? 
                             g_perf_counters.traces_total_time / g_perf_counters.traces_call_count : 0;
            break;
        case PERF_COMPONENT_MARKERS:
            stats->total_time = g_perf_counters.markers_total_time;
            stats->call_count = g_perf_counters.markers_call_count;
            stats->avg_time = g_perf_counters.markers_call_count > 0 ? 
                             g_perf_counters.markers_total_time / g_perf_counters.markers_call_count : 0;
            break;
        case PERF_COMPONENT_PIPELINE:
            stats->total_time = g_perf_counters.pipeline_total_time;
            stats->call_count = g_perf_counters.pipeline_call_count;
            stats->avg_time = g_perf_counters.pipeline_call_count > 0 ? 
                             g_perf_counters.pipeline_total_time / g_perf_counters.pipeline_call_count : 0;
            break;
        case PERF_COMPONENT_DISPLAY:
            stats->total_time = g_perf_counters.display_total_time;
            stats->call_count = g_perf_counters.display_call_count;
            stats->avg_time = g_perf_counters.display_call_count > 0 ? 
                             g_perf_counters.display_total_time / g_perf_counters.display_call_count : 0;
            break;
        default:
            // Zero out stats for unknown component
            stats->total_time = 0;
            stats->call_count = 0;
            stats->avg_time = 0;
            break;
    }
}

/**
 * System tick update function.
 * This should be called periodically by a system timer interrupt to update the tick counter.
 */
void system_tick_update(void) {
    system_tick_counter++;
    
    // Handle overflow if needed
    if (system_tick_counter == 0) {
        overflow_count++;
    }
}

#else  // PERF_COUNTERS_ENABLED is not defined

// Empty implementation when performance counters are disabled
bool perf_counters_init(void) {
    return true;
}

void perf_counters_deinit(void) {
    // No operation when counters are disabled
}

uint32_t get_system_ticks(void) {
    // Return a mock value when not enabled
    return 0;
}

uint32_t ticks_to_microseconds(uint32_t ticks) {
    (void)ticks;
    return 0;
}

void frame_counter_increment(void) {
    // No operation when not enabled
}

void render_operation_increment(void) {
    // No operation when not enabled
}

void grid_operation_increment(void) {
    // No operation when not enabled
}

void trace_operation_increment(void) {
    // No operation when not enabled
}

void marker_operation_increment(void) {
    // No operation when not enabled
}

void pipeline_execution_increment(void) {
    // No operation when not enabled
}

void display_update_increment(void) {
    // No operation when not enabled
}

void get_perf_counters(PerfCounters *counters) {
    if (counters != NULL) {
        // Initialize to zero when not enabled
        counters->frame_count = 0;
        counters->render_operations = 0;
        counters->grid_operations = 0;
        counters->trace_operations = 0;
        counters->marker_operations = 0;
        counters->pipeline_executions = 0;
        counters->display_updates = 0;
        
        counters->last_frame_time = 0;
        counters->avg_frame_time = 0;
        counters->min_frame_time = 0;
        counters->max_frame_time = 0;
        counters->current_fps = 0;
        counters->fps_counter = 0;
        counters->fps_accumulated_time = 0;
    }
}

void reset_perf_counters(void) {
    // No operation when not enabled
}

uint16_t get_current_fps(void) {
    return 0;
}

uint32_t get_avg_frame_time_us(void) {
    return 0;
}

uint32_t get_min_frame_time_us(void) {
    return 0;
}

uint32_t get_max_frame_time_us(void) {
    return 0;
}

uint32_t start_timing(PerfTimerId timer_id) {
    (void)timer_id;
    return 0;
}

uint32_t stop_timing(PerfTimerId timer_id, uint32_t start_time) {
    (void)timer_id;
    (void)start_time;
    return 0;
}

bool measure_function_time(bool (*func)(void*), void *param, uint32_t *exec_time) {
    (void)exec_time;
    return func(param);
}

void start_component_monitoring(PerfComponent comp) {
    (void)comp;
}

uint32_t stop_component_monitoring(PerfComponent comp) {
    (void)comp;
    return 0;
}

void get_component_timing_stats(PerfComponent comp, ComponentTimingStats *stats) {
    (void)comp;
    if (stats != NULL) {
        stats->total_time = 0;
        stats->call_count = 0;
        stats->avg_time = 0;
    }
}

void system_tick_update(void) {
    // No operation when not enabled
}

#endif // PERF_COUNTERS_ENABLED

/**
 * Platform-specific timer initialization for F072.
 * Configures the timer system for performance measurements on the F072 platform.
 * 
 * @return true on success, false on failure
 */
bool platform_timer_init_f072(void) {
#ifndef NANOVNA_F303
    // F072-specific timer initialization
    // Use available timers (SysTick, TIMx, etc.) for time measurements
    // The exact implementation depends on the specific MCU configuration
    
    // For now: return true to indicate successful initialization
    return true;
#else
    return false;  // Should not be called on F303
#endif
}

/**
 * Platform-specific timer initialization for F303.
 * Configures the timer system for performance measurements on the F303 platform,
 * taking advantage of FPU and potentially more advanced timer features.
 * 
 * @return true on success, false on failure
 */
bool platform_timer_init_f303(void) {
#ifdef NANOVNA_F303
    // F303-specific timer initialization
    // Enable DWT cycle counter or configure other high-precision timers
    
    // Enable trace block and cycle counter
    volatile uint32_t *demcr = (volatile uint32_t*)0xE000EDFC;
    *demcr |= (1UL << 24);  // Enable the trace and debug block
    
    // Enable the cycle counter
    *(((volatile uint32_t*)0xE0001000)) |= 1;
    
    // Reset the counter to zero
    *(((volatile uint32_t*)0xE0001004)) = 0;
    
    return true;
#else
    return false;  // Should not be called on F072
#endif
}

/**
 * Get the system clock frequency in Hz.
 * This is needed to convert timer ticks to real time measurements.
 * 
 * @return System clock frequency in Hz
 */
uint32_t get_system_clock_frequency(void) {
    // This should return the actual system clock frequency
    // In a real implementation, this would be defined based on the system configuration
    // For this example, we'll return a common clock frequency
    
#ifdef NANOVNA_F303
    return 72000000;  // 72 MHz common for STM32F303
#else
    return 48000000;  // 48 MHz common for STM32F072
#endif
}

/**
 * Get the timer resolution in nanoseconds.
 * This indicates the minimum measurable time interval.
 * 
 * @return Timer resolution in nanoseconds
 */
uint16_t get_timer_resolution_ns(void) {
#ifdef NANOVNA_F303
    // With DWT cycle counter on F303, resolution based on system clock period
    // For 72MHz: ~13.9ns resolution
    uint32_t sysclk_freq = get_system_clock_frequency();
    if (sysclk_freq > 0) {
        return (uint16_t)(1000000000 / sysclk_freq);  // Resolution in nanoseconds
    }
    return 14;  // Default for 72MHz
#else
    // For F072, resolution depends on timer configuration
    // Using a typical SysTick configuration at 48MHz gives ~20.8ns resolution
    uint32_t sysclk_freq = get_system_clock_frequency();
    if (sysclk_freq > 0) {
        return (uint16_t)(1000000000 / sysclk_freq);
    }
    return 21;  // Default for 48MHz
#endif
}