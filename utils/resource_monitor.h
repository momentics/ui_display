/**
 * Resource Monitoring Tools Module Header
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
 * 
 * Key features include:
 * - Memory usage tracking with pressure monitoring
 * - CPU utilization measurement with load averaging
 * - Temperature and voltage monitoring (when available)
 * - Resource health scoring and alerting
 * - Display-specific resource tracking
 */

#ifndef _RESOURCE_MONITOR_H_
#define _RESOURCE_MONITOR_H_

#include <stdint.h>
#include <stdbool.h>

// Enable or disable resource monitoring (define to enable)
#define RESOURCE_MONITORING_ENABLED 1

// Constants for resource monitoring
#define CPU_LOAD_SAMPLE_COUNT 16
#define MEMORY_PRESSURE_HISTORY_SIZE 32
#define DEFAULT_MEMORY_PRESSURE_THRESHOLD 80
#define DEFAULT_CPU_UTILIZATION_THRESHOLD 85
#define MAX_SAFE_TEMPERATURE_CELSIUS 85

// Resource alert types
typedef enum {
    RESOURCE_ALERT_NONE = 0,
    RESOURCE_ALERT_MEMORY,
    RESOURCE_ALERT_CPU,
    RESOURCE_ALERT_TEMPERATURE,
    RESOURCE_ALERT_VOLTAGE,
    RESOURCE_ALERT_STORAGE
} ResourceAlertType;

// Resource alert severity levels
typedef enum {
    RESOURCE_SEVERITY_NONE = 0,
    RESOURCE_SEVERITY_WARNING,
    RESOURCE_SEVERITY_ERROR,
    RESOURCE_SEVERITY_CRITICAL
} ResourceSeverity;

// Structure to hold resource statistics
typedef struct {
    // Memory statistics
    uint32_t total_ram;                      // Total available RAM in bytes
    uint32_t used_ram;                       // Currently used RAM in bytes
    uint32_t available_ram;                  // Currently available RAM in bytes
    uint8_t ram_utilization_percent;         // RAM utilization percentage (0-100)
    uint8_t current_memory_pressure;         // Current memory pressure level (0-100)
    uint8_t memory_pressure_history[MEMORY_PRESSURE_HISTORY_SIZE];  // Historical memory pressure readings
    uint8_t pressure_history_index;          // Current index in the history buffer
    
    // CPU statistics
    uint8_t cpu_utilization_percent;         // CPU utilization percentage (0-100)
    uint32_t cpu_load_samples[CPU_LOAD_SAMPLE_COUNT];  // Recent CPU load samples
    uint8_t cpu_load_index;                  // Current index in the CPU load buffer
    
    // System health statistics
    uint8_t resource_health_score;           // Composite health score (0-100, where 100 is best)
    uint32_t last_update_timestamp;          // Timestamp of last statistics update
    
    // Thermal and power statistics
    int16_t temperature_celsius;             // System temperature in Celsius (if sensor available)
    uint16_t voltage_mv;                     // System voltage in millivolts (if monitoring available)
    
    // Thresholds for alerts
    uint8_t memory_pressure_threshold;       // Threshold for high memory pressure alert
    uint8_t cpu_utilization_threshold;       // Threshold for high CPU utilization alert
    
    // Monitoring configuration
    uint8_t monitoring_sensitivity;          // Sensitivity level for monitoring (0-5)
} ResourceStats;

// Structure to hold display-specific resource statistics
typedef struct {
    uint16_t current_tile_count;             // Number of tiles currently being managed
    uint8_t render_contexts_count;           // Number of active render contexts
    uint8_t render_buffers_count;            // Number of active render buffers
    uint32_t display_memory_used;            // Memory currently used by display operations
    uint32_t total_display_memory;           // Total memory allocated for display operations
    uint8_t display_utilization_percent;     // Percentage of display memory in use
} DisplayResourceStats;

// Structure for resource alert information
typedef struct {
    ResourceAlertType alert_type;            // Type of resource alert
    ResourceSeverity severity;               // Alert severity level
    const char *message;                     // Alert message string
    uint32_t timestamp;                      // Time when alert was raised
} ResourceAlertInfo;

/**
 * Initialize the resource monitoring system.
 * Sets up monitoring of memory usage, CPU load, and other critical resources.
 * 
 * @return true on success, false on failure
 */
bool resource_monitor_init(void);

/**
 * Deinitialize the resource monitoring system.
 * Cleans up any resources allocated for monitoring.
 */
void resource_monitor_deinit(void);

/**
 * Update resource statistics based on current system state.
 * This function should be called periodically to keep resource stats current.
 */
void update_resource_stats(void);

/**
 * Get the current system resource statistics.
 * 
 * @param[out] stats Structure to populate with current resource statistics
 * @return true on success, false on failure
 */
bool get_resource_stats(ResourceStats *stats);

/**
 * Get CPU utilization percentage based on recent activity monitoring.
 * Returns an averaged CPU utilization percentage based on recent samples to smooth fluctuations.
 * 
 * @return CPU utilization percentage (0-100)
 */
uint8_t get_cpu_utilization_percent(void);

/**
 * Record a CPU load sample for utilization calculation.
 * This function is typically called periodically to track CPU activity.
 * 
 * @param cpu_load Sampled CPU load value (0-100)
 */
void record_cpu_load_sample(uint8_t cpu_load);

/**
 * Get the current RAM utilization percentage.
 * 
 * @return RAM utilization percentage (0-100)
 */
uint8_t get_ram_utilization_percent(void);

/**
 * Report the current memory pressure level.
 * Memory pressure indicates how constrained the memory resources are.
 * 
 * @return Memory pressure level (0-100, where 100 is extremely high pressure)
 */
uint8_t get_memory_pressure_level(void);

/**
 * Check if memory pressure exceeds the configured threshold.
 * This is useful for triggering memory conservation measures.
 * 
 * @return true if memory pressure is high, false otherwise
 */
bool is_memory_pressure_high(void);

/**
 * Check if CPU utilization exceeds the configured threshold.
 * This indicates if the system is approaching CPU saturation.
 * 
 * @return true if CPU utilization is high, false otherwise
 */
bool is_cpu_utilization_high(void);

/**
 * Get the system resource health score.
 * This is a composite score indicating overall system health based on resource utilization.
 * 
 * @return Health score (0-100, where 100 is excellent health)
 */
uint8_t get_resource_health_score(void);

/**
 * Get the average memory pressure over the recent history window.
 * 
 * @return Average memory pressure over the tracked history
 */
uint8_t get_average_memory_pressure(void);

/**
 * Begin monitoring CPU idle time for utilization calculations.
 * This function should be called when entering an idle state to track CPU activity.
 */
void begin_cpu_idle_time(void);

/**
 * End monitoring CPU idle time and update utilization calculations.
 * This function should be called when exiting an idle state.
 */
void end_cpu_idle_time(void);

/**
 * Get the current system temperature in Celsius.
 * On platforms with temperature sensors, returns actual reading.
 * On platforms without sensors, returns an estimated or placeholder value.
 * 
 * @return Temperature in degrees Celsius
 */
int16_t get_system_temperature(void);

/**
 * Get the current system voltage in millivolts.
 * On platforms with voltage monitoring, returns actual reading.
 * On platforms without monitoring, returns an estimated or placeholder value.
 * 
 * @return Voltage in millivolts
 */
uint16_t get_system_voltage_mv(void);

/**
 * Generate a resource usage report in human-readable format.
 * Formats and outputs the current resource statistics.
 * 
 * @param output_buffer Buffer to write the report to
 * @param buffer_size Size of the output buffer
 * @return Number of characters written to the buffer
 */
uint32_t generate_resource_report(char *output_buffer, uint32_t buffer_size);

/**
 * Get the peak RAM usage seen since monitoring began.
 * 
 * @return Peak RAM usage in bytes
 */
uint32_t get_peak_ram_usage(void);

/**
 * Reset peak resource usage tracking.
 * Causes the system to reset its tracking of peak resource usage values.
 */
void reset_peak_resource_trackers(void);

/**
 * Check if the system is operating within safe resource limits.
 * Evaluates current resource utilization against safety thresholds.
 * 
 * @return true if resources are within safe limits, false otherwise
 */
bool is_system_resources_safe(void);

/**
 * Adjust resource monitoring sensitivity.
 * Allows tuning of monitoring responsiveness based on system requirements.
 * 
 * @param sensitivity_level Sensitivity level (0-5, where 5 is most sensitive)
 */
void adjust_monitoring_sensitivity(uint8_t sensitivity_level);

/**
 * Get display-specific resource utilization.
 * Returns resource utilization specific to the display rendering system.
 * 
 * @param[out] disp_stats Structure to populate with display resource statistics
 * @return true on success, false on failure
 */
bool get_display_resource_stats(DisplayResourceStats *disp_stats);

/**
 * Calculate memory efficiency of the rendering system.
 * Returns a score indicating how efficiently memory is being used.
 * 
 * @return Memory efficiency score (0-100)
 */
uint8_t calculate_memory_efficiency(void);

/**
 * Check if resources are approaching critical levels and get alert information.
 * 
 * @param[out] alert_info Structure to populate with alert information (if any)
 * @return true if an alert is active, false otherwise
 */
bool get_resource_alert(ResourceAlertInfo *alert_info);

#endif // _RESOURCE_MONITOR_H_