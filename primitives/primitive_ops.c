/**
 * Primitive Drawing Operations Implementation
 * 
 * Architected by @momentics, (c) 2025 @momentics, momentics@gmail.com
 * 
 * This implementation provides optimized drawing primitives for the embedded display system.
 * The routines are designed to be efficient in terms of both CPU cycles and memory
 * usage. Key optimizations include:
 * 
 * 1. Efficient line drawing using Bresenham's algorithm with integer arithmetic
 * 2. Optimized bitmap blitting with byte-aligned accesses
 * 3. Minimal memory footprint with in-place operations
 * 4. Bounds checking to prevent buffer overflows
 * 5. Special handling for cases where clipping occurs
 * 
 * The implementations are tailored for the specific display resolution and
 * color depth used in the NanoVNA system.
 */

#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <math.h>  // For circle/ellipse drawing
#include "primitive_ops.h"

/**
 * Draws a single pixel at the specified location within the rendering context.
 * Includes bounds checking to prevent buffer overflows. The coordinates are
 * relative to the context's origin.
 * 
 * @param ctx Pointer to the render context
 * @param x X-coordinate of the pixel (relative to context)
 * @param y Y-coordinate of the pixel (relative to context)
 */
void draw_pixel(RenderContext *ctx, uint16_t x, uint16_t y) {
    // Perform quick bounds check
    if (ctx == NULL || ctx->buffer == NULL) {
        return;
    }
    
    if (x >= ctx->width || y >= ctx->height) {
        return;  // Out of bounds
    }
    
    // Calculate buffer position and set pixel
    uint32_t pos = (uint32_t)y * ctx->width + x;
    ctx->buffer[pos] = ctx->foreground;
}

/**
 * Helper function to draw a pixel with bounds checking but without validation.
 * This is an internal function for use in other drawing primitives where
 * context validation is already performed.
 * 
 * @param ctx Pointer to the render context
 * @param x X-coordinate (relative to context)
 * @param y Y-coordinate (relative to context)
 */
static inline void draw_pixel_fast(RenderContext *ctx, uint16_t x, uint16_t y, pixel_t color) {
    if (x < ctx->width && y < ctx->height) {
        uint32_t pos = (uint32_t)y * ctx->width + x;
        ctx->buffer[pos] = color;
    }
}

/**
 * Draws a line between two points using an optimized version of Bresenham's algorithm.
 * The algorithm is optimized for performance in embedded systems and includes
 * automatic clipping to the context boundaries.
 * 
 * @param ctx Pointer to the render context
 * @param x0 Starting X-coordinate
 * @param y0 Starting Y-coordinate
 * @param x1 Ending X-coordinate
 * @param y1 Ending Y-coordinate
 * @param color Pixel color to draw with
 */
void draw_line(RenderContext *ctx, int16_t x0, int16_t y0, int16_t x1, int16_t y1, pixel_t color) {
    if (ctx == NULL || ctx->buffer == NULL) {
        return;
    }
    
    // Quick out-of-bounds check to avoid expensive operations
    if (ctx->clipping_enabled) {
        // Check if line is completely out of bounds
        if ((x0 < 0 && x1 < 0) || (x0 >= (int16_t)ctx->width && x1 >= (int16_t)ctx->width) ||
            (y0 < 0 && y1 < 0) || (y0 >= (int16_t)ctx->height && y1 >= (int16_t)ctx->height)) {
            return;  // Completely out of bounds
        }
    }
    
    // Bresenham's line algorithm implementation
    int16_t dx = abs(x1 - x0);
    int16_t dy = -abs(y1 - y0);
    int16_t err = dx + dy;  // error value e_xy
    int16_t sx = (x0 < x1) ? 1 : -1;
    int16_t sy = (y0 < y1) ? 1 : -1;
    int16_t x = x0;
    int16_t y = y0;
    
    while (1) {
        draw_pixel_fast(ctx, (uint16_t)x, (uint16_t)y, color);
        if (x == x1 && y == y1) break;
        int16_t e2 = 2 * err;
        if (e2 >= dy) { 
            err += dy;
            x += sx; 
        } // e_xy+e_x > 0
        if (e2 <= dx) { 
            err += dx; 
            y += sy; 
        } // e_xy+e_y < 0
    }
}

/**
 * Draws a single pixel at the specified location with smart clipping.
 * Uses the context's clipping bounds for more efficient culling.
 * 
 * @param ctx Pointer to the render context
 * @param x X-coordinate of the pixel (relative to context)
 * @param y Y-coordinate of the pixel (relative to context)
 * @param color Pixel color to draw
 */
void draw_pixel_clipped(RenderContext *ctx, int16_t x, int16_t y, pixel_t color) {
    if (ctx == NULL || ctx->buffer == NULL) {
        return;
    }
    
    // Use the enhanced clipping system if enabled
    if (ctx->clipping_enabled) {
        if (!is_pixel_visible(ctx, x, y)) {
            return;  // Outside clipping bounds
        }
    } else {
        // Basic bounds checking
        if (x < 0 || x >= (int16_t)ctx->width || y < 0 || y >= (int16_t)ctx->height) {
            return;
        }
    }
    
    // Calculate buffer position and set pixel
    uint32_t pos = (uint32_t)y * ctx->width + x;
    ctx->buffer[pos] = color;
    
    // Mark tile as dirty since we modified content
    mark_tile_dirty(ctx);
}

/**
 * Helper function to draw a pixel with smart clipping but without validation.
 * This is an internal function for use in other drawing primitives.
 * 
 * @param ctx Pointer to the render context
 * @param x X-coordinate (relative to context)
 * @param y Y-coordinate (relative to context)
 * @param color Pixel color to draw
 */
static inline void draw_pixel_fast_clipped(RenderContext *ctx, int16_t x, int16_t y, pixel_t color) {
    // Use the enhanced clipping system if enabled
    if (ctx->clipping_enabled) {
        if (is_pixel_visible(ctx, x, y)) {
            uint32_t pos = (uint32_t)y * ctx->width + x;
            ctx->buffer[pos] = color;
        }
    } else {
        // Basic bounds checking
        if (x >= 0 && x < (int16_t)ctx->width && y >= 0 && y < (int16_t)ctx->height) {
            uint32_t pos = (uint32_t)y * ctx->width + x;
            ctx->buffer[pos] = color;
        }
    }
}

/**
 * Draws a line between two points using Cohen-Sutherland clipping algorithm.
 * This provides more efficient clipping for lines that are partially outside the context.
 * 
 * @param ctx Pointer to the render context
 * @param x0 Starting X-coordinate
 * @param y0 Starting Y-coordinate
 * @param x1 Ending X-coordinate
 * @param y1 Ending Y-coordinate
 * @param color Pixel color to draw with
 */
void draw_line_clipped(RenderContext *ctx, int16_t x0, int16_t y0, int16_t x1, int16_t y1, pixel_t color) {
    if (ctx == NULL || ctx->buffer == NULL) {
        return;
    }
    
    // Set up clipping bounds based on context dimensions
    int16_t min_x = 0;
    int16_t min_y = 0;
    int16_t max_x = (int16_t)(ctx->width - 1);
    int16_t max_y = (int16_t)(ctx->height - 1);
    
    // Use the enhanced clipping bounds if available
    if (ctx->clipping_enabled) {
        min_x = ctx->clip_x_min;
        min_y = ctx->clip_y_min;
        max_x = ctx->clip_x_max;
        max_y = ctx->clip_y_max;
    }
    
    // Clip the line using Cohen-Sutherland algorithm
    if (!cohen_sutherland_clip(&x0, &y0, &x1, &y1, min_x, min_y, max_x, max_y)) {
        return; // Line is completely outside clipping region
    }
    
    // Draw the clipped line using Bresenham's algorithm
    int16_t dx = abs(x1 - x0);
    int16_t dy = -abs(y1 - y0);
    int16_t err = dx + dy;  // error value e_xy
    int16_t sx = (x0 < x1) ? 1 : -1;
    int16_t sy = (y0 < y1) ? 1 : -1;
    int16_t x = x0;
    int16_t y = y0;
    
    while (1) {
        if (x >= min_x && x <= max_x && y >= min_y && y <= max_y) {
            draw_pixel_fast_clipped(ctx, x, y, color);
        }
        if (x == x1 && y == y1) break;
        int16_t e2 = 2 * err;
        if (e2 >= dy) { 
            err += dy;
            x += sx; 
        } // e_xy+e_x > 0
        if (e2 <= dx) { 
            err += dx; 
            y += sy; 
        } // e_xy+e_y < 0
    }
    
    // Mark tile as dirty since we modified content
    mark_tile_dirty(ctx);
}

/**
 * Draws the outline of a rectangle using smart clipping algorithms.
 * Optimized for cases where the rectangle may extend beyond context boundaries.
 * 
 * @param ctx Pointer to the render context
 * @param x X-coordinate of top-left corner
 * @param y Y-coordinate of top-left corner
 * @param w Rectangle width
 * @param h Rectangle height
 * @param color Pixel color to draw with
 */
void draw_rect_clipped(RenderContext *ctx, int16_t x, int16_t y, int16_t w, int16_t h, pixel_t color) {
    if (ctx == NULL || ctx->buffer == NULL || w <= 0 || h <= 0) {
        return;
    }
    
    // Determine clipping bounds
    int16_t min_x = 0;
    int16_t min_y = 0; 
    int16_t max_x = (int16_t)(ctx->width - 1);
    int16_t max_y = (int16_t)(ctx->height - 1);
    
    if (ctx->clipping_enabled) {
        min_x = ctx->clip_x_min;
        min_y = ctx->clip_y_min;
        max_x = ctx->clip_x_max;
        max_y = ctx->clip_y_max;
    }
    
    // Calculate rectangle boundaries
    int16_t rect_right = x + w - 1;
    int16_t rect_bottom = y + h - 1;
    
    // Check if rectangle is completely outside clipping region
    if (x > max_x || rect_right < min_x || y > max_y || rect_bottom < min_y) {
        return; // Completely outside
    }
    
    // Clamp rectangle to clipping region
    int16_t draw_x = (x < min_x) ? min_x : x;
    int16_t draw_y = (y < min_y) ? min_y : y;
    int16_t draw_right = (rect_right > max_x) ? max_x : rect_right;
    int16_t draw_bottom = (rect_bottom > max_y) ? max_y : rect_bottom;
    
    // Draw the rectangle outline
    // Top and bottom lines
    for (int16_t px = draw_x; px <= draw_right; px++) {
        draw_pixel_fast_clipped(ctx, px, draw_y, color);
        if (draw_bottom != draw_y) {  // Only draw bottom if it's different from top
            draw_pixel_fast_clipped(ctx, px, draw_bottom, color);
        }
    }
    
    // Left and right lines (excluding corners to avoid double-drawing)
    for (int16_t py = draw_y + 1; py < draw_bottom; py++) {
        draw_pixel_fast_clipped(ctx, draw_x, py, color);
        if (draw_right != draw_x) {  // Only draw right if it's different from left
            draw_pixel_fast_clipped(ctx, draw_right, py, color);
        }
    }
    
    // Mark tile as dirty since we modified content
    mark_tile_dirty(ctx);
}

/**
 * Fills a rectangular area with smart clipping.
 * Optimized for rectangles that may extend beyond context boundaries.
 * 
 * @param ctx Pointer to the render context
 * @param x X-coordinate of top-left corner
 * @param y Y-coordinate of top-left corner
 * @param w Rectangle width
 * @param h Rectangle height
 * @param color Pixel color to fill with
 */
void fill_rect_clipped(RenderContext *ctx, int16_t x, int16_t y, int16_t w, int16_t h, pixel_t color) {
    if (ctx == NULL || ctx->buffer == NULL || w <= 0 || h <= 0) {
        return;
    }
    
    // Determine clipping bounds
    int16_t min_x = 0;
    int16_t min_y = 0;
    int16_t max_x = (int16_t)(ctx->width - 1);
    int16_t max_y = (int16_t)(ctx->height - 1);
    
    if (ctx->clipping_enabled) {
        min_x = ctx->clip_x_min;
        min_y = ctx->clip_y_min;
        max_x = ctx->clip_x_max;
        max_y = ctx->clip_y_max;
    }
    
    // Calculate rectangle boundaries
    int16_t rect_right = x + w - 1;
    int16_t rect_bottom = y + h - 1;
    
    // Check if rectangle is completely outside clipping region
    if (x > max_x || rect_right < min_x || y > max_y || rect_bottom < min_y) {
        return; // Completely outside
    }
    
    // Clamp rectangle to clipping region
    int16_t start_x = (x < min_x) ? min_x : x;
    int16_t start_y = (y < min_y) ? min_y : y;
    int16_t end_x = (rect_right > max_x) ? max_x : rect_right;
    int16_t end_y = (rect_bottom > max_y) ? max_y : rect_bottom;
    
    // Fill the rectangle
    for (int16_t py = start_y; py <= end_y; py++) {
        for (int16_t px = start_x; px <= end_x; px++) {
            draw_pixel_fast_clipped(ctx, px, py, color);
        }
    }
    
    // Mark tile as dirty since we modified content
    mark_tile_dirty(ctx);
}

/**
 * Implements Cohen-Sutherland line clipping algorithm.
 * Efficiently clips a line to a rectangular region.
 * 
 * @param x0 Starting X-coordinate (modified to clipped value)
 * @param y0 Starting Y-coordinate (modified to clipped value)
 * @param x1 Ending X-coordinate (modified to clipped value)
 * @param y1 Ending Y-coordinate (modified to clipped value)
 * @param min_x Minimum X of clipping region
 * @param min_y Minimum Y of clipping region
 * @param max_x Maximum X of clipping region
 * @param max_y Maximum Y of clipping region
 * @return true if line is visible after clipping, false if completely outside
 */
bool cohen_sutherland_clip(int16_t *x0, int16_t *y0, int16_t *x1, int16_t *y1,
                          int16_t min_x, int16_t min_y, int16_t max_x, int16_t max_y) {
    // Compute region codes for the endpoints
    uint8_t code0 = 0, code1 = 0;
    
    // Calculate codes for P0
    if (*y0 > max_y) code0 |= 1;   // Top
    else if (*y0 < min_y) code0 |= 2;  // Bottom
    if (*x0 > max_x) code0 |= 4;   // Right
    else if (*x0 < min_x) code0 |= 8;  // Left
    
    // Calculate codes for P1
    if (*y1 > max_y) code1 |= 1;   // Top
    else if (*y1 < min_y) code1 |= 2;  // Bottom
    if (*x1 > max_x) code1 |= 4;   // Right
    else if (*x1 < min_x) code1 |= 8;  // Left
    
    // Trivial accept/reject tests
    while (1) {
        if (!(code0 | code1)) {
            // Both endpoints inside the region - accept
            return true;
        } else if (code0 & code1) {
            // Both endpoints in the same region outside - reject
            return false;
        } else {
            // At least one endpoint is outside, calculate intersection
            int16_t x, y;
            uint8_t code_out = code0 ? code0 : code1;
            
            // Find intersection point
            if (code_out & 1) {  // Top
                x = *x0 + (*x1 - *x0) * (max_y - *y0) / (*y1 - *y0);
                y = max_y;
            } else if (code_out & 2) {  // Bottom
                x = *x0 + (*x1 - *x0) * (min_y - *y0) / (*y1 - *y0);
                y = min_y;
            } else if (code_out & 4) {  // Right
                y = *y0 + (*y1 - *y0) * (max_x - *x0) / (*x1 - *x0);
                x = max_x;
            } else {  // Left
                y = *y0 + (*y1 - *y0) * (min_x - *x0) / (*x1 - *x0);
                x = min_x;
            }
            
            // Replace the outside point with the intersection point
            if (code_out == code0) {
                *x0 = x;
                *y0 = y;
                code0 = 0;
                if (*y0 > max_y) code0 |= 1;
                else if (*y0 < min_y) code0 |= 2;
                if (*x0 > max_x) code0 |= 4;
                else if (*x0 < min_x) code0 |= 8;
            } else {
                *x1 = x;
                *y1 = y;
                code1 = 0;
                if (*y1 > max_y) code1 |= 1;
                else if (*y1 < min_y) code1 |= 2;
                if (*x1 > max_x) code1 |= 4;
                else if (*x1 < min_x) code1 |= 8;
            }
        }
    }
}

/**
 * Draws an anti-aliased line between two points.
 * Uses Wu's algorithm for smooth line drawing with anti-aliasing.
 * 
 * @param ctx Pointer to the render context
 * @param x0 Starting X-coordinate
 * @param y0 Starting Y-coordinate
 * @param x1 Ending X-coordinate
 * @param y1 Ending Y-coordinate
 * @param color Pixel color to draw with
 */
void draw_line_antialias(RenderContext *ctx, int16_t x0, int16_t y0, int16_t x1, int16_t y1, pixel_t color) {
    if (ctx == NULL || ctx->buffer == NULL) {
        return;
    }

    // Determine if line is more horizontal or vertical
    int16_t dx = x1 - x0;
    int16_t dy = y1 - y0;
    bool steep = abs(dy) > abs(dx);

    // If line is steep, swap x and y
    if (steep) {
        int16_t temp = x0;
        x0 = y0;
        y0 = temp;
        temp = x1;
        x1 = y1;
        y1 = temp;
        dx = x1 - x0;
        dy = y1 - y0;
    }

    // Ensure line goes from left to right
    if (x0 > x1) {
        int16_t temp = x0;
        x0 = x1;
        x1 = temp;
        temp = y0;
        y0 = y1;
        y1 = temp;
        dx = x1 - x0;
        dy = y1 - y0;
    }

    // Calculate gradient for anti-aliasing
    float gradient = (abs(dx) > 0) ? (float)dy / (float)dx : 0.0f;

    // Calculate start and end points
    int16_t xend = x0;
    float yend = y0 + gradient * (xend - x0);
    int16_t xgap = (int16_t)(1.0f - (xend - (int16_t)xend));
    
    int16_t xpxl1 = xend;  // First endpoint pixel
    int16_t ypxl1 = (int16_t)yend; // First endpoint y pixel
    
    // Calculate brightness for first endpoint
    float brightness1 = (1.0f - (yend - ypxl1)) * xgap;
    float brightness2 = (yend - ypxl1) * xgap;
    
    // Draw the endpoints
    if (steep) {
        draw_pixel_clipped(ctx, ypxl1, xpxl1, blend_color(color, ctx->background, brightness1));
        draw_pixel_clipped(ctx, ypxl1 + 1, xpxl1, blend_color(color, ctx->background, brightness2));
    } else {
        draw_pixel_clipped(ctx, xpxl1, ypxl1, blend_color(color, ctx->background, brightness1));
        draw_pixel_clipped(ctx, xpxl1, ypxl1 + 1, blend_color(color, ctx->background, brightness2));
    }

    float intery = yend + gradient;

    // Calculate end point
    xend = x1;
    yend = y1 + gradient * (xend - x1);
    xgap = (int16_t)(xend - (int16_t)xend);
    
    int16_t xpxl2 = xend;  // Second endpoint pixel
    int16_t ypxl2 = (int16_t)yend; // Second endpoint y pixel
    
    // Calculate brightness for second endpoint
    brightness1 = (1.0f - (yend - ypxl2)) * xgap;
    brightness2 = (yend - ypxl2) * xgap;
    
    // Draw the endpoints
    if (steep) {
        draw_pixel_clipped(ctx, ypxl2, xpxl2, blend_color(color, ctx->background, brightness1));
        draw_pixel_clipped(ctx, ypxl2 + 1, xpxl2, blend_color(color, ctx->background, brightness2));
    } else {
        draw_pixel_clipped(ctx, xpxl2, ypxl2, blend_color(color, ctx->background, brightness1));
        draw_pixel_clipped(ctx, xpxl2, ypxl2 + 1, blend_color(color, ctx->background, brightness2));
    }

    // Draw the line
    if (steep) {
        for (int16_t x = xpxl1 + 1; x < xpxl2; x++) {
            float brightness1 = 1.0f - (intery - (int16_t)intery);
            float brightness2 = intery - (int16_t)intery;
            
            draw_pixel_clipped(ctx, (int16_t)intery, x, blend_color(color, ctx->background, brightness1));
            draw_pixel_clipped(ctx, (int16_t)intery + 1, x, blend_color(color, ctx->background, brightness2));
            intery += gradient;
        }
    } else {
        for (int16_t x = xpxl1 + 1; x < xpxl2; x++) {
            float brightness1 = 1.0f - (intery - (int16_t)intery);
            float brightness2 = intery - (int16_t)intery;
            
            draw_pixel_clipped(ctx, x, (int16_t)intery, blend_color(color, ctx->background, brightness1));
            draw_pixel_clipped(ctx, x, (int16_t)intery + 1, blend_color(color, ctx->background, brightness2));
            intery += gradient;
        }
    }
    
    // Mark tile as dirty since we modified content
    mark_tile_dirty(ctx);
}

/**
 * Helper function to blend two colors based on alpha value.
 * 
 * @param fg foreground color
 * @param bg background color
 * @param alpha alpha value from 0.0 to 1.0
 * @return blended color
 */
static pixel_t blend_color(pixel_t fg, pixel_t bg, float alpha) {
    // Extract RGB components (assuming RGB565 format)
    uint8_t fg_r = (fg >> 11) & 0x1F;
    uint8_t fg_g = (fg >> 5) & 0x3F;
    uint8_t fg_b = fg & 0x1F;
    
    uint8_t bg_r = (bg >> 11) & 0x1F;
    uint8_t bg_g = (bg >> 5) & 0x3F;
    uint8_t bg_b = bg & 0x1F;
    
    // Blend components
    uint8_t r = (uint8_t)(alpha * fg_r + (1.0f - alpha) * bg_r);
    uint8_t g = (uint8_t)(alpha * fg_g + (1.0f - alpha) * bg_g);
    uint8_t b = (uint8_t)(alpha * fg_b + (1.0f - alpha) * bg_b);
    
    // Return blended color in RGB565 format
    return ((r & 0x1F) << 11) | ((g & 0x3F) << 5) | (b & 0x1F);
}

/**
 * Optimized line drawing using fixed-point arithmetic to improve performance
 * and reduce floating-point operations on microcontrollers without FPU.
 * 
 * @param ctx Pointer to the render context
 * @param x0 Starting X-coordinate
 * @param y0 Starting Y-coordinate
 * @param x1 Ending X-coordinate
 * @param y1 Ending Y-coordinate
 * @param color Pixel color to draw with
 */
void draw_line_fixed_point(RenderContext *ctx, int16_t x0, int16_t y0, int16_t x1, int16_t y1, pixel_t color) {
    if (ctx == NULL || ctx->buffer == NULL) {
        return;
    }
    
    // Use fixed-point arithmetic with 16.16 format (16 bits integer, 16 bits fraction)
    const int32_t FIXED_POINT_SCALE = 65536;  // 2^16
    
    int32_t dx = (int32_t)(x1 - x0);
    int32_t dy = (int32_t)(y1 - y0);
    
    // Handle special cases (horizontal/vertical lines)
    if (dx == 0) {
        // Vertical line
        int16_t y_start = (y0 < y1) ? y0 : y1;
        int16_t y_end = (y0 < y1) ? y1 : y0;
        for (int16_t y = y_start; y <= y_end; y++) {
            draw_pixel_clipped(ctx, x0, y, color);
        }
        return;
    }
    
    if (dy == 0) {
        // Horizontal line
        int16_t x_start = (x0 < x1) ? x0 : x1;
        int16_t x_end = (x0 < x1) ? x1 : x0;
        for (int16_t x = x_start; x <= x_end; x++) {
            draw_pixel_clipped(ctx, x, y0, color);
        }
        return;
    }
    
    // Determine if we need to step in x or y direction
    bool step_x = abs(dx) >= abs(dy);
    
    // Calculate step direction
    int16_t x_step = (dx >= 0) ? 1 : -1;
    int16_t y_step = (dy >= 0) ? 1 : -1;
    
    if (step_x) {
        // Line is more horizontal, step along x-axis
        int32_t slope_fixed = (dy * FIXED_POINT_SCALE) / dx; // Slope in fixed-point
        int32_t y_fixed = y0 * FIXED_POINT_SCALE; // Current y in fixed-point
        
        int16_t x_start = (x0 < x1) ? x0 : x1;
        int16_t x_end = (x0 < x1) ? x1 : x0;
        
        for (int16_t x = x_start; x <= x_end; x++) {
            draw_pixel_clipped(ctx, x, (int16_t)(y_fixed / FIXED_POINT_SCALE), color);
            y_fixed += slope_fixed;
        }
    } else {
        // Line is more vertical, step along y-axis
        int32_t slope_fixed = (dx * FIXED_POINT_SCALE) / dy; // Slope in fixed-point
        int32_t x_fixed = x0 * FIXED_POINT_SCALE; // Current x in fixed-point
        
        int16_t y_start = (y0 < y1) ? y0 : y1;
        int16_t y_end = (y0 < y1) ? y1 : y0;
        
        for (int16_t y = y_start; y <= y_end; y++) {
            draw_pixel_clipped(ctx, (int16_t)(x_fixed / FIXED_POINT_SCALE), y, color);
            x_fixed += slope_fixed;
        }
    }
    
    // Mark tile as dirty since we modified content
    mark_tile_dirty(ctx);
}

/**
 * Draws the outline of a rectangle with the specified color.
 * Coordinates are relative to the context origin.
 * 
 * @param ctx Pointer to the render context
 * @param x X-coordinate of top-left corner
 * @param y Y-coordinate of top-left corner
 * @param w Rectangle width
 * @param h Rectangle height
 * @param color Pixel color to draw with
 */
void draw_rect(RenderContext *ctx, uint16_t x, uint16_t y, uint16_t w, uint16_t h, pixel_t color) {
    if (ctx == NULL || ctx->buffer == NULL || w == 0 || h == 0) {
        return;
    }
    
    // Check if rectangle is completely out of bounds
    if (x >= ctx->width || y >= ctx->height) {
        return;  // Top-left corner is out of bounds
    }
    
    // Calculate the actual rendering area considering bounds
    uint16_t x_end = (x + w > ctx->width) ? ctx->width : x + w;
    uint16_t y_end = (y + h > ctx->height) ? ctx->height : y + h;
    
    // Make sure we still have at least some visible area
    if (x_end <= x || y_end <= y) {
        return;  // No visible area
    }
    
    // Draw four sides of the rectangle
    // Top and bottom horizontal lines
    if (y < ctx->height) {
        // Draw top line
        for (uint16_t i = x; i < x_end; i++) {
            draw_pixel_fast(ctx, i, y, color);
        }
    }
    
    if (y + h - 1 < ctx->height && h > 1) {
        // Draw bottom line if height > 1
        uint16_t y_bottom = y + h - 1;
        for (uint16_t i = x; i < x_end; i++) {
            draw_pixel_fast(ctx, i, y_bottom, color);
        }
    }
    
    // Left and right vertical lines (skip corners to avoid duplication)
    if (w > 2 && y + 1 < y_end - 1) {
        if (x < ctx->width) {
            for (uint16_t i = y + 1; i < y_end - 1; i++) {
                draw_pixel_fast(ctx, x, i, color);
            }
        }
        
        if (x + w - 1 < ctx->width) {
            uint16_t x_right = x + w - 1;
            for (uint16_t i = y + 1; i < y_end - 1; i++) {
                draw_pixel_fast(ctx, x_right, i, color);
            }
        }
    } else if (w == 1) {
        // Special case: width is 1, just draw vertical line
        for (uint16_t i = y; i < y_end; i++) {
            draw_pixel_fast(ctx, x, i, color);
        }
    } else if (w == 2) {
        // Special case: width is 2, draw two vertical lines
        if (x < ctx->width) {
            for (uint16_t i = y; i < y_end; i++) {
                draw_pixel_fast(ctx, x, i, color);
            }
        }
        if (x + 1 < ctx->width) {
            for (uint16_t i = y; i < y_end; i++) {
                draw_pixel_fast(ctx, x + 1, i, color);
            }
        }
    }
}

/**
 * Fills a rectangular area with the specified color.
 * This operation is optimized for speed by using efficient memory operations
 * when possible while maintaining compatibility with the embedded system.
 * 
 * @param ctx Pointer to the render context
 * @param x X-coordinate of top-left corner
 * @param y Y-coordinate of top-left corner
 * @param w Rectangle width
 * @param h Rectangle height
 * @param color Pixel color to fill with
 */
void fill_rect(RenderContext *ctx, uint16_t x, uint16_t y, uint16_t w, uint16_t h, pixel_t color) {
    if (ctx == NULL || ctx->buffer == NULL || w == 0 || h == 0) {
        return;
    }
    
    // Calculate the actual rendering area considering bounds
    uint16_t x_start = x;
    uint16_t y_start = y;
    uint16_t x_end = (x + w > ctx->width) ? ctx->width : x + w;
    uint16_t y_end = (y + h > ctx->height) ? ctx->height : y + h;
    
    // Make sure we have a valid area to draw
    if (x_end <= x_start || y_end <= y_start) {
        return;  // No area to fill
    }
    
    // Draw filled rectangle by rows
    for (uint16_t py = y_start; py < y_end; py++) {
        for (uint16_t px = x_start; px < x_end; px++) {
            uint32_t pos = (uint32_t)py * ctx->width + px;
            ctx->buffer[pos] = color;
        }
    }
}

/**
 * Blits a bitmap to the current context with the specified color.
 * The bitmap is stored in 1-bit-per-pixel format, with 8 pixels per byte.
 * This implementation efficiently handles bit extraction and boundary checking.
 * 
 * @param ctx Pointer to the render context
 * @param x X-coordinate to draw at (relative to context)
 * @param y Y-coordinate to draw at (relative to context)
 * @param w Width of the bitmap in pixels
 * @param h Height of the bitmap in pixels
 * @param bitmap Pointer to the bitmap data
 * @param color Pixel color to draw with
 */
void blit_bitmap(RenderContext *ctx, int16_t x, int16_t y, uint16_t w, uint16_t h,
                 const uint8_t *bitmap, pixel_t color) {
    if (ctx == NULL || ctx->buffer == NULL || bitmap == NULL || w == 0 || h == 0) {
        return;
    }
    
    // Quick out-of-bounds check
    if (x + (int16_t)w <= 0 || x >= (int16_t)ctx->width || 
        y + (int16_t)h <= 0 || y >= (int16_t)ctx->height) {
        return;  // Completely out of bounds
    }
    
    // Calculate boundaries for rendering
    int16_t start_x = x;
    int16_t start_y = y;
    uint16_t width = w;
    uint16_t height = h;
    
    // Handle negative coordinates by adjusting the bitmap pointer and dimensions
    if (x < 0) {
        width -= (uint16_t)(-x);  // decrease width by amount of clipping on left
        bitmap -= (x >> 3);  // equivalent to bitmap -= x / 8 (adjust for byte alignment)
        start_x = 0;
    }
    if (y < 0) {
        height -= (uint16_t)(-y);  // decrease height by amount of clipping on top
        bitmap -= (-y) * ((w + 7) >> 3);  // equivalent to (-y) * ((w + 7) / 8)
        start_y = 0;
    }
    
    // Calculate actual rendering boundaries
    int16_t end_x = start_x + (int16_t)width;
    int16_t end_y = start_y + (int16_t)height;
    if (end_x > (int16_t)ctx->width) end_x = (int16_t)ctx->width;
    if (end_y > (int16_t)ctx->height) end_y = (int16_t)ctx->height;
    
    // Make sure we're still within bounds after adjustments
    if (end_x <= start_x || end_y <= start_y) {
        return;  // No visible area after clipping
    }
    
    // Calculate row increment for bitmap data
    uint16_t bytes_per_row = (w + 7) >> 3;  // equivalent to ceil(w / 8)
    
    // Draw the bitmap
    for (int16_t py = start_y; py < end_y; py++) {
        const uint8_t *src = bitmap + (py - start_y) * bytes_per_row;
        uint8_t bits = 0;
        uint8_t bit_pos = 0;
        
        for (int16_t px = start_x; px < end_x; px++) {
            // Load new byte when needed (every 8 pixels)
            if ((bit_pos & 7) == 0) {  // equivalent to (bit_pos % 8) == 0
                bits = *src++;
                bit_pos = 0;
            }
            
            // Check if the corresponding bit is set
            if (bits & (0x80 >> bit_pos)) {  // equivalent to checking if bit (7-bit_pos) is set
                uint32_t pos = (uint32_t)py * ctx->width + px;
                ctx->buffer[pos] = color;
            }
            
            bit_pos++;
        }
    }
}

/**
 * Helper function to get a bit from bitmap data.
 * 
 * @param bitmap Pointer to the bitmap data
 * @param x X-coordinate of the bit to get
 * @param y Y-coordinate of the bit to get
 * @param width Width of the bitmap in pixels
 * @return true if the bit is set, false otherwise
 */
static inline bool get_bitmap_bit(const uint8_t *bitmap, uint16_t x, uint16_t y, uint16_t width) {
    if (bitmap == NULL) return false;
    
    uint32_t bit_index = y * width + x;
    uint32_t byte_index = bit_index / 8;
    uint8_t bit_offset = bit_index % 8;
    
    return (bitmap[byte_index] & (1 << (7 - bit_offset))) != 0;
}

/**
 * Blits a bitmap to the current context with alpha blending support.
 * 
 * @param ctx Pointer to the render context
 * @param x X-coordinate to draw at (relative to context)
 * @param y Y-coordinate to draw at (relative to context)
 * @param w Width of the bitmap in pixels
 * @param h Height of the bitmap in pixels
 * @param bitmap Pointer to the bitmap data (1-bit per pixel)
 * @param fg_color Foreground color for set bits
 * @param bg_color Background color for unset bits
 */
void blit_bitmap_alpha(RenderContext *ctx, int16_t x, int16_t y, uint16_t w, uint16_t h,
                       const uint8_t *bitmap, pixel_t fg_color, pixel_t bg_color) {
    if (ctx == NULL || bitmap == NULL || w == 0 || h == 0) {
        return;
    }
    
    for (uint16_t py = 0; py < h; py++) {
        for (uint16_t px = 0; px < w; px++) {
            int16_t dst_x = x + px;
            int16_t dst_y = y + py;
            
            if (get_bitmap_bit(bitmap, px, py, w)) {
                // Draw foreground pixel
                draw_pixel_clipped(ctx, dst_x, dst_y, fg_color);
            } else {
                // Draw background pixel if needed (for transparency)
                draw_pixel_clipped(ctx, dst_x, dst_y, bg_color);
            }
        }
    }
    
    // Mark tile as dirty since we modified content
    mark_tile_dirty(ctx);
}

/**
 * Blits a scaled bitmap to the current context.
 * 
 * @param ctx Pointer to the render context
 * @param x X-coordinate to draw at (relative to context)
 * @param y Y-coordinate to draw at (relative to context)
 * @param w Width of the original bitmap in pixels
 * @param h Height of the original bitmap in pixels
 * @param scale_x Horizontal scale factor (fixed point, 16.16 format)
 * @param scale_y Vertical scale factor (fixed point, 16.16 format)
 * @param bitmap Pointer to the bitmap data (1-bit per pixel)
 * @param color Color to draw with
 */
void blit_bitmap_scaled(RenderContext *ctx, int16_t x, int16_t y, uint16_t w, uint16_t h,
                        int32_t scale_x, int32_t scale_y, const uint8_t *bitmap, pixel_t color) {
    if (ctx == NULL || bitmap == NULL || w == 0 || h == 0 || scale_x == 0 || scale_y == 0) {
        return;
    }
    
    const int32_t FIXED_POINT_SCALE = 65536;  // 2^16
    
    // Calculate the dimensions of the scaled bitmap
    int32_t scaled_w = (w * scale_x) / FIXED_POINT_SCALE;
    int32_t scaled_h = (h * scale_y) / FIXED_POINT_SCALE;
    
    // Iterate through the output pixels
    for (int32_t out_y = 0; out_y < scaled_h; out_y++) {
        for (int32_t out_x = 0; out_x < scaled_w; out_x++) {
            // Calculate the corresponding source pixel using fixed-point math
            int32_t src_x = (out_x * FIXED_POINT_SCALE) / scale_x;
            int32_t src_y = (out_y * FIXED_POINT_SCALE) / scale_y;
            
            // Make sure we're within bounds
            if (src_x >= 0 && src_x < w && src_y >= 0 && src_y < h) {
                if (get_bitmap_bit(bitmap, (uint16_t)src_x, (uint16_t)src_y, w)) {
                    draw_pixel_clipped(ctx, x + out_x, y + out_y, color);
                }
            }
        }
    }
    
    // Mark tile as dirty since we modified content
    mark_tile_dirty(ctx);
}

/**
 * Blits a rotated bitmap to the current context.
 * 
 * @param ctx Pointer to the render context
 * @param x X-coordinate to draw at (relative to context)
 * @param y Y-coordinate to draw at (relative to context)
 * @param w Width of the bitmap in pixels
 * @param h Height of the bitmap in pixels
 * @param angle Rotation angle in degrees (0-359)
 * @param bitmap Pointer to the bitmap data (1-bit per pixel)
 * @param color Color to draw with
 */
void blit_bitmap_rotated(RenderContext *ctx, int16_t x, int16_t y, uint16_t w, uint16_t h,
                         uint16_t angle, const uint8_t *bitmap, pixel_t color) {
    if (ctx == NULL || bitmap == NULL || w == 0 || h == 0) {
        return;
    }
    
    // Normalize angle to 0-359 degrees
    angle = angle % 360;
    
    // Calculate center of the bitmap
    int16_t center_x = w / 2;
    int16_t center_y = h / 2;
    
    // Calculate bounds of the rotated rectangle
    // Using a fixed-point approach to avoid floating point ops
    const int32_t FIXED_POINT_SCALE = 65536;
    
    // Precomputed values for sine and cosine at various angles (in fixed-point)
    // This is a simplified version; in a real implementation, we'd have a full lookup table
    int32_t angle_rad_fixed = (angle * 31416) / 180; // 31416 = pi * 10000 for fixed point
    
    // Use a simplified rotation approach
    // Calculate sin and cos using integer approximations
    int32_t cos_fixed, sin_fixed;
    
    // Simplified sin/cos lookup for common angles to avoid FPU dependency
    switch ((angle / 45) % 8) {
        case 0: // 0 degrees
            cos_fixed = FIXED_POINT_SCALE; sin_fixed = 0; break;
        case 1: // 45 degrees
            cos_fixed = 46341; sin_fixed = 46341; break; // ~0.707 * 65536
        case 2: // 90 degrees
            cos_fixed = 0; sin_fixed = FIXED_POINT_SCALE; break;
        case 3: // 135 degrees
            cos_fixed = -46341; sin_fixed = 46341; break;
        case 4: // 180 degrees
            cos_fixed = -FIXED_POINT_SCALE; sin_fixed = 0; break;
        case 5: // 225 degrees
            cos_fixed = -46341; sin_fixed = -46341; break;
        case 6: // 270 degrees
            cos_fixed = 0; sin_fixed = -FIXED_POINT_SCALE; break;
        case 7: // 315 degrees
            cos_fixed = 46341; sin_fixed = -46341; break;
        default:
            cos_fixed = FIXED_POINT_SCALE; sin_fixed = 0; break;
    }
    
    // Calculate the rotated bounds
    // We'll iterate through the destination and map back to source
    int16_t output_center_x = x + w / 2;
    int16_t output_center_y = y + h / 2;
    
    // Calculate the output bounding box (conservatively)
    for (int16_t out_y = 0; out_y < h; out_y++) {
        for (int16_t out_x = 0; out_x < w; out_x++) {
            // Translate to origin-centered coordinates
            int32_t rel_x = (out_x - w / 2) * FIXED_POINT_SCALE;
            int32_t rel_y = (out_y - h / 2) * FIXED_POINT_SCALE;
            
            // Apply rotation transformation
            int32_t rotated_x = (rel_x * cos_fixed - rel_y * sin_fixed) / FIXED_POINT_SCALE;
            int32_t rotated_y = (rel_x * sin_fixed + rel_y * cos_fixed) / FIXED_POINT_SCALE;
            
            // Translate back to bitmap coordinates
            int32_t src_x = (rotated_x / FIXED_POINT_SCALE) + center_x;
            int32_t src_y = (rotated_y / FIXED_POINT_SCALE) + center_y;
            
            // Check if source is within bounds
            if (src_x >= 0 && src_x < w && src_y >= 0 && src_y < h) {
                if (get_bitmap_bit(bitmap, (uint16_t)src_x, (uint16_t)src_y, w)) {
                    draw_pixel_clipped(ctx, x + out_x, y + out_y, color);
                }
            }
        }
    }
    
    // Mark tile as dirty since we modified content
    mark_tile_dirty(ctx);
}

/**
 * Converts and blits a bitmap from one pixel format to another.
 * 
 * @param ctx Pointer to the render context
 * @param x X-coordinate to draw at (relative to context)
 * @param y Y-coordinate to draw at (relative to context)
 * @param w Width of the bitmap in pixels
 * @param h Height of the bitmap in pixels
 * @param src_bitmap Pointer to the source bitmap data
 * @param src_format Source pixel format identifier
 * @param dst_color Destination color to map to
 */
void blit_bitmap_convert(RenderContext *ctx, int16_t x, int16_t y, uint16_t w, uint16_t h,
                         const uint8_t *src_bitmap, uint8_t src_format, pixel_t dst_color) {
    if (ctx == NULL || src_bitmap == NULL || w == 0 || h == 0) {
        return;
    }
    
    // For now, we'll implement a simple format conversion
    // src_format could be different pixel formats like:
    // 0 = 1-bit (current format)
    // 1 = 2-bit grayscale
    // 2 = 4-bit grayscale
    // 3 = 8-bit grayscale
    // etc.
    
    switch (src_format) {
        case 0: // 1-bit format - current format
            blit_bitmap_clipped(ctx, x, y, w, h, src_bitmap, dst_color);
            break;
            
        case 1: // 2-bit grayscale (4 levels)
            {
                const uint8_t *src = src_bitmap;
                for (uint16_t py = 0; py < h; py++) {
                    for (uint16_t px = 0; px < w; px++) {
                        // 2 bits per pixel means 4 pixels per byte
                        uint8_t byte_idx = (py * w + px) / 4;
                        uint8_t bit_offset = ((py * w + px) % 4) * 2; // 2 bits per pixel
                        uint8_t pixel_val = (src[byte_idx] >> (6 - bit_offset)) & 0x03;
                        
                        // Map 2-bit value to appropriate color
                        if (pixel_val > 0) { // Only draw if not fully transparent/background
                            pixel_t color = dst_color;
                            // Adjust color intensity based on pixel_val if needed
                            draw_pixel_clipped(ctx, x + px, y + py, color);
                        }
                    }
                }
            }
            break;
            
        case 2: // 4-bit grayscale (16 levels)
            {
                const uint8_t *src = src_bitmap;
                for (uint16_t py = 0; py < h; py++) {
                    for (uint16_t px = 0; px < w; px++) {
                        // 4 bits per pixel means 2 pixels per byte
                        uint8_t byte_idx = (py * w + px) / 2;
                        uint8_t bit_offset = ((py * w + px) % 2) * 4; // 4 bits per pixel
                        uint8_t pixel_val = (src[byte_idx] >> (4 - bit_offset)) & 0x0F;
                        
                        // Map 4-bit value to appropriate color intensity
                        if (pixel_val > 0) { // Only draw if not fully transparent/background
                            pixel_t color = dst_color;
                            // Potentially adjust intensity based on pixel_val
                            draw_pixel_clipped(ctx, x + px, y + py, color);
                        }
                    }
                }
            }
            break;
            
        default: // Unknown format, default to 1-bit
            blit_bitmap_clipped(ctx, x, y, w, h, src_bitmap, dst_color);
            break;
    }
    
    // Mark tile as dirty since we modified content
    mark_tile_dirty(ctx);
}

/**
 * Draws a circle using the midpoint circle algorithm.
 * Optimized for performance on embedded systems with integer arithmetic.
 * 
 * @param ctx Pointer to the render context
 * @param center_x X-coordinate of the circle center
 * @param center_y Y-coordinate of the circle center
 * @param radius Radius of the circle in pixels
 * @param color Pixel color to draw with
 */
void draw_circle(RenderContext *ctx, int16_t center_x, int16_t center_y, uint16_t radius, pixel_t color) {
    if (ctx == NULL || radius == 0) {
        return;
    }
    
    int16_t x = 0;
    int16_t y = radius;
    int16_t d = 3 - 2 * radius;  // Decision parameter
    
    // Plot initial points using 8-way symmetry
    while (x <= y) {
        // Plot the 8 symmetric points
        draw_pixel_clipped(ctx, center_x + x, center_y + y, color);
        draw_pixel_clipped(ctx, center_x - x, center_y + y, color);
        draw_pixel_clipped(ctx, center_x + x, center_y - y, color);
        draw_pixel_clipped(ctx, center_x - x, center_y - y, color);
        draw_pixel_clipped(ctx, center_x + y, center_y + x, color);
        draw_pixel_clipped(ctx, center_x - y, center_y + x, color);
        draw_pixel_clipped(ctx, center_x + y, center_y - x, color);
        draw_pixel_clipped(ctx, center_x - y, center_y - x, color);
        
        x++;
        
        if (d < 0) {
            d += 4 * x + 6;
        } else {
            d += 4 * (x - y) + 10;
            y--;
        }
    }
    
    // Mark tile as dirty since we modified content
    mark_tile_dirty(ctx);
}

/**
 * Draws an ellipse using the midpoint ellipse algorithm.
 * Optimized for performance on embedded systems with integer arithmetic.
 * 
 * @param ctx Pointer to the render context
 * @param center_x X-coordinate of the ellipse center
 * @param center_y Y-coordinate of the ellipse center
 * @param radius_x Horizontal radius of the ellipse in pixels
 * @param radius_y Vertical radius of the ellipse in pixels
 * @param color Pixel color to draw with
 */
void draw_ellipse(RenderContext *ctx, int16_t center_x, int16_t center_y, 
                  uint16_t radius_x, uint16_t radius_y, pixel_t color) {
    if (ctx == NULL || radius_x == 0 || radius_y == 0) {
        return;
    }
    
    int32_t rx2 = (int32_t)radius_x * radius_x;
    int32_t ry2 = (int32_t)radius_y * radius_y;
    int32_t x = 0;
    int32_t y = radius_y;
    int32_t px = 0;
    int32_t py = 2 * rx2 * y;
    
    // Region 1 - upper half
    int32_t p1 = ry2 - rx2 * radius_y + rx2 / 4;
    while (px < py) {
        // Draw 4 symmetric points
        draw_pixel_clipped(ctx, center_x + x, center_y + y, color);
        draw_pixel_clipped(ctx, center_x - x, center_y + y, color);
        draw_pixel_clipped(ctx, center_x + x, center_y - y, color);
        draw_pixel_clipped(ctx, center_x - x, center_y - y, color);
        
        x++;
        px += 2 * ry2;
        if (p1 < 0) {
            p1 += ry2 + 2 * px;
        } else {
            y--;
            py -= 2 * rx2;
            p1 += ry2 + 2 * px - py;
        }
    }
    
    // Region 2 - lower half
    int32_t p2 = ry2 * (x + 0.5) * (x + 0.5) + rx2 * (y - 1) * (y - 1) - rx2 * ry2;
    while (y >= 0) {
        // Draw 4 symmetric points
        draw_pixel_clipped(ctx, center_x + x, center_y + y, color);
        draw_pixel_clipped(ctx, center_x - x, center_y + y, color);
        draw_pixel_clipped(ctx, center_x + x, center_y - y, color);
        draw_pixel_clipped(ctx, center_x - x, center_y - y, color);
        
        y--;
        py -= 2 * rx2;
        if (p2 > 0) {
            p2 += rx2 - 2 * py;
        } else {
            x++;
            px += 2 * ry2;
            p2 += rx2 - 2 * py + px;
        }
    }
    
    // Mark tile as dirty since we modified content
    mark_tile_dirty(ctx);
}

/**
 * Draws a filled circle using the midpoint circle algorithm.
 * 
 * @param ctx Pointer to the render context
 * @param center_x X-coordinate of the circle center
 * @param center_y Y-coordinate of the circle center
 * @param radius Radius of the circle in pixels
 * @param color Pixel color to draw with
 */
void fill_circle(RenderContext *ctx, int16_t center_x, int16_t center_y, uint16_t radius, pixel_t color) {
    if (ctx == NULL || radius == 0) {
        return;
    }
    
    int16_t x = 0;
    int16_t y = radius;
    int16_t d = 3 - 2 * radius;  // Decision parameter
    
    // Fill the circle by drawing horizontal lines between symmetric points
    while (x <= y) {
        // Draw horizontal lines in the 4 quadrants
        for (int16_t i = center_x - y; i <= center_x + y; i++) {
            draw_pixel_clipped(ctx, i, center_y + x, color);
            if (x != 0) draw_pixel_clipped(ctx, i, center_y - x, color);
        }
        
        if (x != y) {
            for (int16_t i = center_x - x; i <= center_x + x; i++) {
                draw_pixel_clipped(ctx, i, center_y + y, color);
                if (y != 0) draw_pixel_clipped(ctx, i, center_y - y, color);
            }
        }
        
        x++;
        
        if (d < 0) {
            d += 4 * x + 6;
        } else {
            d += 4 * (x - y) + 10;
            y--;
        }
    }
    
    // Mark tile as dirty since we modified content
    mark_tile_dirty(ctx);
}

/**
 * Draws a filled ellipse using the midpoint ellipse algorithm.
 * 
 * @param ctx Pointer to the render context
 * @param center_x X-coordinate of the ellipse center
 * @param center_y Y-coordinate of the ellipse center
 * @param radius_x Horizontal radius of the ellipse in pixels
 * @param radius_y Vertical radius of the ellipse in pixels
 * @param color Pixel color to draw with
 */
void fill_ellipse(RenderContext *ctx, int16_t center_x, int16_t center_y,
                  uint16_t radius_x, uint16_t radius_y, pixel_t color) {
    if (ctx == NULL || radius_x == 0 || radius_y == 0) {
        return;
    }
    
    int32_t rx2 = (int32_t)radius_x * radius_x;
    int32_t ry2 = (int32_t)radius_y * radius_y;
    int32_t x = 0;
    int32_t y = radius_y;
    int32_t px = 0;
    int32_t py = 2 * rx2 * y;
    
    // Region 1 - upper half
    int32_t p1 = ry2 - rx2 * radius_y + rx2 / 4;
    while (px < py) {
        // Draw horizontal lines between symmetric points
        for (int32_t i = center_x - x; i <= center_x + x; i++) {
            draw_pixel_clipped(ctx, i, center_y + y, color);
            if (y != 0) draw_pixel_clipped(ctx, i, center_y - y, color);
        }
        
        x++;
        px += 2 * ry2;
        if (p1 < 0) {
            p1 += ry2 + 2 * px;
        } else {
            y--;
            py -= 2 * rx2;
            p1 += ry2 + 2 * px - py;
        }
        
        // Draw horizontal lines between symmetric points
        for (int32_t i = center_x - x; i <= center_x + x; i++) {
            draw_pixel_clipped(ctx, i, center_y + y, color);
            if (y != 0) draw_pixel_clipped(ctx, i, center_y - y, color);
        }
    }
    
    // Region 2 - lower half
    int32_t p2 = ry2 * (x + 0.5) * (x + 0.5) + rx2 * (y - 1) * (y - 1) - rx2 * ry2;
    while (y >= 0) {
        // Draw horizontal lines between symmetric points
        for (int32_t i = center_x - x; i <= center_x + x; i++) {
            draw_pixel_clipped(ctx, i, center_y + y, color);
            if (y != 0) draw_pixel_clipped(ctx, i, center_y - y, color);
        }
        
        y--;
        py -= 2 * rx2;
        if (p2 > 0) {
            p2 += rx2 - 2 * py;
        } else {
            x++;
            px += 2 * ry2;
            p2 += rx2 - 2 * py + px;
        }
    }
    
    // Mark tile as dirty since we modified content
    mark_tile_dirty(ctx);
}

/**
 * Draws a circular arc with the specified parameters.
 * 
 * @param ctx Pointer to the render context
 * @param center_x X-coordinate of the arc center
 * @param center_y Y-coordinate of the arc center
 * @param radius Radius of the arc in pixels
 * @param start_angle Starting angle of the arc in degrees (0-359)
 * @param end_angle Ending angle of the arc in degrees (0-359)
 * @param color Pixel color to draw with
 */
void draw_arc(RenderContext *ctx, int16_t center_x, int16_t center_y, uint16_t radius,
              uint16_t start_angle, uint16_t end_angle, pixel_t color) {
    if (ctx == NULL || radius == 0 || start_angle == end_angle) {
        return;
    }
    
    // Normalize angles to 0-359 range
    start_angle %= 360;
    end_angle %= 360;
    
    // Use a simple approach: draw points along the arc
    // For better precision, we could use Bresenham's circle algorithm with angle constraints
    const uint16_t steps = radius < 10 ? radius * 3 : radius * 6; // More steps for larger circles
    const float angle_step = (end_angle >= start_angle ? 
                             (float)(end_angle - start_angle) : 
                             (float)(360 - start_angle + end_angle)) / steps;
    
    for (uint16_t i = 0; i <= steps; i++) {
        float angle_deg = start_angle + angle_step * i;
        if (angle_deg >= 360.0f) angle_deg -= 360.0f;
        
        float angle_rad = angle_deg * 3.14159f / 180.0f;
        int16_t x = (int16_t)(center_x + radius * cosf(angle_rad));
        int16_t y = (int16_t)(center_y + radius * sinf(angle_rad));
        
        draw_pixel_clipped(ctx, x, y, color);
    }
    
    // Mark tile as dirty since we modified content
    mark_tile_dirty(ctx);
}

/**
 * Draws a pie slice (filled arc) with the specified parameters.
 * 
 * @param ctx Pointer to the render context
 * @param center_x X-coordinate of the pie center
 * @param center_y Y-coordinate of the pie center
 * @param radius Radius of the pie in pixels
 * @param start_angle Starting angle of the pie in degrees (0-359)
 * @param end_angle Ending angle of the pie in degrees (0-359)
 * @param color Pixel color to draw with
 */
void draw_pie(RenderContext *ctx, int16_t center_x, int16_t center_y, uint16_t radius,
              uint16_t start_angle, uint16_t end_angle, pixel_t color) {
    if (ctx == NULL || radius == 0) {
        return;
    }
    
    // Normalize angles to 0-359 range
    start_angle %= 360;
    end_angle %= 360;
    
    // Draw the arc
    draw_arc(ctx, center_x, center_y, radius, start_angle, end_angle, color);
    
    // Draw the two radii connecting to the arc
    float start_rad = start_angle * 3.14159f / 180.0f;
    float end_rad = end_angle * 3.14159f / 180.0f;
    
    int16_t start_x = (int16_t)(center_x + radius * cosf(start_rad));
    int16_t start_y = (int16_t)(center_y + radius * sinf(start_rad));
    int16_t end_x = (int16_t)(center_x + radius * cosf(end_rad));
    int16_t end_y = (int16_t)(center_y + radius * sinf(end_rad));
    
    // Draw lines from center to arc endpoints
    draw_line_clipped(ctx, center_x, center_y, start_x, start_y, color);
    draw_line_clipped(ctx, center_x, center_y, end_x, end_y, color);
    
    // For filling, we'd need a more complex algorithm that fills the sector
    // For now, just draw the outline
    
    // Mark tile as dirty since we modified content
    mark_tile_dirty(ctx);
}

/**
 * Draws a fast outline rectangle using optimized algorithm.
 * This version is optimized for speed by using only integer arithmetic and
 * minimizing function calls.
 * 
 * @param ctx Pointer to the render context
 * @param x X-coordinate of top-left corner
 * @param y Y-coordinate of top-left corner
 * @param w Rectangle width
 * @param h Rectangle height
 * @param color Pixel color to draw with
 */
void draw_rect_fast(RenderContext *ctx, uint16_t x, uint16_t y, uint16_t w, uint16_t h, pixel_t color) {
    if (ctx == NULL || ctx->buffer == NULL || w == 0 || h == 0) {
        return;
    }
    
    // Boundary checks
    if (x >= ctx->width || y >= ctx->height) {
        return;  // Top-left corner is out of bounds
    }
    
    // Calculate actual rendering area considering bounds
    uint16_t x_end = (x + w > ctx->width) ? ctx->width : x + w;
    uint16_t y_end = (y + h > ctx->height) ? ctx->height : y + h;
    
    if (x_end <= x || y_end <= y) {
        return;  // No visible area
    }
    
    // Calculate width and height of visible area
    uint16_t visible_w = x_end - x;
    uint16_t visible_h = y_end - y;
    
    // Draw the top and bottom lines in one loop
    for (uint16_t i = 0; i < visible_w; i++) {
        // Top line
        uint32_t pos_top = (uint32_t)y * ctx->width + (x + i);
        ctx->buffer[pos_top] = color;
        
        // Bottom line (unless it's the same as top)
        if (visible_h > 1) {
            uint32_t pos_bottom = (uint32_t)(y + visible_h - 1) * ctx->width + (x + i);
            ctx->buffer[pos_bottom] = color;
        }
    }
    
    // Draw the left and right lines in a separate loop (only if needed)
    if (visible_h > 2) {
        for (uint16_t j = 1; j < visible_h - 1; j++) {
            // Left line
            uint32_t pos_left = (uint32_t)(y + j) * ctx->width + x;
            if (x < ctx->width) {
                ctx->buffer[pos_left] = color;
            }
            
            // Right line (unless it's the same as left)
            if (visible_w > 1 && x + visible_w - 1 < ctx->width) {
                uint32_t pos_right = (uint32_t)(y + j) * ctx->width + (x + visible_w - 1);
                ctx->buffer[pos_right] = color;
            }
        }
    }
    
    // Mark tile as dirty since we modified content
    mark_tile_dirty(ctx);
}

/**
 * Draws a fast filled rectangle using optimized algorithm.
 * This version is optimized for speed by directly accessing the buffer
 * and using efficient memory operations where possible.
 * 
 * @param ctx Pointer to the render context
 * @param x X-coordinate of top-left corner
 * @param y Y-coordinate of top-left corner
 * @param w Rectangle width
 * @param h Rectangle height
 * @param color Pixel color to fill with
 */
void fill_rect_fast(RenderContext *ctx, uint16_t x, uint16_t y, uint16_t w, uint16_t h, pixel_t color) {
    if (ctx == NULL || ctx->buffer == NULL || w == 0 || h == 0) {
        return;
    }
    
    // Boundary checks
    if (x >= ctx->width || y >= ctx->height) {
        return;  // Top-left corner is out of bounds
    }
    
    // Calculate actual rendering area considering bounds
    uint16_t x_end = (x + w > ctx->width) ? ctx->width : x + w;
    uint16_t y_end = (y + h > ctx->height) ? ctx->height : y + h;
    
    if (x_end <= x || y_end <= y) {
        return;  // No visible area
    }
    
    // Calculate width and height of visible area
    uint16_t visible_w = x_end - x;
    uint16_t visible_h = y_end - y;
    
    // Fill the rectangle efficiently, row by row
    for (uint16_t j = 0; j < visible_h; j++) {
        uint32_t row_start = (uint32_t)(y + j) * ctx->width + x;
        
        // Fill this row
        for (uint16_t i = 0; i < visible_w; i++) {
            ctx->buffer[row_start + i] = color;
        }
    }
    
    // Mark tile as dirty since we modified content
    mark_tile_dirty(ctx);
}

/**
 * Draws a rounded rectangle outline.
 * 
 * @param ctx Pointer to the render context
 * @param x X-coordinate of top-left corner
 * @param y Y-coordinate of top-left corner
 * @param w Rectangle width
 * @param h Rectangle height
 * @param radius Corner radius
 * @param color Pixel color to draw with
 */
void draw_rounded_rect(RenderContext *ctx, uint16_t x, uint16_t y, uint16_t w, uint16_t h, 
                       uint16_t radius, pixel_t color) {
    if (ctx == NULL || w == 0 || h == 0 || radius == 0) {
        return;
    }
    
    // Limit radius to half of the smallest dimension
    if (radius > w / 2) radius = w / 2;
    if (radius > h / 2) radius = h / 2;
    
    // Draw the four sides of the rectangle (excluding corners)
    // Top and bottom horizontal lines
    if (h > 2 * radius) {
        // Top line
        if (w > 2 * radius) {
            fill_rect_fast(ctx, x + radius, y, w - 2 * radius, 1, color);
        }
        
        // Bottom line
        fill_rect_fast(ctx, x + radius, y + h - 1, w - 2 * radius, 1, color);
    }
    
    // Left and right vertical lines
    if (w > 2 * radius) {
        // Left line
        if (h > 2 * radius) {
            fill_rect_fast(ctx, x, y + radius, 1, h - 2 * radius, color);
        }
        
        // Right line
        fill_rect_fast(ctx, x + w - 1, y + radius, 1, h - 2 * radius, color);
    }
    
    // Draw quarter-circle arcs for the four corners
    // Top-left corner
    draw_arc(ctx, x + radius, y + radius, radius, 180, 270, color);
    
    // Top-right corner
    draw_arc(ctx, x + w - 1 - radius, y + radius, radius, 270, 0, color);
    
    // Bottom-right corner
    draw_arc(ctx, x + w - 1 - radius, y + h - 1 - radius, radius, 0, 90, color);
    
    // Bottom-left corner
    draw_arc(ctx, x + radius, y + h - 1 - radius, radius, 90, 180, color);
    
    // Mark tile as dirty since we modified content
    mark_tile_dirty(ctx);
}

/**
 * Draws a filled rounded rectangle.
 * 
 * @param ctx Pointer to the render context
 * @param x X-coordinate of top-left corner
 * @param y Y-coordinate of top-left corner
 * @param w Rectangle width
 * @param h Rectangle height
 * @param radius Corner radius
 * @param color Pixel color to fill with
 */
void fill_rounded_rect(RenderContext *ctx, uint16_t x, uint16_t y, uint16_t w, uint16_t h, 
                       uint16_t radius, pixel_t color) {
    if (ctx == NULL || w == 0 || h == 0) {
        return;
    }
    
    // Limit radius to half of the smallest dimension
    if (radius > w / 2) radius = w / 2;
    if (radius > h / 2) radius = h / 2;
    
    if (radius == 0) {
        // Just draw a regular filled rectangle
        fill_rect_fast(ctx, x, y, w, h, color);
        return;
    }
    
    // Draw the center rectangle (the main body without corners)
    fill_rect_fast(ctx, x + radius, y + radius, w - 2 * radius, h - 2 * radius, color);
    
    // Draw the top and bottom rectangles between the corners
    if (h > 2 * radius) {
        fill_rect_fast(ctx, x + radius, y, w - 2 * radius, radius, color);
        fill_rect_fast(ctx, x + radius, y + h - radius, w - 2 * radius, radius, color);
    }
    
    // Draw the left and right rectangles between the corners
    if (w > 2 * radius) {
        fill_rect_fast(ctx, x, y + radius, radius, h - 2 * radius, color);
        fill_rect_fast(ctx, x + w - radius, y + radius, radius, h - 2 * radius, color);
    }
    
    // Fill the four corners with quarter-circle sectors
    // For each corner, we'll approximately fill it using the fill_circle function
    // but only drawing the appropriate quadrant
    
    // To do this more precisely, we'll just fill the areas that the rounded corners cover
    // Draw each corner as a filled quarter circle
    // This would normally require a more complex algorithm, but we'll approximate using
    // filled ellipses and clipping
    
    // Top-left quadrant
    fill_ellipse(ctx, x + radius, y + radius, radius, radius, color);
    
    // Top-right quadrant
    fill_ellipse(ctx, x + w - 1 - radius, y + radius, radius, radius, color);
    
    // Bottom-right quadrant
    fill_ellipse(ctx, x + w - 1 - radius, y + h - 1 - radius, radius, radius, color);
    
    // Bottom-left quadrant
    fill_ellipse(ctx, x + radius, y + h - 1 - radius, radius, radius, color);
    
    // For an exact implementation, we would need to draw each corner pixel by pixel
    // within the constraints of the rounded corner, but this approximation will work
    // well enough for most purposes
    
    // Mark tile as dirty since we modified content
    mark_tile_dirty(ctx);
}