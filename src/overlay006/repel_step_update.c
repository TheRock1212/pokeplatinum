#include "overlay006/repel_step_update.h"

#include <nitro.h>
#include <string.h>

#include "constants/field/script_ranges.h"

#include "field/field_system_decl.h"

#include "savedata.h"
#include "script_manager.h"
#include "special_encounter.h"
#include "system_flags.h"
#include "vars_flags.h"

BOOL Repel_UpdateSteps(SaveData *saveData, FieldSystem *fieldSystem)
{
    u8 *repelSteps = SpecialEncounter_GetRepelSteps(SaveData_GetSpecialEncounters(saveData));

    if (SystemFlag_CheckInfiniteRepel(SaveData_GetVarsFlags(saveData))) {
        *repelSteps = INFINITE_REPEL_STEPS;
        return FALSE;
    }

    if (*repelSteps > 0) {
        (*repelSteps)--;

        if (*repelSteps == 0) {
            ScriptManager_Set(fieldSystem, SCRIPT_ID(COMMON_SCRIPTS, 32), NULL);
            return TRUE;
        }
    }

    return FALSE;
}
