#ifndef CUTTING_LOGIC_H
#define CUTTING_LOGIC_H

#include <Arduino.h>

typedef enum {
    STATE_IDLE, STATE_START_RECIPE, STATE_SPIN_UP_BLADE,
    STATE_FEED_THICKNESS, STATE_CUTTING_STROKE, STATE_RETURN_STROKE,
    STATE_INDEX_CONVEYOR, STATE_RECIPE_COMPLETE
} SlicerState;

extern SlicerState current_state;
extern int slices_completed;
extern int total_target_slices;

void initCuttingLogic();
void processSlicingTask();
void startRecipe(int target_slices);

#endif