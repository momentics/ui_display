/**
 * Trace Layer Implementation
 * 
 * Architected by @momentics, (c) 2025 @momentics, momentics@gmail.com
 * 
 * This module implements rendering of measurement traces for the NanoVNA display system.
 * The implementation is highly optimized for the tile-based rendering approach, using
 * spatial indexing to determine which trace segments need to be rendered for each tile.
 * This dramatically reduces computational overhead, especially when performing
 * partial updates of small screen regions.
 * 
 * The module implements specialized algorithms for different chart types,
 * with particular attention to the mathematical transformations required for
 * Smith chart and polar coordinate plotting. The code is designed to be memory-efficient
 * for microcontroller environments with limited RAM and flash storage.
 */

#include <math.h>
#include <string.h>
#include "trace_layer.h"
#include "primitive_ops.h"
#include "nanovna.h"  // For access to global sweep variables

/**
 * Defines the minimum number of points required to justify
 * using range-based optimization algorithms. For small sweeps,
 * processing all points may be faster than trying to calculate ranges.
 */
#define MIN_POINTS_FOR_RANGE_OPTIMIZATION 30

/**
 * Renders all enabled traces to the provided render context.
 * Optimizes performance by calculating visibility ranges for each trace
 * and only processing points that could appear in the current tile.
 * 
 * @param ctx Render context to draw to
 * @param traces Array of trace configurations
 * @param trace_count Number of traces in the array
 */
void render_traces_layer(RenderContext *ctx, const TraceConfig *traces, uint8_t trace_count) {
    if (ctx == NULL || traces == NULL || trace_count == 0) {
        return;
    }
    
    // Save original foreground color
    pixel_t original_fg = ctx->foreground;
    
    // Process each trace in the configuration
    for (int t = 0; t < trace_count && t < TRACES_MAX; t++) {
        const TraceConfig *config = &traces[t];
        
        // Skip disabled traces
        if (!config->enabled) {
            continue;
        }
        
        // Set the trace color as the foreground
        ctx->foreground = config->color;
        
        // For large sweeps with many points, use range optimization
        if (sweep_points > MIN_POINTS_FOR_RANGE_OPTIMIZATION) {
            uint16_t start_index, end_index;
            if (calculate_trace_visibility_range(ctx, config, &start_index, &end_index)) {
                // Add margin to ensure continuity of line segments
                if (start_index > 0) start_index--;
                if (end_index < sweep_points - 1) end_index++;
                
                // Render based on trace type
                switch (config->type) {
                    case TRC_LOGMAG:
                    case TRC_PHASE:
                    case TRC_LINEAR:
                    case TRC_SWR:
                    case TRC_REAL:
                    case TRC_IMAG:
                    case TRC_DELAY:
                        render_linear_trace(ctx, config, start_index, end_index);
                        break;
                        
                    case TRC_SMITH:
                        render_smith_trace(ctx, config, start_index, end_index);
                        break;
                        
                    case TRC_POLAR:
                        render_polar_trace(ctx, config, start_index, end_index);
                        break;
                        
                    // Add cases for other trace types as needed
                    default:
                        render_linear_trace(ctx, config, start_index, end_index);
                        break;
                }
            }
        } else {
            // For smaller sweeps, render the entire trace
            switch (config->type) {
                case TRC_LOGMAG:
                case TRC_PHASE:
                case TRC_LINEAR:
                case TRC_SWR:
                case TRC_REAL:
                case TRC_IMAG:
                case TRC_DELAY:
                    render_linear_trace(ctx, config, 0, sweep_points - 1);
                    break;
                    
                case TRC_SMITH:
                    render_smith_trace(ctx, config, 0, sweep_points - 1);
                    break;
                    
                case TRC_POLAR:
                    render_polar_trace(ctx, config, 0, sweep_points - 1);
                    break;
                    
                default:
                    render_linear_trace(ctx, config, 0, sweep_points - 1);
                    break;
            }
        }
    }
    
    // Restore original foreground color
    ctx->foreground = original_fg;
}

/**
 * Calculates the visibility range of a trace within the current context.
 * This function determines the first and last sweep points that could potentially
 * intersect with the current render context, enabling significant optimization
 * by reducing the number of points processed.
 * 
 * @param ctx Render context representing the tile area
 * @param trace_config Configuration for the trace
 * @param[out] start_index First index that might be visible
 * @param[out] end_index Last index that might be visible
 * @return true if any part of the trace could be visible in this context, false otherwise
 */
bool calculate_trace_visibility_range(const RenderContext *ctx, const TraceConfig *trace_config,
                                     uint16_t *start_index, uint16_t *end_index) {
    if (ctx == NULL || trace_config == NULL || start_index == NULL || end_index == NULL) {
        return false;
    }
    
    // For rectangular traces, we can optimize by finding x-range that intersects with context
    switch (trace_config->type) {
        case TRC_LOGMAG:
        case TRC_PHASE:
        case TRC_LINEAR:
        case TRC_SWR:
        case TRC_REAL:
        case TRC_IMAG:
        case TRC_DELAY:
        {
            // Calculate the x range in sweep domain that corresponds to the viewable x-range
            // Sweep range (0 to sweep_points-1) maps to x-pixel range (CELL_OFFSET_X to CELL_OFFSET_X+WIDTH)
            uint16_t view_start_x = ctx->x0;
            uint16_t view_end_x = ctx->x0 + ctx->width;
            
            // Calculate corresponding sweep indices based on display mapping
            // Since sweep_points are distributed over WIDTH pixels, we can compute the range
            float x_scale = (float)(sweep_points - 1) / WIDTH;
            *start_index = (uint16_t)((view_start_x) * x_scale);
            *end_index = (uint16_t)((view_end_x) * x_scale);
            
            // Add small margin to handle rounding errors
            if (*start_index > 2) *start_index -= 2;
            if (*end_index < sweep_points - 3) *end_index += 2;
            
            // Clamp to valid range
            if (*start_index >= sweep_points) *start_index = 0;
            if (*end_index >= sweep_points) *end_index = sweep_points - 1;
            
            return (*start_index <= *end_index);
        }
        
        case TRC_SMITH:
        case TRC_POLAR:
        default:
            // For non-linear traces like Smith/Polar charts, conservatively process all points
            // since any point could potentially appear anywhere on the circular display
            *start_index = 0;
            *end_index = sweep_points - 1;
            return true;
    }
}

/**
 * Renders a linear trace (rectangular coordinates) to the context.
 * Optimized for performance by using fixed-point arithmetic and
 * avoiding expensive floating-point operations where possible.
 * 
 * @param ctx Render context to draw to
 * @param trace_config Configuration for the linear trace
 * @param start_index First data point index to render
 * @param end_index Last data point index to render
 */
void render_linear_trace(RenderContext *ctx, const TraceConfig *trace_config,
                         uint16_t start_index, uint16_t end_index) {
    if (ctx == NULL || trace_config == NULL || start_index > end_index) {
        return;
    }
    
    // Get the measurement data for this trace
    float (*array)[2] = measured[trace_config->channel];
    get_value_cb_t value_func = trace_info_list[trace_config->type].get_value_cb;
    
    // Calculate rendering parameters based on trace configuration
    const float refpos = HEIGHT - (trace_config->refpos) * GRIDY + 0.5f;  // Add 0.5 for pixel alignment
    const float scale = trace_config->scale;
    const float dscale = GRIDY / scale;  // Delta scale for value-to-pixel conversion
    
    // Calculate fixed-point x-step to avoid floating point calculations in loop
    const uint32_t dx = ((WIDTH) << 16) / (sweep_points - 1);
    uint32_t x_fixed = (CELLOFFSETX << 16) + (start_index * dx); // Initialize with fixed-point value
    
    // Get coordinates for the first point
    float first_value = value_func ? value_func(start_index, array[start_index]) : 0.0f;
    int16_t prev_y = (first_value == infinityf()) ? 0 :
                     clamp_i16((int16_t)(refpos - first_value * dscale), 0, HEIGHT);
    
    // Calculate context-relative coordinates for the first point
    int16_t prev_x_rel = ((int16_t)(x_fixed >> 16) - (int16_t)ctx->x0);
    prev_y = (int16_t)(prev_y - (int16_t)ctx->y0);
    
    // Ensure previous coordinates are within context bounds before proceeding
    if (prev_x_rel < (int16_t)ctx->width && prev_x_rel >= 0 && 
        prev_y < (int16_t)ctx->height && prev_y >= 0) {
        
        // Process remaining points and draw line segments
        for (uint16_t i = start_index + 1; i <= end_index; i++) {
            x_fixed += dx;  // Increment fixed-point x
            
            float curr_value = value_func ? value_func(i, array[i]) : 0.0f;
            int16_t curr_y;
            
            if (curr_value == infinityf()) {
                curr_y = 0;  // Handle infinity value specially
            } else {
                int32_t raw_y = (int32_t)(refpos - curr_value * dscale);
                curr_y = clamp_i16((int16_t)raw_y, 0, HEIGHT);
            }
            
            // Convert to context-relative coordinates
            int16_t curr_x_rel = ((int16_t)(x_fixed >> 16) - (int16_t)ctx->x0);
            curr_y = (int16_t)(curr_y - (int16_t)ctx->y0);
            
            // Draw line segment from previous point to current point
            draw_line(ctx, prev_x_rel, prev_y, curr_x_rel, curr_y, ctx->foreground);
            
            // Update previous coordinates for next iteration
            prev_x_rel = curr_x_rel;
            prev_y = curr_y;
        }
    }
}

/**
 * Renders a Smith chart trace to the context.
 * Implements the mathematical transformation required to convert complex S-parameters
 * to normalized Smith chart coordinates, then renders the points as connected line segments.
 * The implementation is optimized for performance on embedded systems.
 * 
 * @param ctx Render context to draw to
 * @param trace_config Configuration for the Smith chart trace
 * @param start_index First data point index to render
 * @param end_index Last data point index to render
 */
void render_smith_trace(RenderContext *ctx, const TraceConfig *trace_config,
                        uint16_t start_index, uint16_t end_index) {
    if (ctx == NULL || trace_config == NULL || start_index > end_index) {
        return;
    }
    
    // Get the measurement data for this trace
    float (*array)[2] = measured[trace_config->channel];
    const float scale_factor = P_RADIUS / trace_config->scale;
    
    // Process pairs of points to draw line segments
    for (uint16_t i = start_index; i < end_index; i++) {
        // Calculate Smith chart transformation for current and next points
        float real1 = array[i][0];
        float imag1 = array[i][1];
        float real2 = array[i + 1][0];
        float imag2 = array[i + 1][1];
        
        // Apply Smith chart transformation:
        // x = cx + R * (2*real) / (1 + |Γ|^2)
        // y = cy - R * (2*imag) / (1 + |Γ|^2)
        // where |Γ|^2 = real^2 + imag^2
        float mag_sq1 = real1 * real1 + imag1 * imag1;
        float mag_sq2 = real2 * real2 + imag2 * imag2;
        float denominator1 = 1.0f + mag_sq1;
        float denominator2 = 1.0f + mag_sq2;
        
        // Avoid division by very small numbers
        if (denominator1 < 0.001f || denominator2 < 0.001f) {
            continue;
        }
        
        // Calculate coordinates in absolute display space
        float x1 = P_CENTER_X + (2.0f * real1 / denominator1) * scale_factor;
        float y1 = P_CENTER_Y - (2.0f * imag1 / denominator1) * scale_factor;
        float x2 = P_CENTER_X + (2.0f * real2 / denominator2) * scale_factor;
        float y2 = P_CENTER_Y - (2.0f * imag2 / denominator2) * scale_factor;
        
        // Convert to context-relative coordinates
        int16_t x1_rel = (int16_t)(x1 - ctx->x0);
        int16_t y1_rel = (int16_t)(y1 - ctx->y0);
        int16_t x2_rel = (int16_t)(x2 - ctx->x0);
        int16_t y2_rel = (int16_t)(y2 - ctx->y0);
        
        // Draw line segment connecting the two points if they're in bounds
        if (is_within_context_bounds(ctx, x1_rel, y1_rel) || 
            is_within_context_bounds(ctx, x2_rel, y2_rel) || 
            is_line_intersecting_context(ctx, x1_rel, y1_rel, x2_rel, y2_rel)) {
            draw_line(ctx, x1_rel, y1_rel, x2_rel, y2_rel, ctx->foreground);
        }
    }
}

/**
 * Renders a polar plot trace to the context.
 * Converts complex reflection coefficients to polar coordinates and renders
 * them on a circular polar coordinate system.
 * 
 * @param ctx Render context to draw to
 * @param trace_config Configuration for the polar trace
 * @param start_index First data point index to render
 * @param end_index Last data point index to render
 */
void render_polar_trace(RenderContext *ctx, const TraceConfig *trace_config,
                        uint16_t start_index, uint16_t end_index) {
    if (ctx == NULL || trace_config == NULL || start_index > end_index) {
        return;
    }
    
    // Get the measurement data for this trace
    float (*array)[2] = measured[trace_config->channel];
    const float scale_factor = P_RADIUS / trace_config->scale;
    
    // Process pairs of points to draw line segments
    for (uint16_t i = start_index; i < end_index; i++) {
        float real1 = array[i][0];
        float imag1 = array[i][1];
        float real2 = array[i + 1][0];
        float imag2 = array[i + 1][1];
        
        // Calculate polar coordinates (magnitude and angle)
        float mag1 = sqrtf(real1 * real1 + imag1 * imag1);
        float mag2 = sqrtf(real2 * real2 + imag2 * imag2);
        
        // Calculate angle in radians
        float angle1 = atan2f(imag1, real1);
        float angle2 = atan2f(imag2, real2);
        
        // Calculate display coordinates using polar to Cartesian conversion
        float x1 = P_CENTER_X + mag1 * cosf(angle1) * scale_factor;
        float y1 = P_CENTER_Y - mag1 * sinf(angle1) * scale_factor;  // Flip Y axis
        float x2 = P_CENTER_X + mag2 * cosf(angle2) * scale_factor;
        float y2 = P_CENTER_Y - mag2 * sinf(angle2) * scale_factor;  // Flip Y axis
        
        // Convert to context-relative coordinates
        int16_t x1_rel = (int16_t)(x1 - ctx->x0);
        int16_t y1_rel = (int16_t)(y1 - ctx->y0);
        int16_t x2_rel = (int16_t)(x2 - ctx->x0);
        int16_t y2_rel = (int16_t)(y2 - ctx->y0);
        
        // Draw line segment connecting the two points if they're in bounds
        if (is_within_context_bounds(ctx, x1_rel, y1_rel) || 
            is_within_context_bounds(ctx, x2_rel, y2_rel) || 
            is_line_intersecting_context(ctx, x1_rel, y1_rel, x2_rel, y2_rel)) {
            draw_line(ctx, x1_rel, y1_rel, x2_rel, y2_rel, ctx->foreground);
        }
    }
}

/**
 * Helper function to determine if a line intersects with the context boundaries.
 * This helps determine if a line segment should be drawn even when endpoints are out of bounds.
 * 
 * @param ctx Render context 
 * @param x0 Start X coordinate (relative to context)
 * @param y0 Start Y coordinate (relative to context)
 * @param x1 End X coordinate (relative to context)
 * @param y1 End Y coordinate (relative to context)
 * @return true if the line intersects with the context rectangle, false otherwise
 */
static bool is_line_intersecting_context(const RenderContext *ctx, int16_t x0, int16_t y0, int16_t x1, int16_t y1) {
    // Simple check: if both endpoints are on the same side of any boundary, no intersection
    if ((x0 < 0 && x1 < 0) || (x0 >= (int16_t)ctx->width && x1 >= (int16_t)ctx->width) ||
        (y0 < 0 && y1 < 0) || (y0 >= (int16_t)ctx->height && y1 >= (int16_t)ctx->height)) {
        return false;
    }
    
    // Conservative estimate: if endpoints are outside but not on the same side, likely intersection
    return true;
}

/**
 * Helper function to clamp a value to a signed 16-bit range.
 * 
 * @param value Input value to clamp
 * @param min_value Minimum value
 * @param max_value Maximum value
 * @return Clamped value within the specified range
 */
static int16_t clamp_i16(int32_t value, int16_t min_value, int16_t max_value) {
    if (value < min_value) return min_value;
    if (value > max_value) return max_value;
    return (int16_t)value;
}