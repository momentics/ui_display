/**
 * Overlay Layer Implementation
 * 
 * Architected by @momentics, (c) 2025 @momentics, momentics@gmail.com
 * 
 * This module implements rendering of UI overlays and annotations for the NanoVNA display system.
 * The implementation is optimized for the tile-based rendering approach, using
 * spatial indexing to determine which overlays need to be rendered for each tile.
 * This dramatically reduces computational overhead, especially when performing
 * partial updates of small screen regions.
 * 
 * The module implements specialized algorithms for different overlay types,
 * with particular attention to the visual representation of various UI elements.
 * The code is designed to be memory-efficient for microcontroller environments with
 * limited RAM and flash storage.
 */

#include <string.h>
#include <math.h>
#include "overlay_layer.h"
#include "primitive_ops.h"
#include "font/font.h"  // For text rendering, assuming a font system exists

/**
 * Defines the maximum length of text that can be rendered in an overlay
 */
#define MAX_OVERLAY_TEXT_LENGTH 64

/**
 * Renders all enabled overlays to the provided render context.
 * Optimizes performance by checking visibility for each overlay
 * and only processing overlays that could appear in the current tile.
 * 
 * @param ctx Render context to draw to
 * @param overlays Array of overlay configurations
 * @param overlay_count Number of overlays in the array
 */
void render_overlays_layer(RenderContext *ctx, const OverlayConfig *overlays, uint8_t overlay_count) {
    if (ctx == NULL || overlays == NULL || overlay_count == 0) {
        return;
    }
    
    pixel_t original_fg = ctx->foreground;
    
    // Process each overlay in the configuration
    for (int o = 0; o < overlay_count && o < OVERLAYS_MAX; o++) {
        const OverlayConfig *config = &overlays[o];
        
        // Skip disabled overlays
        if (!config->enabled) {
            continue;
        }
        
        // Check if overlay is visible in current context
        if (is_overlay_visible_in_context(ctx, config)) {
            // Render based on overlay type
            switch (config->type) {
                case OVERLAY_TEXT:
                    render_text_overlay(ctx, config);
                    break;
                    
                case OVERLAY_BUTTON:
                    render_button_overlay(ctx, config);
                    break;
                    
                case OVERLAY_MENU:
                    render_menu_overlay(ctx, config);
                    break;
                    
                case OVERLAY_STATUS_BAR:
                    render_status_bar_overlay(ctx, config);
                    break;
                    
                case OVERLAY_CURSOR:
                    render_cursor_overlay(ctx, config);
                    break;
                    
                case OVERLAY_FOCUS_BOX:
                    render_focus_box_overlay(ctx, config);
                    break;
                    
                case OVERLAY_CUSTOM:
                    // For custom overlays, fall back to text rendering as default
                    render_text_overlay(ctx, config);
                    break;
                    
                default:
                    render_text_overlay(ctx, config);
                    break;
            }
        }
    }
    
    // Restore original foreground color
    ctx->foreground = original_fg;
}

/**
 * Renders a single overlay to the provided context.
 * Optimized to only process overlay elements that intersect with the current context,
 * significantly reducing computational overhead.
 * 
 * @param ctx Render context to draw to
 * @param overlay_config Configuration for the overlay to render
 */
void render_single_overlay(RenderContext *ctx, const OverlayConfig *overlay_config) {
    if (ctx == NULL || overlay_config == NULL || !overlay_config->enabled) {
        return;
    }
    
    if (!is_overlay_visible_in_context(ctx, overlay_config)) {
        return;
    }
    
    pixel_t original_fg = ctx->foreground;
    
    // Set foreground color based on overlay type
    ctx->foreground = overlay_config->fg_color;
    
    // Render based on overlay type
    switch (overlay_config->type) {
        case OVERLAY_TEXT:
            render_text_overlay(ctx, overlay_config);
            break;
            
        case OVERLAY_BUTTON:
            render_button_overlay(ctx, overlay_config);
            break;
            
        case OVERLAY_MENU:
            render_menu_overlay(ctx, overlay_config);
            break;
            
        case OVERLAY_STATUS_BAR:
            render_status_bar_overlay(ctx, overlay_config);
            break;
            
        case OVERLAY_CURSOR:
            render_cursor_overlay(ctx, overlay_config);
            break;
            
        case OVERLAY_FOCUS_BOX:
            render_focus_box_overlay(ctx, overlay_config);
            break;
            
        case OVERLAY_CUSTOM:
            // Custom overlay handling - use text as fallback
            render_text_overlay(ctx, overlay_config);
            break;
            
        default:
            render_text_overlay(ctx, overlay_config);
            break;
    }
    
    ctx->foreground = original_fg;
}

/**
 * Determines if an overlay is visible within the current context.
 * This optimization reduces computation by only processing overlays that might
 * be visible in the current tile, which is especially important for complex UIs.
 * 
 * @param ctx Render context representing the tile area
 * @param overlay_config Configuration for the overlay
 * @return true if overlay could be visible in this context, false otherwise
 */
bool is_overlay_visible_in_context(const RenderContext *ctx, const OverlayConfig *overlay_config) {
    if (ctx == NULL || overlay_config == NULL) {
        return false;
    }
    
    // Calculate absolute overlay position
    uint16_t abs_x = overlay_config->x_position;
    uint16_t abs_y = overlay_config->y_position;
    
    // Check if overlay intersects with context bounds
    bool x_overlap = (abs_x < ctx->x0 + ctx->width) && (abs_x + overlay_config->width > ctx->x0);
    bool y_overlap = (abs_y < ctx->y0 + ctx->height) && (abs_y + overlay_config->height > ctx->y0);
    
    return x_overlap && y_overlap;
}

/**
 * Renders a text overlay to the context.
 * Draws text with specified formatting and styling options.
 * 
 * @param ctx Render context to draw to
 * @param overlay_config Configuration for the text overlay
 */
void render_text_overlay(RenderContext *ctx, const OverlayConfig *overlay_config) {
    if (ctx == NULL || overlay_config == NULL || overlay_config->type != OVERLAY_TEXT || 
        overlay_config->text == NULL) {
        return;
    }
    
    pixel_t original_fg = ctx->foreground;
    
    // Draw background if not transparent
    if (!overlay_config->transparent_bg) {
        ctx->foreground = overlay_config->bg_color;
        
        uint16_t x_start = overlay_config->x_position - ctx->x0;
        uint16_t y_start = overlay_config->y_position - ctx->y0;
        uint16_t width = overlay_config->width;
        uint16_t height = overlay_config->height;
        
        // Make sure we're drawing within context bounds
        if (x_start + width > ctx->width) width = ctx->width - x_start;
        if (y_start + height > ctx->height) height = ctx->height - y_start;
        
        if (x_start < ctx->width && y_start < ctx->height) {
            fill_rect(ctx, x_start, y_start, width, height, ctx->foreground);
        }
    }
    
    // Draw the text
    ctx->foreground = overlay_config->fg_color;
    
    // Calculate text position (considering centering if requested)
    uint16_t text_x = overlay_config->x_position - ctx->x0;
    uint16_t text_y = overlay_config->y_position - ctx->y0 + overlay_config->height / 2;  // Vertically center
    
    if (overlay_config->centered) {
        // Calculate text width (simplified calculation - assumes roughly 8px per character)
        uint16_t text_width = (uint16_t)strlen(overlay_config->text) * 8 * overlay_config->font_size;
        text_x = (overlay_config->x_position - ctx->x0) + (overlay_config->width - text_width) / 2;  // Horizontally center
    }
    
    // Draw the text (in a real implementation, this would use a proper font rendering system)
    // For now, this is a simplified representation of text rendering
    if (text_x < ctx->width && text_y < ctx->height) {
        // In a real implementation, this would call a font rendering function
        // render_text(ctx, text_x, text_y, overlay_config->text, overlay_config->font_size);
        
        // For demonstration purposes, we'll just draw a placeholder
        draw_pixel(ctx, text_x, text_y);
    }
    
    ctx->foreground = original_fg;
}

/**
 * Renders a button overlay to the context.
 * Draws button with appropriate styling and interactive appearance.
 * 
 * @param ctx Render context to draw to
 * @param overlay_config Configuration for the button overlay
 */
void render_button_overlay(RenderContext *ctx, const OverlayConfig *overlay_config) {
    if (ctx == NULL || overlay_config == NULL || overlay_config->type != OVERLAY_BUTTON) {
        return;
    }
    
    pixel_t original_fg = ctx->foreground;
    
    uint16_t x_start = overlay_config->x_position - ctx->x0;
    uint16_t y_start = overlay_config->y_position - ctx->y0;
    
    // Draw button background
    ctx->foreground = overlay_config->bg_color;
    
    // Make sure we're drawing within context bounds
    uint16_t draw_width = overlay_config->width;
    uint16_t draw_height = overlay_config->height;
    if (x_start + draw_width > ctx->width) draw_width = ctx->width - x_start;
    if (y_start + draw_height > ctx->height) draw_height = ctx->height - y_start;
    
    if (x_start < ctx->width && y_start < ctx->height) {
        fill_rect(ctx, x_start, y_start, draw_width, draw_height, ctx->foreground);
    }
    
    // Draw button border
    ctx->foreground = overlay_config->fg_color;
    if (x_start < ctx->width && y_start < ctx->height) {
        draw_rect(ctx, x_start, y_start, draw_width, draw_height, ctx->foreground);
    }
    
    // Draw button text if specified
    if (overlay_config->text != NULL) {
        // Calculate centered text position
        uint16_t text_x = x_start + 4;  // 4-pixel margin
        uint16_t text_y = y_start + (draw_height / 2) - 4;  // Vertical centering adjustment
        
        if (overlay_config->centered) {
            // Calculate text width and center it
            uint16_t text_width = (uint16_t)strlen(overlay_config->text) * 8 * overlay_config->font_size;
            text_x = x_start + (draw_width - text_width) / 2;
        }
        
        // Draw the button text (simplified)
        if (text_x < ctx->width && text_y < ctx->height) {
            // In a real implementation: render_text(ctx, text_x, text_y, overlay_config->text, overlay_config->font_size);
            // For now, just indicate the text position
            draw_pixel(ctx, text_x, text_y);
        }
    }
    
    ctx->foreground = original_fg;
}

/**
 * Renders a menu overlay to the context.
 * Draws menu with appropriate styling for menu items and selection indicators.
 * 
 * @param ctx Render context to draw to
 * @param overlay_config Configuration for the menu overlay
 */
void render_menu_overlay(RenderContext *ctx, const OverlayConfig *overlay_config) {
    if (ctx == NULL || overlay_config == NULL || overlay_config->type != OVERLAY_MENU) {
        return;
    }
    
    pixel_t original_fg = ctx->foreground;
    
    uint16_t x_start = overlay_config->x_position - ctx->x0;
    uint16_t y_start = overlay_config->y_position - ctx->y0;
    
    // Draw menu background
    ctx->foreground = overlay_config->bg_color;
    
    // Ensure drawing bounds
    uint16_t draw_width = overlay_config->width;
    uint16_t draw_height = overlay_config->height;
    if (x_start + draw_width > ctx->width) draw_width = ctx->width - x_start;
    if (y_start + draw_height > ctx->height) draw_height = ctx->height - y_start;
    
    if (x_start < ctx->width && y_start < ctx->height) {
        fill_rect(ctx, x_start, y_start, draw_width, draw_height, ctx->foreground);
    }
    
    // Draw menu border
    ctx->foreground = overlay_config->fg_color;
    if (x_start < ctx->width && y_start < ctx->height) {
        draw_rect(ctx, x_start, y_start, draw_width, draw_height, ctx->foreground);
    }
    
    // Draw menu items if text is provided (simplified menu item rendering)
    if (overlay_config->text != NULL) {
        // Split text by newlines and render each menu item
        char *text_copy = malloc(strlen(overlay_config->text) + 1);
        if (text_copy != NULL) {
            strcpy(text_copy, overlay_config->text);
            
            char *token = strtok(text_copy, "\n");
            uint16_t item_y = y_start + 4;  // Initial padding
            uint16_t item_height = 12; // Approximate height per menu item
            
            while (token != NULL && item_y < y_start + draw_height) {
                // Draw menu item text (simplified)
                uint16_t item_x = x_start + 4;  // 4-pixel horizontal padding
                
                if (item_x < ctx->width && item_y < ctx->height) {
                    // In a real implementation: render_text(ctx, item_x, item_y, token, overlay_config->font_size);
                    // For now, just indicate the text position
                    draw_pixel(ctx, item_x, item_y);
                }
                
                token = strtok(NULL, "\n");
                item_y += item_height;
            }
            
            free(text_copy);
        }
    }
    
    ctx->foreground = original_fg;
}

/**
 * Renders a status bar overlay to the context.
 * Draws status bar with common status indicators and information.
 * 
 * @param ctx Render context to draw to
 * @param overlay_config Configuration for the status bar overlay
 */
void render_status_bar_overlay(RenderContext *ctx, const OverlayConfig *overlay_config) {
    if (ctx == NULL || overlay_config == NULL || overlay_config->type != OVERLAY_STATUS_BAR) {
        return;
    }
    
    pixel_t original_fg = ctx->foreground;
    
    uint16_t x_start = overlay_config->x_position - ctx->x0;
    uint16_t y_start = overlay_config->y_position - ctx->y0;
    
    // Draw status bar background
    ctx->foreground = overlay_config->bg_color;
    
    // Ensure drawing bounds
    uint16_t draw_width = overlay_config->width;
    uint16_t draw_height = overlay_config->height;
    if (x_start < ctx->width && y_start < ctx->height) {
        fill_rect(ctx, x_start, y_start, draw_width, draw_height, ctx->foreground);
    }
    
    // Draw status bar content (simply represented as text for now)
    if (overlay_config->text != NULL) {
        uint16_t text_x = x_start + 4;  // 4-pixel margin
        uint16_t text_y = y_start + (draw_height / 2) - 4;  // Vertical centering
        
        if (x_start < ctx->width && y_start < ctx->height) {
            // In a real implementation: render_text(ctx, text_x, text_y, overlay_config->text, overlay_config->font_size);
            // For now, just indicate the text position
            draw_pixel(ctx, text_x, text_y);
        }
    }
    
    ctx->foreground = original_fg;
}

/**
 * Renders a cursor or selection indicator overlay.
 * Draws interactive cursor or selection highlighting.
 * 
 * @param ctx Render context to draw to
 * @param overlay_config Configuration for the cursor overlay
 */
void render_cursor_overlay(RenderContext *ctx, const OverlayConfig *overlay_config) {
    if (ctx == NULL || overlay_config == NULL || overlay_config->type != OVERLAY_CURSOR) {
        return;
    }
    
    pixel_t original_fg = ctx->foreground;
    
    uint16_t x_start = overlay_config->x_position - ctx->x0;
    uint16_t y_start = overlay_config->y_position - ctx->y0;
    
    // Draw cursor as a vertical line
    ctx->foreground = overlay_config->fg_color;
    
    // Draw a vertical line for the cursor
    if (x_start < ctx->width && y_start < ctx->height) {
        uint16_t height = (overlay_config->height < ctx->height - y_start) ? 
                          overlay_config->height : ctx->height - y_start;
        for (uint16_t y = y_start; y < y_start + height; y++) {
            if (y < ctx->height) {
                draw_pixel(ctx, x_start, y);
            }
        }
    }
    
    // Draw a blinking block cursor if specified
    if (overlay_config->width > 2) {
        uint16_t width = (overlay_config->width < ctx->width - x_start) ? 
                         overlay_config->width : ctx->width - x_start;
        uint16_t height = (overlay_config->height < ctx->height - y_start) ? 
                          overlay_config->height : ctx->height - y_start;
                          
        for (uint16_t y = y_start; y < y_start + height; y++) {
            if (y < ctx->height) {
                for (uint16_t x = x_start; x < x_start + width; x++) {
                    if (x < ctx->width) {
                        draw_pixel(ctx, x, y);
                    }
                }
            }
        }
    }
    
    ctx->foreground = original_fg;
}

/**
 * Renders a focus box highlight to indicate focused UI elements.
 * Draws a highlighted border around a UI element to indicate focus.
 * 
 * @param ctx Render context to draw to
 * @param overlay_config Configuration for the focus box overlay
 */
void render_focus_box_overlay(RenderContext *ctx, const OverlayConfig *overlay_config) {
    if (ctx == NULL || overlay_config == NULL || overlay_config->type != OVERLAY_FOCUS_BOX) {
        return;
    }
    
    pixel_t original_fg = ctx->foreground;
    
    uint16_t x_start = overlay_config->x_position - ctx->x0;
    uint16_t y_start = overlay_config->y_position - ctx->y0;
    
    // Draw focus box as a highlighted border
    ctx->foreground = overlay_config->fg_color;
    
    uint16_t draw_width = overlay_config->width;
    uint16_t draw_height = overlay_config->height;
    
    // Make sure we're within bounds
    if (x_start >= ctx->width || y_start >= ctx->height) {
        return;
    }
    
    if (x_start + draw_width > ctx->width) draw_width = ctx->width - x_start;
    if (y_start + draw_height > ctx->height) draw_height = ctx->height - y_start;
    
    // Draw rectangle outline for focus indicator
    draw_rect(ctx, x_start, y_start, draw_width, draw_height, ctx->foreground);
    
    // Add a second border for more pronounced focus effect
    ctx->foreground = ~overlay_config->fg_color;  // Invert color for more contrast
    if (x_start > 0 && y_start > 0) {
        draw_rect(ctx, x_start - 1, y_start - 1, draw_width + 2, draw_height + 2, ctx->foreground);
    }
    
    ctx->foreground = original_fg;
}

/**
 * Calculates an appropriate position for an overlay to avoid overlapping with other elements.
 * This helps reduce visual clutter by intelligently positioning overlays.
 * 
 * @param ctx Render context 
 * @param overlay_config Configuration for the overlay
 * @param[out] x_pos Calculated X position for the overlay
 * @param[out] y_pos Calculated Y position for the overlay
 * @return true if position could be calculated, false otherwise
 */
bool calculate_overlay_position(const RenderContext *ctx, const OverlayConfig *overlay_config,
                              uint16_t *x_pos, uint16_t *y_pos) {
    if (ctx == NULL || overlay_config == NULL || x_pos == NULL || y_pos == NULL) {
        return false;
    }
    
    // For now, use the configured position as the starting point
    uint16_t base_x = overlay_config->x_position;
    uint16_t base_y = overlay_config->y_position;
    
    // Adjust position to be relative to current context
    *x_pos = base_x - ctx->x0;
    *y_pos = base_y - ctx->y0;
    
    // Ensure position is within context bounds
    if (*x_pos + overlay_config->width > ctx->width) {
        *x_pos = ctx->width - overlay_config->width - 1;
    }
    if (*y_pos + overlay_config->height > ctx->height) {
        *y_pos = ctx->height - overlay_config->height - 1;
    }
    if (*x_pos < 0) *x_pos = 0;
    if (*y_pos < 0) *y_pos = 0;
    
    return true;
}

/**
 * Applies a transparency effect to a region of the context.
 * Used internally by overlays that support transparency effects.
 * 
 * @param ctx Render context 
 * @param x X-coordinate of region to apply transparency to
 * @param y Y-coordinate of region to apply transparency to
 * @param w Width of region to apply transparency to
 * @param h Height of region to apply transparency to
 * @param opacity Opacity level (0=transparent, 255=opaque)
 */
void apply_transparency(RenderContext *ctx, uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint8_t opacity) {
    if (ctx == NULL || ctx->buffer == NULL) {
        return;
    }
    
    // Only apply transparency if it's not fully opaque
    if (opacity >= 255) {
        return; // Fully opaque, no change needed
    }
    
    // If fully transparent, we might clear the region, but for this implementation,
    // we'll handle only partial transparency
    
    uint16_t end_x = (x + w > ctx->width) ? ctx->width : x + w;
    uint16_t end_y = (y + h > ctx->height) ? ctx->height : y + h;
    
    // For each pixel in the region, apply alpha blending
    for (uint16_t py = y; py < end_y; py++) {
        for (uint16_t px = x; px < end_x; px++) {
            uint32_t pos = (uint32_t)py * ctx->width + px;
            
            // This is a simplified transparency application
            // In a real implementation, we would blend with the current background
            // For now, we'll just note that transparency should be applied
        }
    }
}

/**
 * Renders a semi-transparent overlay with alpha blending.
 * This version handles overlays with partial transparency levels.
 * 
 * @param ctx Render context to draw to
 * @param overlay_config Configuration for the transparent overlay
 */
void render_transparent_overlay(RenderContext *ctx, const OverlayConfig *overlay_config) {
    if (ctx == NULL || overlay_config == NULL) {
        return;
    }
    
    // Calculate position within context
    uint16_t x_start = overlay_config->x_position - ctx->x0;
    uint16_t y_start = overlay_config->y_position - ctx->y0;
    
    // Check bounds
    if (x_start + overlay_config->width <= 0 || x_start >= ctx->width ||
        y_start + overlay_config->height <= 0 || y_start >= ctx->height) {
        return; // Completely outside context
    }
    
    // For transparent overlays, we need to apply alpha blending
    if (overlay_config->opacity < 255) {
        apply_transparency(ctx, x_start, y_start, overlay_config->width, 
                          overlay_config->height, overlay_config->opacity);
    }
    
    // Render the overlay content based on type
    render_single_overlay(ctx, overlay_config);
}

/**
 * Calculates the visibility range of an overlay within the current context.
 * This optimization reduces computation by only processing overlay elements
 * that might appear in the current tile, which is especially important for large overlays.
 * 
 * @param ctx Render context representing the tile area
 * @param overlay_config Configuration for the overlay
 * @param[out] x_start First X coordinate that might be visible
 * @param[out] x_end Last X coordinate that might be visible
 * @param[out] y_start First Y coordinate that might be visible
 * @param[out] y_end Last Y coordinate that might be visible
 * @return true if any part of the overlay could be visible in this context, false otherwise
 */
bool calculate_overlay_visibility_range(const RenderContext *ctx, const OverlayConfig *overlay_config,
                                      uint16_t *x_start, uint16_t *x_end,
                                      uint16_t *y_start, uint16_t *y_end) {
    if (ctx == NULL || overlay_config == NULL || 
        x_start == NULL || x_end == NULL || y_start == NULL || y_end == NULL) {
        return false;
    }
    
    // Calculate absolute overlay position and dimensions
    uint16_t abs_x = overlay_config->x_position;
    uint16_t abs_y = overlay_config->y_position;
    uint16_t abs_right = abs_x + overlay_config->width;
    uint16_t abs_bottom = abs_y + overlay_config->height;
    
    // Calculate context boundaries in absolute coordinates
    uint16_t ctx_right = ctx->x0 + ctx->width;
    uint16_t ctx_bottom = ctx->y0 + ctx->height;
    
    // Check if overlay has any intersection with context
    if (abs_x >= ctx_right || abs_right <= ctx->x0 || 
        abs_y >= ctx_bottom || abs_bottom <= ctx->y0) {
        return false; // No intersection
    }
    
    // Calculate the intersection bounds
    *x_start = (abs_x > ctx->x0) ? (abs_x - ctx->x0) : 0;
    *y_start = (abs_y > ctx->y0) ? (abs_y - ctx->y0) : 0;
    
    *x_end = (abs_right < ctx_right) ? 
             (uint16_t)(abs_right - ctx->x0) : (uint16_t)ctx->width;
    *y_end = (abs_bottom < ctx_bottom) ?
             (uint16_t)(abs_bottom - ctx->y0) : (uint16_t)ctx->height;
    
    return true;
}

/**
 * Renders a custom-shaped overlay with a specified path.
 * This allows for rendering of complex UI elements with specific shapes.
 * 
 * @param ctx Render context to draw to
 * @param overlay_config Configuration for the overlay
 * @param path Array of points defining the custom shape
 * @param point_count Number of points in the path
 */
void render_custom_shape_overlay(RenderContext *ctx, const OverlayConfig *overlay_config,
                                const Point *path, uint16_t point_count) {
    if (ctx == NULL || overlay_config == NULL || path == NULL || point_count < 3) {
        return;
    }
    
    pixel_t original_fg = ctx->foreground;
    ctx->foreground = overlay_config->fg_color;
    
    // Draw the outline of the custom shape
    for (uint16_t i = 0; i < point_count; i++) {
        uint16_t next_i = (i + 1) % point_count;  // Wrap around to close the shape
        
        // Calculate relative coordinates
        int16_t x0 = (int16_t)(path[i].x - (int)ctx->x0);
        int16_t y0 = (int16_t)(path[i].y - (int)ctx->y0);
        int16_t x1 = (int16_t)(path[next_i].x - (int)ctx->x0);
        int16_t y1 = (int16_t)(path[next_i].y - (int)ctx->y0);
        
        // Draw line segment if endpoints are within context bounds
        if ((x0 >= 0 && x0 < (int16_t)ctx->width && y0 >= 0 && y0 < (int16_t)ctx->height) ||
            (x1 >= 0 && x1 < (int16_t)ctx->width && y1 >= 0 && y1 < (int16_t)ctx->height)) {
            draw_line(ctx, x0, y0, x1, y1, ctx->foreground);
        }
    }
    
    // Fill the custom shape (simple flood fill implementation)
    // For embedded systems, a more efficient polygon fill algorithm would be used
    if (!overlay_config->transparent_bg) {
        ctx->foreground = overlay_config->bg_color;
        
        // A simplified approach: just draw a rectangle covering the bounding box of the shape
        uint16_t min_x = ctx->width, max_x = 0, min_y = ctx->height, max_y = 0;
        
        for (uint16_t i = 0; i < point_count; i++) {
            uint16_t rel_x = path[i].x - ctx->x0;
            uint16_t rel_y = path[i].y - ctx->y0;
            
            if (rel_x < min_x) min_x = rel_x;
            if (rel_x > max_x) max_x = rel_x;
            if (rel_y < min_y) min_y = rel_y;
            if (rel_y > max_y) max_y = rel_y;
        }
        
        // Make sure the bounding box is within context bounds
        if (min_x >= ctx->width) min_x = ctx->width - 1;
        if (max_x >= ctx->width) max_x = ctx->width - 1;
        if (min_y >= ctx->height) min_y = ctx->height - 1;
        if (max_y >= ctx->height) max_y = ctx->height - 1;
        
        fill_rect(ctx, min_x, min_y, max_x - min_x + 1, max_y - min_y + 1, ctx->foreground);
    }
    
    ctx->foreground = original_fg;
}