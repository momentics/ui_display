/**
 * Primitive Drawing Operations Module
 * 
 * Architected by @momentics, (c) 2025 @momentics, momentics@gmail.com
 * 
 * This module implements efficient drawing primitives optimized for embedded systems.
 * It provides implementations for drawing pixels, lines, rectangles and bitmaps with
 * focus on performance and minimal memory usage. The algorithms are designed to
 * work well with the tile-based rendering used in the NanoVNA display system.
 * 
 * All operations include bounds checking to prevent buffer overflows and support
 * clipping to the rendering context boundaries. The implementations are optimized
 * for the specific pixel formats and resolutions used in the NanoVNA.
 */

#ifndef _PRIMITIVE_OPS_H_
#define _PRIMITIVE_OPS_H_

#include <stdint.h>
#include <stdbool.h>
#include "render_context.h"

/**
 * Draws a single pixel at the specified location within the rendering context.
 * Includes bounds checking to prevent buffer overflows. The coordinates are
 * relative to the context origin.
 * 
 * @param ctx Pointer to the render context
 * @param x X-coordinate of the pixel (relative to context)
 * @param y Y-coordinate of the pixel (relative to context)
 */
void draw_pixel(RenderContext *ctx, uint16_t x, uint16_t y);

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
void draw_line(RenderContext *ctx, int16_t x0, int16_t y0, int16_t x1, int16_t y1, pixel_t color);

/**
 * Draws the outline of a rectangle with the current foreground color.
 * Coordinates are relative to the context origin.
 * 
 * @param ctx Pointer to the render context
 * @param x X-coordinate of top-left corner
 * @param y Y-coordinate of top-left corner
 * @param w Rectangle width
 * @param h Rectangle height
 * @param color Pixel color to draw with
 */
void draw_rect(RenderContext *ctx, uint16_t x, uint16_t y, uint16_t w, uint16_t h, pixel_t color);

/**
 * Fills a rectangular area with the specified color.
 * This operation is optimized for speed by using word-sized memory operations
 * when possible.
 * 
 * @param ctx Pointer to the render context
 * @param x X-coordinate of top-left corner
 * @param y Y-coordinate of top-left corner
 * @param w Rectangle width
 * @param h Rectangle height
 * @param color Pixel color to fill with
 */
void fill_rect(RenderContext *ctx, uint16_t x, uint16_t y, uint16_t w, uint16_t h, pixel_t color);

/**
 * Blits a bitmap to the current context with the specified color.
 * The bitmap is stored in 1-bit-per-pixel format, with 8 pixels per byte.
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
                 const uint8_t *bitmap, pixel_t color);

/**
 * Draws a single pixel at the specified location with smart clipping.
 * Uses the context's clipping bounds for more efficient culling.
 * 
 * @param ctx Pointer to the render context
 * @param x X-coordinate of the pixel (relative to context)
 * @param y Y-coordinate of the pixel (relative to context)
 * @param color Pixel color to draw
 */
void draw_pixel_clipped(RenderContext *ctx, int16_t x, int16_t y, pixel_t color);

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
void draw_line_clipped(RenderContext *ctx, int16_t x0, int16_t y0, int16_t x1, int16_t y1, pixel_t color);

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
void draw_rect_clipped(RenderContext *ctx, int16_t x, int16_t y, int16_t w, int16_t h, pixel_t color);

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
void fill_rect_clipped(RenderContext *ctx, int16_t x, int16_t y, int16_t w, int16_t h, pixel_t color);

/**
 * Blits a bitmap to the current context with advanced clipping.
 * Optimized for bitmaps that may extend beyond context boundaries.
 * 
 * @param ctx Pointer to the render context
 * @param x X-coordinate to draw at (relative to context)
 * @param y Y-coordinate to draw at (relative to context)
 * @param w Width of the bitmap in pixels
 * @param h Height of the bitmap in pixels
 * @param bitmap Pointer to the bitmap data
 * @param color Pixel color to draw with
 */
void blit_bitmap_clipped(RenderContext *ctx, int16_t x, int16_t y, uint16_t w, uint16_t h,
                         const uint8_t *bitmap, pixel_t color);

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
                          int16_t min_x, int16_t min_y, int16_t max_x, int16_t max_y);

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
void draw_line_antialias(RenderContext *ctx, int16_t x0, int16_t y0, int16_t x1, int16_t y1, pixel_t color);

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
void draw_line_fixed_point(RenderContext *ctx, int16_t x0, int16_t y0, int16_t x1, int16_t y1, pixel_t color);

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
                       const uint8_t *bitmap, pixel_t fg_color, pixel_t bg_color);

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
                        int32_t scale_x, int32_t scale_y, const uint8_t *bitmap, pixel_t color);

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
                         uint16_t angle, const uint8_t *bitmap, pixel_t color);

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
                         const uint8_t *src_bitmap, uint8_t src_format, pixel_t dst_color);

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
void draw_circle(RenderContext *ctx, int16_t center_x, int16_t center_y, uint16_t radius, pixel_t color);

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
                  uint16_t radius_x, uint16_t radius_y, pixel_t color);

/**
 * Draws a filled circle using the midpoint circle algorithm.
 * 
 * @param ctx Pointer to the render context
 * @param center_x X-coordinate of the circle center
 * @param center_y Y-coordinate of the circle center
 * @param radius Radius of the circle in pixels
 * @param color Pixel color to draw with
 */
void fill_circle(RenderContext *ctx, int16_t center_x, int16_t center_y, uint16_t radius, pixel_t color);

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
                  uint16_t radius_x, uint16_t radius_y, pixel_t color);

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
              uint16_t start_angle, uint16_t end_angle, pixel_t color);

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
              uint16_t start_angle, uint16_t end_angle, pixel_t color);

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
void draw_rect_fast(RenderContext *ctx, uint16_t x, uint16_t y, uint16_t w, uint16_t h, pixel_t color);

/**
 * Draws a fast filled rectangle using optimized algorithm.
 * This version is optimized for speed by directly accessing the buffer
 * and using memory operations where possible.
 * 
 * @param ctx Pointer to the render context
 * @param x X-coordinate of top-left corner
 * @param y Y-coordinate of top-left corner
 * @param w Rectangle width
 * @param h Rectangle height
 * @param color Pixel color to fill with
 */
void fill_rect_fast(RenderContext *ctx, uint16_t x, uint16_t y, uint16_t w, uint16_t h, pixel_t color);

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
                       uint16_t radius, pixel_t color);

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
                       uint16_t radius, pixel_t color);

#endif // _PRIMITIVE_OPS_H_