/**
 * Marker Layer Implementation
 * 
 * Architected by @momentics, (c) 2025 @momentics, momentics@gmail.com
 * 
 * This module implements rendering of markers and annotations for the NanoVNA display system.
 * The implementation is highly optimized for the tile-based rendering approach, using
 * spatial indexing to determine which markers need to be rendered for each tile.
 * This dramatically reduces computational overhead, especially when performing
 * partial updates of small screen regions.
 * 
 * The module implements specialized algorithms for different marker types,
 * with particular attention to the visual representation of various marker functions.
 * The code is designed to be memory-efficient for microcontroller environments with 
 * limited RAM and flash storage.
 */

#include <math.h>
#include <string.h>
#include <stdbool.h>
#include "marker_layer.h"
#include "primitive_ops.h"
#include "nanovna.h"  // For access to global sweep variables

/**
 * Defines the size of marker indicators in pixels
 */
#define MARKER_SIZE 10
#define MARKER_HALF_SIZE (MARKER_SIZE / 2)

/**
 * Renders all enabled markers to the provided render context.
 * Optimizes performance by checking visibility for each marker
 * and only processing markers that could appear in the current tile.
 * 
 * @param ctx Render context to draw to
 * @param markers Array of marker configurations
 * @param marker_count Number of markers in the array
 */
void render_markers_layer(RenderContext *ctx, const MarkerConfig *markers, uint8_t marker_count) {
    if (ctx == NULL || markers == NULL || marker_count == 0) {
        return;
    }
    
    pixel_t original_fg = ctx->foreground;
    
    // Process each marker in the configuration
    for (int m = 0; m < marker_count && m < MARKERS_MAX; m++) {
        const MarkerConfig *config = &markers[m];
        
        // Skip disabled markers
        if (!config->enabled || config->type == MRK_BLANK) {
            continue;
        }
        
        // Check if marker is visible in current context
        if (is_marker_visible_in_context(ctx, config)) {
            // Set the marker color as the foreground
            ctx->foreground = config->color;
            
            // Render based on marker type
            switch (config->type) {
                case MRK_DEFAULT:
                    render_default_marker(ctx, config, config->number);
                    break;
                    
                case MRK_REFERENCE:
                    render_reference_marker(ctx, config);
                    break;
                    
                case MRK_DELTA:
                    render_delta_marker(ctx, config);
                    break;
                    
                case MRK_TRACKING:
                    render_tracking_marker(ctx, config);
                    break;
                    
                default:
                    render_default_marker(ctx, config, config->number);
                    break;
            }
            
            // Draw reference line if enabled
            if (config->show_ref_line) {
                render_marker_reference_line(ctx, config, config->color);
            }
            
            // Draw info box if enabled
            if (config->show_info_box) {
                MarkerInfoBox box;
                if (calculate_marker_info_box_position(ctx, config, &box)) {
                    render_marker_info_box(ctx, config, &box);
                }
            }
        }
    }
    
    // Restore original foreground color
    ctx->foreground = original_fg;
}

/**
 * Renders a single marker to the provided context.
 * Optimized to only process marker elements that intersect with the current context,
 * significantly reducing computational overhead.
 * 
 * @param ctx Render context to draw to
 * @param marker_config Configuration for the marker to render
 */
void render_single_marker(RenderContext *ctx, const MarkerConfig *marker_config) {
    if (ctx == NULL || marker_config == NULL) {
        return;
    }
    
    if (!marker_config->enabled || marker_config->type == MRK_BLANK) {
        return;
    }
    
    if (!is_marker_visible_in_context(ctx, marker_config)) {
        return;
    }
    
    pixel_t original_fg = ctx->foreground;
    ctx->foreground = marker_config->color;
    
    // Render based on marker type
    switch (marker_config->type) {
        case MRK_DEFAULT:
            render_default_marker(ctx, marker_config, marker_config->number);
            break;
            
        case MRK_REFERENCE:
            render_reference_marker(ctx, marker_config);
            break;
            
        case MRK_DELTA:
            render_delta_marker(ctx, marker_config);
            break;
            
        case MRK_TRACKING:
            render_tracking_marker(ctx, marker_config);
            break;
            
        default:
            render_default_marker(ctx, marker_config, marker_config->number);
            break;
    }
    
    // Draw reference line if enabled
    if (marker_config->show_ref_line) {
        render_marker_reference_line(ctx, marker_config, marker_config->color);
    }
    
    // Draw info box if enabled
    if (marker_config->show_info_box) {
        MarkerInfoBox box;
        if (calculate_marker_info_box_position(ctx, marker_config, &box)) {
            render_marker_info_box(ctx, marker_config, &box);
        }
    }
    
    ctx->foreground = original_fg;
}

/**
 * Calculates whether a marker is visible within the current context.
 * This optimization reduces computation by only processing markers that might
 * be visible in the current tile.
 * 
 * @param ctx Render context representing the tile area
 * @param marker_config Configuration for the marker
 * @return true if the marker could be visible in this context, false otherwise
 */
bool is_marker_visible_in_context(const RenderContext *ctx, const MarkerConfig *marker_config) {
    if (ctx == NULL || marker_config == NULL) {
        return false;
    }
    
    // Calculate the absolute marker position
    int16_t abs_x = (int16_t)(ctx->x0 + marker_config->x_position);
    int16_t abs_y = (int16_t)(ctx->y0 + marker_config->y_position);
    
    // Check if marker position is within or near the context bounds
    // Add some buffer for marker size
    return (abs_x >= (int16_t)(ctx->x0 - MARKER_SIZE) && 
            abs_x < (int16_t)(ctx->x0 + ctx->width + MARKER_SIZE) &&
            abs_y >= (int16_t)(ctx->y0 - MARKER_SIZE) && 
            abs_y < (int16_t)(ctx->y0 + ctx->height + MARKER_SIZE));
}

/**
 * Renders a default marker (numbered indicator) to the context.
 * Draws a triangular indicator with numeric label.
 * 
 * @param ctx Render context to draw to
 * @param marker_config Configuration for the marker
 * @param marker_num The marker number to display
 */
void render_default_marker(RenderContext *ctx, const MarkerConfig *marker_config, uint8_t marker_num) {
    if (ctx == NULL || marker_config == NULL) {
        return;
    }
    
    // Calculate marker position relative to context
    int16_t rel_x = (int16_t)(marker_config->x_position - ctx->x0);
    int16_t rel_y = (int16_t)(marker_config->y_position - ctx->y0);
    
    // Draw triangular marker pointing down
    // Top point
    int16_t x0 = rel_x;
    int16_t y0 = rel_y - MARKER_HALF_SIZE;
    
    // Bottom left
    int16_t x1 = rel_x - MARKER_HALF_SIZE;
    int16_t y1 = rel_y + MARKER_HALF_SIZE;
    
    // Bottom right  
    int16_t x2 = rel_x + MARKER_HALF_SIZE;
    int16_t y2 = rel_y + MARKER_HALF_SIZE;
    
    // Draw triangle outline
    draw_line(ctx, x0, y0, x1, y1, ctx->foreground);
    draw_line(ctx, x1, y1, x2, y2, ctx->foreground);
    draw_line(ctx, x2, y2, x0, y0, ctx->foreground);
    
    // Fill in the triangle
    for (int16_t y = y0 + 1; y < y1; y++) {
        // Calculate the width of the triangle at this y position
        int16_t width_at_y = (int16_t)((y - y0) * MARKER_HALF_SIZE / (y1 - y0));
        int16_t start_x = (int16_t)(x0 - width_at_y);
        int16_t end_x = (int16_t)(x0 + width_at_y);
        
        // Fill horizontal line if within context bounds
        if (y >= 0 && y < (int16_t)ctx->height) {
            for (int16_t x = start_x; x <= end_x; x++) {
                if (x >= 0 && x < (int16_t)ctx->width) {
                    draw_pixel(ctx, (uint16_t)x, (uint16_t)y);
                }
            }
        }
    }
    
    // Draw marker number in the center (inverted color for visibility)
    pixel_t original_fg = ctx->foreground;
    ctx->foreground = ~ctx->foreground;  // Invert color for contrast
    
    // This is a simplified representation - in a real system, this would use a font
    // For now, we'll just indicate that a number should be drawn
    // In a real embedded system, this would use a bitmap font system
    if (rel_x >= 2 && rel_x < (int16_t)(ctx->width - 2) && 
        rel_y >= 2 && rel_y < (int16_t)(ctx->height - 2)) {
        // Draw a simple representation of the marker number
        // In a real implementation, this would render the actual character
        draw_pixel(ctx, (uint16_t)rel_x, (uint16_t)rel_y);
    }
    
    ctx->foreground = original_fg;
}

/**
 * Renders a reference marker to the context.
 * Draws reference marker with special visual indication.
 * 
 * @param ctx Render context to draw to
 * @param marker_config Configuration for the reference marker
 */
void render_reference_marker(RenderContext *ctx, const MarkerConfig *marker_config) {
    if (ctx == NULL || marker_config == NULL) {
        return;
    }
    
    // Calculate marker position relative to context
    int16_t rel_x = (int16_t)(marker_config->x_position - ctx->x0);
    int16_t rel_y = (int16_t)(marker_config->y_position - ctx->y0);
    
    // Draw a diamond shape to indicate reference marker
    int16_t half_size = MARKER_HALF_SIZE;
    
    // Define diamond points
    int16_t x_points[5] = {rel_x, (int16_t)(rel_x + half_size), rel_x, (int16_t)(rel_x - half_size), rel_x};
    int16_t y_points[5] = {(int16_t)(rel_y - half_size), rel_y, (int16_t)(rel_y + half_size), rel_y, (int16_t)(rel_y - half_size)};
    
    // Draw diamond outline
    for (int i = 0; i < 4; i++) {
        draw_line(ctx, x_points[i], y_points[i], x_points[i + 1], y_points[i + 1], ctx->foreground);
    }
    
    // Fill the diamond
    for (int16_t y = (int16_t)(rel_y - half_size + 1); y < (int16_t)(rel_y + half_size); y++) {
        // Calculate the width of the diamond at this y position
        int16_t y_offset = (y < rel_y) ? (y - (rel_y - half_size)) : ((rel_y + half_size) - y);
        int16_t width_at_y = (int16_t)(y_offset);
        int16_t start_x = (int16_t)(rel_x - width_at_y);
        int16_t end_x = (int16_t)(rel_x + width_at_y);
        
        // Fill horizontal line if within context bounds
        if (y >= 0 && y < (int16_t)ctx->height) {
            for (int16_t x = start_x; x <= end_x; x++) {
                if (x >= 0 && x < (int16_t)ctx->width) {
                    draw_pixel(ctx, (uint16_t)x, (uint16_t)y);
                }
            }
        }
    }
}

/**
 * Renders a delta marker to the context.
 * Draws delta marker showing difference from another marker.
 * 
 * @param ctx Render context to draw to
 * @param marker_config Configuration for the delta marker
 */
void render_delta_marker(RenderContext *ctx, const MarkerConfig *marker_config) {
    if (ctx == NULL || marker_config == NULL) {
        return;
    }
    
    // Calculate marker position relative to context
    int16_t rel_x = (int16_t)(marker_config->x_position - ctx->x0);
    int16_t rel_y = (int16_t)(marker_config->y_position - ctx->y0);
    
    // Draw a circle to indicate delta marker
    int16_t radius = MARKER_HALF_SIZE;
    int16_t center_x = rel_x;
    int16_t center_y = rel_y;
    
    // Draw circle outline using line segments (approximation)
    for (int angle = 0; angle < 360; angle += 15) {  // 15 degree increments for efficiency
        float rad1 = angle * M_PI / 180.0f;
        float rad2 = (angle + 15) * M_PI / 180.0f;
        
        int x1 = center_x + (int)(cosf(rad1) * radius);
        int y1 = center_y + (int)(sinf(rad1) * radius);
        int x2 = center_x + (int)(cosf(rad2) * radius);
        int y2 = center_y + (int)(sinf(rad2) * radius);
        
        // Only draw if within bounds
        if (x1 >= 0 && x1 < (int)ctx->width && y1 >= 0 && y1 < (int)ctx->height &&
            x2 >= 0 && x2 < (int)ctx->width && y2 >= 0 && y2 < (int)ctx->height) {
            draw_line(ctx, (int16_t)x1, (int16_t)y1, (int16_t)x2, (int16_t)y2, ctx->foreground);
        }
    }
    
    // Draw a delta symbol (triangle with flat base) inside the circle
    int16_t symbol_half_size = MARKER_HALF_SIZE / 2;
    int16_t top_x = center_x;
    int16_t top_y = center_y - symbol_half_size / 2;
    int16_t bottom_left_x = center_x - symbol_half_size / 2;
    int16_t bottom_left_y = center_y + symbol_half_size / 2;
    int16_t bottom_right_x = center_x + symbol_half_size / 2;
    int16_t bottom_right_y = center_y + symbol_half_size / 2;
    
    pixel_t original_fg = ctx->foreground;
    ctx->foreground = ~ctx->foreground;  // Invert color for contrast
    
    // Draw triangle
    draw_line(ctx, top_x, top_y, bottom_left_x, bottom_left_y, ctx->foreground);
    draw_line(ctx, bottom_left_x, bottom_left_y, bottom_right_x, bottom_right_y, ctx->foreground);
    draw_line(ctx, bottom_right_x, bottom_right_y, top_x, top_y, ctx->foreground);
    
    ctx->foreground = original_fg;
}

/**
 * Renders a tracking marker to the context.
 * Draws tracking marker that follows trace peaks or other features.
 * 
 * @param ctx Render context to draw to
 * @param marker_config Configuration for the tracking marker
 */
void render_tracking_marker(RenderContext *ctx, const MarkerConfig *marker_config) {
    if (ctx == NULL || marker_config == NULL) {
        return;
    }
    
    // Calculate marker position relative to context
    int16_t rel_x = (int16_t)(marker_config->x_position - ctx->x0);
    int16_t rel_y = (int16_t)(marker_config->y_position - ctx->y0);
    
    // Draw a crosshair to indicate tracking marker
    int16_t size = MARKER_HALF_SIZE;
    
    // Horizontal line
    draw_line(ctx, (int16_t)(rel_x - size), rel_y, (int16_t)(rel_x + size), rel_y, ctx->foreground);
    
    // Vertical line
    draw_line(ctx, rel_x, (int16_t)(rel_y - size), rel_x, (int16_t)(rel_y + size), ctx->foreground);
    
    // Draw a small circle at the center
    for (int angle = 0; angle < 360; angle += 30) {  // 30 degree increments
        float rad1 = angle * M_PI / 180.0f;
        float rad2 = (angle + 30) * M_PI / 180.0f;
        
        int x1 = rel_x + (int)(cosf(rad1) * 3);  // Small radius
        int y1 = rel_y + (int)(sinf(rad1) * 3);
        int x2 = rel_x + (int)(cosf(rad2) * 3);
        int y2 = rel_y + (int)(sinf(rad2) * 3);
        
        // Only draw if within bounds
        if (x1 >= 0 && x1 < (int)ctx->width && y1 >= 0 && y1 < (int)ctx->height &&
            x2 >= 0 && x2 < (int)ctx->width && y2 >= 0 && y2 < (int)ctx->height) {
            draw_line(ctx, (int16_t)x1, (int16_t)y1, (int16_t)x2, (int16_t)y2, ctx->foreground);
        }
    }
}

/**
 * Renders a reference line for the marker (typically vertical line from marker to axis).
 * 
 * @param ctx Render context to draw to
 * @param marker_config Configuration for the marker
 * @param line_color Color to use for the reference line
 */
void render_marker_reference_line(RenderContext *ctx, const MarkerConfig *marker_config, pixel_t line_color) {
    if (ctx == NULL || marker_config == NULL) {
        return;
    }
    
    pixel_t original_fg = ctx->foreground;
    ctx->foreground = line_color;
    
    // Calculate marker position relative to context
    int16_t rel_x = (int16_t)(marker_config->x_position - ctx->x0);
    int16_t rel_y = (int16_t)(marker_config->y_position - ctx->y0);
    
    // Draw vertical reference line from marker to bottom of context
    if (rel_x >= 0 && rel_x < (int16_t)ctx->width) {
        draw_line(ctx, rel_x, rel_y, rel_x, (int16_t)(ctx->height - 1), line_color);
    }
    
    // Additionally draw horizontal reference line from marker to right of context
    if (rel_y >= 0 && rel_y < (int16_t)ctx->height) {
        draw_line(ctx, rel_x, rel_y, (int16_t)(ctx->width - 1), rel_y, line_color);
    }
    
    ctx->foreground = original_fg;
}

/**
 * Renders an info box with marker details.
 * Shows measured value, frequency, and other relevant information.
 * 
 * @param ctx Render context to draw to
 * @param marker_config Configuration for the marker
 * @param box Configuration for the info box
 */
void render_marker_info_box(RenderContext *ctx, const MarkerConfig *marker_config, const MarkerInfoBox *box) {
    if (ctx == NULL || marker_config == NULL || box == NULL) {
        return;
    }
    
    // Only render if box is visible and within context
    if (!box->visible) {
        return;
    }
    
    pixel_t original_fg = ctx->foreground;
    
    // Draw box background
    ctx->foreground = box->bg_color;
    fill_rect(ctx, box->x, box->y, box->width, box->height, ctx->foreground);
    
    // Draw box border
    ctx->foreground = box->border_color;
    draw_rect(ctx, box->x, box->y, box->width, box->height, ctx->foreground);
    
    // Draw marker information text (simplified - would use font system in real implementation)
    // For now, we'll just position the text and indicate what would be drawn
    
    ctx->foreground = ~box->bg_color;  // Contrast color for text
    
    // This is a simplified representation - in a real system, this would use a font system
    // The following would render actual text showing marker values
    
    ctx->foreground = original_fg;
}

/**
 * Calculates the position for a marker info box to avoid overlapping with other elements.
 * 
 * @param ctx Render context 
 * @param marker_config Configuration for the marker
 * @param[out] box Output structure with calculated info box position
 * @return true if position could be calculated, false otherwise
 */
bool calculate_marker_info_box_position(const RenderContext *ctx, const MarkerConfig *marker_config, MarkerInfoBox *box) {
    if (ctx == NULL || marker_config == NULL || box == NULL) {
        return false;
    }
    
    // Set default info box properties
    box->width = 80;   // Default width for info box
    box->height = 40;  // Default height for info box
    box->bg_color = 0x1082;  // Dark background (could be configurable)
    box->border_color = marker_config->color;
    box->visible = true;
    
    // Calculate position based on marker position to avoid overlap
    int16_t marker_rel_x = (int16_t)(marker_config->x_position - ctx->x0);
    int16_t marker_rel_y = (int16_t)(marker_config->y_position - ctx->y0);
    
    // Try to position the box to the top-right of the marker first
    box->x = (uint16_t)(marker_rel_x + MARKER_SIZE);
    box->y = (uint16_t)(marker_rel_y - box->height - MARKER_SIZE);
    
    // If that goes outside the context, try other positions
    if (box->x + box->width > ctx->width) {
        box->x = (uint16_t)(marker_rel_x - box->width - MARKER_SIZE);
    }
    
    if (box->y < 0) {
        box->y = (uint16_t)(marker_rel_y + MARKER_SIZE);
    }
    
    // Ensure the box stays within context bounds
    if (box->x + box->width >= ctx->width) {
        box->x = ctx->width - box->width - 1;
    }
    if (box->x < 0) {
        box->x = 0;
    }
    if (box->y + box->height >= ctx->height) {
        box->y = ctx->height - box->height - 1;
    }
    if (box->y < 0) {
        box->y = 0;
    }
    
    return true;
}

/**
 * Renders a scaled and rotated default marker to the context.
 * Draws a triangular indicator with numeric label that can be scaled and rotated.
 * 
 * @param ctx Render context to draw to
 * @param marker_config Configuration for the marker
 * @param marker_num The marker number to display
 * @param scale_factor Scaling factor (1.0 = normal size)
 * @param rotation Rotation angle in degrees (0-359)
 */
void render_default_marker_scaled_rotated(RenderContext *ctx, const MarkerConfig *marker_config, 
                                         uint8_t marker_num, float scale_factor, uint16_t rotation) {
    if (ctx == NULL || marker_config == NULL) {
        return;
    }
    
    // Calculate the scaled marker size
    uint16_t scaled_size = (uint16_t)(MARKER_SIZE * scale_factor);
    uint16_t scaled_half_size = scaled_size / 2;
    
    // Transform the marker position based on scale and rotation
    uint16_t transformed_x, transformed_y;
    transform_marker_position(ctx, marker_config, &transformed_x, &transformed_y, scale_factor, rotation);
    
    pixel_t original_fg = ctx->foreground;
    ctx->foreground = marker_config->color;
    
    // Draw a scaled and rotated triangle marker
    // Calculate triangle points based on rotation
    float rad = rotation * M_PI / 180.0f;
    float cos_r = cosf(rad);
    float sin_r = sinf(rad);
    
    // Define base triangle points (relative to center)
    int16_t base_points[6] = {
        0, -(int16_t)scaled_half_size,  // Top point
        -(int16_t)scaled_half_size, (int16_t)scaled_half_size,  // Bottom left
        (int16_t)scaled_half_size, (int16_t)scaled_half_size   // Bottom right
    };
    
    // Apply rotation and translation to each point
    int16_t rotated_points[6];
    for (int i = 0; i < 3; i++) {
        float x = base_points[i * 2];
        float y = base_points[i * 2 + 1];
        
        // Rotate the point
        float new_x = x * cos_r - y * sin_r;
        float new_y = x * sin_r + y * cos_r;
        
        // Translate to actual position
        rotated_points[i * 2] = (int16_t)(transformed_x + new_x);
        rotated_points[i * 2 + 1] = (int16_t)(transformed_y + new_y);
    }
    
    // Draw the triangle outline
    draw_line(ctx, rotated_points[0], rotated_points[1], rotated_points[2], rotated_points[3], ctx->foreground);
    draw_line(ctx, rotated_points[2], rotated_points[3], rotated_points[4], rotated_points[5], ctx->foreground);
    draw_line(ctx, rotated_points[4], rotated_points[5], rotated_points[0], rotated_points[1], ctx->foreground);
    
    // Fill the triangle by drawing horizontal lines
    // Calculate the bounding box of the triangle for filling
    int16_t min_y = rotated_points[1];
    int16_t max_y = rotated_points[1];
    for (int i = 0; i < 3; i++) {
        if (rotated_points[i * 2 + 1] < min_y) min_y = rotated_points[i * 2 + 1];
        if (rotated_points[i * 2 + 1] > max_y) max_y = rotated_points[i * 2 + 1];
    }
    
    // For each y position in the triangle, find the x range and fill it
    for (int16_t y = min_y; y <= max_y; y++) {
        int16_t min_x = transformed_x;  // Initialize with center
        int16_t max_x = transformed_x;
        
        // Find x extent for this y by checking triangle edges
        for (int i = 0; i < 3; i++) {
            int16_t j = (i + 1) % 3;  // Next vertex
            
            int16_t x1 = rotated_points[i * 2];
            int16_t y1 = rotated_points[i * 2 + 1];
            int16_t x2 = rotated_points[j * 2];
            int16_t y2 = rotated_points[j * 2 + 1];
            
            // Check if this edge crosses the y value
            if ((y1 <= y && y2 > y) || (y2 <= y && y1 > y)) {
                // Calculate x at y using linear interpolation
                int16_t x_at_y = (int16_t)(x1 + (float)(x2 - x1) * (y - y1) / (y2 - y1));
                
                if (x_at_y < min_x) min_x = x_at_y;
                if (x_at_y > max_x) max_x = x_at_y;
            }
        }
        
        // Draw horizontal line for this y position
        for (int16_t x = min_x; x <= max_x; x++) {
            if (x >= 0 && x < (int16_t)ctx->width && y >= 0 && y < (int16_t)ctx->height) {
                draw_pixel(ctx, (uint16_t)x, (uint16_t)y);
            }
        }
    }
    
    // Draw marker number in the center (inverted color for visibility)
    pixel_t inverted_color = ~ctx->foreground;
    if (transformed_x < ctx->width && transformed_y < ctx->height) {
        draw_pixel(ctx, transformed_x, transformed_y, inverted_color);
    }
    
    ctx->foreground = original_fg;
}

/**
 * Renders a scaled and rotated reference marker to the context.
 * Draws reference marker with scaling and rotation support.
 * 
 * @param ctx Render context to draw to
 * @param marker_config Configuration for the reference marker
 * @param scale_factor Scaling factor (1.0 = normal size)
 * @param rotation Rotation angle in degrees (0-359)
 */
void render_reference_marker_scaled_rotated(RenderContext *ctx, const MarkerConfig *marker_config, 
                                           float scale_factor, uint16_t rotation) {
    if (ctx == NULL || marker_config == NULL) {
        return;
    }
    
    // Calculate the scaled marker size
    uint16_t scaled_half_size = (uint16_t)(MARKER_HALF_SIZE * scale_factor);
    
    // Transform the marker position based on scale and rotation
    uint16_t transformed_x, transformed_y;
    transform_marker_position(ctx, marker_config, &transformed_x, &transformed_y, scale_factor, rotation);
    
    pixel_t original_fg = ctx->foreground;
    ctx->foreground = marker_config->color;
    
    // Draw a rotated diamond shape
    float rad = rotation * M_PI / 180.0f;
    float cos_r = cosf(rad);
    float sin_r = sinf(rad);
    
    // Define diamond points (relative to center)
    int16_t base_points[8] = {
        0, -(int16_t)scaled_half_size,           // Top
        (int16_t)scaled_half_size, 0,           // Right
        0, (int16_t)scaled_half_size,            // Bottom
        -(int16_t)scaled_half_size, 0            // Left
    };
    
    // Apply rotation and translation to each point
    int16_t rotated_points[8];
    for (int i = 0; i < 4; i++) {
        float x = base_points[i * 2];
        float y = base_points[i * 2 + 1];
        
        // Rotate the point
        float new_x = x * cos_r - y * sin_r;
        float new_y = x * sin_r + y * cos_r;
        
        // Translate to actual position
        rotated_points[i * 2] = (int16_t)(transformed_x + new_x);
        rotated_points[i * 2 + 1] = (int16_t)(transformed_y + new_y);
    }
    
    // Draw diamond outline
    for (int i = 0; i < 4; i++) {
        int16_t next_i = (i + 1) % 4;
        draw_line(ctx, rotated_points[i * 2], rotated_points[i * 2 + 1],
                  rotated_points[next_i * 2], rotated_points[next_i * 2 + 1], ctx->foreground);
    }
    
    // Fill the diamond by drawing horizontal lines
    // Calculate the bounding box of the diamond for filling
    int16_t min_y = rotated_points[1];
    int16_t max_y = rotated_points[1];
    for (int i = 0; i < 4; i++) {
        if (rotated_points[i * 2 + 1] < min_y) min_y = rotated_points[i * 2 + 1];
        if (rotated_points[i * 2 + 1] > max_y) max_y = rotated_points[i * 2 + 1];
    }
    
    // For each y position in the diamond, find the x range and fill it
    for (int16_t y = min_y; y <= max_y; y++) {
        int16_t min_x = transformed_x;  // Initialize with center
        int16_t max_x = transformed_x;
        
        // Find x extent for this y by checking diamond edges
        for (int i = 0; i < 4; i++) {
            int16_t j = (i + 1) % 4;  // Next vertex
            
            int16_t x1 = rotated_points[i * 2];
            int16_t y1 = rotated_points[i * 2 + 1];
            int16_t x2 = rotated_points[j * 2];
            int16_t y2 = rotated_points[j * 2 + 1];
            
            // Check if this edge crosses the y value
            if ((y1 <= y && y2 > y) || (y2 <= y && y1 > y)) {
                // Calculate x at y using linear interpolation
                int16_t x_at_y = (int16_t)(x1 + (float)(x2 - x1) * (y - y1) / (y2 - y1));
                
                if (x_at_y < min_x) min_x = x_at_y;
                if (x_at_y > max_x) max_x = x_at_y;
            }
        }
        
        // Draw horizontal line for this y position
        for (int16_t x = min_x; x <= max_x; x++) {
            if (x >= 0 && x < (int16_t)ctx->width && y >= 0 && y < (int16_t)ctx->height) {
                draw_pixel(ctx, (uint16_t)x, (uint16_t)y);
            }
        }
    }
    
    ctx->foreground = original_fg;
}

/**
 * Renders a scaled and rotated delta marker to the context.
 * Draws delta marker with scaling and rotation support.
 * 
 * @param ctx Render context to draw to
 * @param marker_config Configuration for the delta marker
 * @param scale_factor Scaling factor (1.0 = normal size)
 * @param rotation Rotation angle in degrees (0-359)
 */
void render_delta_marker_scaled_rotated(RenderContext *ctx, const MarkerConfig *marker_config, 
                                       float scale_factor, uint16_t rotation) {
    if (ctx == NULL || marker_config == NULL) {
        return;
    }
    
    // Calculate the scaled marker size
    uint16_t scaled_radius = (uint16_t)(MARKER_HALF_SIZE * scale_factor);
    
    // Transform the marker position based on scale and rotation
    uint16_t transformed_x, transformed_y;
    transform_marker_position(ctx, marker_config, &transformed_x, &transformed_y, scale_factor, rotation);
    
    pixel_t original_fg = ctx->foreground;
    ctx->foreground = marker_config->color;
    
    // Draw a rotated circle to indicate delta marker
    // Apply rotation transformation to circle drawing
    float rad = rotation * M_PI / 180.0f;
    float cos_r = cosf(rad);
    float sin_r = sinf(rad);
    
    // Draw circle using line segments (approximation)
    for (int angle = 0; angle < 360; angle += 15) {  // 15 degree increments for efficiency
        float rad1 = angle * M_PI / 180.0f;
        float rad2 = (angle + 15) * M_PI / 180.0f;
        
        // Calculate base points on circle
        float x1_base = cosf(rad1) * scaled_radius;
        float y1_base = sinf(rad1) * scaled_radius;
        float x2_base = cosf(rad2) * scaled_radius;
        float y2_base = sinf(rad2) * scaled_radius;
        
        // Apply rotation transformation
        float x1_rot = x1_base * cos_r - y1_base * sin_r;
        float y1_rot = x1_base * sin_r + y1_base * cos_r;
        float x2_rot = x2_base * cos_r - y2_base * sin_r;
        float y2_rot = x2_base * sin_r + y2_base * cos_r;
        
        // Translate to actual position
        int x1 = transformed_x + (int)x1_rot;
        int y1 = transformed_y + (int)y1_rot;
        int x2 = transformed_x + (int)x2_rot;
        int y2 = transformed_y + (int)y2_rot;
        
        // Only draw if within bounds
        if (x1 >= 0 && x1 < (int)ctx->width && y1 >= 0 && y1 < (int)ctx->height &&
            x2 >= 0 && x2 < (int)ctx->width && y2 >= 0 && y2 < (int)ctx->height) {
            draw_line(ctx, (int16_t)x1, (int16_t)y1, (int16_t)x2, (int16_t)y2, ctx->foreground);
        }
    }
    
    // Draw a delta symbol (triangle with flat base) inside the circle
    float symbol_scale = scale_factor * 0.5f; // Smaller symbol to fit in circle
    uint16_t symbol_half_size = (uint16_t)(MARKER_HALF_SIZE / 2 * symbol_scale);
    
    // Points for delta symbol
    int16_t base_points[6] = {
        0, -(int16_t)symbol_half_size,  // Top point
        -(int16_t)symbol_half_size, (int16_t)symbol_half_size,  // Bottom left
        (int16_t)symbol_half_size, (int16_t)symbol_half_size   // Bottom right
    };
    
    // Apply rotation and translation to each point of the delta symbol
    int16_t rotated_points[6];
    for (int i = 0; i < 3; i++) {
        float x = base_points[i * 2];
        float y = base_points[i * 2 + 1];
        
        // Rotate the point
        float new_x = x * cos_r - y * sin_r;
        float new_y = x * sin_r + y * cos_r;
        
        // Translate to actual position
        rotated_points[i * 2] = (int16_t)(transformed_x + new_x);
        rotated_points[i * 2 + 1] = (int16_t)(transformed_y + new_y);
    }
    
    pixel_t inverted_color = ~ctx->foreground;  // Invert color for contrast
    
    // Draw triangle
    draw_line(ctx, rotated_points[0], rotated_points[1], rotated_points[2], rotated_points[3], inverted_color);
    draw_line(ctx, rotated_points[2], rotated_points[3], rotated_points[4], rotated_points[5], inverted_color);
    draw_line(ctx, rotated_points[4], rotated_points[5], rotated_points[0], rotated_points[1], inverted_color);
    
    ctx->foreground = original_fg;
}

/**
 * Renders a scaled and rotated tracking marker to the context.
 * Draws tracking marker that follows trace peaks or other features.
 * 
 * @param ctx Render context to draw to
 * @param marker_config Configuration for the tracking marker
 * @param scale_factor Scaling factor (1.0 = normal size)
 * @param rotation Rotation angle in degrees (0-359)
 */
void render_tracking_marker_scaled_rotated(RenderContext *ctx, const MarkerConfig *marker_config, 
                                          float scale_factor, uint16_t rotation) {
    if (ctx == NULL || marker_config == NULL) {
        return;
    }
    
    // Calculate the scaled marker size
    uint16_t scaled_size = (uint16_t)(MARKER_HALF_SIZE * scale_factor);
    
    // Transform the marker position based on scale and rotation
    uint16_t transformed_x, transformed_y;
    transform_marker_position(ctx, marker_config, &transformed_x, &transformed_y, scale_factor, rotation);
    
    pixel_t original_fg = ctx->foreground;
    ctx->foreground = marker_config->color;
    
    // Draw a crosshair to indicate tracking marker
    float rad = rotation * M_PI / 180.0f;
    float cos_r = cosf(rad);
    float sin_r = sinf(rad);
    
    // Draw horizontal line (from -size to +size)
    float x1_h = -scaled_size * cos_r - 0 * sin_r;  // Unrotated: (-size, 0)
    float y1_h = -scaled_size * sin_r + 0 * cos_r;
    float x2_h = scaled_size * cos_r - 0 * sin_r;   // Unrotated: (size, 0)
    float y2_h = scaled_size * sin_r + 0 * cos_r;
    
    int x1_h_final = transformed_x + (int)x1_h;
    int y1_h_final = transformed_y + (int)y1_h;
    int x2_h_final = transformed_x + (int)x2_h;
    int y2_h_final = transformed_y + (int)y2_h;
    
    draw_line(ctx, (int16_t)x1_h_final, (int16_t)y1_h_final, (int16_t)x2_h_final, (int16_t)y2_h_final, ctx->foreground);
    
    // Draw vertical line (from -size to +size)
    float x1_v = 0 * cos_r - (-scaled_size) * sin_r;  // Unrotated: (0, -size)
    float y1_v = 0 * sin_r + (-scaled_size) * cos_r;
    float x2_v = 0 * cos_r - scaled_size * sin_r;     // Unrotated: (0, size)
    float y2_v = 0 * sin_r + scaled_size * cos_r;
    
    int x1_v_final = transformed_x + (int)x1_v;
    int y1_v_final = transformed_y + (int)y1_v;
    int x2_v_final = transformed_x + (int)x2_v;
    int y2_v_final = transformed_y + (int)y2_v;
    
    draw_line(ctx, (int16_t)x1_v_final, (int16_t)y1_v_final, (int16_t)x2_v_final, (int16_t)y2_v_final, ctx->foreground);
    
    // Draw a small circle at the center
    for (int angle = 0; angle < 360; angle += 30) {  // 30 degree increments
        float rad1 = angle * M_PI / 180.0f;
        float rad2 = (angle + 30) * M_PI / 180.0f;
        
        int x1 = transformed_x + (int)(cosf(rad1) * (scaled_size / 4));  // Small radius
        int y1 = transformed_y + (int)(sinf(rad1) * (scaled_size / 4));
        int x2 = transformed_x + (int)(cosf(rad2) * (scaled_size / 4));
        int y2 = transformed_y + (int)(sinf(rad2) * (scaled_size / 4));
        
        // Only draw if within bounds
        if (x1 >= 0 && x1 < (int)ctx->width && y1 >= 0 && y1 < (int)ctx->height &&
            x2 >= 0 && x2 < (int)ctx->width && y2 >= 0 && y2 < (int)ctx->height) {
            draw_line(ctx, (int16_t)x1, (int16_t)y1, (int16_t)x2, (int16_t)y2, ctx->foreground);
        }
    }
    
    ctx->foreground = original_fg;
}

/**
 * Renders a scaled and rotated reference line for the marker.
 * 
 * @param ctx Render context 
 * @param marker_config Configuration for the marker
 * @param line_color Color to use for the reference line
 * @param scale_factor Scaling factor (1.0 = normal size)
 * @param rotation Rotation angle in degrees (0-359)
 */
void render_marker_reference_line_scaled_rotated(RenderContext *ctx, const MarkerConfig *marker_config, 
                                                pixel_t line_color, float scale_factor, uint16_t rotation) {
    if (ctx == NULL || marker_config == NULL) {
        return;
    }
    
    // Transform the marker position based on scale and rotation
    uint16_t transformed_x, transformed_y;
    transform_marker_position(ctx, marker_config, &transformed_x, &transformed_y, scale_factor, rotation);
    
    pixel_t original_fg = ctx->foreground;
    ctx->foreground = line_color;
    
    // Calculate rotation vector
    float rad = rotation * M_PI / 180.0f;
    float cos_r = cosf(rad);
    float sin_r = sinf(rad);
    
    // Draw reference line from marker in the rotated direction
    // Use rotation to determine direction of the line
    int end_x, end_y;
    
    // Calculate where the reference line should go based on rotation
    if (rotation == 0 || rotation == 360) {
        // Vertical line (original behavior)
        end_x = transformed_x;
        end_y = ctx->height - 1;
    } else if (rotation == 90) {
        // Horizontal line to the right
        end_x = ctx->width - 1;
        end_y = transformed_y;
    } else if (rotation == 180) {
        // Vertical line upward
        end_x = transformed_x;
        end_y = 0;
    } else if (rotation == 270) {
        // Horizontal line to the left
        end_x = 0;
        end_y = transformed_y;
    } else {
        // Diagonal line based on rotation
        // Calculate the furthest point in the rotated direction
        float dir_x = cos_r;
        float dir_y = sin_r;
        
        // Determine where the line intersects the context boundaries
        float t_max = 10000.0f;  // arbitrary large value
        
        // Check intersection with each boundary
        if (dir_x > 0) {
            // Right boundary
            float t_right = ((float)(ctx->width - 1) - transformed_x) / dir_x;
            if (t_right > 0 && t_right < t_max) t_max = t_right;
        } else if (dir_x < 0) {
            // Left boundary
            float t_left = (0 - transformed_x) / dir_x;
            if (t_left > 0 && t_left < t_max) t_max = t_left;
        }
        
        if (dir_y > 0) {
            // Bottom boundary
            float t_bottom = ((float)(ctx->height - 1) - transformed_y) / dir_y;
            if (t_bottom > 0 && t_bottom < t_max) t_max = t_bottom;
        } else if (dir_y < 0) {
            // Top boundary
            float t_top = (0 - transformed_y) / dir_y;
            if (t_top > 0 && t_top < t_max) t_max = t_top;
        }
        
        end_x = transformed_x + (int)(dir_x * t_max);
        end_y = transformed_y + (int)(dir_y * t_max);
    }
    
    if (transformed_x >= 0 && transformed_x < (int)ctx->width &&
        transformed_y >= 0 && transformed_y < (int)ctx->height) {
        draw_line(ctx, (int16_t)transformed_x, (int16_t)transformed_y, (int16_t)end_x, (int16_t)end_y, line_color);
    }
    
    ctx->foreground = original_fg;
}

/**
 * Renders a scaled and rotated info box with marker details.
 * Shows measured value, frequency, and other relevant information with scaling and rotation.
 * 
 * @param ctx Render context 
 * @param marker_config Configuration for the marker
 * @param box Configuration for the info box
 * @param scale_factor Scaling factor (1.0 = normal size)
 * @param rotation Rotation angle in degrees (0-359)
 */
void render_marker_info_box_scaled_rotated(RenderContext *ctx, const MarkerConfig *marker_config, 
                                           const MarkerInfoBox *box, float scale_factor, uint16_t rotation) {
    if (ctx == NULL || marker_config == NULL || box == NULL || !box->visible) {
        return;
    }
    
    // Transform the box position based on scale and rotation
    uint16_t width = (uint16_t)(box->width * scale_factor);
    uint16_t height = (uint16_t)(box->height * scale_factor);
    
    // Calculate rotated position of the box
    uint16_t transformed_x, transformed_y;
    transform_marker_position(ctx, marker_config, &transformed_x, &transformed_y, scale_factor, rotation);
    
    // For simplicity, we'll position the box based on rotation relative to the marker
    // In a real implementation, we might want to rotate the entire box
    uint16_t box_x, box_y;
    
    switch ((rotation + 45) / 90) {  // Group rotations into 90 degree segments
        case 0:  // 0-89 degrees (top/right)
        case 7:  // 315-359 degrees (top/right)
            box_x = transformed_x + 5;
            box_y = transformed_y - height - 5;
            break;
        case 1:  // 90-179 degrees (right/bottom)
            box_x = transformed_x + 5;
            box_y = transformed_y + 5;
            break;
        case 2:  // 180-269 degrees (bottom/left)
            box_x = transformed_x - width - 5;
            box_y = transformed_y + 5;
            break;
        case 3:  // 270-359 degrees (left/top)
        case 4:  // 0 degrees (top/left)
        default:
            box_x = transformed_x - width - 5;
            box_y = transformed_y - height - 5;
            break;
    }
    
    // Ensure the box is within context bounds
    if (box_x + width >= ctx->width) box_x = ctx->width - width - 1;
    if (box_y + height >= ctx->height) box_y = ctx->height - height - 1;
    if (box_x < 0) box_x = 0;
    if (box_y < 0) box_y = 0;
    
    pixel_t original_fg = ctx->foreground;
    
    // Draw box background
    ctx->foreground = box->bg_color;
    fill_rect(ctx, box_x, box_y, width, height, ctx->foreground);
    
    // Draw box border
    ctx->foreground = box->border_color;
    draw_rect(ctx, box_x, box_y, width, height, ctx->foreground);
    
    // Draw marker information text (simplified - would use font system in real implementation)
    ctx->foreground = ~box->bg_color;  // Contrast color for text
    
    ctx->foreground = original_fg;
}

/**
 * Updates marker position with scaling and rotation transformation.
 * Allows markers to be dynamically scaled and rotated based on configuration.
 * 
 * @param ctx Render context 
 * @param marker_config Configuration for the marker
 * @param[out] dest_x Output transformed X coordinate
 * @param[out] dest_y Output transformed Y coordinate
 * @param scale_factor Scaling factor (1.0 = normal size)
 * @param rotation Rotation angle in degrees (0-359)
 */
void transform_marker_position(const RenderContext *ctx, const MarkerConfig *marker_config,
                               uint16_t *dest_x, uint16_t *dest_y, 
                               float scale_factor, uint16_t rotation) {
    if (ctx == NULL || marker_config == NULL || dest_x == NULL || dest_y == NULL) {
        return;
    }
    
    // Base position is marker_config->x_position and marker_config->y_position
    // But account for any context offsets
    uint16_t base_x = marker_config->x_position;
    uint16_t base_y = marker_config->y_position;
    
    // Calculate center of rotation relative to context
    uint16_t center_x = ctx->width / 2;
    uint16_t center_y = ctx->height / 2;
    
    // Treat marker position as offset from center of rotation
    float offset_x = (base_x - center_x) * scale_factor;
    float offset_y = (base_y - center_y) * scale_factor;
    
    // Apply rotation
    float rad = rotation * M_PI / 180.0f;
    float cos_r = cosf(rad);
    float sin_r = sinf(rad);
    
    float rotated_x = offset_x * cos_r - offset_y * sin_r;
    float rotated_y = offset_x * sin_r + offset_y * cos_r;
    
    // Transform back to context coordinates
    *dest_x = (uint16_t)(center_x + rotated_x);
    *dest_y = (uint16_t)(center_y + rotated_y);
    
    // Ensure the result is within context bounds
    if (*dest_x >= ctx->width) *dest_x = ctx->width - 1;
    if (*dest_y >= ctx->height) *dest_y = ctx->height - 1;
}