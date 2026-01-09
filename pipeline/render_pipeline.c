/**
 * Render Pipeline Implementation
 * 
 * Architected by @momentics, (c) 2025 @momentics, momentics@gmail.com
 * 
 * This module implements the multi-stage rendering pipeline for the NanoVNA display system.
 * The pipeline provides a structured way to execute different rendering phases in sequence,
 * with each stage responsible for a specific aspect of the display. This modular approach
 * enables:
 * 
 * 1. Conditional rendering - stages can be skipped based on system state
 * 2. Optimized execution - stages can be reordered for performance
 * 3. Modular design - each stage is isolated with clear inputs/outputs
 * 4. Easy extension - new stages can be added without disrupting existing functionality
 * 
 * The implementation is optimized for embedded systems with limited resources,
 * using static allocation where possible and minimizing memory overhead.
 */

#include <stdlib.h>
#include <string.h>
#include "render_pipeline.h"
#include "primitive_ops.h"
#include "trace_layer.h"
#include "grid_layer.h"
#include "marker_layer.h"

/**
 * Creates and initializes a new rendering pipeline with default stages.
 * The pipeline is initialized with common rendering stages in a typical order:
 * setup -> background -> grid -> traces -> markers -> UI overlays -> post-process -> finish
 * 
 * @return Pointer to new RenderPipeline instance, or NULL on failure
 */
RenderPipeline *create_render_pipeline(void) {
    RenderPipeline *pipeline = (RenderPipeline*)malloc(sizeof(RenderPipeline));
    if (pipeline == NULL) {
        return NULL;
    }
    
    // Initialize pipeline structure to defaults
    memset(pipeline, 0, sizeof(RenderPipeline));
    pipeline->initialized = true;
    pipeline->active_stage_count = 0;
    pipeline->current_stage_index = 0;
    
    // Add default stages in a logical order
    // Stage 1: Setup - Initialize context and clear background
    add_stage_to_pipeline(pipeline, RENDER_STAGE_SETUP, 
                         render_stage_setup_execute, 
                         render_stage_always_condition,
                         "Setup", NULL);
    
    // Stage 2: Background - Render background elements
    add_stage_to_pipeline(pipeline, RENDER_STAGE_BACKGROUND, 
                         render_stage_background_execute, 
                         render_stage_always_condition,
                         "Background", NULL);
    
    // Stage 3: Grid - Render grid lines and scales
    add_stage_to_pipeline(pipeline, RENDER_STAGE_GRID, 
                         render_stage_grid_execute, 
                         render_stage_grid_enabled_condition,
                         "Grid", NULL);
    
    // Stage 4: Traces - Render measurement traces
    add_stage_to_pipeline(pipeline, RENDER_STAGE_TRACES, 
                         render_stage_traces_execute, 
                         render_stage_traces_enabled_condition,
                         "Traces", NULL);
    
    // Stage 5: Markers - Render marker indicators and annotations
    add_stage_to_pipeline(pipeline, RENDER_STAGE_MARKERS, 
                         render_stage_markers_execute, 
                         render_stage_markers_enabled_condition,
                         "Markers", NULL);
    
    // Stage 6: UI Overlays - Render UI controls and annotations
    add_stage_to_pipeline(pipeline, RENDER_STAGE_UI_OVERLAYS, 
                         render_stage_ui_overlays_execute, 
                         render_stage_always_condition,
                         "UI Overlays", NULL);
    
    // Stage 7: Post-process - Apply final effects (not needed in simple implementations)
    add_stage_to_pipeline(pipeline, RENDER_STAGE_POST_PROCESS, 
                         render_stage_post_process_execute, 
                         render_stage_never_condition,  // Disabled by default
                         "Post-Process", NULL);
    
    // Stage 8: Finish - Finalize rendering operations
    add_stage_to_pipeline(pipeline, RENDER_STAGE_FINISH, 
                         render_stage_finish_execute, 
                         render_stage_always_condition,
                         "Finish", NULL);
    
    return pipeline;
}

/**
 * Destroys and cleans up resources associated with a rendering pipeline.
 * 
 * @param pipeline Pointer to pipeline to destroy (may be NULL)
 */
void destroy_render_pipeline(RenderPipeline *pipeline) {
    if (pipeline == NULL) {
        return;
    }
    
    // Clean up any per-stage private data
    for (uint8_t i = 0; i < pipeline->active_stage_count && i < RENDER_STAGE_COUNT; i++) {
        if (pipeline->stages[i].private_data != NULL) {
            free(pipeline->stages[i].private_data);
            pipeline->stages[i].private_data = NULL;
        }
    }
    
    // Free pipeline data if it was allocated
    if (pipeline->pipeline_data != NULL) {
        free(pipeline->pipeline_data);
        pipeline->pipeline_data = NULL;
    }
    
    // Free the pipeline structure itself
    free(pipeline);
}

/**
 * Resets the pipeline to its initial state without deallocating memory.
 * This is useful for reusing the same pipeline structure for multiple render operations.
 * 
 * @param pipeline Pointer to pipeline to reset
 */
void reset_render_pipeline(RenderPipeline *pipeline) {
    if (pipeline != NULL) {
        pipeline->current_stage_index = 0;
        
        // Reset each stage's internal state if needed
        for (uint8_t i = 0; i < pipeline->active_stage_count && i < RENDER_STAGE_COUNT; i++) {
            // For now, we don't have per-stage reset logic, but we could add it here
        }
    }
}

/**
 * Adds a stage to the rendering pipeline with the specified parameters.
 * 
 * @param pipeline Pipeline to add stage to
 * @param type Type of the stage to add
 * @param execute_fn Function to execute when this stage runs
 * @param condition_fn Function to determine if stage should execute (may be NULL for always-run)
 * @param name Name for the stage (for debugging)
 * @param private_data Private data for the stage (may be NULL)
 * @return true on success, false on failure
 */
bool add_stage_to_pipeline(RenderPipeline *pipeline, RenderStageType type,
                          RenderStageExecuteFn execute_fn, 
                          RenderStageConditionFn condition_fn,
                          const char *name, void *private_data) {
    if (pipeline == NULL || execute_fn == NULL || pipeline->active_stage_count >= RENDER_STAGE_COUNT) {
        return false;
    }
    
    // Get reference to the next available stage slot
    RenderStage *stage = &pipeline->stages[pipeline->active_stage_count];
    
    // Initialize stage properties
    stage->type = type;
    stage->execute = execute_fn;
    stage->condition = condition_fn ? condition_fn : render_stage_always_condition;
    stage->private_data = private_data;
    stage->enabled = true;  // Stage is enabled by default
    stage->name = name;
    
    // Increment active stage count
    pipeline->active_stage_count++;
    
    return true;
}

/**
 * Executes all enabled stages in the pipeline for the given context.
 * Stages are executed in sequence, with conditional execution based on each stage's
 * condition function. This allows for adaptive rendering that skips stages when
 * not necessary, improving performance.
 * 
 * @param pipeline Pipeline to execute
 * @param ctx Render context to use for all stages
 * @return true on success, false on failure
 */
bool execute_render_pipeline(RenderPipeline *pipeline, RenderContext *ctx) {
    if (pipeline == NULL || ctx == NULL || !pipeline->initialized) {
        return false;
    }
    
    // Execute each active stage in sequence
    for (uint8_t i = 0; i < pipeline->active_stage_count; i++) {
        RenderStage *stage = &pipeline->stages[i];
        pipeline->current_stage_index = i;
        
        // Check if stage is enabled and condition function passes
        if (stage->enabled && stage->condition(pipeline)) {
            // Execute the stage
            stage->execute(pipeline, ctx);
        }
    }
    
    return true;
}

/**
 * Default stage condition function that always returns true.
 * Used for stages that should always execute.
 * 
 * @param pipeline Pointer to the pipeline (unused)
 * @return true
 */
bool render_stage_always_condition(const RenderPipeline *pipeline) {
    (void)pipeline;  // Suppress unused parameter warning
    return true;
}

/**
 * Default stage condition function that always returns false.
 * Used for stages that should never execute.
 * 
 * @param pipeline Pointer to the pipeline (unused)
 * @return false
 */
bool render_stage_never_condition(const RenderPipeline *pipeline) {
    (void)pipeline;  // Suppress unused parameter warning
    return false;
}

/**
 * Condition function that checks if grid rendering should be performed.
 * In a real implementation, this would check system settings or state.
 * 
 * @param pipeline Pointer to the pipeline
 * @return true if grid rendering is enabled, false otherwise
 */
bool render_stage_grid_enabled_condition(const RenderPipeline *pipeline) {
    (void)pipeline;  // Suppress unused parameter warning
    // In a real implementation, this would check if grid display is enabled
    // For now, we return true to always render grid
    return true;
}

/**
 * Condition function that checks if trace rendering should be performed.
 * In a real implementation, this would check if any traces are enabled.
 * 
 * @param pipeline Pointer to the pipeline
 * @return true if trace rendering is enabled, false otherwise
 */
bool render_stage_traces_enabled_condition(const RenderPipeline *pipeline) {
    (void)pipeline;  // Suppress unused parameter warning
    // In a real implementation, this would check if any traces are enabled
    // For now, we return true to always render traces
    return true;
}

/**
 * Condition function that checks if marker rendering should be performed.
 * In a real implementation, this would check if any markers are active.
 * 
 * @param pipeline Pointer to the pipeline
 * @return true if marker rendering is enabled, false otherwise
 */
bool render_stage_markers_enabled_condition(const RenderPipeline *pipeline) {
    (void)pipeline;  // Suppress unused parameter warning
    // In a real implementation, this would check if any markers are enabled
    // For now, we return true to always render markers
    return true;
}

/**
 * Execute function for the setup stage.
 * Initializes the rendering context and prepares for subsequent stages.
 * 
 * @param pipeline Pointer to the pipeline being executed
 * @param ctx Render context to set up
 */
void render_stage_setup_execute(RenderPipeline *pipeline, RenderContext *ctx) {
    (void)pipeline;  // Suppress unused parameter warning
    
    // Clear the rendering area to the background color
    cell_clear(ctx, GET_PALTETTE_COLOR(LCD_BG_COLOR));
}

/**
 * Execute function for the background stage.
 * Renders static background elements that don't change frequently.
 * 
 * @param pipeline Pointer to the pipeline being executed
 * @param ctx Render context to draw to
 */
void render_stage_background_execute(RenderPipeline *pipeline, RenderContext *ctx) {
    (void)pipeline;  // Suppress unused parameter warning
    (void)ctx;       // Suppress unused parameter warning
    // For now, this stage is a placeholder - in a real implementation it might
    // draw background gradients, logos, or other static elements
}

/**
 * Execute function for the grid stage.
 * Renders grid lines and scale markings based on current settings.
 * 
 * @param pipeline Pointer to the pipeline being executed
 * @param ctx Render context to draw to
 */
void render_stage_grid_execute(RenderPipeline *pipeline, RenderContext *ctx) {
    (void)pipeline;  // Suppress unused parameter warning
    
    // Determine which types of grid need to be drawn
    bool smith_impedance = false;
    uint32_t trace_mask = gather_trace_mask(&smith_impedance);
    pixel_t grid_color = GET_PALTETTE_COLOR(LCD_GRID_COLOR);
    
    // Render appropriate grid type based on active traces
    if (trace_mask & RECTANGULAR_GRID_MASK) {
        render_rectangular_grid_layer(ctx, grid_color);
    }
    if (trace_mask & ROUND_GRID_MASK) {
        render_round_grid_layer(ctx, grid_color, trace_mask, smith_impedance);
    }
}

/**
 * Execute function for the traces stage.
 * Renders all enabled measurement traces based on their configurations.
 * 
 * @param pipeline Pointer to the pipeline being executed
 * @param ctx Render context to draw to
 */
void render_stage_traces_execute(RenderPipeline *pipeline, RenderContext *ctx) {
    (void)pipeline;  // Suppress unused parameter warning
    
    // Render all active traces to the context
    render_traces_layer(ctx, trace_configs, active_trace_count);
}

/**
 * Execute function for the markers stage.
 * Renders marker indicators and associated information.
 * 
 * @param pipeline Pointer to the pipeline being executed
 * @param ctx Render context to draw to
 */
void render_stage_markers_execute(RenderPipeline *pipeline, RenderContext *ctx) {
    (void)pipeline;  // Suppress unused parameter warning
    
    // Render all active markers to the context
    render_markers_layer(ctx, marker_configs, active_marker_count);
}

/**
 * Execute function for the UI overlays stage.
 * Renders user interface elements like menus, status text, and controls.
 * 
 * @param pipeline Pointer to the pipeline being executed
 * @param ctx Render context to draw to
 */
void render_stage_ui_overlays_execute(RenderPipeline *pipeline, RenderContext *ctx) {
    (void)pipeline;  // Suppress unused parameter warning
    
    // Render UI overlays such as marker info, frequencies, etc.
    render_overlays(ctx);
}

/**
 * Execute function for the post-process stage.
 * Applies final effects like shadows, highlights, or anti-aliasing.
 * 
 * @param pipeline Pointer to the pipeline being executed
 * @param ctx Render context to draw to
 */
void render_stage_post_process_execute(RenderPipeline *pipeline, RenderContext *ctx) {
    (void)pipeline;  // Suppress unused parameter warning
    (void)ctx;       // Suppress unused parameter warning
    // For embedded systems, this stage may be minimal or unused
    // This could include effects like slight smoothing or contrast enhancement
}

/**
 * Execute function for the finish stage.
 * Performs finalization tasks and cleanup for the rendering operation.
 * 
 * @param pipeline Pointer to the pipeline being executed
 * @param ctx Render context that was rendered to
 */
void render_stage_finish_execute(RenderPipeline *pipeline, RenderContext *ctx) {
    (void)pipeline;  // Suppress unused parameter warning
    (void)ctx;       // Suppress unused parameter warning
    // Finalize rendering operations - in tile-based rendering this might
    // involve signaling the display subsystem that the tile is ready
}