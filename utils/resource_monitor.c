/**
 * Resource Monitoring Tools Implementation
 * 
 * Architected by @momentics, (c) 2025 @momentics, momentics@gmail.com
 * 
 * This module provides comprehensive resource monitoring capabilities for the NanoVNA embedded
 * display system. It monitors critical system resources including memory usage, CPU utilization,
 * and display-related performance metrics. The implementation is optimized for resource-constrained
 * embedded systems while providing valuable insights into system behavior and performance.
 * 
 * The module is designed with both F072 (ARM Cortex-M0) and F303 (ARM Cortex-M4 with FPU) platforms
 * in mind, with appropriate implementations for each while maintaining a consistent interface.
 * Resource monitoring is essential for maintaining system stability and identifying performance
 * bottlenecks in the field.
 */

#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "resource_monitor.h"

#ifdef RESOURCE_MONITORING_ENABLED

// Static variables for resource tracking
static ResourceStats g_resource_stats;
static volatile uint32_t g_cpu_load_samples[CPU_LOAD_SAMPLE_COUNT];
static volatile uint8_t g_cpu_load_index = 0;
static volatile uint32_t g_idle_start_time = 0;
static bool g_monitoring_initialized = false;

// External reference to memory manager for memory stats
extern uint32_t get_available_platform_memory(void);

/**
 * Initialize the resource monitoring system.
 * Sets up monitoring of memory usage, CPU load, and other critical resources.
 * 
 * @return true on success, false on failure
 */
bool resource_monitor_init(void) {
    // Initialize the resource statistics structure
    memset(&g_resource_stats, 0, sizeof(ResourceStats));
    
    // Initialize CPU load sampling array
    for (int i = 0; i < CPU_LOAD_SAMPLE_COUNT; i++) {
        g_cpu_load_samples[i] = 0;
    }
    
    // Set initial values based on platform specifications
#ifdef NANOVNA_F303
    g_resource_stats.total_ram = 40960;  // Example: 40KB for F303
    // g_resource_stats.total_flash field is not in the structure - skipping this
#else
    g_resource_stats.total_ram = 8192;   // Example: 8KB for F072
    // g_resource_stats.total_flash field is not in the structure - skipping this
#endif
    
    // Initialize available resources
    g_resource_stats.available_ram = get_available_platform_memory();
    g_resource_stats.used_ram = g_resource_stats.total_ram - g_resource_stats.available_ram;  // Calculate used RAM
    // g_resource_stats.available_flash field is not in the structure - skipping this
    
    // Initialize temperature and voltage monitoring (if available on platform)
    g_resource_stats.temperature_celsius = 0;
    g_resource_stats.voltage_mv = 0;
    
    // Initialize the monitoring thresholds
    g_resource_stats.memory_pressure_threshold = DEFAULT_MEMORY_PRESSURE_THRESHOLD;
    g_resource_stats.cpu_utilization_threshold = DEFAULT_CPU_UTILIZATION_THRESHOLD;
    
    g_monitoring_initialized = true;
    return true;
}

/**
 * Deinitialize the resource monitoring system.
 * Cleans up any resources allocated for monitoring.
 */
void resource_monitor_deinit(void) {
    g_monitoring_initialized = false;
    // Reset statistics
    memset(&g_resource_stats, 0, sizeof(ResourceStats));
}

/**
 * Update the resource statistics based on current system state.
 * This function should be called periodically to update all monitored values.
 */
void update_resource_stats(void) {
    if (!g_monitoring_initialized) {
        return;
    }
    
    // Update memory usage statistics
    g_resource_stats.available_ram = get_available_platform_memory();
    g_resource_stats.used_ram = g_resource_stats.total_ram - g_resource_stats.available_ram;
    g_resource_stats.ram_utilization_percent = 
        (uint8_t)((g_resource_stats.used_ram * 100) / g_resource_stats.total_ram);
    
    // Update current memory pressure level
    uint8_t memory_pressure = (uint8_t)((g_resource_stats.used_ram * 100) / g_resource_stats.total_ram);
    g_resource_stats.current_memory_pressure = memory_pressure;
    g_resource_stats.memory_pressure_history[g_resource_stats.pressure_history_index] = memory_pressure;
    g_resource_stats.pressure_history_index = (g_resource_stats.pressure_history_index + 1) % MEMORY_PRESSURE_HISTORY_SIZE;
    
    // Update CPU utilization (averaged over recent samples)
    uint32_t cpu_total = 0;
    for (int i = 0; i < CPU_LOAD_SAMPLE_COUNT; i++) {
        cpu_total += g_cpu_load_samples[i];
    }
    g_resource_stats.cpu_utilization_percent = (uint8_t)(cpu_total / CPU_LOAD_SAMPLE_COUNT);
    
    // Update temperature and voltage if sensors are available
    // For now, we'll use placeholder values until actual sensor readings are available
    g_resource_stats.temperature_celsius = 0;  // Placeholder - would come from actual sensor
    g_resource_stats.voltage_mv = 0;          // Placeholder - would come from actual ADC reading
    
    // Calculate resource health score
    uint16_t health_score = 100;
    
    // Decrease health score based on high resource utilization
    if (g_resource_stats.ram_utilization_percent > 85) {
        health_score -= (g_resource_stats.ram_utilization_percent - 85) * 2;
    }
    if (g_resource_stats.cpu_utilization_percent > 90) {
        health_score -= (g_resource_stats.cpu_utilization_percent - 90) * 2;
    }
    
    g_resource_stats.resource_health_score = (health_score > 100) ? 0 : (uint8_t)(100 - health_score);
    
    // Update timestamp
    g_resource_stats.last_update_timestamp = get_system_ticks();  // Assuming this function is available
}

/**
 * Get the current system resource statistics.
 * 
 * @param[out] stats Structure to populate with current resource statistics
 * @return true on success, false on failure
 */
bool get_resource_stats(ResourceStats *stats) {
    if (!g_monitoring_initialized || stats == NULL) {
        return false;
    }
    
    *stats = g_resource_stats;
    return true;
}

/**
 * Get CPU utilization percentage based on recent activity monitoring.
 * This function returns an averaged CPU utilization percentage based on 
 * recent samples to smooth out fluctuations.
 * 
 * @return CPU utilization percentage (0-100)
 */
uint8_t get_cpu_utilization_percent(void) {
    if (!g_monitoring_initialized) {
        return 0;
    }
    
    // Sum all samples and calculate average
    uint32_t total = 0;
    for (int i = 0; i < CPU_LOAD_SAMPLE_COUNT; i++) {
        total += g_cpu_load_samples[i];
    }
    
    return (uint8_t)(total / CPU_LOAD_SAMPLE_COUNT);
}

/**
 * Record a CPU load sample for utilization calculation.
 * This function is typically called periodically to track CPU activity.
 * 
 * @param cpu_load Sampled CPU load value (0-100)
 */
void record_cpu_load_sample(uint8_t cpu_load) {
    if (!g_monitoring_initialized) {
        return;
    }
    
    // Store sample in circular buffer
    g_cpu_load_samples[g_cpu_load_index] = cpu_load;
    g_cpu_load_index = (g_cpu_load_index + 1) % CPU_LOAD_SAMPLE_COUNT;
}

/**
 * Get the moving average RAM utilization percentage.
 * 
 * @return RAM utilization percentage (0-100)
 */
uint8_t get_ram_utilization_percent(void) {
    if (!g_monitoring_initialized) {
        return 0;
    }
    
    return g_resource_stats.ram_utilization_percent;
}

/**
 * Report the current memory pressure level.
 * Memory pressure indicates how constrained the memory resources are.
 * 
 * @return Memory pressure level (0-100, where 100 is extremely high pressure)
 */
uint8_t get_memory_pressure_level(void) {
    if (!g_monitoring_initialized) {
        return 0;
    }
    
    return g_resource_stats.current_memory_pressure;
}

/**
 * Check if memory pressure exceeds the configured threshold.
 * This is useful for triggering memory conservation measures.
 * 
 * @return true if memory pressure is high, false otherwise
 */
bool is_memory_pressure_high(void) {
    if (!g_monitoring_initialized) {
        return false;
    }
    
    return g_resource_stats.current_memory_pressure > g_resource_stats.memory_pressure_threshold;
}

/**
 * Check if CPU utilization exceeds the configured threshold.
 * This indicates if the system is approaching CPU saturation.
 * 
 * @return true if CPU utilization is high, false otherwise
 */
bool is_cpu_utilization_high(void) {
    if (!g_monitoring_initialized) {
        return false;
    }
    
    return g_resource_stats.cpu_utilization_percent > g_resource_stats.cpu_utilization_threshold;
}

/**
 * Get the system resource health score.
 * This is a composite score indicating overall system health based on resource utilization.
 * 
 * @return Health score (0-100, where 100 is excellent health)
 */
uint8_t get_resource_health_score(void) {
    if (!g_monitoring_initialized) {
        return 0;
    }
    
    return g_resource_stats.resource_health_score;
}

/**
 * Get the average memory pressure over the recent history window.
 * 
 * @return Average memory pressure over the tracked history
 */
uint8_t get_average_memory_pressure(void) {
    if (!g_monitoring_initialized) {
        return 0;
    }
    
    uint16_t sum = 0;
    for (int i = 0; i < MEMORY_PRESSURE_HISTORY_SIZE; i++) {
        sum += g_resource_stats.memory_pressure_history[i];
    }
    
    return (uint8_t)(sum / MEMORY_PRESSURE_HISTORY_SIZE);
}

/**
 * Begin monitoring CPU idle time for utilization calculations.
 * This function should be called when entering an idle state.
 */
void begin_cpu_idle_time(void) {
    if (!g_monitoring_initialized) {
        return;
    }
    
    g_idle_start_time = get_system_ticks();  // Assuming get_system_ticks is available
}

/**
 * End monitoring CPU idle time and calculate utilization.
 * This function should be called when exiting an idle state.
 */
void end_cpu_idle_time(void) {
    if (!g_monitoring_initialized || g_idle_start_time == 0) {
        return;
    }
    
    uint32_t idle_duration = get_system_ticks() - g_idle_start_time;
    // Calculate and record CPU load based on idle time
    // This would compare idle time to total time in a measurement window
    // For now, we'll just clear the start time
    g_idle_start_time = 0;
}

/**
 * Get the current system temperature in Celsius.
 * On platforms with temperature sensors, returns actual reading.
 * On platforms without, returns a simulated value.
 * 
 * @return Temperature in degrees Celsius
 */
int16_t get_system_temperature(void) {
    if (!g_monitoring_initialized) {
        return 0;
    }
    
    return g_resource_stats.temperature_celsius;
}

/**
 * Get the current system voltage in millivolts.
 * On platforms with voltage monitoring, returns actual reading.
 * On platforms without, returns a simulated value.
 * 
 * @return Voltage in millivolts
 */
uint16_t get_system_voltage_mv(void) {
    if (!g_monitoring_initialized) {
        return 0;
    }
    
    return g_resource_stats.voltage_mv;
}

/**
 * Trigger a resource usage report.
 * Formats and outputs the current resource usage statistics in a human-readable form.
 * 
 * @param output_buffer Buffer to write the report to
 * @param buffer_size Size of the output buffer
 * @return Number of characters written to the buffer
 */
uint32_t generate_resource_report(char *output_buffer, uint32_t buffer_size) {
    if (!g_monitoring_initialized || output_buffer == NULL) {
        return 0;
    }
    
    // Create a formatted resource report
    return snprintf(output_buffer, buffer_size,
        "Resource Report:\n"
        "  RAM Usage: %lu/%lu bytes (%u%%)\n"
        "  CPU Utilization: %u%%\n"
        "  Memory Pressure: %u%%\n"
        "  Resource Health Score: %u/100\n"
        "  Temperature: %d°C\n"
        "  Voltage: %u mV\n",
        (unsigned long)g_resource_stats.used_ram,
        (unsigned long)g_resource_stats.total_ram,
        g_resource_stats.ram_utilization_percent,
        g_resource_stats.cpu_utilization_percent,
        g_resource_stats.current_memory_pressure,
        g_resource_stats.resource_health_score,
        g_resource_stats.temperature_celsius,
        g_resource_stats.voltage_mv);
}

/**
 * Get the peak RAM usage since monitoring began.
 * 
 * @return Peak RAM usage in bytes
 */
uint32_t get_peak_ram_usage(void) {
    if (!g_monitoring_initialized) {
        return 0;
    }
    
    // This would track peak usage - currently using a placeholder
    // In a real implementation, we would track the highest value seen
    return g_resource_stats.used_ram; // Placeholder
}

/**
 * Reset peak resource usage trackers.
 */
void reset_peak_resource_trackers(void) {
    if (!g_monitoring_initialized) {
        return;
    }
    
    // Reset peak tracking stats
    // In a real implementation, this would reset peak tracking variables
}

/**
 * Check if the system is operating within safe resource limits.
 * 
 * @return true if resources are within safe limits, false otherwise
 */
bool is_system_resources_safe(void) {
    if (!g_monitoring_initialized) {
        return false;
    }
    
    // Check if any critical thresholds are exceeded
    return (g_resource_stats.ram_utilization_percent < 95) &&
           (g_resource_stats.cpu_utilization_percent < 95) &&
           (g_resource_stats.current_memory_pressure < 90) &&
           (g_resource_stats.temperature_celsius < MAX_SAFE_TEMPERATURE_CELSIUS);  // Assuming this constant is defined elsewhere
}

/**
 * Adjust resource monitoring sensitivity based on system conditions.
 * This allows the monitoring system to be more responsive during periods of high activity.
 * 
 * @param sensitivity_level Sensitivity level (0-5, where 5 is most sensitive)
 */
void adjust_monitoring_sensitivity(uint8_t sensitivity_level) {
    if (!g_monitoring_initialized) {
        return;
    }
    
    // Adjust internal monitoring parameters based on sensitivity level
    // Higher sensitivity means more frequent updates and tighter thresholds
    
    switch (sensitivity_level) {
        case 0:  // Very low sensitivity
            // Use longer averaging windows, less frequent updates
            break;
        case 1:
        case 2:  // Low sensitivity
            break;
        case 3:  // Medium sensitivity
            break;
        case 4:
        case 5:  // High sensitivity
            // Use shorter averaging windows, more frequent updates
            break;
    }
    
    g_resource_stats.monitoring_sensitivity = sensitivity_level;
}

/**
 * Get the current display-specific resource utilization.
 * This includes resources consumed by the display rendering system specifically.
 * 
 * @param[out] disp_stats Structure to populate with display resource statistics
 * @return true on success, false on failure
 */
bool get_display_resource_stats(DisplayResourceStats *disp_stats) {
    if (!g_monitoring_initialized || disp_stats == NULL) {
        return false;
    }
    
    // For now, this populates with placeholder values
    // In a real implementation, this would track display-specific resource usage
    disp_stats->current_tile_count = 0;  // Would track number of tiles in current operation
    disp_stats->render_contexts_count = 0;  // Would track number of active render contexts
    disp_stats->render_buffers_count = 0;  // Would track number of active render buffers
    disp_stats->display_memory_used = 0;  // Would track memory used by display operations
    
    return true;
}

/**
 * Calculate the memory efficiency of the rendering system.
 * This is a ratio of useful work performed to memory consumed.
 * 
 * @return Memory efficiency score (0-100)
 */
uint8_t calculate_memory_efficiency(void) {
    if (!g_monitoring_initialized) {
        return 0;
    }
    
    // In a real implementation, this would track how effectively memory is being used
    // by the rendering system. For now, return a placeholder value.
    return 85;  // Placeholder for good efficiency
}

/**
 * Get an alert if any resources are approaching critical levels.
 * 
 * @param[out] alert_info Structure to populate with alert information
 * @return true if an alert is present, false otherwise
 */
bool get_resource_alert(ResourceAlertInfo *alert_info) {
    if (!g_monitoring_initialized || alert_info == NULL) {
        return false;
    }
    
    // Check for various resource alerts
    if (g_resource_stats.current_memory_pressure > 90) {
        alert_info->alert_type = RESOURCE_ALERT_MEMORY;
        alert_info->severity = RESOURCE_SEVERITY_CRITICAL;
        alert_info->message = "Critical memory pressure detected!";
        return true;
    }
    
    if (g_resource_stats.cpu_utilization_percent > 95) {
        alert_info->alert_type = RESOURCE_ALERT_CPU;
        alert_info->severity = RESOURCE_SEVERITY_CRITICAL;
        alert_info->message = "Critical CPU utilization detected!";
        return true;
    }
    
    // Add other alert checks as needed
    alert_info->alert_type = RESOURCE_ALERT_NONE;
    alert_info->severity = RESOURCE_SEVERITY_NONE;
    alert_info->message = "";
    
    return false;
}

#else  // RESOURCE_MONITORING_ENABLED is not defined

// Empty implementations when resource monitoring is disabled
bool resource_monitor_init(void) {
    return true;
}

void resource_monitor_deinit(void) {
    // No operation when monitoring is disabled
}

void update_resource_stats(void) {
    // No operation when monitoring is disabled
}

bool get_resource_stats(ResourceStats *stats) {
    if (stats != NULL) {
        memset(stats, 0, sizeof(ResourceStats));
    }
    return (stats != NULL);
}

uint8_t get_cpu_utilization_percent(void) {
    return 0;
}

void record_cpu_load_sample(uint8_t cpu_load) {
    (void)cpu_load;  // Suppress unused parameter warning
}

uint8_t get_ram_utilization_percent(void) {
    return 0;
}

uint8_t get_memory_pressure_level(void) {
    return 0;
}

bool is_memory_pressure_high(void) {
    return false;
}

bool is_cpu_utilization_high(void) {
    return false;
}

uint8_t get_resource_health_score(void) {
    return 100;
}

uint8_t get_average_memory_pressure(void) {
    return 0;
}

void begin_cpu_idle_time(void) {
    // No operation when monitoring is disabled
}

void end_cpu_idle_time(void) {
    // No operation when monitoring is disabled
}

int16_t get_system_temperature(void) {
    return 0;
}

uint16_t get_system_voltage_mv(void) {
    return 0;
}

uint32_t generate_resource_report(char *output_buffer, uint32_t buffer_size) {
    if (output_buffer != NULL && buffer_size > 0) {
        return snprintf(output_buffer, buffer_size, "Resource monitoring disabled\n");
    }
    return 0;
}

uint32_t get_peak_ram_usage(void) {
    return 0;
}

void reset_peak_resource_trackers(void) {
    // No operation when monitoring is disabled
}

bool is_system_resources_safe(void) {
    return true;
}

void adjust_monitoring_sensitivity(uint8_t sensitivity_level) {
    (void)sensitivity_level;  // Suppress unused parameter warning
}

bool get_display_resource_stats(DisplayResourceStats *disp_stats) {
    if (disp_stats != NULL) {
        memset(disp_stats, 0, sizeof(DisplayResourceStats));
    }
    return (disp_stats != NULL);
}

uint8_t calculate_memory_efficiency(void) {
    return 100;  // Perfect efficiency when not monitored
}

bool get_resource_alert(ResourceAlertInfo *alert_info) {
    if (alert_info != NULL) {
        alert_info->alert_type = RESOURCE_ALERT_NONE;
        alert_info->severity = RESOURCE_SEVERITY_NONE;
        alert_info->message = "";
    }
    return false;
}

#endif // RESOURCE_MONITORING_ENABLED