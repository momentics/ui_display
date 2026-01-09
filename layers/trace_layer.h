/**
 * Trace Layer Module
 * 
 * Architected by @momentics, (c) 2025 @momentics, momentics@gmail.com
 * 
 * This module handles rendering of measurement traces in the NanoVNA display system.
 * It provides optimized rendering algorithms for different types of traces including linear,
 * logarithmic, Smith chart, and polar plots. The implementation efficiently handles
 * rendering of multiple traces simultaneously with support for different visual styles
 * and colors.
 * 
 * The module implements algorithms optimized for the tile-based rendering system used
 * in the display, minimizing computation by only processing trace points that
 * intersect with the current tile. This approach significantly reduces CPU load
 * during frequent updates of small screen regions.
 */

#ifndef _TRACE_LAYER_H_
#define _TRACE_LAYER_H_

#include <stdint.h>
#include <stdbool.h>
#include "render_context.h"

// Trace types supported by the system
typedef enum {
    TRC_LOGMAG = 0,    // Log magnitude (dB)
    TRC_PHASE,         // Phase in degrees
    TRC_DELAY,         // Delay
    TRC_SMITH,         // Smith chart
    TRC_POLAR,         // Polar plot
    TRC_LINEAR,        // Linear magnitude
    TRC_SWR,           // Standing Wave Ratio
    TRC_REAL,          // Real part
    TRC_IMAG,          // Imaginary part
    TRC_R,             // Resistance
    TRC_X,             // Reactance
    TRC_Z,             // Impedance magnitude
    TRC_ZPHASE,        // Impedance phase
    TRC_G,             // Conductance
    TRC_B,             // Susceptance
    TRC_Y,             // Admittance magnitude
    TRC_RP,            // Parallel resistance
    TRC_XP,            // Parallel reactance
    TRC_CS,            // Series capacitance
    TRC_LS,            // Series inductance
    TRC_CP,            // Parallel capacitance
    TRC_LP,            // Parallel inductance
    TRC_Q,             // Quality factor
    TRC_RS,            // Series resistance
    TRC_XS,            // Series reactance
    TRC_ZSER,          // Series impedance magnitude
    TRC_RSH,           // Shunt resistance
    TRC_XSH,           // Shunt reactance
    TRC_ZSH,           // Shunt impedance magnitude
    TRC_QS21           // S21 quality factor
} TraceType;

// Structure to hold trace rendering configuration
typedef struct {
    bool enabled;              // Whether this trace is enabled
    TraceType type;           // Type of trace
    int channel;              // Source channel (0=S11, 1=S21)
    float scale;              // Scale factor for this trace
    float refpos;             // Reference position in pixels from top
    uint8_t smith_format;     // Smith chart format (for SMITH type traces)
    pixel_t color;            // Color to use for this trace
} TraceConfig;

// Maximum number of simultaneous traces that can be rendered
#define TRACES_MAX 4

// Maximum number of stored traces that can be displayed
#define STORED_TRACES 4

/**
 * Renders all enabled traces to the provided render context.
 * Only renders the portions of traces that intersect with the context area,
 * optimizing performance by avoiding processing of off-screen data.
 * 
 * @param ctx Render context to draw to
 * @param traces Array of trace configurations
 * @param trace_count Number of traces in the array
 */
void render_traces_layer(RenderContext *ctx, const TraceConfig *traces, uint8_t trace_count);

/**
 * Renders a single trace to the provided context.
 * Optimized to only process points that intersect with the current context,
 * significantly reducing computational overhead.
 * 
 * @param ctx Render context to draw to
 * @param trace_config Configuration for the trace to render
 */
void render_single_trace(RenderContext *ctx, const TraceConfig *trace_config);

/**
 * Calculates the visibility range of a trace within the current context.
 * This optimization reduces computation by only processing points that might
 * be visible in the current tile, which is especially important for high-resolution sweeps.
 * 
 * @param ctx Render context representing the tile area
 * @param trace_config Configuration for the trace
 * @param[out] start_index First index that might be visible
 * @param[out] end_index Last index that might be visible
 * @return true if any part of the trace could be visible in this context, false otherwise
 */
bool calculate_trace_visibility_range(const RenderContext *ctx, const TraceConfig *trace_config,
                                     uint16_t *start_index, uint16_t *end_index);

/**
 * Renders a linear trace (rectangular coordinates) to the context.
 * Uses optimized algorithms for efficiently drawing connected line segments.
 * 
 * @param ctx Render context to draw to
 * @param trace_config Configuration for the linear trace
 * @param start_index First data point index to render
 * @param end_index Last data point index to render
 */
void render_linear_trace(RenderContext *ctx, const TraceConfig *trace_config,
                         uint16_t start_index, uint16_t end_index);

/**
 * Renders a Smith chart trace to the context.
 * Implements the specific mathematical transformations required for Smith chart impedance plots.
 * 
 * @param ctx Render context to draw to
 * @param trace_config Configuration for the Smith chart trace
 * @param start_index First data point index to render
 * @param end_index Last data point index to render
 */
void render_smith_trace(RenderContext *ctx, const TraceConfig *trace_config,
                        uint16_t start_index, uint16_t end_index);

/**
 * Renders a polar plot trace to the context.
 * Optimized for displaying complex reflection coefficients on a polar coordinate system.
 * 
 * @param ctx Render context to draw to
 * @param trace_config Configuration for the polar trace
 * @param start_index First data point index to render
 * @param end_index Last data point index to render
 */
void render_polar_trace(RenderContext *ctx, const TraceConfig *trace_config,
                        uint16_t start_index, uint16_t end_index);

#endif // _TRACE_LAYER_H_