/**
 * Anti-Aliased Grid Layer Implementation
 * 
 * Architected by @momentics, (c) 2025 @momentics, momentics@gmail.com
 * 
 * This module implements anti-aliased rendering of grid lines and scales for the NanoVNA display system.
 * The implementation is optimized for the tile-based rendering approach while providing smoother
 * grid lines using anti-aliasing techniques. This dramatically reduces the jagged appearance
 * of diagonal grid lines, especially on lower-resolution displays.
 * 
 * The module implements specialized algorithms for different grid types,
 * with particular attention to the anti-aliasing algorithms required for
 * high-quality rendering of various grid types. The code is designed to be memory-efficient
 * for microcontroller environments with limited RAM and flash storage.
 */

#include <math.h>
#include <string.h>
#include "grid_layer.h"
#include "primitive_ops.h"
#include "nanovna.h"  // For access to global sweep variables

/**
 * Internal helper function to draw an anti-aliased line.
 * Uses a variation of Xiaolin Wu's algorithm optimized for embedded systems.
 * 
 * @param ctx Render context to draw to
 * @param x0 Starting X-coordinate
 * @param y0 Starting Y-coordinate
 * @param x1 Ending X-coordinate
 * @param y1 Ending Y-coordinate
 * @param color Base color for the line
 * @param thickness Thickness of the line in pixels
 */
static void draw_line_aa(RenderContext *ctx, int16_t x0, int16_t y0, int16_t x1, int16_t y1, 
                         pixel_t color, uint8_t thickness) {
    (void)thickness;  // Suppress unused parameter warning for now
    
    // For embedded systems, we implement a simplified anti-aliasing approach
    // Draw the main line
    draw_line_antialias(ctx, x0, y0, x1, y1, color);
    
    // Optionally draw adjacent lines at reduced intensity for thicker anti-aliasing
    // Only if not at the edges of the context
    if (x0 > 0 && x1 > 0 && y0 > 0 && y1 > 0) {
        pixel_t dim_color = (color >> 1) & 0x55555555;  // Dim the color by halving each RGB component
        draw_line_antialias(ctx, x0, y0 - 1, x1, y1 - 1, dim_color);
        draw_line_antialias(ctx, x0, y0 + 1, x1, y1 + 1, dim_color);
    }
}

/**
 * Renders an anti-aliased rectangular grid (for linear/log magnitude) to the context.
 * Uses optimized algorithms for efficiently drawing horizontal and vertical grid lines
 * with anti-aliasing to reduce visual artifacts.
 * 
 * @param ctx Render context to draw to
 * @param grid_config Configuration for the rectangular grid
 * @param x_start First X coordinate to render from
 * @param x_end Last X coordinate to render to
 * @param y_start First Y coordinate to render from
 * @param y_end Last Y coordinate to render to
 */
void render_rectangular_grid_aa(RenderContext *ctx, const GridConfig *grid_config,
                                uint16_t x_start, uint16_t x_end,
                                uint16_t y_start, uint16_t y_end) {
    if (ctx == NULL || grid_config == NULL) {
        return;
    }
    
    pixel_t original_fg = ctx->foreground;
    
    // Draw major vertical lines
    ctx->foreground = grid_config->major_color;
    for (uint16_t x = x_start; x <= x_end; x += grid_config->major_spacing) {
        if (x >= ctx->width) break;
        draw_line_aa(ctx, (int16_t)x, (int16_t)y_start, (int16_t)x, (int16_t)y_end, 
                     grid_config->major_color, 1);
    }
    
    // Draw major horizontal lines
    for (uint16_t y = y_start; y <= y_end; y += grid_config->major_spacing) {
        if (y >= ctx->height) break;
        draw_line_aa(ctx, (int16_t)x_start, (int16_t)y, (int16_t)x_end, (int16_t)y, 
                     grid_config->major_color, 1);
    }
    
    // Draw minor vertical lines if spacing is appropriate
    if (grid_config->minor_spacing > 0 && grid_config->minor_spacing < grid_config->major_spacing) {
        ctx->foreground = grid_config->minor_color;
        for (uint16_t x = x_start; x <= x_end; x += grid_config->minor_spacing) {
            if (x >= ctx->width) break;
            // Only draw if this isn't also a major grid line
            if ((x % grid_config->major_spacing) != 0) {
                draw_line_aa(ctx, (int16_t)x, (int16_t)y_start, (int16_t)x, (int16_t)y_end, 
                             grid_config->minor_color, 1);
            }
        }
    }
    
    // Draw minor horizontal lines if spacing is appropriate
    if (grid_config->minor_spacing > 0 && grid_config->minor_spacing < grid_config->major_spacing) {
        for (uint16_t y = y_start; y <= y_end; y += grid_config->minor_spacing) {
            if (y >= ctx->height) break;
            // Only draw if this isn't also a major grid line
            if ((y % grid_config->major_spacing) != 0) {
                draw_line_aa(ctx, (int16_t)x_start, (int16_t)y, (int16_t)x_end, (int16_t)y, 
                             grid_config->minor_color, 1);
            }
        }
    }
    
    ctx->foreground = original_fg;
}

/**
 * Renders an anti-aliased Smith chart grid to the context.
 * Implements the specific mathematical transformations required for Smith chart impedance plots
 * with anti-aliasing for smoother curves.
 * 
 * @param ctx Render context to draw to
 * @param grid_config Configuration for the Smith chart grid
 * @param x_start First X coordinate to render from
 * @param x_end Last X coordinate to render to
 * @param y_start First Y coordinate to render from
 * @param y_end Last Y coordinate to render to
 */
void render_smith_grid_aa(RenderContext *ctx, const GridConfig *grid_config,
                          uint16_t x_start, uint16_t x_end,
                          uint16_t y_start, uint16_t y_end) {
    if (ctx == NULL || grid_config == NULL) {
        return;
    }
    
    pixel_t original_fg = ctx->foreground;
    ctx->foreground = grid_config->major_color;
    
    // Calculate center and radius for Smith chart
    uint16_t center_x = ctx->width / 2;
    uint16_t center_y = ctx->height / 2;
    uint16_t radius = (ctx->width < ctx->height) ? ctx->width / 2 : ctx->height / 2;
    
    // Draw resistance circles (constant resistance, varying reactance)
    for (int r = 1; r <= 9; r++) {  // Resistance circles for 0.1, 0.2, ..., 0.9 normalized resistance
        // Calculate circle center and radius for resistance r/10
        float norm_r = r / 5.0f;  // Normalize to typical Smith chart (0 to 2)
        float center_x_offset = (norm_r / (norm_r + 1.0f)) * radius;
        float circle_radius = 1.0f / (norm_r + 1.0f) * radius;
        
        // Only draw if the circle could intersect with the current tile
        int circle_center_x = center_x - (int)(center_x_offset);
        if (circle_center_x - (int)(circle_radius) <= (int)(x_end + radius) && 
            circle_center_x + (int)(circle_radius) >= (int)(x_start - radius)) {
            
            // Draw the circle using anti-aliased line segments
            for (int angle = 0; angle < 360; angle += 5) {  // 5 degree increments for efficiency
                float rad1 = angle * M_PI / 180.0f;
                float rad2 = (angle + 5) * M_PI / 180.0f;
                
                int x1 = circle_center_x + (int)(cosf(rad1) * circle_radius);
                int y1 = center_y + (int)(sinf(rad1) * circle_radius);
                int x2 = circle_center_x + (int)(cosf(rad2) * circle_radius);
                int y2 = center_y + (int)(sinf(rad2) * circle_radius);
                
                // Only draw if within bounds
                if (x1 >= 0 && x1 < (int)ctx->width && y1 >= 0 && y1 < (int)ctx->height &&
                    x2 >= 0 && x2 < (int)ctx->width && y2 >= 0 && y2 < (int)ctx->height) {
                    draw_line_aa(ctx, (int16_t)x1, (int16_t)y1, (int16_t)x2, (int16_t)y2, 
                                 grid_config->major_color, 1);
                }
            }
        }
    }
    
    // Draw conductance arcs (constant conductance, varying susceptance)
    for (int g = 1; g <= 9; g++) {  // Conductance arcs for 0.1, 0.2, ..., 0.9 normalized conductance
        float norm_g = g / 5.0f;  // Normalize to typical Smith chart (0 to 2)
        float center_y_offset = -1.0f / norm_g * radius;  // Negative for upper half
        float circle_radius = 1.0f / norm_g * radius;
        
        // Draw upper and lower arcs
        for (int sign = -1; sign <= 1; sign += 2) {
            int circle_center_y = center_y - (int)(sign * center_y_offset);
            if (circle_center_y - (int)(circle_radius) <= (int)(y_end + radius) && 
                circle_center_y + (int)(circle_radius) >= (int)(y_start - radius)) {
                
                // Draw the arc using anti-aliased line segments
                int start_angle = sign == -1 ? 180 : 0;  // Upper or lower half
                int end_angle = sign == -1 ? 360 : 180;
                
                for (int angle = start_angle; angle < end_angle; angle += 5) {
                    float rad1 = angle * M_PI / 180.0f;
                    float rad2 = (angle + 5) * M_PI / 180.0f;
                    
                    int x1 = center_x + (int)(cosf(rad1) * circle_radius);
                    int y1 = circle_center_y + (int)(sinf(rad1) * circle_radius);
                    int x2 = center_x + (int)(cosf(rad2) * circle_radius);
                    int y2 = circle_center_y + (int)(sinf(rad2) * circle_radius);
                    
                    // Only draw if within bounds
                    if (x1 >= 0 && x1 < (int)ctx->width && y1 >= 0 && y1 < (int)ctx->height &&
                        x2 >= 0 && x2 < (int)ctx->width && y2 >= 0 && y2 < (int)ctx->height) {
                        draw_line_aa(ctx, (int16_t)x1, (int16_t)y1, (int16_t)x2, (int16_t)y2, 
                                     grid_config->major_color, 1);
                    }
                }
            }
        }
    }
    
    // Draw real impedance axis (horizontal line)
    draw_line_aa(ctx, 0, (int16_t)center_y, (int16_t)(ctx->width - 1), (int16_t)center_y, 
                 grid_config->major_color, 1);
    
    ctx->foreground = original_fg;
}

/**
 * Renders an anti-aliased polar coordinate grid to the context.
 * Implements radial and angular grid lines for polar coordinate systems with anti-aliasing.
 * 
 * @param ctx Render context to draw to
 * @param grid_config Configuration for the polar grid
 * @param x_start First X coordinate to render from
 * @param x_end Last X coordinate to render to
 * @param y_start First Y coordinate to render from
 * @param y_end Last Y coordinate to render to
 */
void render_polar_grid_aa(RenderContext *ctx, const GridConfig *grid_config,
                          uint16_t x_start, uint16_t x_end,
                          uint16_t y_start, uint16_t y_end) {
    if (ctx == NULL || grid_config == NULL) {
        return;
    }
    
    pixel_t original_fg = ctx->foreground;
    ctx->foreground = grid_config->major_color;
    
    // Calculate center for polar coordinate system
    uint16_t center_x = ctx->width / 2;
    uint16_t center_y = ctx->height / 2;
    uint16_t max_radius = (ctx->width < ctx->height) ? ctx->width / 2 : ctx->height / 2;
    
    // Draw radial circles (constant radius)
    for (uint16_t r = grid_config->major_spacing; r <= max_radius; r += grid_config->major_spacing) {
        // Only draw if the circle could intersect with the current tile
        if (center_x - r <= x_end && center_x + r >= x_start && 
            center_y - r <= y_end && center_y + r >= y_start) {
            
            // Draw the circle using anti-aliased line segments
            for (int angle = 0; angle < 360; angle += 5) {  // 5 degree increments for efficiency
                float rad1 = angle * M_PI / 180.0f;
                float rad2 = (angle + 5) * M_PI / 180.0f;
                
                int x1 = center_x + (int)(cosf(rad1) * r);
                int y1 = center_y + (int)(sinf(rad1) * r);
                int x2 = center_x + (int)(cosf(rad2) * r);
                int y2 = center_y + (int)(sinf(rad2) * r);
                
                // Only draw if within bounds
                if (x1 >= 0 && x1 < (int)ctx->width && y1 >= 0 && y1 < (int)ctx->height &&
                    x2 >= 0 && x2 < (int)ctx->width && y2 >= 0 && y2 < (int)ctx->height) {
                    draw_line_aa(ctx, (int16_t)x1, (int16_t)y1, (int16_t)x2, (int16_t)y2, 
                                 grid_config->major_color, 1);
                }
            }
        }
    }
    
    // Draw angular lines (constant angle)
    int angular_steps = 360 / grid_config->major_spacing;  // If major_spacing interpreted as degrees between lines
    if (angular_steps == 0) angular_steps = 12;  // Default to 30-degree increments if spacing is inappropriate
    
    for (int angle = 0; angle < 360; angle += (360 / angular_steps)) {
        float rad = angle * M_PI / 180.0f;
        int end_x = center_x + (int)(cosf(rad) * max_radius);
        int end_y = center_y + (int)(sinf(rad) * max_radius);
        
        // Draw line from center to edge
        draw_line_aa(ctx, (int16_t)center_x, (int16_t)center_y, (int16_t)end_x, (int16_t)end_y, 
                     grid_config->major_color, 1);
    }
    
    ctx->foreground = original_fg;
}

/**
 * Renders all enabled anti-aliased grids to the provided render context.
 * Optimizes performance by calculating visibility ranges for each grid
 * and only processing elements that could appear in the current tile.
 * 
 * @param ctx Render context to draw to
 * @param grid_config Array of grid configurations
 * @param grid_count Number of grids in the array
 */
void render_grids_layer_aa(RenderContext *ctx, const GridConfig *grid_config, uint8_t grid_count) {
    if (ctx == NULL || grid_config == NULL || grid_count == 0) {
        return;
    }
    
    pixel_t original_fg = ctx->foreground;
    
    // Process each grid in the configuration
    for (int g = 0; g < grid_count && g < GRIDS_MAX; g++) {
        const GridConfig *config = &grid_config[g];
        
        // Skip disabled grids
        if (!config->enabled) {
            continue;
        }
        
        // For large spacing, use range optimization
        if (config->major_spacing >= 5) {  // Use anti-aliasing for larger grids
            uint16_t x_start, x_end, y_start, y_end;
            if (calculate_grid_visibility_range(ctx, config, &x_start, &x_end, &y_start, &y_end)) {
                // Render based on grid type
                switch (config->type) {
                    case GRID_TYPE_RECTANGULAR:
                        render_rectangular_grid_aa(ctx, config, x_start, x_end, y_start, y_end);
                        break;
                        
                    case GRID_TYPE_SMITH:
                        render_smith_grid_aa(ctx, config, x_start, x_end, y_start, y_end);
                        break;
                        
                    case GRID_TYPE_POLAR:
                        render_polar_grid_aa(ctx, config, x_start, x_end, y_start, y_end);
                        break;
                        
                    case GRID_TYPE_SWR:
                        // SWR grid uses rectangular approach with special scaling
                        render_rectangular_grid_aa(ctx, config, x_start, x_end, y_start, y_end);
                        break;
                        
                    case GRID_TYPE_CUSTOM:
                        // Custom grid rendering - handle as rectangular for now
                        render_rectangular_grid_aa(ctx, config, x_start, x_end, y_start, y_end);
                        break;
                        
                    default:
                        render_rectangular_grid_aa(ctx, config, x_start, x_end, y_start, y_end);
                        break;
                }
                
                // Render labels if enabled
                if (config->show_labels) {
                    render_grid_labels(ctx, config, x_start, y_start, config->major_spacing, config->major_spacing);
                }
            }
        } else {
            // For smaller spacing, render the entire grid (fall back to non-AA)
            switch (config->type) {
                case GRID_TYPE_RECTANGULAR:
                    render_rectangular_grid(ctx, config, 0, ctx->width, 0, ctx->height);
                    break;
                    
                case GRID_TYPE_SMITH:
                    render_smith_grid(ctx, config, 0, ctx->width, 0, ctx->height);
                    break;
                    
                case GRID_TYPE_POLAR:
                    render_polar_grid(ctx, config, 0, ctx->width, 0, ctx->height);
                    break;
                    
                case GRID_TYPE_SWR:
                    render_rectangular_grid(ctx, config, 0, ctx->width, 0, ctx->height);
                    break;
                    
                case GRID_TYPE_CUSTOM:
                    render_rectangular_grid(ctx, config, 0, ctx->width, 0, ctx->height);
                    break;
                    
                default:
                    render_rectangular_grid(ctx, config, 0, ctx->width, 0, ctx->height);
                    break;
            }
            
            // Render labels if enabled
            if (config->show_labels) {
                render_grid_labels(ctx, config, 0, 0, config->major_spacing, config->major_spacing);
            }
        }
    }
    
    // Restore original foreground color
    ctx->foreground = original_fg;
}

/**
 * Renders a single anti-aliased grid to the provided context.
 * Optimized to only process grid elements that intersect with the current context,
 * significantly reducing computational overhead.
 * 
 * @param ctx Render context to draw to
 * @param grid_config Configuration for the grid to render
 */
void render_single_grid_aa(RenderContext *ctx, const GridConfig *grid_config) {
    if (ctx == NULL || grid_config == NULL) {
        return;
    }
    
    if (!grid_config->enabled) {
        return;
    }
    
    pixel_t original_fg = ctx->foreground;
    
    if (grid_config->major_spacing >= 5) {  // Use anti-aliasing for larger grids
        uint16_t x_start, x_end, y_start, y_end;
        if (calculate_grid_visibility_range(ctx, grid_config, &x_start, &x_end, &y_start, &y_end)) {
            switch (grid_config->type) {
                case GRID_TYPE_RECTANGULAR:
                    render_rectangular_grid_aa(ctx, grid_config, x_start, x_end, y_start, y_end);
                    break;
                    
                case GRID_TYPE_SMITH:
                    render_smith_grid_aa(ctx, grid_config, x_start, x_end, y_start, y_end);
                    break;
                    
                case GRID_TYPE_POLAR:
                    render_polar_grid_aa(ctx, grid_config, x_start, x_end, y_start, y_end);
                    break;
                    
                case GRID_TYPE_SWR:
                    render_rectangular_grid_aa(ctx, grid_config, x_start, x_end, y_start, y_end);
                    break;
                    
                case GRID_TYPE_CUSTOM:
                    render_rectangular_grid_aa(ctx, grid_config, x_start, x_end, y_start, y_end);
                    break;
                    
                default:
                    render_rectangular_grid_aa(ctx, grid_config, x_start, x_end, y_start, y_end);
                    break;
            }
            
            if (grid_config->show_labels) {
                render_grid_labels(ctx, grid_config, x_start, y_start, 
                                   grid_config->major_spacing, grid_config->major_spacing);
            }
        }
    } else {
        // Fall back to non-AA rendering for dense grids
        switch (grid_config->type) {
            case GRID_TYPE_RECTANGULAR:
                render_rectangular_grid(ctx, grid_config, 0, ctx->width, 0, ctx->height);
                break;
                
            case GRID_TYPE_SMITH:
                render_smith_grid(ctx, grid_config, 0, ctx->width, 0, ctx->height);
                break;
                
            case GRID_TYPE_POLAR:
                render_polar_grid(ctx, grid_config, 0, ctx->width, 0, ctx->height);
                break;
                
            case GRID_TYPE_SWR:
                render_rectangular_grid(ctx, grid_config, 0, ctx->width, 0, ctx->height);
                break;
                
            case GRID_TYPE_CUSTOM:
                render_rectangular_grid(ctx, grid_config, 0, ctx->width, 0, ctx->height);
                break;
                
            default:
                render_rectangular_grid(ctx, grid_config, 0, ctx->width, 0, ctx->height);
                break;
        }
        
        if (grid_config->show_labels) {
            render_grid_labels(ctx, grid_config, 0, 0, 
                               grid_config->major_spacing, grid_config->major_spacing);
        }
    }
    
    ctx->foreground = original_fg;
}