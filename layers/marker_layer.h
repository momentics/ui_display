/**
 * Marker Layer Module
 * 
 * Architected by @momentics, (c) 2025 @momentics, momentics@gmail.com
 * 
 * This module handles rendering of markers and annotations in the NanoVNA display system.
 * It provides optimized algorithms for displaying marker indicators, numerical values,
 * and reference lines. The implementation efficiently handles rendering of multiple
 * markers simultaneously with support for different visual styles and colors.
 * 
 * The module implements algorithms optimized for the tile-based rendering system used
 * in the display, minimizing computation by only processing markers that
 * intersect with the current tile. This approach significantly reduces CPU load
 * during frequent updates of small screen regions.
 */

#ifndef _MARKER_LAYER_H_
#define _MARKER_LAYER_H_

#include <stdint.h>
#include <stdbool.h>
#include "render_context.h"

// Marker types supported by the system
typedef enum {
    MRK_DEFAULT = 0,       // Default marker with numerical indicator
    MRK_REFERENCE,         // Reference marker (often displayed differently)
    MRK_DELTA,             // Delta marker showing difference from another marker
    MRK_TRACKING,          // Tracking marker that follows trace peaks
    MRK_BLANK              // Disabled/invisible marker
} MarkerType;

// Structure to hold marker rendering configuration
typedef struct {
    bool enabled;              // Whether this marker is enabled
    MarkerType type;           // Type of marker
    uint8_t number;            // Marker number (1-9 typically)
    uint16_t x_position;       // X coordinate in display pixels
    uint16_t y_position;       // Y coordinate in display pixels
    float value;               // Measured value at marker position
    float frequency;           // Frequency at marker position
    pixel_t color;             // Color to use for this marker
    bool show_value;           // Whether to show the measured value
    bool show_ref_line;        // Whether to show reference line (vertical)
    bool show_info_box;        // Whether to show info box with details
    uint8_t trace_index;       // Which trace this marker is associated with
} MarkerConfig;

// Maximum number of simultaneous markers that can be rendered
#define MARKERS_MAX 9

// Maximum number of stored markers that can be displayed
#define STORED_MARKERS 16

// Structure to hold marker info box properties
typedef struct {
    uint16_t x;                // X position of info box
    uint16_t y;                // Y position of info box
    uint16_t width;            // Width of info box
    uint16_t height;           // Height of info box
    bool visible;              // Whether info box is visible
    pixel_t bg_color;          // Background color of info box
    pixel_t border_color;      // Border color of info box
} MarkerInfoBox;

/**
 * Renders all enabled markers to the provided render context.
 * Only renders the portions of markers that intersect with the context area,
 * optimizing performance by avoiding processing of off-screen data.
 * 
 * @param ctx Render context to draw to
 * @param markers Array of marker configurations
 * @param marker_count Number of markers in the array
 */
void render_markers_layer(RenderContext *ctx, const MarkerConfig *markers, uint8_t marker_count);

/**
 * Renders a single marker to the provided context.
 * Optimized to only process marker elements that intersect with the current context,
 * significantly reducing computational overhead.
 * 
 * @param ctx Render context to draw to
 * @param marker_config Configuration for the marker to render
 */
void render_single_marker(RenderContext *ctx, const MarkerConfig *marker_config);

/**
 * Calculates whether a marker is visible within the current context.
 * This optimization reduces computation by only processing markers that might
 * be visible in the current tile.
 * 
 * @param ctx Render context representing the tile area
 * @param marker_config Configuration for the marker
 * @return true if the marker could be visible in this context, false otherwise
 */
bool is_marker_visible_in_context(const RenderContext *ctx, const MarkerConfig *marker_config);

/**
 * Renders a default marker (numbered indicator) to the context.
 * Draws a triangular indicator with numeric label.
 * 
 * @param ctx Render context to draw to
 * @param marker_config Configuration for the marker
 * @param marker_num The marker number to display
 */
void render_default_marker(RenderContext *ctx, const MarkerConfig *marker_config, uint8_t marker_num);

/**
 * Renders a reference marker to the context.
 * Draws reference marker with special visual indication.
 * 
 * @param ctx Render context to draw to
 * @param marker_config Configuration for the reference marker
 */
void render_reference_marker(RenderContext *ctx, const MarkerConfig *marker_config);

/**
 * Renders a delta marker to the context.
 * Draws delta marker showing difference from another marker.
 * 
 * @param ctx Render context to draw to
 * @param marker_config Configuration for the delta marker
 */
void render_delta_marker(RenderContext *ctx, const MarkerConfig *marker_config);

/**
 * Renders a tracking marker to the context.
 * Draws tracking marker that follows trace peaks or other features.
 * 
 * @param ctx Render context to draw to
 * @param marker_config Configuration for the tracking marker
 */
void render_tracking_marker(RenderContext *ctx, const MarkerConfig *marker_config);

/**
 * Renders a reference line for the marker (typically vertical line from marker to axis).
 * 
 * @param ctx Render context to draw to
 * @param marker_config Configuration for the marker
 * @param line_color Color to use for the reference line
 */
void render_marker_reference_line(RenderContext *ctx, const MarkerConfig *marker_config, pixel_t line_color);

/**
 * Renders an info box with marker details.
 * Shows measured value, frequency, and other relevant information.
 * 
 * @param ctx Render context to draw to
 * @param marker_config Configuration for the marker
 * @param box Configuration for the info box
 */
void render_marker_info_box(RenderContext *ctx, const MarkerConfig *marker_config, const MarkerInfoBox *box);

/**
 * Calculates the position for a marker info box to avoid overlapping with other elements.
 * 
 * @param ctx Render context 
 * @param marker_config Configuration for the marker
 * @param[out] box Output structure with calculated info box position
 * @return true if position could be calculated, false otherwise
 */
bool calculate_marker_info_box_position(const RenderContext *ctx, const MarkerConfig *marker_config, MarkerInfoBox *box);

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
                                         uint8_t marker_num, float scale_factor, uint16_t rotation);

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
                                           float scale_factor, uint16_t rotation);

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
                                       float scale_factor, uint16_t rotation);

/**
 * Renders a scaled and rotated tracking marker to the context.
 * Draws tracking marker with scaling and rotation support.
 * 
 * @param ctx Render context to draw to
 * @param marker_config Configuration for the tracking marker
 * @param scale_factor Scaling factor (1.0 = normal size)
 * @param rotation Rotation angle in degrees (0-359)
 */
void render_tracking_marker_scaled_rotated(RenderContext *ctx, const MarkerConfig *marker_config, 
                                          float scale_factor, uint16_t rotation);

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
                                                pixel_t line_color, float scale_factor, uint16_t rotation);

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
                                           const MarkerInfoBox *box, float scale_factor, uint16_t rotation);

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
                               float scale_factor, uint16_t rotation);

#endif // _MARKER_LAYER_H_