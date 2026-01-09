/**
 * Grid Layer Module
 * 
 * Architected by @momentics, (c) 2025 @momentics, momentics@gmail.com
 * 
 * This module handles rendering of grid lines and scales in the NanoVNA display system.
 * It provides optimized algorithms for drawing various types of grids including linear,
 * logarithmic, Smith chart, and polar coordinate systems. The implementation efficiently
 * handles rendering of multiple grid types simultaneously with support for different
 * visual styles and colors.
 * 
 * The module implements algorithms optimized for the tile-based rendering system used
 * in the display, minimizing computation by only processing grid elements that
 * intersect with the current tile. This approach significantly reduces CPU load
 * during frequent updates of small screen regions.
 */

#ifndef _GRID_LAYER_H_
#define _GRID_LAYER_H_

#include <stdint.h>
#include <stdbool.h>
#include "render_context.h"

// Grid types supported by the system
typedef enum {
    GRID_TYPE_RECTANGULAR = 0,    // Rectangular coordinate system (for linear/log magnitude)
    GRID_TYPE_SMITH,              // Smith chart grid
    GRID_TYPE_POLAR,              // Polar coordinate system
    GRID_TYPE_SWR,                // Standing Wave Ratio grid
    GRID_TYPE_CUSTOM              // Custom grid type
} GridType;

// Structure to hold grid rendering configuration
typedef struct {
    bool enabled;                 // Whether this grid is enabled
    GridType type;                // Type of grid to render
    uint16_t major_spacing;       // Spacing for major grid lines in pixels
    uint16_t minor_spacing;       // Spacing for minor grid lines in pixels
    uint8_t divisions;            // Number of minor divisions between major lines
    pixel_t major_color;          // Color for major grid lines
    pixel_t minor_color;          // Color for minor grid lines
    uint8_t line_width;           // Width of grid lines in pixels (1-3 typically)
    bool show_labels;             // Whether to show coordinate labels on grid
    uint8_t label_precision;      // Decimal precision for grid labels
} GridConfig;

// Maximum number of simultaneous grids that can be rendered
#define GRIDS_MAX 2

// Maximum number of stored grid configurations
#define STORED_GRIDS 4

/**
 * Renders all enabled grids to the provided render context.
 * Only renders the portions of grids that intersect with the context area,
 * optimizing performance by avoiding processing of off-screen data.
 * 
 * @param ctx Render context to draw to
 * @param grid_config Array of grid configurations
 * @param grid_count Number of grids in the array
 */
void render_grids_layer(RenderContext *ctx, const GridConfig *grid_config, uint8_t grid_count);

/**
 * Renders a single grid to the provided context.
 * Optimized to only process grid elements that intersect with the current context,
 * significantly reducing computational overhead.
 * 
 * @param ctx Render context to draw to
 * @param grid_config Configuration for the grid to render
 */
void render_single_grid(RenderContext *ctx, const GridConfig *grid_config);

/**
 * Calculates the visibility range of a grid within the current context.
 * This optimization reduces computation by only processing grid elements that might
 * be visible in the current tile, which is especially important for high-resolution displays.
 * 
 * @param ctx Render context representing the tile area
 * @param grid_config Configuration for the grid
 * @param[out] x_start First X coordinate that might be visible
 * @param[out] x_end Last X coordinate that might be visible
 * @param[out] y_start First Y coordinate that might be visible
 * @param[out] y_end Last Y coordinate that might be visible
 * @return true if any part of the grid could be visible in this context, false otherwise
 */
bool calculate_grid_visibility_range(const RenderContext *ctx, const GridConfig *grid_config,
                                     uint16_t *x_start, uint16_t *x_end,
                                     uint16_t *y_start, uint16_t *y_end);

/**
 * Renders a rectangular grid (for linear/log magnitude) to the context.
 * Uses optimized algorithms for efficiently drawing horizontal and vertical grid lines.
 * 
 * @param ctx Render context to draw to
 * @param grid_config Configuration for the rectangular grid
 * @param x_start First X coordinate to render from
 * @param x_end Last X coordinate to render to
 * @param y_start First Y coordinate to render from
 * @param y_end Last Y coordinate to render to
 */
void render_rectangular_grid(RenderContext *ctx, const GridConfig *grid_config,
                             uint16_t x_start, uint16_t x_end,
                             uint16_t y_start, uint16_t y_end);

/**
 * Renders a Smith chart grid to the context.
 * Implements the specific mathematical transformations required for Smith chart impedance plots.
 * 
 * @param ctx Render context to draw to
 * @param grid_config Configuration for the Smith chart grid
 * @param x_start First X coordinate to render from
 * @param x_end Last X coordinate to render to
 * @param y_start First Y coordinate to render from
 * @param y_end Last Y coordinate to render to
 */
void render_smith_grid(RenderContext *ctx, const GridConfig *grid_config,
                       uint16_t x_start, uint16_t x_end,
                       uint16_t y_start, uint16_t y_end);

/**
 * Renders a polar coordinate grid to the context.
 * Implements radial and angular grid lines for polar coordinate systems.
 * 
 * @param ctx Render context to draw to
 * @param grid_config Configuration for the polar grid
 * @param x_start First X coordinate to render from
 * @param x_end Last X coordinate to render to
 * @param y_start First Y coordinate to render from
 * @param y_end Last Y coordinate to render to
 */
void render_polar_grid(RenderContext *ctx, const GridConfig *grid_config,
                       uint16_t x_start, uint16_t x_end,
                       uint16_t y_start, uint16_t y_end);

/**
 * Renders labels for grid coordinates.
 * Draws numerical labels at appropriate grid intersections based on the grid type.
 * 
 * @param ctx Render context to draw to
 * @param grid_config Configuration for the grid
 * @param x_start First X coordinate for label placement
 * @param y_start First Y coordinate for label placement
 * @param x_spacing Spacing between X-axis labels
 * @param y_spacing Spacing between Y-axis labels
 */
void render_grid_labels(RenderContext *ctx, const GridConfig *grid_config,
                        uint16_t x_start, uint16_t y_start,
                        uint16_t x_spacing, uint16_t y_spacing);

/**
 * Renders all enabled anti-aliased grids to the provided render context.
 * Optimizes performance by calculating visibility ranges for each grid
 * and only processing elements that could appear in the current tile.
 * 
 * @param ctx Render context to draw to
 * @param grid_config Array of grid configurations
 * @param grid_count Number of grids in the array
 */
void render_grids_layer_aa(RenderContext *ctx, const GridConfig *grid_config, uint8_t grid_count);

/**
 * Renders a single anti-aliased grid to the provided context.
 * Optimized to only process grid elements that intersect with the current context,
 * significantly reducing computational overhead.
 * 
 * @param ctx Render context to draw to
 * @param grid_config Configuration for the grid to render
 */
void render_single_grid_aa(RenderContext *ctx, const GridConfig *grid_config);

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
                                uint16_t y_start, uint16_t y_end);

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
                          uint16_t y_start, uint16_t y_end);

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
                          uint16_t y_start, uint16_t y_end);

#endif // _GRID_LAYER_H_