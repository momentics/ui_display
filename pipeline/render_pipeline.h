/**
 * Render Pipeline Module
 * 
 * Architected by @momentics, (c) 2025 @momentics, momentics@gmail.com
 * 
 * This module implements a multi-stage rendering pipeline for the NanoVNA display system.
 * The pipeline approach allows for efficient processing of different rendering tasks
 * in a structured manner, with support for conditional execution of stages based on
 * system state. This design reduces coupling between different rendering components
 * while enabling optimizations such as batched operations and early stage termination.
 * 
 * The pipeline is designed to work efficiently with the tile-based rendering system,
 * allowing different stages to process tiles in different orders or to skip tiles
 * that don't require certain updates. The modular design also makes it easier to
 * add or remove rendering features without affecting other parts of the system.
 */

#ifndef _RENDER_PIPELINE_H_
#define _RENDER_PIPELINE_H_

#include <stdint.h>
#include <stdbool.h>
#include "render_context.h"

// Enumerate the available rendering stages
typedef enum {
    RENDER_STAGE_SETUP = 0,      // Initialization and context setup
    RENDER_STAGE_BACKGROUND,     // Background rendering (grid background)
    RENDER_STAGE_GRID,           // Grid line rendering
    RENDER_STAGE_TRACES,         // Trace/plot rendering
    RENDER_STAGE_MARKERS,        // Marker and annotation rendering
    RENDER_STAGE_UI_OVERLAYS,    // UI elements, text, buttons
    RENDER_STAGE_POST_PROCESS,   // Post-processing effects (shadows, highlights)
    RENDER_STAGE_FINISH,         // Finalization and cleanup
    RENDER_STAGE_COUNT           // Total number of available stages
} RenderStageType;

// Function pointer types for pipeline operations
typedef struct RenderPipeline RenderPipeline;  // Forward declaration

/**
 * Function type for executing a render stage.
 * The stage receives the pipeline and context, and performs its specific rendering tasks.
 * 
 * @param pipeline Pointer to the pipeline being executed
 * @param ctx Render context to draw to
 */
typedef void (*RenderStageExecuteFn)(RenderPipeline *pipeline, RenderContext *ctx);

/**
 * Function type for determining whether a stage should execute.
 * Returns true if the stage should run given the current pipeline state.
 * 
 * @param pipeline Pointer to the pipeline
 * @return true if stage should execute, false otherwise
 */
typedef bool (*RenderStageConditionFn)(const RenderPipeline *pipeline);

// Structure defining a single stage in the rendering pipeline
typedef struct {
    RenderStageType type;                // Type identifier for this stage
    RenderStageExecuteFn execute;         // Function to execute this stage
    RenderStageConditionFn condition;     // Function to determine if stage should run
    void *private_data;                  // Stage-specific private data
    bool enabled;                        // Whether this stage is currently enabled
    const char *name;                    // Name for debugging purposes
} RenderStage;

// Main pipeline structure
struct RenderPipeline {
    RenderStage stages[RENDER_STAGE_COUNT];  // Array of stages in execution order
    uint8_t active_stage_count;             // Number of stages that will execute
    uint8_t current_stage_index;            // Index of currently executing stage
    void *pipeline_data;                   // Pipeline-wide private data
    bool initialized;                      // Whether the pipeline has been initialized
};

/**
 * Creates and initializes a new rendering pipeline.
 * 
 * @return Pointer to new RenderPipeline instance, or NULL on failure
 */
RenderPipeline *create_render_pipeline(void);

/**
 * Destroys and frees resources associated with a rendering pipeline.
 * 
 * @param pipeline Pointer to pipeline to destroy
 */
void destroy_render_pipeline(RenderPipeline *pipeline);

/**
 * Resets the pipeline to its initial state without deallocating memory.
 * 
 * @param pipeline Pointer to pipeline to reset
 */
void reset_render_pipeline(RenderPipeline *pipeline);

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
                          const char *name, void *private_data);

/**
 * Executes all enabled stages in the pipeline for the given context.
 * Stages will be executed in the order they were added to the pipeline,
 * with condition functions checked before execution of each stage.
 * 
 * @param pipeline Pipeline to execute
 * @param ctx Render context to use for all stages
 * @return true on success, false on failure
 */
bool execute_render_pipeline(RenderPipeline *pipeline, RenderContext *ctx);

/**
 * Default condition functions for common rendering scenarios
 */
bool render_stage_always_condition(const RenderPipeline *pipeline);     // Always returns true
bool render_stage_never_condition(const RenderPipeline *pipeline);      // Always returns false
bool render_stage_grid_enabled_condition(const RenderPipeline *pipeline);  // Check if grid is enabled
bool render_stage_traces_enabled_condition(const RenderPipeline *pipeline);  // Check if traces are enabled
bool render_stage_markers_enabled_condition(const RenderPipeline *pipeline);  // Check if markers are enabled

/**
 * Execute functions for standard rendering stages
 */
void render_stage_setup_execute(RenderPipeline *pipeline, RenderContext *ctx);
void render_stage_background_execute(RenderPipeline *pipeline, RenderContext *ctx);
void render_stage_grid_execute(RenderPipeline *pipeline, RenderContext *ctx);
void render_stage_traces_execute(RenderPipeline *pipeline, RenderContext *ctx);
void render_stage_markers_execute(RenderPipeline *pipeline, RenderContext *ctx);
void render_stage_ui_overlays_execute(RenderPipeline *pipeline, RenderContext *ctx);
void render_stage_post_process_execute(RenderPipeline *pipeline, RenderContext *ctx);
void render_stage_finish_execute(RenderPipeline *pipeline, RenderContext *ctx);

#endif // _RENDER_PIPELINE_H_