#include "level_cap.h"

#include <nitro.h>

#include "constants/pokemon.h"
#include "generated/badges.h"
#include "generated/trainers.h"

#include "save_player.h"
#include "savedata.h"
#include "system_flags.h"
#include "trainer_info.h"
#include "vars_flags.h"

#define LEVEL_CAP_CHAMPION MAX_BADGES
#define LEVEL_CAP_ENTRIES  (MAX_BADGES + 1)

// One entry per badge (BADGE_ID_COAL ... BADGE_ID_BEACON), then the Champion. The tag "LVLCAP" and numEntries let
// tools (e.g. the randomizer) find the table: they rewrite level[] with the ace of each trainer after changing them.
// volatile, so that the compiler never folds the levels into the code.
struct LevelCapTable {
    char tag[6]; // no terminator: numEntries follows
    u8 numEntries;
    u8 padding;
    u16 trainer[LEVEL_CAP_ENTRIES];
    u8 level[LEVEL_CAP_ENTRIES];
};

const volatile struct LevelCapTable sLevelCapTable = {
    .tag = { 'L', 'V', 'L', 'C', 'A', 'P' },
    .numEntries = LEVEL_CAP_ENTRIES,
    .trainer = {
        [BADGE_ID_COAL] = TRAINER_LEADER_ROARK,
        [BADGE_ID_FOREST] = TRAINER_LEADER_GARDENIA,
        [BADGE_ID_COBBLE] = TRAINER_LEADER_MAYLENE,
        [BADGE_ID_FEN] = TRAINER_LEADER_WAKE,
        [BADGE_ID_RELIC] = TRAINER_LEADER_FANTINA,
        [BADGE_ID_MINE] = TRAINER_LEADER_BYRON,
        [BADGE_ID_ICICLE] = TRAINER_LEADER_CANDICE,
        [BADGE_ID_BEACON] = TRAINER_LEADER_VOLKNER,
        [LEVEL_CAP_CHAMPION] = TRAINER_CHAMPION_CYNTHIA,
    },
    .level = {
        [BADGE_ID_COAL] = 14,
        [BADGE_ID_FOREST] = 22,
        [BADGE_ID_COBBLE] = 32,
        [BADGE_ID_FEN] = 37,
        [BADGE_ID_RELIC] = 26,
        [BADGE_ID_MINE] = 41,
        [BADGE_ID_ICICLE] = 44,
        [BADGE_ID_BEACON] = 50,
        [LEVEL_CAP_CHAMPION] = 62,
    },
};

u32 LevelCap_Get(void)
{
    SaveData *saveData = SaveData_Ptr();

    if (SystemFlag_CheckGameCompleted(SaveData_GetVarsFlags(saveData))) {
        return MAX_POKEMON_LEVEL;
    }

    TrainerInfo *trainerInfo = SaveData_GetTrainerInfo(saveData);
    u32 cap = 0;

    for (int badge = 0; badge < MAX_BADGES; badge++) {
        if (!TrainerInfo_HasBadge(trainerInfo, badge)) {
            u32 level = sLevelCapTable.level[badge];

            if (cap == 0 || level < cap) {
                cap = level;
            }
        }
    }

    if (cap == 0) {
        cap = sLevelCapTable.level[LEVEL_CAP_CHAMPION];
    }

    if (cap == 0 || cap > MAX_POKEMON_LEVEL) {
        cap = MAX_POKEMON_LEVEL;
    }

    return cap;
}
