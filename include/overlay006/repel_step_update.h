#ifndef POKEPLATINUM_REPEL_STEP_UPDATE_H
#define POKEPLATINUM_REPEL_STEP_UPDATE_H

#include "field/field_system_decl.h"

#include "savedata.h"

// steps a Repel lasts while the infinite Repel (Select in the overworld) is on; it never runs out
#define INFINITE_REPEL_STEPS 250

BOOL Repel_UpdateSteps(SaveData *saveData, FieldSystem *fieldSystem);

#endif // POKEPLATINUM_REPEL_STEP_UPDATE_H
