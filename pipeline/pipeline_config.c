/**
 * Pipeline Configuration Data
 * 
 * Architected by @momentics, (c) 2025 @momentics, momentics@gmail.com
 * 
 * This module provides default configurations and state variables for the rendering pipeline.
 * It includes trace configurations, marker configurations, and other state that may be
 * referenced by the pipeline and helper functions.
 */

#include <stdint.h>
#include "../layers/trace_layer.h"
#include "../layers/marker_layer.h"

// Default trace configurations - up to 4 traces supported
TraceConfig trace_configs[4] = {
    {
        .enabled = true,
        .type = TRC_LOGMAG,
        .channel = 0,
        .scale = 1.0f,
        .refpos = 50.0f,
        .smith_format = 0,
        .color = 0xFFFF  // White
    },
    {
        .enabled = false,
        .type = TRC_PHASE,
        .channel = 1,
        .scale = 1.0f,
        .refpos = 50.0f,
        .smith_format = 0,
        .color = 0xF800  // Red
    },
    {
        .enabled = false,
        .type = TRC_SMITH,
        .channel = 0,
        .scale = 1.0f,
        .refpos = 50.0f,
        .smith_format = 0,
        .color = 0x07E0  // Green
    },
    {
        .enabled = false,
        .type = TRC_LINEAR,
        .channel = 1,
        .scale = 1.0f,
        .refpos = 50.0f,
        .smith_format = 0,
        .color = 0x001F  // Blue
    }
};

// Number of active traces
uint8_t active_trace_count = 1;

// Default marker configurations - up to 16 markers supported
MarkerConfig marker_configs[16] = {
    {
        .enabled = true,
        .type = MRK_DEFAULT,
        .number = 1,
        .x_position = 100,
        .y_position = 100,
        .value = 0.0f,
        .frequency = 1000000.0f,  // 1 MHz
        .color = 0xFFFF,  // White
        .show_value = true,
        .show_ref_line = true,
        .show_info_box = true,
        .trace_index = 0
    },
    {
        .enabled = true,
        .type = MRK_REFERENCE,
        .number = 2,
        .x_position = 200,
        .y_position = 150,
        .value = 0.0f,
        .frequency = 2000000.0f,  // 2 MHz
        .color = 0xFFE0,  // Yellow
        .show_value = true,
        .show_ref_line = true,
        .show_info_box = true,
        .trace_index = 0
    },
    {
        .enabled = false,
        .type = MRK_DEFAULT,
        .number = 3,
        .x_position = 0,
        .y_position = 0,
        .value = 0.0f,
        .frequency = 0.0f,
        .color = 0xF81F,  // Magenta
        .show_value = true,
        .show_ref_line = true,
        .show_info_box = true,
        .trace_index = 0
    },
    {
        .enabled = false,
        .type = MRK_DEFAULT,
        .number = 4,
        .x_position = 0,
        .y_position = 0,
        .value = 0.0f,
        .frequency = 0.0f,
        .color = 0x07FF,  // Cyan
        .show_value = true,
        .show_ref_line = true,
        .show_info_box = true,
        .trace_index = 0
    },
    {
        .enabled = false,
        .type = MRK_DELTA,
        .number = 5,
        .x_position = 0,
        .y_position = 0,
        .value = 0.0f,
        .frequency = 0.0f,
        .color = 0xFFFF,
        .show_value = true,
        .show_ref_line = true,
        .show_info_box = true,
        .trace_index = 0
    },
    {
        .enabled = false,
        .type = MRK_DEFAULT,
        .number = 6,
        .x_position = 0,
        .y_position = 0,
        .value = 0.0f,
        .frequency = 0.0f,
        .color = 0xFFFF,
        .show_value = true,
        .show_ref_line = true,
        .show_info_box = true,
        .trace_index = 0
    },
    {
        .enabled = false,
        .type = MRK_DEFAULT,
        .number = 7,
        .x_position = 0,
        .y_position = 0,
        .value = 0.0f,
        .frequency = 0.0f,
        .color = 0xFFFF,
        .show_value = true,
        .show_ref_line = true,
        .show_info_box = true,
        .trace_index = 0
    },
    {
        .enabled = false,
        .type = MRK_DEFAULT,
        .number = 8,
        .x_position = 0,
        .y_position = 0,
        .value = 0.0f,
        .frequency = 0.0f,
        .color = 0xFFFF,
        .show_value = true,
        .show_ref_line = true,
        .show_info_box = true,
        .trace_index = 0
    },
    {
        .enabled = false,
        .type = MRK_DEFAULT,
        .number = 9,
        .x_position = 0,
        .y_position = 0,
        .value = 0.0f,
        .frequency = 0.0f,
        .color = 0xFFFF,
        .show_value = true,
        .show_ref_line = true,
        .show_info_box = true,
        .trace_index = 0
    },
    {
        .enabled = false,
        .type = MRK_BLANK,
        .number = 0,
        .x_position = 0,
        .y_position = 0,
        .value = 0.0f,
        .frequency = 0.0f,
        .color = 0xFFFF,
        .show_value = true,
        .show_ref_line = true,
        .show_info_box = true,
        .trace_index = 0
    },
    {
        .enabled = false,
        .type = MRK_BLANK,
        .number = 0,
        .x_position = 0,
        .y_position = 0,
        .value = 0.0f,
        .frequency = 0.0f,
        .color = 0xFFFF,
        .show_value = true,
        .show_ref_line = true,
        .show_info_box = true,
        .trace_index = 0
    },
    {
        .enabled = false,
        .type = MRK_BLANK,
        .number = 0,
        .x_position = 0,
        .y_position = 0,
        .value = 0.0f,
        .frequency = 0.0f,
        .color = 0xFFFF,
        .show_value = true,
        .show_ref_line = true,
        .show_info_box = true,
        .trace_index = 0
    },
    {
        .enabled = false,
        .type = MRK_BLANK,
        .number = 0,
        .x_position = 0,
        .y_position = 0,
        .value = 0.0f,
        .frequency = 0.0f,
        .color = 0xFFFF,
        .show_value = true,
        .show_ref_line = true,
        .show_info_box = true,
        .trace_index = 0
    },
    {
        .enabled = false,
        .type = MRK_BLANK,
        .number = 0,
        .x_position = 0,
        .y_position = 0,
        .value = 0.0f,
        .frequency = 0.0f,
        .color = 0xFFFF,
        .show_value = true,
        .show_ref_line = true,
        .show_info_box = true,
        .trace_index = 0
    },
    {
        .enabled = false,
        .type = MRK_BLANK,
        .number = 0,
        .x_position = 0,
        .y_position = 0,
        .value = 0.0f,
        .frequency = 0.0f,
        .color = 0xFFFF,
        .show_value = true,
        .show_ref_line = true,
        .show_info_box = true,
        .trace_index = 0
    },
    {
        .enabled = false,
        .type = MRK_BLANK,
        .number = 0,
        .x_position = 0,
        .y_position = 0,
        .value = 0.0f,
        .frequency = 0.0f,
        .color = 0xFFFF,
        .show_value = true,
        .show_ref_line = true,
        .show_info_box = true,
        .trace_index = 0
    }
};

// Number of active markers
uint8_t active_marker_count = 2;

/**
 * Update active trace count based on enabled traces in configuration
 */
void update_active_trace_count(void) {
    uint8_t count = 0;
    for (int i = 0; i < 4; i++) {
        if (trace_configs[i].enabled) {
            count++;
        }
    }
    active_trace_count = count;
}

/**
 * Update active marker count based on enabled markers in configuration
 */
void update_active_marker_count(void) {
    uint8_t count = 0;
    for (int i = 0; i < 16; i++) {
        if (marker_configs[i].enabled && marker_configs[i].type != MRK_BLANK) {
            count++;
        }
    }
    active_marker_count = count;
}