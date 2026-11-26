#include "battle/battle_controller_player.h"

#include "nitro/types.h"
#include <nitro.h>
#include <string.h>

#include "constants/battle.h"
#include "constants/game_options.h"
#include "constants/heap.h"
#include "constants/items.h"
#include "constants/moves.h"
#include "constants/narc.h"
#include "constants/pokemon.h"
#include "constants/species.h"
#include "generated/abilities.h"
#include "generated/game_records.h"
#include "generated/trainer_classes.h"

#include "struct_decls/battle_system.h"
#include "struct_defs/battler_data.h"
#include "struct_defs/trainer.h"

#include "battle/ai_context.h"
#include "battle/battle_context.h"
#include "battle/battle_controller.h"
#include "battle/battle_display.h"
#include "battle/battle_lib.h"
#include "battle/battle_main.h"
#include "battle/battle_script.h"
#include "battle/battle_system.h"
#include "battle/common.h"
#include "battle/message_defs.h"

#include "bag.h"
#include "communication_system.h"
#include "flags.h"
#include "heap.h"
#include "item.h"
#include "move_table.h"
#include "party.h"
#include "pokemon.h"
#include "screen_fade.h"
#include "sound_playback.h"
#include "trainer_info.h"

#include "res/battle/scripts/sub_seq.naix"
#include "res/text/bank/battle_strings.h"

enum BattleControllerState {
    STATE_PROCESSING = 0,
    STATE_BREAK_OUT,
    STATE_DONE
};

typedef void (*BattleControlFunc)(BattleSystem *, BattleContext *);

static void BattleControllerPlayer_InitBattleMons(BattleSystem *battleSys, BattleContext *battleCtx);
static void BattleControllerPlayer_StartEncounter(BattleSystem *battleSys, BattleContext *battleCtx);
static void BattleControllerPlayer_TrainerMessage(BattleSystem *battleSys, BattleContext *battleCtx);
static void BattleControllerPlayer_ShowBattleMon(BattleSystem *battleSys, BattleContext *battleCtx);
static void BattleControllerPlayer_InitCommandSelection(BattleSystem *battleSys, BattleContext *battleCtx);
static void BattleControllerPlayer_CommandSelectionInput(BattleSystem *battleSys, BattleContext *battleCtx);
static void BattleControllerPlayer_CalcTurnOrder(BattleSystem *battleSys, BattleContext *battleCtx);
static void BattleControllerPlayer_CheckPreMoveActions(BattleSystem *battleSys, BattleContext *battleCtx);
static void BattleControllerPlayer_BranchActions(BattleSystem *battleSys, BattleContext *battleCtx);
static void BattleControllerPlayer_CheckFieldConditions(BattleSystem *battleSys, BattleContext *battleCtx);
static void BattleControllerPlayer_CheckMonConditions(BattleSystem *battleSys, BattleContext *battleCtx);
static void BattleControllerPlayer_CheckSideConditions(BattleSystem *battleSys, BattleContext *battleCtx);
static void BattleControllerPlayer_TurnEnd(BattleSystem *battleSys, BattleContext *battleCtx);
static void BattleControllerPlayer_FightCommand(BattleSystem *battleSys, BattleContext *battleCtx);
static void BattleControllerPlayer_ItemCommand(BattleSystem *battleSys, BattleContext *battleCtx);
static void BattleControllerPlayer_SwitchCommand(BattleSystem *battleSys, BattleContext *battleCtx);
static void BattleControllerPlayer_FleeCommand(BattleSystem *battleSys, BattleContext *battleCtx);
static void BattleControllerPlayer_SafariBallCommand(BattleSystem *battleSys, BattleContext *battleCtx);
static void BattleControllerPlayer_SafariBaitCommand(BattleSystem *battleSys, BattleContext *battleCtx);
static void BattleControllerPlayer_SafariRockCommand(BattleSystem *battleSys, BattleContext *battleCtx);
static void BattleControllerPlayer_SafariFleeCommand(BattleSystem *battleSys, BattleContext *battleCtx);
static void BattleControllerPlayer_ExecScript(BattleSystem *battleSys, BattleContext *battleCtx);
static void BattleControllerPlayer_BeforeMove(BattleSystem *battleSys, BattleContext *battleCtx);
static void BattleControllerPlayer_TryMove(BattleSystem *battleSys, BattleContext *battleCtx);
static void BattleControllerPlayer_PrimaryEffect(BattleSystem *battleSys, BattleContext *battleCtx);
static void BattleControllerPlayer_CheckMoveFailure(BattleSystem *battleSys, BattleContext *battleCtx);
static void BattleControllerPlayer_UseMove(BattleSystem *battleSys, BattleContext *battleCtx);
static void BattleControllerPlayer_UpdateHP(BattleSystem *battleSys, BattleContext *battleCtx);
static void BattleControllerPlayer_AfterMoveMessage(BattleSystem *battleSys, BattleContext *battleCtx);
static void BattleControllerPlayer_LeftoverState29(BattleSystem *battleSys, BattleContext *battleCtx);
static void BattleControllerPlayer_AfterMoveEffects(BattleSystem *battleSys, BattleContext *battleCtx);
static void BattleControllerPlayer_LoopMultiHit(BattleSystem *battleSys, BattleContext *battleCtx);
static void BattleControllerPlayer_LeftoverState32(BattleSystem *battleSys, BattleContext *battleCtx);
static void BattleControllerPlayer_LoopWhileFainted(BattleSystem *battleSys, BattleContext *battleCtx);
static void BattleControllerPlayer_LoopSpreadMoves(BattleSystem *battleSys, BattleContext *battleCtx);
static void BattleControllerPlayer_FaintAfterSelfdestruct(BattleSystem *battleSys, BattleContext *battleCtx);
static void BattleControllerPlayer_TriggerAfterHitEffects(BattleSystem *battleSys, BattleContext *battleCtx);
static void BattleControllerPlayer_LeftoverState37(BattleSystem *battleSys, BattleContext *battleCtx);
static void BattleControllerPlayer_UpdateMoveBuffers(BattleSystem *battleSys, BattleContext *battleCtx);
static void BattleControllerPlayer_MoveEnd(BattleSystem *battleSys, BattleContext *battleCtx);
static void BattleControllerPlayer_CheckAnyFainted(BattleSystem *battleSys, BattleContext *battleCtx);
static void BattleControllerPlayer_HandleResult(BattleSystem *battleSys, BattleContext *battleCtx);
static void BattleControllerPlayer_ScreenWipe(BattleSystem *battleSys, BattleContext *battleCtx);
static void BattleControllerPlayer_EndFight(BattleSystem *battleSys, BattleContext *battleCtx);
static void BattleControllerPlayer_EndWait(BattleSystem *battleSys, BattleContext *battleCtx);

static int BattleControllerPlayer_CheckObedience(BattleSystem *battleSys, BattleContext *battleCtx, int *nextSeq);
static BOOL BattleControllerPlayer_DecrementPP(BattleSystem *battleSys, BattleContext *battleCtx);
static BOOL BattleControllerPlayer_HasNoTarget(BattleSystem *battleSys, BattleContext *battleCtx);
static int BattleControllerPlayer_CheckTypeChart(BattleSystem *battleSys, BattleContext *battleCtx);
static BOOL BattleControllerPlayer_CheckStatusDisruption(BattleSystem *battleSys, BattleContext *battleCtx);
static BOOL BattleControllerPlayer_TriggerImmunityAbilities(BattleSystem *battleSys, BattleContext *battleCtx);
static BOOL BattleControllerPlayer_LoadQuickClawCheck(BattleSystem *battleSys, BattleContext *battleCtx);
static int BattleControllerPlayer_CheckMoveHitAccuracy(BattleSystem *battleSys, BattleContext *battleCtx, int attacker, int defender, int move);
static int BattleControllerPlayer_CheckMoveHitOverrides(BattleSystem *battleSys, BattleContext *battleCtx, int attacker, int defender, int move);
static BOOL BattleControllerPlayer_MoveStolen(BattleSystem *battleSys, BattleContext *battleCtx);
static BOOL BattleControllerPlayer_ReplaceFainted(BattleSystem *battleSys, BattleContext *battleCtx);
static BOOL BattleControllerPlayer_CheckBattleOver(BattleSystem *battleSys, BattleContext *battleCtx);
static BOOL BattleControllerPlayer_MustSelectTarget(BattleSystem *battleSys, BattleContext *battleCtx, u8 battler, u32 battleType, int *range, int moveSlot, u32 *target);
static void BattleControllerPlayer_ClearFlags(BattleSystem *battleSys, BattleContext *battleCtx);
static BOOL BattleControllerPlayer_AnyFainted(BattleContext *battleCtx, int nextCmd, int nextCmdNoFainted, BOOL onlyFaint);
static BOOL BattleControllerPlayer_AnyExpPayout(BattleContext *battleCtx, int nextCmd, int nextCmdNoExp);
static void BattleControllerPlayer_UpdateFlagsWhenHit(BattleSystem *battleSys, BattleContext *battleCtx);
static BOOL BattleControllerPlayer_TriggerAfterMoveHitEffects(BattleSystem *battleSys, BattleContext *battleCtx);
static BOOL BattleControllerPlayer_CriticalMessage(BattleSystem *battleSys, BattleContext *battleCtx);
static BOOL BattleControllerPlayer_FollowupMessage(BattleSystem *battleSys, BattleContext *battleCtx);
static BOOL BattleControllerPlayer_RageBuilding(BattleSystem *battleSys, BattleContext *battleCtx);
static void BattleControllerPlayer_CountRageFistHit(BattleSystem *battleSys, BattleContext *battleCtx);
static BOOL BattleControllerPlayer_EerieSpell(BattleSystem *battleSys, BattleContext *battleCtx);
static BOOL BattleControllerPlayer_BatchLAfterHit(BattleSystem *battleSys, BattleContext *battleCtx);
static BOOL BattleControllerPlayer_ParityAfterHit(BattleSystem *battleSys, BattleContext *battleCtx);
static void Expansion_DragonDartsTarget(BattleSystem *battleSys, BattleContext *battleCtx, BOOL firstHit);

enum DragonDartsStatus { // expansion: BattleContext.dragonDartsStatus
    DRAGON_DARTS_NO_DIVERTING = 0,
    DRAGON_DARTS_CAN_DIVERT, // doubles: the second dart goes to the target's ally
    DRAGON_DARTS_DIVERTING, // both darts go to the same Pokémon
};
static BOOL BattleControllerPlayer_BatchMAfterHit(BattleSystem *battleSys, BattleContext *battleCtx);
static BOOL BattleControllerPlayer_CheckExtraFlinch(BattleSystem *battleSys, BattleContext *battleCtx);
static BOOL BattleControllerPlayer_ToggleSemiInvulnMons(BattleSystem *battleSys, BattleContext *battleCtx);
static void BattleControllerPlayer_InitAI(BattleSystem *battleSys, BattleContext *battleCtx);
static void BattleSystem_RecordCommand(BattleSystem *battleSys, BattleContext *battleCtx);

extern u32 gTrainerAITable[];

static const BattleControlFunc sBattleControlCommands[] = {
    [BATTLE_CONTROL_GET_BATTLE_MON] = BattleControllerPlayer_InitBattleMons,
    [BATTLE_CONTROL_START_ENCOUNTER] = BattleControllerPlayer_StartEncounter,
    [BATTLE_CONTROL_TRAINER_MESSAGE] = BattleControllerPlayer_TrainerMessage,
    [BATTLE_CONTROL_SHOW_BATTLE_MON] = BattleControllerPlayer_ShowBattleMon,
    [BATTLE_CONTROL_INIT_COMMAND_SELECTION] = BattleControllerPlayer_InitCommandSelection,
    [BATTLE_CONTROL_COMMAND_SELECTION_INPUT] = BattleControllerPlayer_CommandSelectionInput,
    [BATTLE_CONTROL_CALC_TURN_ORDER] = BattleControllerPlayer_CalcTurnOrder,
    [BATTLE_CONTROL_CHECK_PRE_MOVE_ACTIONS] = BattleControllerPlayer_CheckPreMoveActions,
    [BATTLE_CONTROL_BRANCH_ACTIONS] = BattleControllerPlayer_BranchActions,
    [BATTLE_CONTROL_CHECK_FIELD_CONDITIONS] = BattleControllerPlayer_CheckFieldConditions,
    [BATTLE_CONTROL_CHECK_MON_CONDITIONS] = BattleControllerPlayer_CheckMonConditions,
    [BATTLE_CONTROL_CHECK_SIDE_CONDITIONS] = BattleControllerPlayer_CheckSideConditions,
    [BATTLE_CONTROL_TURN_END] = BattleControllerPlayer_TurnEnd,
    [BATTLE_CONTROL_FIGHT] = BattleControllerPlayer_FightCommand,
    [BATTLE_CONTROL_ITEM] = BattleControllerPlayer_ItemCommand,
    [BATTLE_CONTROL_PARTY] = BattleControllerPlayer_SwitchCommand,
    [BATTLE_CONTROL_RUN] = BattleControllerPlayer_FleeCommand,
    [BATTLE_CONTROL_SAFARI_BALL] = BattleControllerPlayer_SafariBallCommand,
    [BATTLE_CONTROL_SAFARI_BAIT] = BattleControllerPlayer_SafariBaitCommand,
    [BATTLE_CONTROL_SAFARI_ROCK] = BattleControllerPlayer_SafariRockCommand,
    [BATTLE_CONTROL_SAFARI_WAIT] = BattleControllerPlayer_SafariFleeCommand,
    [BATTLE_CONTROL_EXEC_SCRIPT] = BattleControllerPlayer_ExecScript,
    [BATTLE_CONTROL_BEFORE_MOVE] = BattleControllerPlayer_BeforeMove,
    [BATTLE_CONTROL_TRY_MOVE] = BattleControllerPlayer_TryMove,
    [BATTLE_CONTROL_PRIMARY_EFFECT] = BattleControllerPlayer_PrimaryEffect,
    [BATTLE_CONTROL_MOVE_FAILED] = BattleControllerPlayer_CheckMoveFailure,
    [BATTLE_CONTROL_USE_MOVE] = BattleControllerPlayer_UseMove,
    [BATTLE_CONTROL_UPDATE_HP] = BattleControllerPlayer_UpdateHP,
    [BATTLE_CONTROL_AFTER_MOVE_MESSAGE] = BattleControllerPlayer_AfterMoveMessage,
    [BATTLE_CONTROL_UNUSED_29] = BattleControllerPlayer_LeftoverState29,
    [BATTLE_CONTROL_AFTER_MOVE_EFFECT] = BattleControllerPlayer_AfterMoveEffects,
    [BATTLE_CONTROL_LOOP_MULTI_HIT] = BattleControllerPlayer_LoopMultiHit,
    [BATTLE_CONTROL_UNUSED_32] = BattleControllerPlayer_LeftoverState32,
    [BATTLE_CONTROL_LOOP_FAINTED] = BattleControllerPlayer_LoopWhileFainted,
    [BATTLE_CONTROL_LOOP_SPREAD_MOVES] = BattleControllerPlayer_LoopSpreadMoves,
    [BATTLE_CONTROL_FAINT_AFTER_SELFDESTRUCT] = BattleControllerPlayer_FaintAfterSelfdestruct,
    [BATTLE_CONTROL_TRIGGER_AFTER_HIT_EFFECTS] = BattleControllerPlayer_TriggerAfterHitEffects,
    [BATTLE_CONTROL_UNUSED_37] = BattleControllerPlayer_LeftoverState37,
    [BATTLE_CONTROL_UPDATE_MOVE_BUFFERS] = BattleControllerPlayer_UpdateMoveBuffers,
    [BATTLE_CONTROL_MOVE_END] = BattleControllerPlayer_MoveEnd,
    [BATTLE_CONTROL_CHECK_ANY_FAINTED] = BattleControllerPlayer_CheckAnyFainted,
    [BATTLE_CONTROL_RESULT] = BattleControllerPlayer_HandleResult,
    [BATTLE_CONTROL_SCREEN_WIPE] = BattleControllerPlayer_ScreenWipe,
    [BATTLE_CONTROL_FIGHT_END] = BattleControllerPlayer_EndFight,
    [BATTLE_CONTROL_END_WAIT] = BattleControllerPlayer_EndWait
};

void *BattleContext_New(BattleSystem *battleSys)
{
    BattleContext *battleContext = Heap_Alloc(HEAP_ID_BATTLE, sizeof(BattleContext));

    MI_CpuClearFast(battleContext, sizeof(BattleContext));

    BattleContext_Init(battleContext);
    BattleContext_InitCounters(battleSys, battleContext);
    BattleControllerPlayer_InitAI(battleSys, battleContext);

    MoveTable_Load(&battleContext->aiContext.moveTable);
    battleContext->aiContext.itemTable = ItemTable_Load(HEAP_ID_BATTLE);

    return battleContext;
}

BOOL BattleContext_Main(BattleSystem *battleSys, BattleContext *battleCtx)
{
    if (battleCtx->battleEndFlag == FALSE
        && BattleSystem_GetResultMask(battleSys)
        && (BattleSystem_GetResultMask(battleSys) & BATTLE_RESULT_TRY_FLEE_WAIT) == FALSE) {
        battleCtx->command = BATTLE_CONTROL_RESULT;
    }

    sBattleControlCommands[battleCtx->command](battleSys, battleCtx);

    if (battleCtx->command == BATTLE_CONTROL_END_WAIT) {
        return TRUE;
    }

    return FALSE;
}

void BattleContext_Free(BattleContext *battleCtx)
{
    Heap_Free(battleCtx->aiContext.itemTable);
    Heap_Free(battleCtx);
}

void BattleControllerPlayer_CheckMoveHit(BattleSystem *battleSys, BattleContext *battleCtx, int attacker, int defender, int move)
{
    BattleControllerPlayer_CheckMoveHitAccuracy(battleSys, battleCtx, attacker, defender, move);
    BattleControllerPlayer_CheckMoveHitOverrides(battleSys, battleCtx, attacker, defender, move);
}

static void BattleControllerPlayer_InitBattleMons(BattleSystem *battleSys, BattleContext *battleCtx)
{
    int maxBattlers = BattleSystem_GetMaxBattlers(battleSys);
    for (int i = 0; i < maxBattlers; i++) {
        BattleSystem_InitBattleMon(battleSys, battleCtx, i, battleCtx->selectedPartySlot[i]);
    }

    battleCtx->hpTemp = battleCtx->battleMons[BATTLER_THEM].curHP;
    battleCtx->command = BATTLE_CONTROL_START_ENCOUNTER;
}

static void BattleControllerPlayer_StartEncounter(BattleSystem *battleSys, BattleContext *battleCtx)
{
    LOAD_SUBSEQ(subscript_start_encounter);
    battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;
    battleCtx->commandNext = BATTLE_CONTROL_TRAINER_MESSAGE;
}

static void BattleControllerPlayer_TrainerMessage(BattleSystem *battleSys, BattleContext *battleCtx)
{
    if (BattleSystem_CheckTrainerMessage(battleSys, battleCtx)) {
        LOAD_SUBSEQ(subscript_trainer_message);
        battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;
        battleCtx->commandNext = BATTLE_CONTROL_SHOW_BATTLE_MON;
    } else {
        battleCtx->command = BATTLE_CONTROL_SHOW_BATTLE_MON;
    }

    BattleSystem_SortMonSpeedOrder(battleSys, battleCtx);
}

static void BattleControllerPlayer_ShowBattleMon(BattleSystem *battleSys, BattleContext *battleCtx)
{
    int nextSeq = BattleSystem_TriggerEffectOnSwitch(battleSys, battleCtx);

    if (nextSeq) {
        LOAD_SUBSEQ(nextSeq);
        battleCtx->commandNext = battleCtx->command;
        battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;
    } else {
        BattleSystem_SortMonSpeedOrder(battleSys, battleCtx);
        BattleSystem_ShowStopPlaybackButton(battleSys);
        battleCtx->command = BATTLE_CONTROL_INIT_COMMAND_SELECTION;
    }
}

static void BattleControllerPlayer_InitCommandSelection(BattleSystem *battleSys, BattleContext *battleCtx)
{
    int i; // this has to be declared up here to match
    int maxBattlers = BattleSystem_GetMaxBattlers(battleSys);

    for (i = 0; i < maxBattlers; i++) {
        battleCtx->curCommandState[i] = 0;
        battleCtx->battleMons[i].moveEffectsTemp = battleCtx->battleMons[i].moveEffectsMask;
        battleCtx->recordedCommandFlags[i] = 0;
    }

    BattleSystem_SetCommandSelectionFlags(battleSys, 0);
    BattleSystem_LoadFightOverlay(battleSys, TRUE);

    battleCtx->command = BATTLE_CONTROL_COMMAND_SELECTION_INPUT;
}

enum CommandSelectionState {
    COMMAND_SELECTION_INIT = 0,
    COMMAND_SELECTION_SELECT,
    COMMAND_SELECTION_SELECT2,
    COMMAND_SELECTION_MOVE_SELECT_INIT,
    COMMAND_SELECTION_MOVE_SELECT,
    COMMAND_SELECTION_TARGET_SELECT_INIT,
    COMMAND_SELECTION_TARGET_SELECT,
    COMMAND_SELECTION_ITEM_SELECT_INIT,
    COMMAND_SELECTION_ITEM_SELECT,
    COMMAND_SELECTION_PARTY_SELECT_INIT,
    COMMAND_SELECTION_PARTY_SELECT,
    COMMAND_SELECTION_RUN_SELECT_INIT,
    COMMAND_SELECTION_RUN_SELECT,
    COMMAND_SELECTION_WAIT,
    COMMAND_SELECTION_END,
    COMMAND_SELECTION_ALERT_MESSAGE_WAIT,
    COMMAND_SELECTION_STRUGGLE_MESSAGE,
    COMMAND_SELECTION_CLEAR_TOUCH_SCREEN,
};

static inline BOOL SingleControllerForSide(BattleContext *battleCtx, int battler, int side)
{
    return battler == side + 2 && battleCtx->curCommandState[side] != COMMAND_SELECTION_END;
}

static void BattleControllerPlayer_CommandSelectionInput(BattleSystem *battleSys, BattleContext *battleCtx)
{
    int maxBattlers = BattleSystem_GetMaxBattlers(battleSys);
    int battleType = BattleSystem_GetBattleType(battleSys);
    int battlersDone = 0;
    BattleMessage msg;

    for (int i = 0; i < maxBattlers; i++) {
        switch (battleCtx->curCommandState[i]) {
        case COMMAND_SELECTION_INIT:
            // No need to reinitialize if the same controller acts for both battlers on a side.
            if ((battleType & BATTLE_TYPE_DOUBLES)
                && (battleType & BATTLE_TYPE_2vs2) == FALSE
                && (SingleControllerForSide(battleCtx, i, BATTLE_SIDE_PLAYER)
                    || SingleControllerForSide(battleCtx, i, BATTLE_SIDE_ENEMY))) {
                break;
            }

            if (battleCtx->battlersSwitchingMask & FlagIndex(i)) {
                battleCtx->curCommandState[i] = COMMAND_SELECTION_WAIT;
                battleCtx->battlerActions[i][BATTLE_ACTION_PICK_COMMAND] = BATTLE_CONTROL_MOVE_END;
                break;
            } else if (Battler_CanPickCommand(battleCtx, i) == FALSE) {
                battleCtx->turnFlags[i].ppDecremented = TRUE;
                battleCtx->curCommandState[i] = COMMAND_SELECTION_WAIT;
                battleCtx->battlerActions[i][BATTLE_ACTION_PICK_COMMAND] = BATTLE_CONTROL_FIGHT;
                break;
            }

            // Don't let slow AI processing delay the player from picking their action for the turn
            if (BattlerData_GetBootState(BattleSystem_GetBattlerData(battleSys, i)) == BATTLER_BOOT_STATE_AI || battleCtx->totalTurns) {
                BattleController_EmitSetCommandSelection(battleSys, battleCtx, i, battleCtx->selectedPartySlot[i]);
                battleCtx->curCommandState[i] = COMMAND_SELECTION_SELECT;
            } else {
                battleCtx->curCommandState[i] = COMMAND_SELECTION_SELECT2;
            }

            break;

        case COMMAND_SELECTION_SELECT2:
            int j;
            for (j = 0; j < maxBattlers; j++) {
                if (j == i || BattlerData_GetBootState(BattleSystem_GetBattlerData(battleSys, j)) != BATTLER_BOOT_STATE_AI) {
                    continue;
                }

                if (battleCtx->curCommandState[j] != COMMAND_SELECTION_END) {
                    break;
                }
            }

            if (j == maxBattlers) {
                BattleController_EmitSetCommandSelection(battleSys, battleCtx, i, battleCtx->selectedPartySlot[i]);
                battleCtx->curCommandState[i] = COMMAND_SELECTION_SELECT;
            } else {
                break;
            }
            // fall-through

        case COMMAND_SELECTION_SELECT:
            if (BattleContext_IOBufferVal(battleCtx, i)) {
                battleCtx->battlerActions[i][BATTLE_ACTION_SELECTED_COMMAND] = battleCtx->ioBuffer[i][0];

                if (battleType & BATTLE_TYPE_PAL_PARK) {
                    switch (BattleContext_IOBufferVal(battleCtx, i)) {
                    case PLAYER_INPUT_PAL_PARK_BALL:
                        battleCtx->curCommandState[i] = COMMAND_SELECTION_CLEAR_TOUCH_SCREEN;
                        battleCtx->nextCommandState[i] = BATTLE_CONTROL_FIGHT;
                        battleCtx->battlerActions[i][BATTLE_ACTION_PICK_COMMAND] = BATTLE_CONTROL_SAFARI_BALL;
                        break;

                    case PLAYER_INPUT_PAL_PARK_RUN:
                        battleCtx->curCommandState[i] = COMMAND_SELECTION_CLEAR_TOUCH_SCREEN;
                        battleCtx->nextCommandState[i] = BATTLE_CONTROL_FIGHT;
                        battleCtx->battlerActions[i][BATTLE_ACTION_PICK_COMMAND] = BATTLE_CONTROL_RUN;
                        break;
                    }

                    break;
                } else if (battleType & BATTLE_TYPE_SAFARI) {
                    switch (BattleContext_IOBufferVal(battleCtx, i)) {
                    case PLAYER_INPUT_SAFARI_BALL:
                        battleCtx->curCommandState[i] = COMMAND_SELECTION_CLEAR_TOUCH_SCREEN;
                        battleCtx->nextCommandState[i] = COMMAND_SELECTION_WAIT;
                        battleCtx->battlerActions[i][BATTLE_ACTION_PICK_COMMAND] = BATTLE_CONTROL_SAFARI_BALL;
                        break;

                    case PLAYER_INPUT_SAFARI_BAIT:
                        battleCtx->curCommandState[i] = COMMAND_SELECTION_CLEAR_TOUCH_SCREEN;
                        battleCtx->nextCommandState[i] = COMMAND_SELECTION_WAIT;
                        battleCtx->battlerActions[i][BATTLE_ACTION_PICK_COMMAND] = BATTLE_CONTROL_SAFARI_BAIT;
                        break;

                    case PLAYER_INPUT_SAFARI_ROCK:
                        battleCtx->curCommandState[i] = COMMAND_SELECTION_CLEAR_TOUCH_SCREEN;
                        battleCtx->nextCommandState[i] = COMMAND_SELECTION_WAIT;
                        battleCtx->battlerActions[i][BATTLE_ACTION_PICK_COMMAND] = BATTLE_CONTROL_SAFARI_ROCK;
                        break;

                    case PLAYER_INPUT_SAFARI_RUN:
                        battleCtx->curCommandState[i] = COMMAND_SELECTION_CLEAR_TOUCH_SCREEN;
                        battleCtx->nextCommandState[i] = COMMAND_SELECTION_WAIT;
                        battleCtx->battlerActions[i][BATTLE_ACTION_PICK_COMMAND] = BATTLE_CONTROL_RUN;
                        break;

                    case PLAYER_INPUT_SAFARI_WAIT:
                        battleCtx->curCommandState[i] = COMMAND_SELECTION_CLEAR_TOUCH_SCREEN;
                        battleCtx->curCommandState[i] = COMMAND_SELECTION_WAIT;
                        battleCtx->battlerActions[i][BATTLE_ACTION_PICK_COMMAND] = BATTLE_CONTROL_SAFARI_WAIT;
                        break;
                    }

                    break;
                }

                if (BattleContext_IOBufferVal(battleCtx, i) != PLAYER_INPUT_CANCEL) {
                    battleCtx->recordedCommandFlags[i] |= RECORDED_CMD_FLAG_ACTION;
                }

                switch (BattleContext_IOBufferVal(battleCtx, i)) {
                case PLAYER_INPUT_FIGHT:
                    if (BattleSystem_CheckInvalidMoves(battleSys, battleCtx, i, 0, CHECK_INVALID_ALL) == STRUGGLING_ALL) {
                        // Don't let the player select a move if they are out of PP on all moves
                        battleCtx->turnFlags[i].struggling = TRUE;

                        if (BattleSystem_GetBattleStatusMask(battleSys) & BATTLE_STATUS_RECORDING) {
                            battleCtx->curCommandState[i] = COMMAND_SELECTION_WAIT;
                        } else {
                            battleCtx->curCommandState[i] = COMMAND_SELECTION_CLEAR_TOUCH_SCREEN;
                            battleCtx->nextCommandState[i] = COMMAND_SELECTION_STRUGGLE_MESSAGE;
                        }
                    } else if (battleCtx->battleMons[i].moveEffectsData.encoredMove) {
                        // Don't let the player select a move if they are under the effect of Encore
                        battleCtx->moveSlot[i] = battleCtx->battleMons[i].moveEffectsData.encoredMoveSlot;
                        battleCtx->moveSelected[i] = battleCtx->battleMons[i].moveEffectsData.encoredMove;
                        battleCtx->battlerActions[i][BATTLE_ACTION_TEMP_VALUE] = 0;

                        if (BattleSystem_GetBattleStatusMask(battleSys) & BATTLE_STATUS_RECORDING) {
                            battleCtx->curCommandState[i] = COMMAND_SELECTION_WAIT;
                        } else {
                            battleCtx->curCommandState[i] = COMMAND_SELECTION_CLEAR_TOUCH_SCREEN;
                            battleCtx->nextCommandState[i] = COMMAND_SELECTION_WAIT;
                        }
                    } else {
                        battleCtx->curCommandState[i] = COMMAND_SELECTION_MOVE_SELECT_INIT;
                    }

                    battleCtx->battlerActions[i][BATTLE_ACTION_PICK_COMMAND] = BATTLE_CONTROL_FIGHT;
                    break;

                case PLAYER_INPUT_ITEM:
                    if (BattleSystem_GetBattleType(battleSys) & BATTLE_TYPE_FRONTIER_LINK) {
                        msg.id = 593; // "Items can’t be used here."
                        msg.tags = TAG_NONE;
                        BattleController_EmitSetAlertMessage(battleSys, i, msg);

                        battleCtx->curCommandState[i] = COMMAND_SELECTION_ALERT_MESSAGE_WAIT;
                        battleCtx->nextCommandState[i] = COMMAND_SELECTION_INIT;
                    } else {
                        battleCtx->battlerActions[i][BATTLE_ACTION_PICK_COMMAND] = BATTLE_CONTROL_ITEM;
                        battleCtx->curCommandState[i] = COMMAND_SELECTION_ITEM_SELECT_INIT;
                    }
                    break;

                case PLAYER_INPUT_PARTY:
                    battleCtx->battlerActions[i][BATTLE_ACTION_PICK_COMMAND] = BATTLE_CONTROL_PARTY;
                    battleCtx->curCommandState[i] = COMMAND_SELECTION_PARTY_SELECT_INIT;
                    break;

                case PLAYER_INPUT_RUN:
                    battleCtx->battlerActions[i][BATTLE_ACTION_PICK_COMMAND] = BATTLE_CONTROL_RUN;
                    battleCtx->curCommandState[i] = COMMAND_SELECTION_RUN_SELECT_INIT;
                    break;

                case PLAYER_INPUT_CANCEL:
                    if (battleType & BATTLE_TYPE_LINK) {
                        BattleController_EmitStopGaugeAnimation(battleSys, i);
                        battleCtx->curCommandState[i] = BATTLE_CONTROL_GET_BATTLE_MON;
                        battleCtx->curCommandState[BattleSystem_GetPartner(battleSys, i)] = BATTLE_CONTROL_GET_BATTLE_MON;
                    } else if ((battleType & BATTLE_TYPE_DOUBLES) && i == BATTLER_PLAYER_2) {
                        BattleController_EmitStopGaugeAnimation(battleSys, i);
                        battleCtx->curCommandState[BATTLER_PLAYER_1] = BATTLE_CONTROL_GET_BATTLE_MON;
                        battleCtx->curCommandState[BATTLER_PLAYER_2] = BATTLE_CONTROL_GET_BATTLE_MON;
                    }

                    break;
                }
            }
            break;

        case COMMAND_SELECTION_MOVE_SELECT_INIT:
            BattleController_EmitShowMoveSelectMenu(battleSys, battleCtx, i);
            battleCtx->curCommandState[i] = COMMAND_SELECTION_MOVE_SELECT;
            // fall-through

        case COMMAND_SELECTION_MOVE_SELECT:
            if (BattleContext_IOBufferVal(battleCtx, i) == PLAYER_INPUT_CANCEL) {
                battleCtx->curCommandState[i] = COMMAND_SELECTION_INIT;
            } else if (BattleContext_IOBufferVal(battleCtx, i)) {
                if ((battleCtx->ioBuffer[i][0] - 1) == 4) {
                    battleCtx->battlerActions[i][BATTLE_ACTION_PICK_COMMAND] = BATTLE_CONTROL_RUN;
                    battleCtx->curCommandState[i] = COMMAND_SELECTION_RUN_SELECT_INIT;
                    break;
                } else if (BattleSystem_CanUseMove(battleSys, battleCtx, i, battleCtx->ioBuffer[i][0] - 1, &msg) == FALSE) {
                    if (BattleSystem_GetBattleStatusMask(battleSys) & BATTLE_STATUS_RECORDING) {
                        BattleSystem_SetStopRecording(battleSys, 1);
                        BattleSystem_IsRecordingStopped(battleSys, BattleSystem_GetBattleContext(battleSys));
                    } else {
                        BattleController_EmitSetAlertMessage(battleSys, i, msg);
                        battleCtx->curCommandState[i] = COMMAND_SELECTION_ALERT_MESSAGE_WAIT;
                        battleCtx->nextCommandState[i] = COMMAND_SELECTION_MOVE_SELECT_INIT;
                    }
                } else {
                    battleCtx->battlerActions[i][2] = battleCtx->ioBuffer[i][0];
                    battleCtx->moveSlot[i] = battleCtx->ioBuffer[i][0] - 1;
                    battleCtx->moveSelected[i] = battleCtx->battleMons[i].moves[battleCtx->moveSlot[i]];
                    battleCtx->curCommandState[i] = COMMAND_SELECTION_TARGET_SELECT_INIT;
                    battleCtx->recordedCommandFlags[i] |= RECORDED_CMD_FLAG_TARGET;
                }
            }
            break;

        case COMMAND_SELECTION_TARGET_SELECT_INIT:
            int target;
            if (BattleControllerPlayer_MustSelectTarget(battleSys, battleCtx, i, battleType, &target, battleCtx->moveSlot[i], &battleCtx->battlerActions[i][1])) {
                BattleCommand_EmitShowTargetSelectMenu(battleSys, battleCtx, target, i);
                battleCtx->curCommandState[i] = COMMAND_SELECTION_TARGET_SELECT;
            } else {
                battleCtx->curCommandState[i] = COMMAND_SELECTION_WAIT;
            }
            break;

        case COMMAND_SELECTION_TARGET_SELECT:
            if (BattleContext_IOBufferVal(battleCtx, i) == PLAYER_INPUT_CANCEL) {
                battleCtx->curCommandState[i] = COMMAND_SELECTION_MOVE_SELECT_INIT;
            } else if (BattleContext_IOBufferVal(battleCtx, i)) {
                battleCtx->battlerActions[i][1] = battleCtx->ioBuffer[i][0] - 1;
                battleCtx->curCommandState[i] = COMMAND_SELECTION_WAIT;

                battleCtx->recordedCommandFlags[i] |= RECORDED_CMD_FLAG_MOVE_SLOT;
            }
            break;

        case COMMAND_SELECTION_ITEM_SELECT_INIT:
            BattleController_EmitShowBagMenu(battleSys, battleCtx, i);
            battleCtx->curCommandState[i] = COMMAND_SELECTION_ITEM_SELECT;
            // fall-through

        case COMMAND_SELECTION_ITEM_SELECT:
            if (BattleContext_IOBufferVal(battleCtx, i) == PLAYER_INPUT_CANCEL) {
                battleCtx->curCommandState[i] = COMMAND_SELECTION_INIT;
            } else if (BattleContext_IOBufferVal(battleCtx, i)) {
                u32 *data = &battleCtx->ioBuffer[i][0];
                battleCtx->battlerActions[i][BATTLE_ACTION_TEMP_VALUE] = *data;
                battleCtx->curCommandState[i] = COMMAND_SELECTION_WAIT;
            }
            break;

        case COMMAND_SELECTION_PARTY_SELECT_INIT:
            int doublesSelection = 6;
            BOOL canSwitch = Battler_IsTrapped(battleSys, battleCtx, i);

            // Check the partner's selection in a double battle
            if ((BattleSystem_GetBattlerType(battleSys, i) == BATTLER_TYPE_PLAYER_SIDE_SLOT_2 || BattleSystem_GetBattlerType(battleSys, i) == BATTLER_TYPE_ENEMY_SIDE_SLOT_2)
                && (battleType == BATTLE_TYPE_TRAINER_DOUBLES
                    || battleType == BATTLE_TYPE_LINK_DOUBLES
                    || battleType == BATTLE_TYPE_FRONTIER_DOUBLES
                    || (battleType == BATTLE_TYPE_TAG_DOUBLES && BattleSystem_GetBattlerType(battleSys, i) == BATTLER_TYPE_PLAYER_SIDE_SLOT_2))) {
                int partner = BattleSystem_GetPartner(battleSys, i);

                if (battleCtx->battlerActions[partner][BATTLE_ACTION_PICK_COMMAND] == BATTLE_CONTROL_PARTY) {
                    doublesSelection = battleCtx->battlerActions[partner][2];
                }
            }

            BattleController_EmitShowPartyMenu(battleSys, battleCtx, i, 0, canSwitch, doublesSelection);
            battleCtx->curCommandState[i] = COMMAND_SELECTION_PARTY_SELECT;
            // fall-through

        case COMMAND_SELECTION_PARTY_SELECT:
            if (BattleContext_IOBufferVal(battleCtx, i) == PLAYER_INPUT_CANCEL) {
                battleCtx->curCommandState[i] = COMMAND_SELECTION_INIT;
            } else if (BattleContext_IOBufferVal(battleCtx, i)) {
                battleCtx->battlerActions[i][BATTLE_ACTION_TEMP_VALUE] = battleCtx->ioBuffer[i][0] - 1;
                battleCtx->switchedPartySlot[i] = battleCtx->ioBuffer[i][0] - 1;
                battleCtx->curCommandState[i] = COMMAND_SELECTION_WAIT;
            }
            break;

        case COMMAND_SELECTION_RUN_SELECT_INIT:
            if (battleType & BATTLE_TYPE_FRONTIER) {
                // "Would you like to forfeit the match and quit now?"
                BattleController_EmitShowYesNoMenu(battleSys, battleCtx, i, 955, 0, NULL, NULL);
                battleCtx->curCommandState[i] = COMMAND_SELECTION_RUN_SELECT;
            } else if ((battleType & BATTLE_TYPE_TRAINER) && (battleType & BATTLE_TYPE_LINK) == FALSE) {
                if (BattleSystem_GetBattleStatusMask(battleSys) & BATTLE_STATUS_RECORDING) {
                    BattleSystem_SetStopRecording(battleSys, 1);
                    BattleSystem_IsRecordingStopped(battleSys, BattleSystem_GetBattleContext(battleSys));
                } else {
                    msg.tags = 0;
                    msg.id = 793;
                    BattleController_EmitSetAlertMessage(battleSys, i, msg);

                    battleCtx->curCommandState[i] = COMMAND_SELECTION_ALERT_MESSAGE_WAIT;
                    battleCtx->nextCommandState[i] = COMMAND_SELECTION_INIT;
                }
            } else if (Battler_IsTrappedMsg(battleSys, battleCtx, i, &msg)) {
                if (BattleSystem_GetBattleStatusMask(battleSys) & BATTLE_STATUS_RECORDING) {
                    BattleSystem_SetStopRecording(battleSys, 1);
                    BattleSystem_IsRecordingStopped(battleSys, BattleSystem_GetBattleContext(battleSys));
                } else {
                    BattleController_EmitSetAlertMessage(battleSys, i, msg);
                    battleCtx->curCommandState[i] = COMMAND_SELECTION_ALERT_MESSAGE_WAIT;
                    battleCtx->nextCommandState[i] = COMMAND_SELECTION_INIT;
                }
            } else {
                battleCtx->curCommandState[i] = COMMAND_SELECTION_RUN_SELECT;
            }
            break;

        case COMMAND_SELECTION_RUN_SELECT:
            if (battleType & BATTLE_TYPE_FRONTIER) {
                if (BattleContext_IOBufferVal(battleCtx, i)) {
                    if (BattleContext_IOBufferVal(battleCtx, i) == PLAYER_INPUT_CANCEL) {
                        battleCtx->curCommandState[i] = COMMAND_SELECTION_INIT;
                    } else {
                        battleCtx->curCommandState[i] = COMMAND_SELECTION_WAIT;
                    }
                }
            } else {
                battleCtx->curCommandState[i] = COMMAND_SELECTION_WAIT;
            }

            if ((battleType & BATTLE_TYPE_DOUBLES)
                && (battleType & BATTLE_TYPE_2vs2) == FALSE
                && (battleCtx->curCommandState[i] == COMMAND_SELECTION_WAIT)) {
                battleCtx->curCommandState[BattleSystem_GetPartner(battleSys, i)] = COMMAND_SELECTION_WAIT;
            }
            break;

        case COMMAND_SELECTION_WAIT:
            BattleController_EmitStopGaugeAnimation(battleSys, i);

            if (battleType == BATTLE_TYPE_LINK_DOUBLES) {
                if (battleCtx->curCommandState[BattleSystem_GetPartner(battleSys, i)] == COMMAND_SELECTION_END) {
                    BattleController_EmitPrintLinkWaitMessage(battleSys, i);
                }
            } else {
                BattleController_EmitPrintLinkWaitMessage(battleSys, i);
            }

            battleCtx->curCommandState[i] = COMMAND_SELECTION_END;
            // fall-through

        case COMMAND_SELECTION_END:
            battlersDone++;
            break;

        case COMMAND_SELECTION_ALERT_MESSAGE_WAIT:
            if (BattleContext_IOBufferVal(battleCtx, i)) {
                BattleIO_ClearBuffer(battleCtx, i);
                battleCtx->curCommandState[i] = battleCtx->nextCommandState[i];
            }
            break;

        case COMMAND_SELECTION_STRUGGLE_MESSAGE:
            msg.tags = TAG_NICKNAME;
            msg.id = 608; // "{0} has no moves left!"
            msg.params[0] = BattleSystem_NicknameTag(battleCtx, i);
            BattleController_EmitSetAlertMessage(battleSys, i, msg);

            battleCtx->curCommandState[i] = COMMAND_SELECTION_ALERT_MESSAGE_WAIT;
            battleCtx->nextCommandState[i] = COMMAND_SELECTION_WAIT;
            break;

        case COMMAND_SELECTION_CLEAR_TOUCH_SCREEN:
            BattleController_EmitClearTouchScreen(battleSys, i);
            battleCtx->curCommandState[i] = battleCtx->nextCommandState[i];
            break;
        }
    }

    if (battlersDone == maxBattlers) {
        BattleSystem_RecordCommand(battleSys, battleCtx);
        BattleSystem_LoadFightOverlay(battleSys, FALSE);

        battleCtx->command = BATTLE_CONTROL_CALC_TURN_ORDER;
        for (int i = 0; i < maxBattlers; i++) {
            if (battleCtx->battlerActions[i][BATTLE_ACTION_PICK_COMMAND] == BATTLE_CONTROL_PARTY) {
                BattleSystem_SwitchSlots(battleSys, battleCtx, i, battleCtx->switchedPartySlot[i]);
            }
        }
    }
}

static void BattleControllerPlayer_CalcTurnOrder(BattleSystem *battleSys, BattleContext *battleCtx)
{
    int battler, i, j; // Must declare these here to match.

    int maxBattlers = BattleSystem_GetMaxBattlers(battleSys);
    u32 battleType = BattleSystem_GetBattleType(battleSys);
    int order = 0;

    if (battleType & (BATTLE_TYPE_SAFARI | BATTLE_TYPE_PAL_PARK)) {
        // The player always acts before a wild mon encountered in the Safari Zone or the Pal Park.
        for (battler = 0; battler < maxBattlers; battler++) {
            battleCtx->battlerActionOrder[battler] = battler;
        }
    } else {
        if (battleType & BATTLE_TYPE_LINK) {
            // Check if any battler decided to forfeit. If so, break out and process the forfeit first.
            for (battler = 0; battler < maxBattlers; battler++) {
                if (battleCtx->battlerActions[battler][BATTLE_ACTION_SELECTED_COMMAND] == PLAYER_INPUT_RUN) {
                    order = 5;
                    break;
                }
            }
        } else {
            // If the player decided to Run using either of their mons, process that first.
            if (battleCtx->battlerActions[BATTLER_PLAYER_1][BATTLE_ACTION_SELECTED_COMMAND] == PLAYER_INPUT_RUN) {
                battler = BATTLER_PLAYER_1;
                order = 5;
            }

            if (battleCtx->battlerActions[BATTLER_PLAYER_2][BATTLE_ACTION_SELECTED_COMMAND] == PLAYER_INPUT_RUN) {
                battler = BATTLER_PLAYER_2;
                order = 5;
            }
        }

        if (order == 5) {
            battleCtx->battlerActionOrder[0] = battler;
            order = 1;

            // All other battlers should be defaulted to a position after the one running/forfeiting.
            for (i = 0; i < maxBattlers; i++) {
                if (i != battler) {
                    battleCtx->battlerActionOrder[order] = i;
                    order++;
                }
            }
        } else {
            // Items and switching are processed next.
            for (battler = 0; battler < maxBattlers; battler++) {
                if (battleCtx->battlerActions[battler][BATTLE_ACTION_SELECTED_COMMAND] == PLAYER_INPUT_ITEM
                    || battleCtx->battlerActions[battler][BATTLE_ACTION_SELECTED_COMMAND] == PLAYER_INPUT_PARTY) {
                    battleCtx->battlerActionOrder[order] = battler;
                    order++;
                }
            }

            // Fight is always processed last.
            for (battler = 0; battler < maxBattlers; battler++) {
                if (battleCtx->battlerActions[battler][BATTLE_ACTION_SELECTED_COMMAND] != PLAYER_INPUT_ITEM
                    && battleCtx->battlerActions[battler][BATTLE_ACTION_SELECTED_COMMAND] != PLAYER_INPUT_PARTY) {
                    battleCtx->battlerActionOrder[order] = battler;
                    order++;
                }
            }

            // Reorder battlers that chose to Fight according to their speed and priority.
            for (i = 0; i < maxBattlers - 1; i++) {
                for (j = i + 1; j < maxBattlers; j++) {
                    int battler1 = battleCtx->battlerActionOrder[i];
                    int battler2 = battleCtx->battlerActionOrder[j];

                    if (battleCtx->battlerActions[battler1][BATTLE_ACTION_SELECTED_COMMAND] == battleCtx->battlerActions[battler2][BATTLE_ACTION_SELECTED_COMMAND]) {
                        BOOL skipPriority = battleCtx->battlerActions[battler1][BATTLE_ACTION_SELECTED_COMMAND] != PLAYER_INPUT_FIGHT;
                        if (BattleSystem_CompareBattlerSpeed(battleSys, battleCtx, battler1, battler2, skipPriority)) {
                            battleCtx->battlerActionOrder[i] = battler2;
                            battleCtx->battlerActionOrder[j] = battler1;
                        }
                    }
                }
            }
        }
    }

    battleCtx->command = BATTLE_CONTROL_CHECK_PRE_MOVE_ACTIONS;
}

enum PreMoveActionState {
    PRE_MOVE_ACTION_START = 0,

    PRE_MOVE_ACTION_STATE_TIGHTEN_FOCUS = PRE_MOVE_ACTION_START,
    PRE_MOVE_ACTION_STATE_CHECK_RAGE_FLAG,
    PRE_MOVE_ACTION_STATE_SPEED_RNG,

    PRE_MOVE_ACTION_END
};

static void BattleControllerPlayer_CheckPreMoveActions(BattleSystem *battleSys, BattleContext *battleCtx)
{
    int state = STATE_PROCESSING;
    int maxBattlers = BattleSystem_GetMaxBattlers(battleSys);
    int battler;

    do {
        switch (battleCtx->turnStartCheckState) {
        case PRE_MOVE_ACTION_STATE_TIGHTEN_FOCUS:
            while (battleCtx->turnStartCheckTemp < maxBattlers) {
                battler = battleCtx->battlerActionOrder[battleCtx->turnStartCheckTemp];

                if (battleCtx->battlersSwitchingMask & FlagIndex(battler)) {
                    battleCtx->turnStartCheckTemp++;
                    continue;
                }

                battleCtx->turnStartCheckTemp++;

                if ((battleCtx->battleMons[battler].status & MON_CONDITION_SLEEP) == FALSE
                    && Battler_SelectedMove(battleCtx, battler) == MOVE_FOCUS_PUNCH
                    && Battler_CheckTruant(battleCtx, battler) == FALSE
                    && battleCtx->turnFlags[battler].struggling == FALSE) {
                    BattleController_EmitClearMessageBox(battleSys);
                    battleCtx->msgBattlerTemp = battler;

                    LOAD_SUBSEQ(subscript_tighten_focus);
                    battleCtx->commandNext = battleCtx->command;
                    battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;

                    return;
                }

                // Expansion: Beak Blast heats up, Shell Trap is set
                if ((Battler_SelectedMove(battleCtx, battler) == MOVE_BEAK_BLAST || Battler_SelectedMove(battleCtx, battler) == MOVE_SHELL_TRAP)
                    && Battler_CheckTruant(battleCtx, battler) == FALSE
                    && battleCtx->turnFlags[battler].struggling == FALSE) {
                    BattleController_EmitClearMessageBox(battleSys);
                    battleCtx->msgBattlerTemp = battler;

                    if (Battler_SelectedMove(battleCtx, battler) == MOVE_BEAK_BLAST) {
                        battleCtx->turnFlags[battler].beakBlastCharging = TRUE;
                        LOAD_SUBSEQ(subscript_beak_blast_heat);
                    } else {
                        battleCtx->turnFlags[battler].shellTrapSet = TRUE;
                        LOAD_SUBSEQ(subscript_shell_trap_set);
                    }
                    battleCtx->commandNext = battleCtx->command;
                    battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;

                    return;
                }
            }

            battleCtx->turnStartCheckTemp = 0;
            battleCtx->turnStartCheckState++;
            break;

        case PRE_MOVE_ACTION_STATE_CHECK_RAGE_FLAG:
            for (battler = 0; battler < maxBattlers; battler++) {
                if (battleCtx->battleMons[battler].statusVolatile & VOLATILE_CONDITION_RAGE
                    && Battler_SelectedMove(battleCtx, battler) != MOVE_RAGE) {
                    // bug: clears every volatile status except rage
                    battleCtx->battleMons[battler].statusVolatile &= VOLATILE_CONDITION_RAGE;
                }
            }

            battleCtx->turnStartCheckState++;
            break;

        case PRE_MOVE_ACTION_STATE_SPEED_RNG:
            for (battler = 0; battler < MAX_BATTLERS; battler++) {
                battleCtx->speedRand[battler] = BattleSystem_RandNext(battleSys);
            }

            battleCtx->turnStartCheckState++;
            break;

        case PRE_MOVE_ACTION_END:
            battleCtx->turnStartCheckState = 0;
            state = STATE_DONE;
            break;
        }
    } while (state == STATE_PROCESSING);

    if (state == STATE_DONE) {
        battleCtx->command = BATTLE_CONTROL_BRANCH_ACTIONS;
    }
}

static void BattleControllerPlayer_BranchActions(BattleSystem *battleSys, BattleContext *battleCtx)
{
    int maxBattlers = BattleSystem_GetMaxBattlers(battleSys);

    if (BattleSystem_IsRecordingStopped(battleSys, battleCtx)) {
        return;
    }

    battleCtx->waitingBattlers = 0;
    for (int i = 0; i < maxBattlers; i++) {
        if (battleCtx->battlerActions[i][BATTLE_ACTION_PICK_COMMAND] != BATTLE_CONTROL_MOVE_END) {
            battleCtx->waitingBattlers++;
        }
    }

    BattleSystem_SortMonSpeedOrder(battleSys, battleCtx);
    if (battleCtx->turnOrderCounter == maxBattlers) {
        battleCtx->turnOrderCounter = 0;
        battleCtx->command = BATTLE_CONTROL_CHECK_FIELD_CONDITIONS;
    } else {
        battleCtx->command = battleCtx->battlerActions[battleCtx->battlerActionOrder[battleCtx->turnOrderCounter]][BATTLE_ACTION_PICK_COMMAND];
    }
}

enum FieldCondCheckState {
    FIELD_COND_CHECK_START = 0,

    FIELD_COND_CHECK_STATE_REFLECT = FIELD_COND_CHECK_START,
    FIELD_COND_CHECK_STATE_LIGHT_SCREEN,
    FIELD_COND_CHECK_STATE_AURORA_VEIL,
    FIELD_COND_CHECK_STATE_MIST,
    FIELD_COND_CHECK_STATE_SAFEGUARD,
    FIELD_COND_CHECK_STATE_TAILWIND,
    FIELD_COND_CHECK_STATE_LUCKY_CHANT,
    FIELD_COND_CHECK_STATE_RAINBOW,
    FIELD_COND_CHECK_STATE_SEA_OF_FIRE,
    FIELD_COND_CHECK_STATE_SWAMP,
    FIELD_COND_CHECK_STATE_WISH,
    FIELD_COND_CHECK_STATE_RAINING,
    FIELD_COND_CHECK_STATE_SANDSTORM,
    FIELD_COND_CHECK_STATE_SUNNY,
    FIELD_COND_CHECK_STATE_HAILING,
    FIELD_COND_CHECK_STATE_SNOW,
    FIELD_COND_CHECK_STATE_DEEP_FOG,
    FIELD_COND_CHECK_STATE_GRAVITY,
    FIELD_COND_CHECK_STATE_MAGIC_ROOM,
    FIELD_COND_CHECK_STATE_WONDER_ROOM,
    FIELD_COND_CHECK_STATE_ION_DELUGE,
    FIELD_COND_CHECK_STATE_TERRAIN,

    FIELD_COND_CHECK_END
};

static inline void PrepareSubroutineSequence(BattleContext *battleCtx, int script)
{
    LOAD_SUBSEQ(script);
    battleCtx->commandNext = battleCtx->command;
    battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;
}

static inline void StepFieldConditionCheck(BattleContext *battleCtx, int state)
{
    if (state == STATE_PROCESSING) {
        battleCtx->fieldConditionCheckState++;
        battleCtx->fieldConditionCheckTemp = 0;
    }
}

static void BattleControllerPlayer_CheckFieldConditions(BattleSystem *battleSys, BattleContext *battleCtx)
{
    int state = STATE_PROCESSING;
    int maxBattlers = BattleSystem_GetMaxBattlers(battleSys);
    int side;

    do {
        // Explicit `== TRUE` is needed to match on these
        if (BattleControllerPlayer_AnyFainted(battleCtx, battleCtx->command, battleCtx->command, 1) == TRUE
            || BattleControllerPlayer_AnyExpPayout(battleCtx, battleCtx->command, battleCtx->command) == TRUE
            || BattleControllerPlayer_CheckBattleOver(battleSys, battleCtx) == TRUE) {
            return;
        }

        switch (battleCtx->fieldConditionCheckState) {
        case FIELD_COND_CHECK_STATE_REFLECT:
            while (battleCtx->fieldConditionCheckTemp < NUM_BATTLE_SIDES) {
                side = battleCtx->fieldConditionCheckTemp;

                if (battleCtx->sideConditionsMask[side] & SIDE_CONDITION_REFLECT
                    && --battleCtx->sideConditions[side].reflectTurns == 0) {
                    battleCtx->sideConditionsMask[side] &= ~SIDE_CONDITION_REFLECT;
                    battleCtx->msgMoveTemp = MOVE_REFLECT;

                    PrepareSubroutineSequence(battleCtx, subscript_move_effect_end);
                    battleCtx->msgBattlerTemp = BattleSystem_SideToBattler(battleSys, battleCtx, side);
                    state = STATE_BREAK_OUT;
                }

                battleCtx->fieldConditionCheckTemp++;
                if (state) {
                    break;
                }
            }

            StepFieldConditionCheck(battleCtx, state);
            break;

        case FIELD_COND_CHECK_STATE_LIGHT_SCREEN:
            while (battleCtx->fieldConditionCheckTemp < NUM_BATTLE_SIDES) {
                side = battleCtx->fieldConditionCheckTemp;

                if (battleCtx->sideConditionsMask[side] & SIDE_CONDITION_LIGHT_SCREEN
                    && --battleCtx->sideConditions[side].lightScreenTurns == 0) {
                    battleCtx->sideConditionsMask[side] &= ~SIDE_CONDITION_LIGHT_SCREEN;
                    battleCtx->msgMoveTemp = MOVE_LIGHT_SCREEN;

                    PrepareSubroutineSequence(battleCtx, subscript_move_effect_end);
                    battleCtx->msgBattlerTemp = BattleSystem_SideToBattler(battleSys, battleCtx, side);
                    state = STATE_BREAK_OUT;
                }

                battleCtx->fieldConditionCheckTemp++;
                if (state) {
                    break;
                }
            }

            StepFieldConditionCheck(battleCtx, state);
            break;

        case FIELD_COND_CHECK_STATE_AURORA_VEIL:
            while (battleCtx->fieldConditionCheckTemp < NUM_BATTLE_SIDES) {
                side = battleCtx->fieldConditionCheckTemp;

                if (battleCtx->sideConditionsMask[side] & SIDE_CONDITION_AURORA_VEIL
                    && --battleCtx->sideConditions[side].auroraVeilTurns == 0) {
                    battleCtx->sideConditionsMask[side] &= ~SIDE_CONDITION_AURORA_VEIL;
                    battleCtx->msgMoveTemp = MOVE_AURORA_VEIL;

                    PrepareSubroutineSequence(battleCtx, subscript_move_effect_end);
                    battleCtx->msgBattlerTemp = BattleSystem_SideToBattler(battleSys, battleCtx, side);
                    state = STATE_BREAK_OUT;
                }

                battleCtx->fieldConditionCheckTemp++;
                if (state) {
                    break;
                }
            }

            StepFieldConditionCheck(battleCtx, state);
            break;

        case FIELD_COND_CHECK_STATE_MIST:
            while (battleCtx->fieldConditionCheckTemp < NUM_BATTLE_SIDES) {
                side = battleCtx->fieldConditionCheckTemp;

                if (battleCtx->sideConditionsMask[side] & SIDE_CONDITION_MIST
                    && --battleCtx->sideConditions[side].mistTurns == 0) {
                    battleCtx->sideConditionsMask[side] &= ~SIDE_CONDITION_MIST;
                    battleCtx->msgMoveTemp = MOVE_MIST;

                    PrepareSubroutineSequence(battleCtx, subscript_move_effect_end);
                    battleCtx->msgBattlerTemp = BattleSystem_SideToBattler(battleSys, battleCtx, side);
                    state = STATE_BREAK_OUT;
                }

                battleCtx->fieldConditionCheckTemp++;
                if (state) {
                    break;
                }
            }

            StepFieldConditionCheck(battleCtx, state);
            break;

        case FIELD_COND_CHECK_STATE_SAFEGUARD:
            while (battleCtx->fieldConditionCheckTemp < NUM_BATTLE_SIDES) {
                side = battleCtx->fieldConditionCheckTemp;

                if (battleCtx->sideConditionsMask[side] & SIDE_CONDITION_SAFEGUARD
                    && --battleCtx->sideConditions[side].safeguardTurns == 0) {
                    battleCtx->sideConditionsMask[side] &= ~SIDE_CONDITION_SAFEGUARD;
                    battleCtx->msgBattlerTemp = battleCtx->sideConditions[side].safeguardUser;

                    PrepareSubroutineSequence(battleCtx, subscript_safeguard_end);
                    battleCtx->msgBattlerTemp = BattleSystem_SideToBattler(battleSys, battleCtx, side);
                    state = STATE_BREAK_OUT;
                }

                battleCtx->fieldConditionCheckTemp++;
                if (state) {
                    break;
                }
            }

            StepFieldConditionCheck(battleCtx, state);
            break;

        case FIELD_COND_CHECK_STATE_TAILWIND:
            while (battleCtx->fieldConditionCheckTemp < NUM_BATTLE_SIDES) {
                side = battleCtx->fieldConditionCheckTemp;

                if (battleCtx->sideConditionsMask[side] & SIDE_CONDITION_TAILWIND) {
                    battleCtx->sideConditionsMask[side] -= SIDE_CONDITION_TAILWIND_SHIFT;

                    if ((battleCtx->sideConditionsMask[side] & SIDE_CONDITION_TAILWIND) == FALSE) {
                        PrepareSubroutineSequence(battleCtx, subscript_tailwind_end);
                        battleCtx->msgBattlerTemp = BattleSystem_SideToBattler(battleSys, battleCtx, side);
                        state = STATE_BREAK_OUT;
                    }
                }

                battleCtx->fieldConditionCheckTemp++;
                if (state) {
                    break;
                }
            }

            StepFieldConditionCheck(battleCtx, state);
            break;

        case FIELD_COND_CHECK_STATE_RAINBOW:
        case FIELD_COND_CHECK_STATE_SEA_OF_FIRE:
        case FIELD_COND_CHECK_STATE_SWAMP: { // Expansion: Pledge combinations
            static const int sEndScripts[] = { subscript_rainbow_end, subscript_sea_of_fire_end, subscript_swamp_end };
            int which = battleCtx->fieldConditionCheckState - FIELD_COND_CHECK_STATE_RAINBOW;
            u8 *turns = which == 0 ? battleCtx->rainbowTurns : which == 1 ? battleCtx->seaOfFireTurns : battleCtx->swampTurns;

            while (battleCtx->fieldConditionCheckTemp < NUM_BATTLE_SIDES) {
                side = battleCtx->fieldConditionCheckTemp;

                if (turns[side] && --turns[side] == 0) {
                    PrepareSubroutineSequence(battleCtx, sEndScripts[which]);
                    battleCtx->msgBattlerTemp = BattleSystem_SideToBattler(battleSys, battleCtx, side);
                    state = STATE_BREAK_OUT;
                }

                battleCtx->fieldConditionCheckTemp++;
                if (state) {
                    break;
                }
            }

            StepFieldConditionCheck(battleCtx, state);
            break;
        }

        case FIELD_COND_CHECK_STATE_LUCKY_CHANT:
            while (battleCtx->fieldConditionCheckTemp < NUM_BATTLE_SIDES) {
                side = battleCtx->fieldConditionCheckTemp;

                if (battleCtx->sideConditionsMask[side] & SIDE_CONDITION_LUCKY_CHANT) {
                    battleCtx->sideConditionsMask[side] -= SIDE_CONDITION_LUCKY_CHANT_SHIFT;

                    if ((battleCtx->sideConditionsMask[side] & SIDE_CONDITION_LUCKY_CHANT) == FALSE) {
                        PrepareSubroutineSequence(battleCtx, subscript_lucky_chant_end);
                        battleCtx->msgBattlerTemp = BattleSystem_SideToBattler(battleSys, battleCtx, side);
                        state = STATE_BREAK_OUT;
                    }
                }

                battleCtx->fieldConditionCheckTemp++;
                if (state) {
                    break;
                }
            }

            StepFieldConditionCheck(battleCtx, state);
            break;

        case FIELD_COND_CHECK_STATE_WISH:
            while (battleCtx->fieldConditionCheckTemp < maxBattlers) {
                side = battleCtx->monSpeedOrder[battleCtx->fieldConditionCheckTemp]; // actually a battler, but must reuse side var to match

                if (battleCtx->fieldConditions.wishTurns[side]
                    && --battleCtx->fieldConditions.wishTurns[side] == 0
                    && battleCtx->battleMons[side].curHP) {
                    battleCtx->msgBattlerTemp = side;

                    battleCtx->msgBuffer.tags = TAG_NICKNAME;
                    battleCtx->msgBuffer.id = 533; // "{0}'s wish came true!"
                    battleCtx->msgBuffer.params[0] = side | (battleCtx->fieldConditions.wishTarget[side] << 8);

                    battleCtx->hpCalcTemp = BattleSystem_Divide(battleCtx->battleMons[side].maxHP, 2);

                    PrepareSubroutineSequence(battleCtx, subscript_wish_heal);
                    state = STATE_BREAK_OUT;
                }

                battleCtx->fieldConditionCheckTemp++;
                if (state) {
                    break;
                }
            }

            StepFieldConditionCheck(battleCtx, state);
            break;

        case FIELD_COND_CHECK_STATE_RAINING:
            if (battleCtx->fieldConditionsMask & FIELD_CONDITION_RAINING) {
                if (battleCtx->fieldConditionsMask & FIELD_CONDITION_RAINING_PERM) {
                    battleCtx->msgBuffer.id = 801; // "Rain continues to fall."
                    battleCtx->msgBuffer.tags = TAG_NONE;

                    PrepareSubroutineSequence(battleCtx, subscript_weather_continues);
                } else {
                    if (--battleCtx->fieldConditions.weatherTurns == 0) {
                        PrepareSubroutineSequence(battleCtx, subscript_raining_end);
                    } else {
                        battleCtx->msgBuffer.id = 801; // "Rain continues to fall."
                        battleCtx->msgBuffer.tags = TAG_NONE;

                        PrepareSubroutineSequence(battleCtx, subscript_weather_continues);
                    }
                }

                battleCtx->scriptTemp = BATTLE_ANIMATION_WEATHER_RAIN;
                state = STATE_BREAK_OUT;
            }

            battleCtx->fieldConditionCheckState++;
            break;

        case FIELD_COND_CHECK_STATE_SANDSTORM:
            if (battleCtx->fieldConditionsMask & FIELD_CONDITION_SANDSTORM) {
                if (battleCtx->fieldConditionsMask & FIELD_CONDITION_SANDSTORM_PERM) {
                    battleCtx->msgBuffer.id = 805; // "The sandstorm rages."
                    battleCtx->msgBuffer.tags = TAG_NONE;

                    PrepareSubroutineSequence(battleCtx, subscript_weather_continues);
                } else {
                    if (--battleCtx->fieldConditions.weatherTurns == 0) {
                        PrepareSubroutineSequence(battleCtx, subscript_sandstorm_end);
                    } else {
                        battleCtx->msgBuffer.id = 805; // "The sandstorm rages."
                        battleCtx->msgBuffer.tags = TAG_NONE;

                        PrepareSubroutineSequence(battleCtx, subscript_weather_continues);
                    }
                }

                battleCtx->scriptTemp = BATTLE_ANIMATION_WEATHER_SAND;
                state = STATE_BREAK_OUT;
            }

            battleCtx->fieldConditionCheckState++;
            break;

        case FIELD_COND_CHECK_STATE_SUNNY:
            if (battleCtx->fieldConditionsMask & FIELD_CONDITION_SUNNY) {
                if (battleCtx->fieldConditionsMask & FIELD_CONDITION_SUNNY_PERM) {
                    battleCtx->msgBuffer.id = 808; // "The sunlight is strong."
                    battleCtx->msgBuffer.tags = TAG_NONE;

                    PrepareSubroutineSequence(battleCtx, subscript_weather_continues);
                } else {
                    if (--battleCtx->fieldConditions.weatherTurns == 0) {
                        PrepareSubroutineSequence(battleCtx, subscript_sunny_end);
                    } else {
                        battleCtx->msgBuffer.id = 808; // "The sunlight is strong."
                        battleCtx->msgBuffer.tags = TAG_NONE;

                        PrepareSubroutineSequence(battleCtx, subscript_weather_continues);
                    }
                }

                battleCtx->scriptTemp = BATTLE_ANIMATION_WEATHER_SUN;
                state = STATE_BREAK_OUT;
            }

            battleCtx->fieldConditionCheckState++;
            break;

        case FIELD_COND_CHECK_STATE_HAILING:
            if (battleCtx->fieldConditionsMask & FIELD_CONDITION_HAILING) {
                if (battleCtx->fieldConditionsMask & FIELD_CONDITION_HAILING_PERM) {
                    battleCtx->msgBuffer.id = 811; // "Hail continues to fall."
                    battleCtx->msgBuffer.tags = TAG_NONE;

                    PrepareSubroutineSequence(battleCtx, subscript_weather_continues);
                } else {
                    if (--battleCtx->fieldConditions.weatherTurns == 0) {
                        PrepareSubroutineSequence(battleCtx, subscript_hailing_end);
                    } else {
                        battleCtx->msgBuffer.id = 811; // "Hail continues to fall."
                        battleCtx->msgBuffer.tags = TAG_NONE;

                        PrepareSubroutineSequence(battleCtx, subscript_weather_continues);
                    }
                }

                battleCtx->scriptTemp = BATTLE_ANIMATION_WEATHER_HAIL;
                state = STATE_BREAK_OUT;
            }

            battleCtx->fieldConditionCheckState++;
            break;

        case FIELD_COND_CHECK_STATE_SNOW:
            if (battleCtx->fieldConditionsMask & FIELD_CONDITION_SNOW) {
                if ((battleCtx->fieldConditionsMask & FIELD_CONDITION_SNOW_PERM) == FALSE
                    && --battleCtx->fieldConditions.weatherTurns == 0) {
                    PrepareSubroutineSequence(battleCtx, subscript_snow_end);
                } else {
                    battleCtx->msgBuffer.id = BattleStrings_Text_SnowContinuesToFall;
                    battleCtx->msgBuffer.tags = TAG_NONE;

                    PrepareSubroutineSequence(battleCtx, subscript_weather_continues);
                }

                // there is no snow animation: reuse the hail one
                battleCtx->scriptTemp = BATTLE_ANIMATION_WEATHER_HAIL;
                state = STATE_BREAK_OUT;
            }

            battleCtx->fieldConditionCheckState++;
            break;

        case FIELD_COND_CHECK_STATE_DEEP_FOG:
            if (battleCtx->fieldConditionsMask & FIELD_CONDITION_DEEP_FOG) {
                battleCtx->msgBuffer.id = 813; // "The fog is deep..."
                battleCtx->msgBuffer.tags = TAG_NONE;

                PrepareSubroutineSequence(battleCtx, subscript_weather_continues);

                battleCtx->scriptTemp = BATTLE_ANIMATION_WEATHER_FOG;
                state = STATE_BREAK_OUT;
            }

            battleCtx->fieldConditionCheckState++;
            break;

        case FIELD_COND_CHECK_STATE_GRAVITY:
            if (battleCtx->fieldConditionsMask & FIELD_CONDITION_GRAVITY) {
                battleCtx->fieldConditionsMask -= (1 << FIELD_CONDITION_GRAVITY_SHIFT);

                if ((battleCtx->fieldConditionsMask & FIELD_CONDITION_GRAVITY) == 0) {
                    PrepareSubroutineSequence(battleCtx, subscript_gravity_end);
                    state = STATE_BREAK_OUT;
                }
            }

            battleCtx->fieldConditionCheckState++;
            break;

        case FIELD_COND_CHECK_STATE_MAGIC_ROOM:
            if ((battleCtx->fieldConditions2Mask & FIELD_CONDITION_2_MAGIC_ROOM)
                && battleCtx->magicRoomTurns
                && --battleCtx->magicRoomTurns == 0) {
                PrepareSubroutineSequence(battleCtx, subscript_magic_room_end);
                state = STATE_BREAK_OUT;
            }

            battleCtx->fieldConditionCheckState++;
            break;

        case FIELD_COND_CHECK_STATE_WONDER_ROOM:
            if ((battleCtx->fieldConditions2Mask & FIELD_CONDITION_2_WONDER_ROOM)
                && battleCtx->wonderRoomTurns
                && --battleCtx->wonderRoomTurns == 0) {
                PrepareSubroutineSequence(battleCtx, subscript_wonder_room_end);
                state = STATE_BREAK_OUT;
            }

            battleCtx->fieldConditionCheckState++;
            break;

        case FIELD_COND_CHECK_STATE_ION_DELUGE:
            battleCtx->fieldConditionsMask &= ~FIELD_CONDITION_ION_DELUGE;

            // Fairy Lock: the turn it is used, then the next one
            if (battleCtx->fieldConditions2Mask & FIELD_CONDITION_2_FAIRY_LOCK) {
                battleCtx->fieldConditions2Mask &= ~FIELD_CONDITION_2_FAIRY_LOCK;
            } else if (battleCtx->fieldConditions2Mask & FIELD_CONDITION_2_FAIRY_LOCK_START) {
                battleCtx->fieldConditions2Mask &= ~FIELD_CONDITION_2_FAIRY_LOCK_START;
                battleCtx->fieldConditions2Mask |= FIELD_CONDITION_2_FAIRY_LOCK;
            }

            // Electrify and Powder only last for the turn; Laser Focus until the end of the next one
            for (int i = 0; i < MAX_BATTLERS; i++) {
                battleCtx->battleMons[i].moveEffectsData.electrified = FALSE;
                battleCtx->battleMons[i].moveEffectsData.powdered = FALSE;

                if (battleCtx->battleMons[i].moveEffectsData.laserFocusTurns) {
                    battleCtx->battleMons[i].moveEffectsData.laserFocusTurns--;
                }
            }
            battleCtx->fieldConditionCheckState++;
            break;

        case FIELD_COND_CHECK_STATE_TERRAIN:
            if (battleCtx->terrain != TERRAIN_NONE
                && battleCtx->terrainTurns
                && --battleCtx->terrainTurns == 0) {
                PrepareSubroutineSequence(battleCtx, subscript_handle_terrain_end);
                state = STATE_BREAK_OUT;
            }

            battleCtx->fieldConditionCheckState++;
            break;

        case FIELD_COND_CHECK_END:
            state = STATE_DONE;
            break;
        }
    } while (state == STATE_PROCESSING);

    if (state == STATE_BREAK_OUT) {
        BattleController_EmitClearMessageBox(battleSys);
    }

    if (state == STATE_DONE) {
        battleCtx->fieldConditionCheckState = FIELD_COND_CHECK_START;
        battleCtx->command = BATTLE_CONTROL_CHECK_MON_CONDITIONS;
    }
}

enum MonCondCheckState {
    MON_COND_CHECK_START = 0,

    MON_COND_CHECK_STATE_INGRAIN = MON_COND_CHECK_START,
    MON_COND_CHECK_STATE_AQUA_RING,
    MON_COND_CHECK_STATE_SEA_OF_FIRE,
    MON_COND_CHECK_STATE_GRASSY_TERRAIN,
    MON_COND_CHECK_STATE_ABILITY,
    MON_COND_CHECK_STATE_USE_ITEM,
    MON_COND_CHECK_STATE_LEFTOVERS,
    MON_COND_CHECK_STATE_LEECH_SEED,
    MON_COND_CHECK_STATE_POISON,
    MON_COND_CHECK_STATE_TOXIC,
    MON_COND_CHECK_STATE_BURN,
    MON_COND_CHECK_STATE_NIGHTMARE,
    MON_COND_CHECK_STATE_CURSE,
    MON_COND_CHECK_STATE_BIND,
    MON_COND_CHECK_STATE_OCTOLOCK,
    MON_COND_CHECK_STATE_SALT_CURE,
    MON_COND_CHECK_STATE_SYRUP_BOMB,
    MON_COND_CHECK_STATE_SKY_DROP,
    MON_COND_CHECK_STATE_BAD_DREAMS,
    MON_COND_CHECK_STATE_UPROAR,
    MON_COND_CHECK_STATE_THRASH,
    MON_COND_CHECK_STATE_DISABLE,
    MON_COND_CHECK_STATE_ENCORE,
    MON_COND_CHECK_STATE_LOCK_ON,
    MON_COND_CHECK_STATE_CHARGE,
    MON_COND_CHECK_STATE_TAUNT,
    MON_COND_CHECK_STATE_MAGNET_RISE,
    MON_COND_CHECK_STATE_TELEKINESIS,
    MON_COND_CHECK_STATE_HEAL_BLOCK,
    MON_COND_CHECK_STATE_EMBARGO,
    MON_COND_CHECK_STATE_YAWN,
    MON_COND_CHECK_STATE_ITEM_CONDITION,
    MON_COND_CHECK_STATE_ITEM_DETRIMENTAL_EFFECT,

    MON_COND_CHECK_END
};

static void BattleControllerPlayer_CheckMonConditions(BattleSystem *battleSys, BattleContext *battleCtx)
{
    u8 state = STATE_PROCESSING;
    int maxBattlers = BattleSystem_GetMaxBattlers(battleSys);

    // Explicit `== TRUE` is needed to match on these.
    if (BattleControllerPlayer_AnyFainted(battleCtx, battleCtx->command, battleCtx->command, 1) == TRUE
        || BattleControllerPlayer_AnyExpPayout(battleCtx, battleCtx->command, battleCtx->command) == TRUE
        || BattleControllerPlayer_CheckBattleOver(battleSys, battleCtx) == TRUE) {
        return;
    }

    int i, battler;
    while (battleCtx->monConditionCheckTemp < maxBattlers) {
        battler = battleCtx->monSpeedOrder[battleCtx->monConditionCheckTemp];

        if (battleCtx->battlersSwitchingMask & FlagIndex(battler)) {
            battleCtx->monConditionCheckTemp++;
            continue;
        }

        switch (battleCtx->monConditionCheckState) {
        case MON_COND_CHECK_STATE_INGRAIN:
            if ((battleCtx->battleMons[battler].moveEffectsMask & MOVE_EFFECT_INGRAIN)
                && battleCtx->battleMons[battler].curHP != battleCtx->battleMons[battler].maxHP
                && battleCtx->battleMons[battler].curHP) {
                if (battleCtx->battleMons[battler].moveEffectsData.healBlockTurns) {
                    battleCtx->msgBattlerTemp = battler;
                    LOAD_SUBSEQ(subscript_cannot_heal);
                } else {
                    battleCtx->msgBattlerTemp = battler;
                    LOAD_SUBSEQ(subscript_ingrain_heal);
                }

                battleCtx->commandNext = battleCtx->command;
                battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;

                state = STATE_BREAK_OUT;
            }

            battleCtx->monConditionCheckState++;
            break;

        case MON_COND_CHECK_STATE_SEA_OF_FIRE: // Expansion: 1/8 of max HP to Pokémon that aren't Fire type
            if (battleCtx->seaOfFireTurns[BattleSystem_GetBattlerSide(battleSys, battler)]
                && battleCtx->battleMons[battler].curHP
                && MON_HAS_TYPE(battler, TYPE_FIRE) == FALSE
                && Battler_Ability(battleCtx, battler) != ABILITY_MAGIC_GUARD) {
                battleCtx->msgBattlerTemp = battler;
                battleCtx->hpCalcTemp = -BattleSystem_Divide(battleCtx->battleMons[battler].maxHP, 8);
                PrepareSubroutineSequence(battleCtx, subscript_sea_of_fire_damage);
                state = STATE_BREAK_OUT;
            }

            battleCtx->monConditionCheckState++;
            break;

        case MON_COND_CHECK_STATE_GRASSY_TERRAIN:
            if (battleCtx->terrain == GRASSY_TERRAIN
                && battleCtx->battleMons[battler].curHP
                && battleCtx->battleMons[battler].curHP != battleCtx->battleMons[battler].maxHP
                && battleCtx->battleMons[battler].moveEffectsData.healBlockTurns == 0
                && Battler_IsGrounded(battleCtx, battler)) {
                battleCtx->msgBattlerTemp = battler;
                battleCtx->hpCalcTemp = BattleSystem_Divide(battleCtx->battleMons[battler].maxHP, 16);
                PrepareSubroutineSequence(battleCtx, subscript_handle_field_effects_end_of_turn);
                state = STATE_BREAK_OUT;
            }

            battleCtx->monConditionCheckState++;
            break;

        case MON_COND_CHECK_STATE_AQUA_RING:
            if ((battleCtx->battleMons[battler].moveEffectsMask & MOVE_EFFECT_AQUA_RING)
                && battleCtx->battleMons[battler].curHP != battleCtx->battleMons[battler].maxHP
                && battleCtx->battleMons[battler].curHP) {
                if (battleCtx->battleMons[battler].moveEffectsData.healBlockTurns) {
                    battleCtx->msgBattlerTemp = battler;
                    LOAD_SUBSEQ(subscript_cannot_heal);
                } else {
                    battleCtx->msgBattlerTemp = battler;
                    battleCtx->msgMoveTemp = MOVE_AQUA_RING;
                    battleCtx->hpCalcTemp = BattleSystem_Divide(battleCtx->battleMons[battler].maxHP, 16);
                    LOAD_SUBSEQ(subscript_aqua_ring_heal);
                }

                battleCtx->commandNext = battleCtx->command;
                battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;

                state = STATE_BREAK_OUT;
            }

            battleCtx->monConditionCheckState++;
            break;
        case MON_COND_CHECK_STATE_ABILITY:
            if (BattleSystem_TriggerTurnEndAbility(battleSys, battleCtx, battler) == TRUE) {
                state = STATE_BREAK_OUT;
            }

            battleCtx->monConditionCheckState++;
            break;

        case MON_COND_CHECK_STATE_USE_ITEM:
            if (BattleSystem_TriggerHeldItem(battleSys, battleCtx, battler) == TRUE) {
                state = STATE_BREAK_OUT;
            }

            battleCtx->monConditionCheckState++;
            break;

        case MON_COND_CHECK_STATE_LEFTOVERS:
            if (BattleSystem_TriggerLeftovers(battleSys, battleCtx, battler) == TRUE) {
                state = STATE_BREAK_OUT;
            }

            battleCtx->monConditionCheckState++;
            break;

        case MON_COND_CHECK_STATE_LEECH_SEED:
            if ((battleCtx->battleMons[battler].moveEffectsMask & MOVE_EFFECT_LEECH_SEED)
                && battleCtx->battleMons[battleCtx->battleMons[battler].moveEffectsMask & MOVE_EFFECT_LEECH_SEED_RECIPIENT].curHP
                && Battler_Ability(battleCtx, battler) != ABILITY_MAGIC_GUARD
                && battleCtx->battleMons[battler].curHP) {
                battleCtx->msgAttacker = battleCtx->battleMons[battler].moveEffectsMask & MOVE_EFFECT_LEECH_SEED_RECIPIENT;
                battleCtx->msgDefender = battler;

                PrepareSubroutineSequence(battleCtx, subscript_leech_seed_effect);
                state = STATE_BREAK_OUT;
            }

            battleCtx->monConditionCheckState++;
            break;

        case MON_COND_CHECK_STATE_POISON:
            if ((battleCtx->battleMons[battler].status & MON_CONDITION_POISON) && battleCtx->battleMons[battler].curHP) {
                battleCtx->msgBattlerTemp = battler;
                battleCtx->hpCalcTemp = BattleSystem_Divide(battleCtx->battleMons[battler].maxHP * -1, 8);

                PrepareSubroutineSequence(battleCtx, subscript_poison_damage);
                state = STATE_BREAK_OUT;
            }

            battleCtx->monConditionCheckState++;
            break;

        case MON_COND_CHECK_STATE_TOXIC:
            if ((battleCtx->battleMons[battler].status & MON_CONDITION_TOXIC) && battleCtx->battleMons[battler].curHP) {
                battleCtx->msgBattlerTemp = battler;
                battleCtx->hpCalcTemp = BattleSystem_Divide(battleCtx->battleMons[battler].maxHP, 16);

                // If we're not already at the maximum Toxic stage, increment the counter
                if ((battleCtx->battleMons[battler].status & MON_CONDITION_TOXIC_COUNTER) != MON_CONDITION_TOXIC_COUNTER) {
                    battleCtx->battleMons[battler].status += MON_CONDITION_TOXIC_COUNT_INC;
                }

                battleCtx->hpCalcTemp *= ((battleCtx->battleMons[battler].status & MON_CONDITION_TOXIC_COUNTER) >> 8);
                battleCtx->hpCalcTemp *= -1;

                PrepareSubroutineSequence(battleCtx, subscript_poison_damage);
                state = STATE_BREAK_OUT;
            }

            battleCtx->monConditionCheckState++;
            break;

        case MON_COND_CHECK_STATE_BURN:
            if ((battleCtx->battleMons[battler].status & MON_CONDITION_BURN) && battleCtx->battleMons[battler].curHP) {
                battleCtx->msgBattlerTemp = battler;

                PrepareSubroutineSequence(battleCtx, subscript_burn_damage);
                state = STATE_BREAK_OUT;
            }

            battleCtx->monConditionCheckState++;
            break;

        case MON_COND_CHECK_STATE_NIGHTMARE:
            if ((battleCtx->battleMons[battler].statusVolatile & VOLATILE_CONDITION_NIGHTMARE) && battleCtx->battleMons[battler].curHP) {
                if (battleCtx->battleMons[battler].status & MON_CONDITION_SLEEP) {
                    battleCtx->msgBattlerTemp = battler;

                    PrepareSubroutineSequence(battleCtx, subscript_nightmare_effect);
                    state = STATE_BREAK_OUT;
                } else {
                    battleCtx->battleMons[battler].statusVolatile &= ~VOLATILE_CONDITION_NIGHTMARE;
                }
            }

            battleCtx->monConditionCheckState++;
            break;

        case MON_COND_CHECK_STATE_CURSE:
            if ((battleCtx->battleMons[battler].statusVolatile & VOLATILE_CONDITION_CURSE) && battleCtx->battleMons[battler].curHP) {
                battleCtx->msgBattlerTemp = battler;

                PrepareSubroutineSequence(battleCtx, subscript_curse_damage);
                state = STATE_BREAK_OUT;
            }

            battleCtx->monConditionCheckState++;
            break;

        case MON_COND_CHECK_STATE_BIND:
            if ((battleCtx->battleMons[battler].statusVolatile & VOLATILE_CONDITION_BIND) && battleCtx->battleMons[battler].curHP) {
                battleCtx->battleMons[battler].statusVolatile -= (1 << VOLATILE_CONDITION_BIND_SHIFT);

                if (battleCtx->battleMons[battler].statusVolatile & VOLATILE_CONDITION_BIND) {
                    battleCtx->hpCalcTemp = BattleSystem_Divide(battleCtx->battleMons[battler].maxHP * -1, 16);
                    LOAD_SUBSEQ(subscript_bind_effect);
                } else {
                    LOAD_SUBSEQ(subscript_bind_end);
                }

                battleCtx->msgMoveTemp = battleCtx->battleMons[battler].moveEffectsData.bindingMove;
                battleCtx->msgBattlerTemp = battler;
                battleCtx->commandNext = battleCtx->command;
                battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;

                state = STATE_BREAK_OUT;
            }

            battleCtx->monConditionCheckState++;
            break;

        case MON_COND_CHECK_STATE_OCTOLOCK:
            if (battleCtx->battleMons[battler].moveEffectsData.octolocked && battleCtx->battleMons[battler].curHP) {
                battleCtx->msgBattlerTemp = battler;
                // the stat drops come from the Octolock user (Mist, Clear Body...)
                battleCtx->attacker = battleCtx->battleMons[battler].moveEffectsData.octolockedBy;
                LOAD_SUBSEQ(subscript_octolock_end_turn);
                battleCtx->commandNext = battleCtx->command;
                battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;

                state = STATE_BREAK_OUT;
            }

            battleCtx->monConditionCheckState++;
            break;

        case MON_COND_CHECK_STATE_SALT_CURE: // Expansion: 1/8 of max HP (1/4 for Water / Steel types)
            if (battleCtx->battleMons[battler].moveEffectsData.saltCured
                && battleCtx->battleMons[battler].curHP
                && Battler_Ability(battleCtx, battler) != ABILITY_MAGIC_GUARD) {
                battleCtx->msgBattlerTemp = battler;
                battleCtx->hpCalcTemp = -BattleSystem_Divide(battleCtx->battleMons[battler].maxHP,
                    (MON_HAS_TYPE(battler, TYPE_WATER) || MON_HAS_TYPE(battler, TYPE_STEEL)) ? 4 : 8);
                PrepareSubroutineSequence(battleCtx, subscript_salt_cure_damage);
                state = STATE_BREAK_OUT;
            }

            battleCtx->monConditionCheckState++;
            break;

        case MON_COND_CHECK_STATE_SYRUP_BOMB: // Expansion: Speed -1, coming from the Syrup Bomb user
            if (battleCtx->syrupBombTurns[battler]) {
                battleCtx->syrupBombTurns[battler]--;
                if (battleCtx->battleMons[battler].curHP) {
                    battleCtx->msgBattlerTemp = battler;
                    battleCtx->attacker = battleCtx->syrupBombBy[battler];
                    LOAD_SUBSEQ(subscript_syrup_bomb_speed);
                    battleCtx->commandNext = battleCtx->command;
                    battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;

                    state = STATE_BREAK_OUT;
                }
            }

            battleCtx->monConditionCheckState++;
            break;

        case MON_COND_CHECK_STATE_SKY_DROP: // Expansion: the holder fainted, left or couldn't finish Sky Drop
            if (battleCtx->skyDropHolder[battler]) {
                int holder = battleCtx->skyDropHolder[battler] - 1;
                if (battleCtx->battleMons[holder].curHP == 0
                    || (battleCtx->battleMons[holder].statusVolatile & VOLATILE_CONDITION_MOVE_LOCKED) == FALSE
                    || battleCtx->skyDropTarget[holder] != battler + 1) {
                    if (battleCtx->skyDropTarget[holder] == battler + 1) {
                        battleCtx->skyDropTarget[holder] = 0;
                    }
                    battleCtx->skyDropHolder[battler] = 0;
                    battleCtx->battleMons[battler].moveEffectsMask &= ~MOVE_EFFECT_AIRBORNE;
                    if (battleCtx->battleMons[battler].curHP) {
                        battleCtx->msgBattlerTemp = battler;
                        LOAD_SUBSEQ(subscript_sky_drop_freed);
                        battleCtx->commandNext = battleCtx->command;
                        battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;

                        state = STATE_BREAK_OUT;
                    }
                }
            }

            battleCtx->monConditionCheckState++;
            break;

        case MON_COND_CHECK_STATE_BAD_DREAMS:
            battleCtx->scriptTemp = BattleSystem_CountAbility(battleSys, battleCtx, COUNT_ALIVE_BATTLERS_THEIR_SIDE_FLAG, battler, ABILITY_BAD_DREAMS);

            if ((battleCtx->battleMons[battler].status & MON_CONDITION_SLEEP)
                && Battler_Ability(battleCtx, battler) != ABILITY_MAGIC_GUARD
                && battleCtx->battleMons[battler].curHP
                && battleCtx->scriptTemp) {
                battleCtx->hpCalcTemp = BattleSystem_Divide(battleCtx->battleMons[battler].maxHP * -1, 8);

                LOAD_SUBSEQ(subscript_bad_dreams);
                battleCtx->battleStatusMask |= SYSCTL_SKIP_SPRITE_BLINK;
                battleCtx->msgBattlerTemp = battler;
                battleCtx->commandNext = battleCtx->command;
                battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;

                state = STATE_BREAK_OUT;
            }

            battleCtx->monConditionCheckState++;
            break;

        case MON_COND_CHECK_STATE_UPROAR:
            if (battleCtx->battleMons[battler].statusVolatile & VOLATILE_CONDITION_UPROAR) {
                u8 j;
                for (j = 0; j < maxBattlers; j++) {
                    if ((battleCtx->battleMons[j].status & MON_CONDITION_SLEEP)
                        && battleCtx->battleMons[j].curHP
                        && Battler_Ability(battleCtx, j) != ABILITY_SOUNDPROOF) {
                        battleCtx->msgBattlerTemp = j;
                        PrepareSubroutineSequence(battleCtx, subscript_wake_up);
                        break;
                    }
                }

                if (j != maxBattlers) {
                    state = STATE_DONE;
                    break;
                }

                battleCtx->battleMons[battler].statusVolatile -= (1 << VOLATILE_CONDITION_UPROAR_SHIFT);

                if (BattleContext_MoveFailed(battleCtx, battler)) {
                    i = subscript_uproar_end;
                    battleCtx->battleMons[battler].statusVolatile &= ~VOLATILE_CONDITION_UPROAR;
                    battleCtx->fieldConditionsMask &= ((FlagIndex(battler) << FIELD_CONDITION_UPROAR_SHIFT) ^ 0xFFFFFFFF);
                } else if (battleCtx->battleMons[battler].statusVolatile & VOLATILE_CONDITION_UPROAR) {
                    i = subscript_uproar_continues;
                } else {
                    i = subscript_uproar_end;
                    battleCtx->battleMons[battler].statusVolatile &= ~VOLATILE_CONDITION_UPROAR;
                    battleCtx->fieldConditionsMask &= ((FlagIndex(battler) << FIELD_CONDITION_UPROAR_SHIFT) ^ 0xFFFFFFFF);
                }

                battleCtx->msgBattlerTemp = battler;
                PrepareSubroutineSequence(battleCtx, i);
                state = STATE_BREAK_OUT;
            }

            if (state != STATE_DONE) {
                battleCtx->monConditionCheckState++;
            }
            break;

        case MON_COND_CHECK_STATE_THRASH:
            if (battleCtx->battleMons[battler].statusVolatile & VOLATILE_CONDITION_THRASH) {
                battleCtx->battleMons[battler].statusVolatile -= (1 << VOLATILE_CONDITION_THRASH_SHIFT);

                if (BattleContext_MoveFailed(battleCtx, battler)) {
                    battleCtx->battleMons[battler].statusVolatile &= ~VOLATILE_CONDITION_THRASH;
                } else if ((battleCtx->battleMons[battler].statusVolatile & VOLATILE_CONDITION_THRASH) == FALSE
                    && (battleCtx->battleMons[battler].statusVolatile & VOLATILE_CONDITION_CONFUSION) == FALSE) {
                    battleCtx->sideEffectMon = battler;

                    PrepareSubroutineSequence(battleCtx, subscript_thrash_end);
                    state = STATE_BREAK_OUT;
                }
            }

            battleCtx->monConditionCheckState++;
            break;

        case MON_COND_CHECK_STATE_DISABLE:
            if (battleCtx->battleMons[battler].moveEffectsData.disabledMove) {
                for (i = 0; i < MAX_BATTLERS; i++) {
                    if (battleCtx->battleMons[battler].moveEffectsData.disabledMove == battleCtx->battleMons[battler].moves[i]) {
                        break;
                    }
                }

                if (i == MAX_BATTLERS) {
                    battleCtx->battleMons[battler].moveEffectsData.disabledTurns = 0;
                }

                if (battleCtx->battleMons[battler].moveEffectsData.disabledTurns) {
                    battleCtx->battleMons[battler].moveEffectsData.disabledTurns--;
                } else {
                    battleCtx->battleMons[battler].moveEffectsData.disabledMove = 0;
                    battleCtx->msgBattlerTemp = battler;

                    PrepareSubroutineSequence(battleCtx, subscript_disable_end);
                    state = STATE_BREAK_OUT;
                }
            }

            battleCtx->monConditionCheckState++;
            break;

        case MON_COND_CHECK_STATE_ENCORE:
            if (battleCtx->battleMons[battler].moveEffectsData.encoredMove) {
                for (i = 0; i < MAX_BATTLERS; i++) {
                    if (battleCtx->battleMons[battler].moveEffectsData.encoredMove == battleCtx->battleMons[battler].moves[i]) {
                        break;
                    }
                }

                // this chain is kind of ugly, but it does not match unless it is structured this way
                if (i == MAX_BATTLERS || (i != MAX_BATTLERS && battleCtx->battleMons[battler].ppCur[i] == 0)) {
                    battleCtx->battleMons[battler].moveEffectsData.encoredTurns = 0;
                }

                if (battleCtx->battleMons[battler].moveEffectsData.encoredTurns) {
                    battleCtx->battleMons[battler].moveEffectsData.encoredTurns--;
                } else {
                    battleCtx->battleMons[battler].moveEffectsData.encoredMove = 0;
                    battleCtx->msgBattlerTemp = battler;

                    PrepareSubroutineSequence(battleCtx, subscript_encore_end);
                    state = STATE_BREAK_OUT;
                }
            }

            battleCtx->monConditionCheckState++;
            break;

        case MON_COND_CHECK_STATE_LOCK_ON:
            if (battleCtx->battleMons[battler].moveEffectsMask & MOVE_EFFECT_LOCK_ON) {
                battleCtx->battleMons[battler].moveEffectsMask -= (1 << MOVE_EFFECT_LOCK_ON_SHIFT);
            }

            battleCtx->monConditionCheckState++;
            break;

        case MON_COND_CHECK_STATE_CHARGE:
            if (battleCtx->battleMons[battler].moveEffectsData.chargedTurns
                && --battleCtx->battleMons[battler].moveEffectsData.chargedTurns == 0) {
                battleCtx->battleMons[battler].moveEffectsMask &= ~MOVE_EFFECT_CHARGE;
            }

            battleCtx->monConditionCheckState++;
            break;

        case MON_COND_CHECK_STATE_TAUNT:
            if (battleCtx->battleMons[battler].moveEffectsData.throatChopTurns) {
                battleCtx->battleMons[battler].moveEffectsData.throatChopTurns--;
            }

            if (battleCtx->battleMons[battler].moveEffectsData.tauntedTurns
                && --battleCtx->battleMons[battler].moveEffectsData.tauntedTurns == 0) {
                battleCtx->msgBattlerTemp = battler;

                PrepareSubroutineSequence(battleCtx, subscript_taunt_end);
                state = STATE_BREAK_OUT;
            }

            battleCtx->monConditionCheckState++;
            break;

        case MON_COND_CHECK_STATE_MAGNET_RISE:
            if (battleCtx->battleMons[battler].moveEffectsData.magnetRiseTurns
                && --battleCtx->battleMons[battler].moveEffectsData.magnetRiseTurns == 0) {
                battleCtx->msgBattlerTemp = battler;

                PrepareSubroutineSequence(battleCtx, subscript_magnet_rise_end);
                state = STATE_BREAK_OUT;
            }

            battleCtx->monConditionCheckState++;
            break;

        case MON_COND_CHECK_STATE_TELEKINESIS:
            if (battleCtx->battleMons[battler].moveEffectsData.telekinesisTurns) {
                if (battleCtx->fieldConditionsMask & FIELD_CONDITION_GRAVITY) {
                    // Gravity brings it down
                    battleCtx->battleMons[battler].moveEffectsData.telekinesisTurns = 0;
                } else if (--battleCtx->battleMons[battler].moveEffectsData.telekinesisTurns == 0
                    && battleCtx->battleMons[battler].curHP) {
                    battleCtx->msgBattlerTemp = battler;

                    PrepareSubroutineSequence(battleCtx, subscript_telekinesis_end);
                    state = STATE_BREAK_OUT;
                }
            }

            battleCtx->monConditionCheckState++;
            break;

        case MON_COND_CHECK_STATE_HEAL_BLOCK:
            if (battleCtx->battleMons[battler].moveEffectsData.healBlockTurns
                && --battleCtx->battleMons[battler].moveEffectsData.healBlockTurns == 0) {
                battleCtx->msgBattlerTemp = battler;

                PrepareSubroutineSequence(battleCtx, subscript_heal_block_end);
                state = STATE_BREAK_OUT;
            }

            battleCtx->monConditionCheckState++;
            break;

        case MON_COND_CHECK_STATE_EMBARGO:
            if (battleCtx->battleMons[battler].moveEffectsData.embargoTurns
                && --battleCtx->battleMons[battler].moveEffectsData.embargoTurns == 0) {
                battleCtx->msgBattlerTemp = battler;

                PrepareSubroutineSequence(battleCtx, subscript_embargo_end);
                state = STATE_BREAK_OUT;
            }

            battleCtx->monConditionCheckState++;
            break;

        case MON_COND_CHECK_STATE_YAWN:
            if (battleCtx->battleMons[battler].moveEffectsMask & MOVE_EFFECT_YAWN) {
                battleCtx->battleMons[battler].moveEffectsMask -= (1 << MOVE_EFFECT_YAWN_SHIFT);

                if ((battleCtx->battleMons[battler].moveEffectsMask & MOVE_EFFECT_YAWN) == FALSE) {
                    battleCtx->sideEffectMon = battler;
                    battleCtx->sideEffectType = SIDE_EFFECT_TYPE_MOVE_EFFECT;

                    PrepareSubroutineSequence(battleCtx, subscript_fall_asleep);
                    state = STATE_BREAK_OUT;
                }
            }

            battleCtx->monConditionCheckState++;
            break;

        case MON_COND_CHECK_STATE_ITEM_CONDITION:
            int nextSeq;
            if (BattleSystem_TriggerHeldItemOnStatus(battleSys, battleCtx, battler, &nextSeq) == TRUE) {
                battleCtx->msgBattlerTemp = battler;

                PrepareSubroutineSequence(battleCtx, nextSeq);
                state = STATE_BREAK_OUT;
            }

            battleCtx->monConditionCheckState++;
            break;

        case MON_COND_CHECK_STATE_ITEM_DETRIMENTAL_EFFECT:
            if (BattleSystem_TriggerDetrimentalHeldItem(battleSys, battleCtx, battler) == TRUE) {
                state = STATE_BREAK_OUT;
            }

            battleCtx->monConditionCheckState++;
            break;

        case MON_COND_CHECK_END:
            battleCtx->monConditionCheckState = MON_COND_CHECK_START;
            battleCtx->monConditionCheckTemp++;
            break;
        }

        if (state) {
            BattleController_EmitClearMessageBox(battleSys);
            return;
        }
    }

    battleCtx->monConditionCheckState = MON_COND_CHECK_START;
    battleCtx->monConditionCheckTemp = 0;
    battleCtx->command = BATTLE_CONTROL_CHECK_SIDE_CONDITIONS;
}

enum SideCondCheckState {
    SIDE_COND_CHECK_START = 0,

    SIDE_COND_CHECK_STATE_FUTURE_SIGHT = SIDE_COND_CHECK_START,
    SIDE_COND_CHECK_STATE_PERISH_SONG,
    SIDE_COND_CHECK_STATE_TRICK_ROOM,

    SIDE_COND_CHECK_END
};

static void BattleControllerPlayer_CheckSideConditions(BattleSystem *battleSys, BattleContext *battleCtx)
{
    int maxBattlers = BattleSystem_GetMaxBattlers(battleSys);

    if (BattleControllerPlayer_AnyFainted(battleCtx, battleCtx->command, battleCtx->command, 1) == TRUE) {
        return;
    }

    BattleController_EmitClearMessageBox(battleSys);

    int battler;
    switch (battleCtx->sideConditionCheckState) {
    case SIDE_COND_CHECK_STATE_FUTURE_SIGHT:
        while (battleCtx->sideConditionCheckTemp < maxBattlers) {
            battler = battleCtx->monSpeedOrder[battleCtx->sideConditionCheckTemp];
            if (battleCtx->battlersSwitchingMask & FlagIndex(battler)) {
                battleCtx->sideConditionCheckTemp++;
                continue;
            }

            battleCtx->sideConditionCheckTemp++;
            if (battleCtx->fieldConditions.futureSightTurns[battler]
                && --battleCtx->fieldConditions.futureSightTurns[battler] == FALSE
                && battleCtx->battleMons[battler].curHP) {
                battleCtx->sideConditionsMask[BattleSystem_GetBattlerSide(battleSys, battler)] &= ~SIDE_CONDITION_FUTURE_SIGHT;

                battleCtx->msgBuffer.id = 475;
                battleCtx->msgBuffer.tags = TAG_NICKNAME_MOVE;
                battleCtx->msgBuffer.params[0] = BattleSystem_NicknameTag(battleCtx, battler);
                battleCtx->msgBuffer.params[1] = battleCtx->fieldConditions.futureSightMove[battler];

                battleCtx->msgBattlerTemp = battler;
                battleCtx->msgAttacker = battleCtx->fieldConditions.futureSightAttacker[battler];
                battleCtx->msgMoveTemp = battleCtx->fieldConditions.futureSightMove[battler];
                battleCtx->hpCalcTemp = battleCtx->fieldConditions.futureSightDamage[battler];

                PrepareSubroutineSequence(battleCtx, subscript_future_sight_damage);
                return;
            }
        }

        battleCtx->sideConditionCheckState++;
        battleCtx->sideConditionCheckTemp = 0;
        // fall-through

    case SIDE_COND_CHECK_STATE_PERISH_SONG:
        while (battleCtx->sideConditionCheckTemp < maxBattlers) {
            battler = battleCtx->monSpeedOrder[battleCtx->sideConditionCheckTemp];
            if (battleCtx->battlersSwitchingMask & FlagIndex(battler)) {
                battleCtx->sideConditionCheckTemp++;
                continue;
            }

            battleCtx->sideConditionCheckTemp++;
            if (battleCtx->battleMons[battler].moveEffectsMask & MOVE_EFFECT_PERISH_SONG) {
                if (battleCtx->battleMons[battler].moveEffectsData.perishSongTurns == 0) {
                    battleCtx->battleMons[battler].moveEffectsMask &= ~MOVE_EFFECT_PERISH_SONG;

                    battleCtx->msgTemp = battleCtx->battleMons[battler].moveEffectsData.perishSongTurns;
                    battleCtx->hpCalcTemp = battleCtx->battleMons[battler].curHP * -1;
                    battleCtx->battleStatusMask |= SYSCTL_SKIP_SPRITE_BLINK;
                } else {
                    battleCtx->msgTemp = battleCtx->battleMons[battler].moveEffectsData.perishSongTurns;
                    battleCtx->battleMons[battler].moveEffectsData.perishSongTurns--;
                }

                battleCtx->msgBattlerTemp = battler;
                PrepareSubroutineSequence(battleCtx, subscript_continue_perish_song);
                return;
            }
        }

        battleCtx->sideConditionCheckState++;
        battleCtx->sideConditionCheckTemp = 0;
        // fall-through

    case SIDE_COND_CHECK_STATE_TRICK_ROOM:
        if (battleCtx->fieldConditionsMask & FIELD_CONDITION_TRICK_ROOM) {
            battleCtx->fieldConditionsMask -= (1 << FIELD_CONDITION_TRICK_ROOM_SHIFT);
            if ((battleCtx->fieldConditionsMask & FIELD_CONDITION_TRICK_ROOM) == FALSE) {
                PrepareSubroutineSequence(battleCtx, subscript_trick_room_end);
                return;
            }
        }

        battleCtx->sideConditionCheckState++;
        battleCtx->sideConditionCheckTemp = 0;
        break;

    default:
        break;
    }

    battleCtx->sideConditionCheckState = SIDE_COND_CHECK_START;
    battleCtx->sideConditionCheckTemp = 0;
    battleCtx->command = BATTLE_CONTROL_TURN_END;
}

static void BattleControllerPlayer_TurnEnd(BattleSystem *battleSys, BattleContext *battleCtx)
{
    if (BattleControllerPlayer_AnyExpPayout(battleCtx, battleCtx->command, battleCtx->command) == TRUE
        || BattleControllerPlayer_CheckBattleOver(battleSys, battleCtx) == TRUE
        || BattleControllerPlayer_ReplaceFainted(battleSys, battleCtx) == TRUE) {
        return;
    }

    battleCtx->totalTurns++;
    battleCtx->meFirstTurnOrder++;

    // Expansion: per-turn move tracking (Fusion Flare / Fusion Bolt, Round, Echoed Voice)
    battleCtx->lastSuccessfulMoveThisTurn = MOVE_NONE;
    for (int i = 0; i < MAX_BATTLERS; i++) {
        battleCtx->pledgeCombo[i] = MOVE_NONE;
    }
    battleCtx->roundUsedThisTurn = FALSE;
    battleCtx->statRaisedThisTurn = 0;
    if (battleCtx->echoedVoiceUsedThisTurn) {
        if (battleCtx->echoedVoiceCounter < 4) {
            battleCtx->echoedVoiceCounter++;
        }
    } else {
        battleCtx->echoedVoiceCounter = 0;
    }
    battleCtx->echoedVoiceUsedThisTurn = FALSE;

    BattleContext_Init(battleCtx);
    BattleSystem_SetupNextTurn(battleSys, battleCtx);

    battleCtx->command = BATTLE_CONTROL_TRAINER_MESSAGE;
}

static void BattleControllerPlayer_FightCommand(BattleSystem *battleSys, BattleContext *battleCtx)
{
    BOOL randomizeTarget = FALSE;
    battleCtx->attacker = battleCtx->battlerActionOrder[battleCtx->turnOrderCounter];

    if (ATTACKER_TURN_FLAGS.struggling) {
        battleCtx->moveTemp = MOVE_STRUGGLE;
        randomizeTarget = TRUE;
    } else if (ATTACKING_MON.moveEffectsData.encoredMove
        && ATTACKING_MON.moveEffectsData.encoredMove == ATTACKING_MON.moves[ATTACKING_MON.moveEffectsData.encoredMoveSlot]) {
        // Attacker is locked into one of its moves by Encore
        battleCtx->moveTemp = ATTACKING_MON.moveEffectsData.encoredMove;
        randomizeTarget = TRUE;
    } else if (ATTACKING_MON.moveEffectsData.encoredMove
        && ATTACKING_MON.moveEffectsData.encoredMove != ATTACKING_MON.moves[ATTACKING_MON.moveEffectsData.encoredMoveSlot]) {
        // Attacker is Encored, but does not actually know the move in the Encored slot. This can
        // happen if the attacker is Encored into something like Metronome. Note that this means
        // that if the attacker is Encored into a Metronome'd move that it knows, it will not be
        // forced to use that move the following turn.
        battleCtx->moveTemp = ATTACKING_MON.moves[ATTACKING_MON.moveEffectsData.encoredMoveSlot];
        ATTACKING_MON.moveEffectsData.encoredMove = MOVE_NONE;
        ATTACKING_MON.moveEffectsData.encoredMoveSlot = 0;
        ATTACKING_MON.moveEffectsData.encoredTurns = 0;
        randomizeTarget = TRUE;
    } else if (Battler_CanPickCommand(battleCtx, battleCtx->attacker) == FALSE) {
        // Relock the attacker into its move. There should be no override here, as the attacker
        // should not have been able to choose any input.
        battleCtx->moveTemp = battleCtx->moveLockedInto[battleCtx->attacker];
    } else if (battleCtx->moveSelected[battleCtx->attacker] != ATTACKING_MON.moves[battleCtx->moveSlot[battleCtx->attacker]]) {
        // If the attacker somehow selected a move that it does not know, prefer the move that's
        // actually in the chosen slot.
        battleCtx->moveTemp = ATTACKING_MON.moves[battleCtx->moveSlot[battleCtx->attacker]];
        randomizeTarget = TRUE;
    } else {
        battleCtx->moveTemp = ATTACKING_MON.moves[battleCtx->moveSlot[battleCtx->attacker]];
    }

    battleCtx->moveCur = battleCtx->moveTemp;
    battleCtx->command = BATTLE_CONTROL_BEFORE_MOVE;
    battleCtx->defender = BattleSystem_Defender(battleSys, battleCtx, battleCtx->attacker, battleCtx->moveTemp, randomizeTarget, 0);

    BattleController_EmitClearMessageBox(battleSys);
}

static void BattleControllerPlayer_ItemCommand(BattleSystem *battleSys, BattleContext *battleCtx)
{
    battleCtx->attacker = battleCtx->battlerActionOrder[battleCtx->turnOrderCounter];
    battleCtx->defender = BattleSystem_RandomOpponent(battleSys, battleCtx, battleCtx->attacker);

    BattleItemUse *used = (BattleItemUse *)&battleCtx->battlerActions[battleCtx->attacker][BATTLE_ACTION_TEMP_VALUE];
    int nextSeq;
    if (BattleSystem_GetBattlerSide(battleSys, battleCtx->attacker)) {
        switch (battleCtx->aiContext.usedItemType[battleCtx->attacker >> 1]) {
        case ITEM_AI_CATEGORY_FULL_RESTORE:
            nextSeq = subscript_use_full_restore;
            break;

        case ITEM_AI_CATEGORY_RECOVER_HP:
            nextSeq = subscript_use_potion;
            break;

        case ITEM_AI_CATEGORY_RECOVER_STATUS:
            if ((battleCtx->aiContext.usedItemCondition[battleCtx->attacker >> 1] & ITEM_RECOVER_CONFUSION)
                && (battleCtx->aiContext.usedItemCondition[battleCtx->attacker >> 1] & ITEM_RECOVER_FULL)) {
                battleCtx->msgTemp = 6;
            } else {
                battleCtx->msgTemp = LowestBit(battleCtx->aiContext.usedItemCondition[battleCtx->attacker >> 1]);
            }

            nextSeq = subscript_use_status_recovery;
            break;

        case ITEM_AI_CATEGORY_STAT_BOOSTER:
            battleCtx->msgTemp = battleCtx->aiContext.usedItemCondition[battleCtx->attacker >> 1];
            nextSeq = subscript_use_stat_booster;
            break;

        case ITEM_AI_CATEGORY_GUARD_SPEC:
            nextSeq = subscript_use_guard_spec;
            break;
        }

        battleCtx->msgItemTemp = battleCtx->aiContext.usedItem[battleCtx->attacker >> 1];
    } else {
        switch (used->category) {
        case ITEM_BATTLE_CATEGORY_RECOVER_STATUS:
        case ITEM_BATTLE_CATEGORY_RECOVER_HP:
        case ITEM_BATTLE_CATEGORY_BATTLE_ITEMS:
            if (used->item == ITEM_POKE_DOLL || used->item == ITEM_FLUFFY_TAIL) {
                nextSeq = subscript_escape_item;
            } else {
                nextSeq = subscript_battle_item;
            }

            break;

        case ITEM_BATTLE_CATEGORY_POKE_BALLS:
            nextSeq = subscript_throw_pokeball;
            if ((BattleSystem_GetBattleType(battleSys) & BATTLE_TYPE_TRAINER) == FALSE
                && (BattleSystem_GetBattleType(battleSys) & BATTLE_TYPE_CATCH_TUTORIAL) == FALSE) {
                Bag_TryRemoveItem(BattleSystem_GetBag(battleSys), used->item, 1, HEAP_ID_BATTLE);
                Bag_SetLastBattleItemUsed(BattleSystem_GetBagCursor(battleSys), used->item, used->category);
            }

            break;
        }

        battleCtx->msgItemTemp = used->item;
    }

    LOAD_SUBSEQ(nextSeq);
    battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;
    battleCtx->commandNext = BATTLE_CONTROL_MOVE_END;
    battleCtx->moveStatusFlags |= MOVE_STATUS_NO_MORE_WORK;
}

static void BattleControllerPlayer_SwitchCommand(BattleSystem *battleSys, BattleContext *battleCtx)
{
    LOAD_SUBSEQ(subscript_switch_pokemon);

    battleCtx->attacker = battleCtx->battlerActionOrder[battleCtx->turnOrderCounter];
    battleCtx->switchedMon = battleCtx->attacker;
    battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;
    battleCtx->commandNext = BATTLE_CONTROL_CHECK_ANY_FAINTED;
    battleCtx->scriptTemp = 0;
    battleCtx->moveStatusFlags |= MOVE_STATUS_NO_MORE_WORK;
}

static void BattleControllerPlayer_FleeCommand(BattleSystem *battleSys, BattleContext *battleCtx)
{
    battleCtx->attacker = battleCtx->battlerActionOrder[battleCtx->turnOrderCounter];

    if (BattleSystem_GetBattlerSide(battleSys, battleCtx->attacker)
        && (BattleSystem_GetBattleType(battleSys) & BATTLE_TYPE_LINK) == FALSE) {
        if (ATTACKING_MON.statusVolatile & (VOLATILE_CONDITION_BIND | VOLATILE_CONDITION_MEAN_LOOK)) {
            LOAD_SUBSEQ(subscript_enemy_escape_failed);
            battleCtx->scriptCursor = 0;
            battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;
            battleCtx->commandNext = BATTLE_CONTROL_MOVE_END;
        } else {
            LOAD_SUBSEQ(subscript_enemy_escape);
            battleCtx->scriptCursor = 0;
            battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;
            battleCtx->commandNext = BATTLE_CONTROL_FIGHT_END;
        }
    } else {
        if (Battler_CanEscape(battleSys, battleCtx, battleCtx->attacker)) {
            LOAD_SUBSEQ(subscript_escape);
            battleCtx->scriptCursor = 0;
            battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;
            battleCtx->commandNext = BATTLE_CONTROL_FIGHT_END;
        } else {
            LOAD_SUBSEQ(subscript_escape_failed);
            battleCtx->scriptCursor = 0;
            battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;
            battleCtx->commandNext = BATTLE_CONTROL_MOVE_END;
        }
    }
}

static void BattleControllerPlayer_SafariBallCommand(BattleSystem *battleSys, BattleContext *battleCtx)
{
    LOAD_SUBSEQ(subscript_throw_safari_ball);

    battleCtx->attacker = BATTLER_US;
    battleCtx->defender = BATTLER_THEM;
    battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;
    battleCtx->commandNext = BATTLE_CONTROL_MOVE_END;
    battleCtx->msgItemTemp = ITEM_SAFARI_BALL;

    int balls = BattleSystem_GetNumSafariBalls(battleSys) - 1;
    BattleSystem_SetNumSafariBalls(battleSys, balls);
    BattleController_EmitRefreshHPGauge(battleSys, battleCtx, BATTLER_US);
}

static void BattleControllerPlayer_SafariBaitCommand(BattleSystem *battleSys, BattleContext *battleCtx)
{
    LOAD_SUBSEQ(subscript_safari_throw_bait);

    battleCtx->attacker = BATTLER_US;
    battleCtx->defender = BATTLER_THEM;
    battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;
    battleCtx->commandNext = BATTLE_CONTROL_MOVE_END;
    battleCtx->scriptTemp = BattleSystem_RandNext(battleSys) % 10;

    if (battleCtx->safariCatchStage < SAFARI_STAGE_MAX) {
        battleCtx->safariCatchStage++;
    }

    if (battleCtx->scriptTemp != 0) {
        if (battleCtx->safariEscapeCount < SAFARI_STAGE_MAX) {
            battleCtx->safariEscapeCount++;
        }
    }
}

static void BattleControllerPlayer_SafariRockCommand(BattleSystem *battleSys, BattleContext *battleCtx)
{
    LOAD_SUBSEQ(subscript_safari_throw_rock);

    battleCtx->attacker = BATTLER_US;
    battleCtx->defender = BATTLER_THEM;
    battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;
    battleCtx->commandNext = BATTLE_CONTROL_MOVE_END;
    battleCtx->scriptTemp = BattleSystem_RandNext(battleSys) % 10;

    if (battleCtx->safariEscapeCount) {
        battleCtx->safariEscapeCount--;
    }

    if (battleCtx->scriptTemp != 0) {
        battleCtx->msgTemp = 1;

        if (battleCtx->safariCatchStage) {
            battleCtx->safariCatchStage--;
        }
    }
}

static void BattleControllerPlayer_SafariFleeCommand(BattleSystem *battleSys, BattleContext *battleCtx)
{
    LOAD_SUBSEQ(subscript_safari_escape);

    battleCtx->attacker = BATTLER_US;
    battleCtx->defender = BATTLER_THEM;
    battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;
    battleCtx->commandNext = BATTLE_CONTROL_MOVE_END;
}

enum ObedienceCheckResult {
    OBEY_CHECK_SUCCESS = 0,
    OBEY_CHECK_DO_NOTHING,
    OBEY_CHECK_DIFFERENT_MOVE,
    OBEY_CHECK_HIT_SELF
};

/**
 * @brief Check if the attacking battler obeys its trainer.
 *
 * If the obedience check is failed, then nextSeq will be populated with an
 * interjecting subroutine sequence that should be invoked instead of the
 * move that its trainer chose.
 *
 * @param battleSys
 * @param battleCtx
 * @param[out] nextSeq  A subroutine sequence to override the chosen move
 * @return A value from enum ObedienceCheckResult describing the check result
 */
static int BattleControllerPlayer_CheckObedience(BattleSystem *battleSys, BattleContext *battleCtx, int *nextSeq)
{
    int rand1, rand2; // must be defined up here to match
    u8 maxLevel = 0;
    u32 battleType = BattleSystem_GetBattleType(battleSys);
    TrainerInfo *trInfo = BattleSystem_GetTrainerInfo(battleSys, 0);

    // These separate sentinels do not match if chained into a single sentinel
    if (battleType & BATTLE_TYPE_FRONTIER_LINK) {
        return OBEY_CHECK_SUCCESS;
    }
    if (BattleSystem_GetBattlerSide(battleSys, battleCtx->attacker)) {
        return OBEY_CHECK_SUCCESS;
    }
    if ((battleType & BATTLE_TYPE_AI)
        && BattleSystem_GetBattlerType(battleSys, battleCtx->attacker) == BATTLER_TYPE_PLAYER_SIDE_SLOT_2) {
        return OBEY_CHECK_SUCCESS;
    }
    if (BattleSystem_TrainerIsOT(battleSys, battleCtx) == TRUE) {
        return OBEY_CHECK_SUCCESS;
    }
    if (Battler_CanPickCommand(battleCtx, battleCtx->attacker) == FALSE) {
        return OBEY_CHECK_SUCCESS;
    }
    if (battleCtx->moveCur == MOVE_BIDE && (battleCtx->battleStatusMask & SYSCTL_LAST_OF_MULTI_TURN)) {
        return OBEY_CHECK_SUCCESS;
    }
    if (TrainerInfo_BadgeCount(trInfo) >= 8) {
        return OBEY_CHECK_SUCCESS;
    }

    maxLevel = 10;
    if (TrainerInfo_BadgeCount(trInfo) >= 2) {
        maxLevel = 30;
    }
    if (TrainerInfo_BadgeCount(trInfo) >= 4) {
        maxLevel = 50;
    }
    if (TrainerInfo_BadgeCount(trInfo) >= 6) {
        maxLevel = 70;
    }

    if (ATTACKING_MON.level <= maxLevel) {
        return OBEY_CHECK_SUCCESS;
    }

    rand1 = ((BattleSystem_RandNext(battleSys) & 0xFF) * (ATTACKING_MON.level + maxLevel)) >> 8;
    if (rand1 < maxLevel) {
        return OBEY_CHECK_SUCCESS;
    }

    if (battleCtx->moveCur == MOVE_RAGE) {
        ATTACKING_MON.statusVolatile &= ~VOLATILE_CONDITION_RAGE;
    }

    if ((ATTACKING_MON.status & MON_CONDITION_SLEEP)
        && (battleCtx->moveCur == MOVE_SNORE || battleCtx->moveCur == MOVE_SLEEP_TALK)) {
        *nextSeq = subscript_disobey_while_asleep;
        return OBEY_CHECK_DO_NOTHING;
    }

    rand1 = ((BattleSystem_RandNext(battleSys) & 0xFF) * (ATTACKING_MON.level + maxLevel)) >> 8;
    if (rand1 < maxLevel) {
        rand1 = BattleSystem_CheckInvalidMoves(battleSys, battleCtx, battleCtx->attacker, FlagIndex(ATTACKER_MOVE_SLOT), CHECK_INVALID_ALL);

        if (rand1 == STRUGGLING_ALL) {
            *nextSeq = subscript_disobey_do_nothing;
            return OBEY_CHECK_DO_NOTHING;
        }

        do {
            rand2 = BattleSystem_RandNext(battleSys) & 3;
        } while (rand1 & FlagIndex(rand2));

        ATTACKER_MOVE_SLOT = rand2;
        battleCtx->moveTemp = ATTACKING_MON.moves[ATTACKER_MOVE_SLOT];
        battleCtx->moveCur = battleCtx->moveTemp;
        battleCtx->defender = BattleSystem_Defender(battleSys, battleCtx, battleCtx->attacker, battleCtx->moveTemp, TRUE, 0);

        if (battleCtx->defender == BATTLER_NONE) {
            ATTACKER_ACTION[BATTLE_ACTION_CHOOSE_TARGET] = BattleSystem_RandomOpponent(battleSys, battleCtx, battleCtx->attacker);
        } else {
            ATTACKER_ACTION[BATTLE_ACTION_CHOOSE_TARGET] = battleCtx->defender;
        }

        *nextSeq = subscript_disobey_orders;
        battleCtx->multiHitCheckFlags |= SYSCTL_SKIP_OBEDIENCE_CHECK;
        return OBEY_CHECK_DIFFERENT_MOVE;
    }

    maxLevel = ATTACKING_MON.level - maxLevel;
    rand1 = BattleSystem_RandNext(battleSys) & 0xFF;
    if ((rand1 < maxLevel && (ATTACKING_MON.status & MON_CONDITION_ANY) == FALSE)
        && Battler_Ability(battleCtx, battleCtx->attacker) != ABILITY_VITAL_SPIRIT
        && Battler_Ability(battleCtx, battleCtx->attacker) != ABILITY_INSOMNIA
        && (battleCtx->fieldConditionsMask & FIELD_CONDITION_UPROAR) == FALSE) {
        *nextSeq = subscript_disobey_sleep;
        return OBEY_CHECK_DO_NOTHING;
    }

    rand1 -= maxLevel;
    if (rand1 < maxLevel) {
        battleCtx->defender = battleCtx->attacker;
        battleCtx->msgBattlerTemp = battleCtx->defender;

        battleCtx->hpCalcTemp = CALC_SELF_HIT(MOVE_POUND, 40);
        battleCtx->hpCalcTemp = BattleSystem_CalcDamageVariance(battleSys, battleCtx, battleCtx->hpCalcTemp);
        battleCtx->hpCalcTemp *= -1;

        *nextSeq = subscript_disobey_hit_self;
        battleCtx->battleStatusMask |= SYSCTL_CHECK_LOOP_ONLY_ONCE;
        return OBEY_CHECK_HIT_SELF;
    }

    *nextSeq = subscript_disobey_do_nothing;
    return OBEY_CHECK_DO_NOTHING;
}

/**
 * @brief Determine the PP cost for a particular move (depending on its target(s))
 * and decucts that amount from the used move.
 *
 * @param battleSys
 * @param battleCtx
 * @return Always FALSE.
 */
static BOOL BattleControllerPlayer_DecrementPP(BattleSystem *battleSys, BattleContext *battleCtx)
{
    int ppCost = 1;
    if (ATTACKER_SELF_TURN_FLAGS.skipPressureCheck == FALSE && battleCtx->defender != BATTLER_NONE) {
        if (battleCtx->moveTemp == MOVE_IMPRISON) {
            ppCost += BattleSystem_CountAbility(battleSys, battleCtx, COUNT_ALIVE_BATTLERS_THEIR_SIDE, battleCtx->attacker, ABILITY_PRESSURE);
        } else {
            switch (battleCtx->aiContext.moveTable[battleCtx->moveTemp].range) {
            case RANGE_ALL_ADJACENT:
            case RANGE_FIELD:
                // Number of mons on the field with Pressure
                ppCost += BattleSystem_CountAbility(battleSys, battleCtx, COUNT_ALIVE_BATTLERS_EXCEPT_ME, battleCtx->attacker, ABILITY_PRESSURE);
                break;

            case RANGE_ADJACENT_OPPONENTS:
            case RANGE_OPPONENT_SIDE:
                // Number of mons on the enemy side with Pressure
                ppCost += BattleSystem_CountAbility(battleSys, battleCtx, COUNT_ALIVE_BATTLERS_THEIR_SIDE, battleCtx->attacker, ABILITY_PRESSURE);
                break;

            case RANGE_USER_SIDE:
            case RANGE_USER:
            case RANGE_USER_OR_ALLY:
            case RANGE_ALLY:
                break;

            default:
                if (battleCtx->attacker != battleCtx->defender
                    && Battler_Ability(battleCtx, battleCtx->defender) == ABILITY_PRESSURE) {
                    ppCost++;
                }

                break;
            }
        }
    }

    int moveSlot = Battler_SlotForMove(&ATTACKING_MON, battleCtx->moveTemp);
    if (ATTACKER_TURN_FLAGS.ppDecremented == FALSE && ATTACKER_TURN_FLAGS.struggling == FALSE) {
        ATTACKER_TURN_FLAGS.ppDecremented = 1;

        if (ATTACKING_MON.ppCur[moveSlot] && moveSlot < LEARNED_MOVES_MAX) {
            if (ATTACKING_MON.ppCur[moveSlot] > ppCost) {
                ATTACKING_MON.ppCur[moveSlot] -= ppCost;
            } else {
                ATTACKING_MON.ppCur[moveSlot] = 0;
            }

            BattleMon_CopyToParty(battleSys, battleCtx, battleCtx->attacker);
        } else {
            battleCtx->moveStatusFlags |= MOVE_STATUS_NO_PP;
        }
    } else if (ATTACKING_MON.ppCur[moveSlot] == 0
        && (battleCtx->battleStatusMask & SYSCTL_LAST_OF_MULTI_TURN) == FALSE
        && (ATTACKING_MON.statusVolatile & VOLATILE_CONDITION_MOVE_LOCKED) == FALSE
        && (ATTACKING_MON.statusVolatile & VOLATILE_CONDITION_THRASH) == FALSE
        && MON_IS_UPROARING(battleCtx->attacker) == FALSE
        && moveSlot < LEARNED_MOVES_MAX) {
        battleCtx->moveStatusFlags |= MOVE_STATUS_NO_PP;
    }

    return FALSE;
}

/**
 * @brief Determine if the currently-used move still has a valid target.
 *
 * @param battleSys
 * @param battleCtx
 * @return TRUE if the move should now fail due to having no target; FALSE otherwise.
 */
static BOOL BattleControllerPlayer_HasNoTarget(BattleSystem *battleSys, BattleContext *battleCtx)
{
    BOOL result = FALSE;
    BOOL solarMove = FALSE;

    if (NO_TARGET) {
        LOAD_SUBSEQ(subscript_no_target);
        battleCtx->commandNext = BATTLE_CONTROL_UPDATE_MOVE_BUFFERS;
        battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;

        result = TRUE;
    }

    // need this if-statement to match, even though it's a single assignment
    if (NO_CLOUD_NINE
        && CURRENT_MOVE_DATA.effect == BATTLE_EFFECT_SKIP_CHARGE_TURN_IN_SUN
        && (battleCtx->fieldConditionsMask & FIELD_CONDITION_SUNNY)) {
        solarMove = TRUE;
    }

    // Don't alter the target for charge-turn moves that are just charging up this turn
    if (battleCtx->defender == BATTLER_NONE
        && Move_IsMultiTurn(battleCtx, battleCtx->moveCur) == TRUE
        && result == FALSE
        && solarMove == FALSE
        && Battler_HeldItemEffect(battleCtx, battleCtx->attacker) != HOLD_EFFECT_CHARGE_SKIP
        && (ATTACKING_MON.statusVolatile & VOLATILE_CONDITION_MOVE_LOCKED) == FALSE) {
        battleCtx->defender = battleCtx->attacker;
    }

    return result;
}

/**
 * @brief Invoke the type-effectiveness chart to determine the current move's
 * effectiveness on its target.
 *
 * Note: Levitate is included in the type-effectiveness chart as a functional
 * immunity to Ground-type attacks.
 *
 * @param battleSys
 * @param battleCtx
 * @return Always 0.
 */
static int BattleControllerPlayer_CheckTypeChart(BattleSystem *battleSys, BattleContext *battleCtx)
{
    if ((CURRENT_MOVE_DATA.range != RANGE_USER
            && CURRENT_MOVE_DATA.range != RANGE_USER_SIDE
            && CURRENT_MOVE_DATA.power
            && (battleCtx->battleStatusMask & SYSCTL_IGNORE_IMMUNITIES) == FALSE
            && (battleCtx->battleStatusMask & SYSCTL_FIRST_OF_MULTI_TURN) == FALSE)
        || battleCtx->moveCur == MOVE_THUNDER_WAVE) {
        battleCtx->damage = BattleSystem_ApplyTypeChart(battleSys,
            battleCtx,
            battleCtx->moveCur,
            battleCtx->moveType,
            battleCtx->attacker,
            battleCtx->defender,
            battleCtx->damage,
            &battleCtx->moveStatusFlags);

        if (battleCtx->moveStatusFlags & MOVE_STATUS_INEFFECTIVE) {
            battleCtx->moveFailFlags[battleCtx->attacker].noEffect = TRUE;
        }
    }

    return 0;
}

enum CheckStatusState {
    CHECK_STATUS_START = 0,

    CHECK_STATUS_STATE_SLEEP,
    CHECK_STATUS_STATE_FREEZE,
    CHECK_STATUS_STATE_TRUANT,
    CHECK_STATUS_STATE_RECHARGING,
    CHECK_STATUS_STATE_FLINCH,
    CHECK_STATUS_STATE_DISABLE,
    CHECK_STATUS_STATE_TAUNT,
    CHECK_STATUS_STATE_IMPRISON,
    CHECK_STATUS_STATE_GRAVITY,
    CHECK_STATUS_STATE_HEAL_BLOCK,
    CHECK_STATUS_STATE_CONFUSION,
    CHECK_STATUS_STATE_PARALYSIS,
    CHECK_STATUS_STATE_ATTRACT,
    CHECK_STATUS_STATE_BIDE,
    CHECK_STATUS_STATE_SELF_THAW,

    CHECK_STATUS_END,
};

enum CheckStatusAction {
    CHECK_STATUS_LOOP_BACK = 0,
    CHECK_STATUS_DISRUPT_MOVE, // wholly disrupt the move; attacker does not get a turn
    CHECK_STATUS_GO_TO_SCRIPT, // execute a given script, then proceed with the chosen move
    CHECK_STATUS_DONE,
};

/**
 * @brief Determine if status should disrupt the attacker's current turn.
 *
 * "Disruption" is defined as the attacker functionally wasting a turn, e.g.,
 * continuing to sleep, or being fully paralyzed. Some status conditions have a
 * "partial disruption," where an interjecting subroutine will be run before
 * the attacker executes its move, e.g. confusion or infatuation.
 *
 * @param battleSys
 * @param battleCtx
 * @return TRUE if there is a disruption effect to apply or an interjecting
 * script to invoke before the attacker executes its move for turn.
 */
static BOOL BattleControllerPlayer_CheckStatusDisruption(BattleSystem *battleSys, BattleContext *battleCtx)
{
    int moveEffect = battleCtx->aiContext.moveTable[battleCtx->moveCur].effect;
    int result = CHECK_STATUS_LOOP_BACK;

    do {
        switch (battleCtx->statusCheckState) {
        case CHECK_STATUS_START:
            ATTACKING_MON.statusVolatile &= ~VOLATILE_CONDITION_DESTINY_BOND;
            ATTACKING_MON.moveEffectsMask &= ~MOVE_EFFECT_GRUDGE;
            battleCtx->statusCheckState++;
            break;

        case CHECK_STATUS_STATE_SLEEP:
            if (ATTACKING_MON.status & MON_CONDITION_SLEEP) {
                if ((battleCtx->fieldConditionsMask & FIELD_CONDITION_UPROAR)
                    && Battler_Ability(battleCtx, battleCtx->attacker) != ABILITY_SOUNDPROOF) {
                    battleCtx->msgBattlerTemp = battleCtx->attacker;

                    LOAD_SUBSEQ(subscript_wake_up);
                    battleCtx->commandNext = battleCtx->command;
                    battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;
                    result = CHECK_STATUS_GO_TO_SCRIPT;
                } else if ((battleCtx->moveCur != MOVE_SLEEP_TALK && battleCtx->moveTemp == MOVE_SLEEP_TALK) == FALSE) {
                    int sleepDec;
                    if (Battler_Ability(battleCtx, battleCtx->attacker) == ABILITY_EARLY_BIRD) {
                        sleepDec = 2;
                    } else {
                        sleepDec = 1;
                    }

                    if ((ATTACKING_MON.status & MON_CONDITION_SLEEP) < sleepDec) {
                        ATTACKING_MON.status &= ~MON_CONDITION_SLEEP;
                    } else {
                        ATTACKING_MON.status -= sleepDec;
                    }

                    if (ATTACKING_MON.status & MON_CONDITION_SLEEP) {
                        if (battleCtx->moveCur != MOVE_SNORE && battleCtx->moveTemp != MOVE_SLEEP_TALK) {
                            LOAD_SUBSEQ(subscript_sleeping);

                            battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;
                            battleCtx->commandNext = BATTLE_CONTROL_UPDATE_MOVE_BUFFERS;

                            result = CHECK_STATUS_GO_TO_SCRIPT;
                        }
                    } else {
                        battleCtx->msgBattlerTemp = battleCtx->attacker;

                        LOAD_SUBSEQ(subscript_wake_up);
                        battleCtx->commandNext = battleCtx->command;
                        battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;

                        result = CHECK_STATUS_GO_TO_SCRIPT;
                    }
                }
            }

            battleCtx->statusCheckState++;
            break;

        case CHECK_STATUS_STATE_FREEZE:
            if (ATTACKING_MON.status & MON_CONDITION_FREEZE) {
                if (BattleSystem_RandNext(battleSys) % 5 != 0) {
                    if (moveEffect != BATTLE_EFFECT_THAW_AND_BURN_HIT
                        && moveEffect != BATTLE_EFFECT_RECOIL_BURN_HIT) {
                        LOAD_SUBSEQ(subscript_frozen);
                        battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;
                        battleCtx->commandNext = BATTLE_CONTROL_UPDATE_MOVE_BUFFERS;

                        result = CHECK_STATUS_DISRUPT_MOVE;
                    }
                } else {
                    battleCtx->msgBattlerTemp = battleCtx->attacker;

                    LOAD_SUBSEQ(subscript_thaw_out);
                    battleCtx->commandNext = battleCtx->command;
                    battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;
                    result = CHECK_STATUS_GO_TO_SCRIPT;
                }
            }

            battleCtx->statusCheckState++;
            break;

        case CHECK_STATUS_STATE_TRUANT:
            if (Battler_CheckTruant(battleCtx, battleCtx->attacker) == TRUE) {
                LOAD_SUBSEQ(subscript_loafing_around);
                battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;
                battleCtx->commandNext = BATTLE_CONTROL_UPDATE_MOVE_BUFFERS;

                result = CHECK_STATUS_DISRUPT_MOVE;
            }

            battleCtx->statusCheckState++;
            break;

        case CHECK_STATUS_STATE_RECHARGING:
            if (ATTACKING_MON.statusVolatile & VOLATILE_CONDITION_RECHARGING) {
                ATTACKING_MON.statusVolatile &= ~VOLATILE_CONDITION_RECHARGING;

                LOAD_SUBSEQ(subscript_recharging);
                battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;
                battleCtx->commandNext = BATTLE_CONTROL_UPDATE_MOVE_BUFFERS;

                result = CHECK_STATUS_DISRUPT_MOVE;
            }

            battleCtx->statusCheckState++;
            break;

        case CHECK_STATUS_STATE_FLINCH:
            if (ATTACKING_MON.statusVolatile & VOLATILE_CONDITION_FLINCH) {
                ATTACKING_MON.statusVolatile &= ~VOLATILE_CONDITION_FLINCH;
                battleCtx->moveFailFlags[battleCtx->attacker].flinched = TRUE;

                LOAD_SUBSEQ(subscript_flinched);
                battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;
                battleCtx->commandNext = BATTLE_CONTROL_UPDATE_MOVE_BUFFERS;

                result = CHECK_STATUS_DISRUPT_MOVE;
            }

            battleCtx->statusCheckState++;
            break;

        case CHECK_STATUS_STATE_DISABLE:
            if (ATTACKING_MON.moveEffectsData.disabledMove == battleCtx->moveTemp) {
                battleCtx->moveFailFlags[battleCtx->attacker].disabled = TRUE;

                LOAD_SUBSEQ(subscript_move_is_disabled);
                battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;
                battleCtx->commandNext = BATTLE_CONTROL_UPDATE_MOVE_BUFFERS;

                result = CHECK_STATUS_DISRUPT_MOVE;
            }

            battleCtx->statusCheckState++;
            break;

        case CHECK_STATUS_STATE_TAUNT:
            if (ATTACKING_MON.moveEffectsData.tauntedTurns
                && battleCtx->aiContext.moveTable[battleCtx->moveCur].power == 0) {
                battleCtx->moveFailFlags[battleCtx->attacker].taunted = TRUE;

                LOAD_SUBSEQ(subscript_move_fail_taunted);
                battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;
                battleCtx->commandNext = BATTLE_CONTROL_UPDATE_MOVE_BUFFERS;

                result = CHECK_STATUS_DISRUPT_MOVE;
            } else if (ATTACKING_MON.moveEffectsData.throatChopTurns
                && Move_IsSoundBased(battleCtx->moveCur)) {
                // expansion: Throat Chop, reusing the Taunt failure flag
                battleCtx->moveFailFlags[battleCtx->attacker].taunted = TRUE;

                LOAD_SUBSEQ(subscript_move_fail_throat_chop);
                battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;
                battleCtx->commandNext = BATTLE_CONTROL_UPDATE_MOVE_BUFFERS;

                result = CHECK_STATUS_DISRUPT_MOVE;
            } else if (ATTACKING_MON.moveEffectsData.powdered
                && (Battler_Ability(battleCtx, battleCtx->attacker) == ABILITY_NORMALIZE ? TYPE_NORMAL : CURRENT_MOVE_DATA.type) == TYPE_FIRE) {
                // expansion: Powder makes a Fire move explode on its user (hg-engine BeforeMove)
                battleCtx->hpCalcTemp = 0;
                if (Battler_Ability(battleCtx, battleCtx->attacker) != ABILITY_MAGIC_GUARD) {
                    battleCtx->hpCalcTemp = -BattleSystem_Divide(ATTACKING_MON.maxHP, 4);
                }

                battleCtx->msgBuffer.id = BattleStrings_Text_HgEngine1612; // "When the flame touched the powder on the Pokémon, it exploded!"
                battleCtx->msgBuffer.tags = TAG_NONE;
                battleCtx->msgBattlerTemp = battleCtx->attacker;
                battleCtx->moveFailFlags[battleCtx->attacker].taunted = TRUE;

                LOAD_SUBSEQ(subscript_take_powder_damage);
                battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;
                battleCtx->commandNext = BATTLE_CONTROL_UPDATE_MOVE_BUFFERS;

                result = CHECK_STATUS_DISRUPT_MOVE;
            }

            battleCtx->statusCheckState++;
            break;

        case CHECK_STATUS_STATE_IMPRISON:
            if (Move_Imprisoned(battleSys, battleCtx, battleCtx->attacker, battleCtx->moveCur)) {
                battleCtx->moveFailFlags[battleCtx->attacker].imprisoned = TRUE;

                LOAD_SUBSEQ(subscript_move_is_imprisoned);
                battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;
                battleCtx->commandNext = BATTLE_CONTROL_UPDATE_MOVE_BUFFERS;

                result = CHECK_STATUS_DISRUPT_MOVE;
            }

            battleCtx->statusCheckState++;
            break;

        case CHECK_STATUS_STATE_GRAVITY:
            if (Move_FailsInHighGravity(battleSys, battleCtx, battleCtx->attacker, battleCtx->moveCur)) {
                battleCtx->moveFailFlags[battleCtx->attacker].gravity = TRUE;

                LOAD_SUBSEQ(subscript_move_fail_gravity);
                battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;
                battleCtx->commandNext = BATTLE_CONTROL_UPDATE_MOVE_BUFFERS;

                result = CHECK_STATUS_DISRUPT_MOVE;
            }

            battleCtx->statusCheckState++;
            break;

        case CHECK_STATUS_STATE_HEAL_BLOCK:
            if (Move_HealBlocked(battleSys, battleCtx, battleCtx->attacker, battleCtx->moveCur)) {
                battleCtx->moveFailFlags[battleCtx->attacker].healBlocked = TRUE;

                LOAD_SUBSEQ(subscript_move_is_heal_blocked);
                battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;
                battleCtx->commandNext = BATTLE_CONTROL_UPDATE_MOVE_BUFFERS;

                result = CHECK_STATUS_DISRUPT_MOVE;
            }

            battleCtx->statusCheckState++;
            break;

        case CHECK_STATUS_STATE_CONFUSION:
            battleCtx->statusCheckState++;

            if (ATTACKING_MON.statusVolatile & VOLATILE_CONDITION_CONFUSION) {
                ATTACKING_MON.statusVolatile -= (1 << VOLATILE_CONDITION_CONFUSION_SHIFT);

                if (ATTACKING_MON.statusVolatile & VOLATILE_CONDITION_CONFUSION) {
                    if (BattleSystem_RandNext(battleSys) & 1) {
                        LOAD_SUBSEQ(subscript_confused);
                        battleCtx->commandNext = battleCtx->command;
                        battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;

                        result = CHECK_STATUS_GO_TO_SCRIPT;
                    } else {
                        battleCtx->moveFailFlags[battleCtx->attacker].confused = TRUE;
                        battleCtx->defender = battleCtx->attacker;
                        battleCtx->msgBattlerTemp = battleCtx->defender;

                        battleCtx->hpCalcTemp = CALC_SELF_HIT(MOVE_STRUGGLE, 40);
                        battleCtx->hpCalcTemp = BattleSystem_CalcDamageVariance(battleSys, battleCtx, battleCtx->hpCalcTemp);
                        battleCtx->hpCalcTemp *= -1;

                        LOAD_SUBSEQ(subscript_hurt_self_in_confusion);
                        battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;
                        battleCtx->commandNext = BATTLE_CONTROL_LOOP_FAINTED;

                        result = CHECK_STATUS_DISRUPT_MOVE;
                    }
                } else {
                    LOAD_SUBSEQ(subscript_snap_out_of_confusion);
                    battleCtx->commandNext = battleCtx->command;
                    battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;

                    result = CHECK_STATUS_GO_TO_SCRIPT;
                }
            }
            break;

        case CHECK_STATUS_STATE_PARALYSIS:
            if ((ATTACKING_MON.status & MON_CONDITION_PARALYSIS)
                && Battler_Ability(battleCtx, battleCtx->attacker) != ABILITY_MAGIC_GUARD) {
                if (BattleSystem_RandNext(battleSys) % 4 == 0) {
                    battleCtx->moveFailFlags[battleCtx->attacker].paralyzed = TRUE;

                    LOAD_SUBSEQ(subscript_fully_paralyzed);
                    battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;
                    battleCtx->commandNext = BATTLE_CONTROL_UPDATE_MOVE_BUFFERS;

                    result = CHECK_STATUS_DISRUPT_MOVE;
                }
            }

            battleCtx->statusCheckState++;
            break;

        case CHECK_STATUS_STATE_ATTRACT:
            if (ATTACKING_MON.statusVolatile & VOLATILE_CONDITION_ATTRACT) {
                battleCtx->msgBattlerTemp = LowestBit(
                    (ATTACKING_MON.statusVolatile & VOLATILE_CONDITION_ATTRACT) >> VOLATILE_CONDITION_ATTRACT_SHIFT);

                if (BattleSystem_RandNext(battleSys) & 1) {
                    LOAD_SUBSEQ(subscript_infatuated);
                    battleCtx->commandNext = battleCtx->command;
                    battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;

                    result = CHECK_STATUS_GO_TO_SCRIPT;
                } else {
                    battleCtx->moveFailFlags[battleCtx->attacker].infatuated = TRUE;

                    LOAD_SUBSEQ(subscript_immobilized_by_love);
                    battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;
                    battleCtx->commandNext = BATTLE_CONTROL_UPDATE_MOVE_BUFFERS;

                    result = CHECK_STATUS_DISRUPT_MOVE;
                }
            }

            battleCtx->statusCheckState++;
            break;

        case CHECK_STATUS_STATE_BIDE:
            battleCtx->statusCheckState++;

            if (ATTACKING_MON.statusVolatile & VOLATILE_CONDITION_BIDE) {
                ATTACKING_MON.statusVolatile -= (1 << VOLATILE_CONDITION_BIDE_SHIFT);

                if ((ATTACKING_MON.statusVolatile & VOLATILE_CONDITION_BIDE) == FALSE
                    && battleCtx->storedDamage[battleCtx->attacker]) {
                    battleCtx->damage = battleCtx->storedDamage[battleCtx->attacker] * 2;

                    if (battleCtx->battleMons[battleCtx->lastHitByBattler[battleCtx->attacker]].curHP) {
                        battleCtx->defender = battleCtx->lastHitByBattler[battleCtx->attacker];
                    } else {
                        battleCtx->defender = BattleSystem_RandomOpponent(battleSys, battleCtx, battleCtx->attacker);

                        if (DEFENDING_MON.curHP == 0) {
                            LOAD_SUBSEQ(subscript_bide_no_target);
                            battleCtx->commandNext = BATTLE_CONTROL_UPDATE_MOVE_BUFFERS;
                            battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;

                            result = CHECK_STATUS_GO_TO_SCRIPT;
                            break;
                        }
                    }
                }

                LOAD_SUBSEQ(subscript_bide_end);
                battleCtx->commandNext = battleCtx->command;
                battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;

                result = CHECK_STATUS_GO_TO_SCRIPT;
            }
            break;

        case CHECK_STATUS_STATE_SELF_THAW:
            if ((ATTACKING_MON.status & MON_CONDITION_FREEZE)
                && (moveEffect == BATTLE_EFFECT_THAW_AND_BURN_HIT || moveEffect == BATTLE_EFFECT_RECOIL_BURN_HIT)) {
                LOAD_SUBSEQ(subscript_defrosted_by_move);
                battleCtx->commandNext = battleCtx->command;
                battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;

                result = CHECK_STATUS_GO_TO_SCRIPT;
            }

            battleCtx->statusCheckState++;
            break;

        case CHECK_STATUS_END:
            battleCtx->statusCheckState = CHECK_STATUS_START;
            result = CHECK_STATUS_DONE;
            break;
        }
    } while (result == CHECK_STATUS_LOOP_BACK);

    BattleMon_CopyToParty(battleSys, battleCtx, battleCtx->attacker);

    if (result == CHECK_STATUS_DISRUPT_MOVE) {
        battleCtx->battleStatusMask |= SYSCTL_CHECK_LOOP_ONLY_ONCE;
        battleCtx->moveStatusFlags |= MOVE_STATUS_NO_MORE_WORK;
    }

    return result != CHECK_STATUS_DONE;
}

enum ImmunityAbilityState {
    IMMUNITY_ABILITY_STATE_START = 0,

    IMMUNITY_ABILITY_STATE_CHECK = IMMUNITY_ABILITY_STATE_START,

    IMMUNITY_ABILITY_STATE_END
};

/**
 * @brief Trigger any applicable immunity abilities.
 *
 * Immunity abilities include (but are not limited to) those similar to:
 * - Volt Absorb
 * - Flash Fire
 * - Soundproof
 *
 * Of note: Levitate is *not* checked here; it is checked as part of the type-
 * effectiveness chart.
 *
 * @param battleSys
 * @param battleCtx
 * @return TRUE if there is an interjecting subroutine to execute instead of
 * the rest of the user's move.
 */
static BOOL BattleControllerPlayer_TriggerImmunityAbilities(BattleSystem *battleSys, BattleContext *battleCtx)
{
    int result = STATE_PROCESSING;

    do {
        switch (battleCtx->abilityCheckState) {
        case IMMUNITY_ABILITY_STATE_CHECK:
            int nextSeq = BattleSystem_TriggerImmunityAbility(battleCtx, battleCtx->attacker, battleCtx->defender);

            if ((nextSeq && (battleCtx->moveStatusFlags & MOVE_STATUS_DID_NOT_HIT) == FALSE)
                || nextSeq == subscript_blocked_by_soundproof) {
                LOAD_SUBSEQ(nextSeq);
                battleCtx->commandNext = battleCtx->command;
                battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;
                battleCtx->moveStatusFlags |= MOVE_STATUS_NO_MORE_WORK;

                result = STATE_BREAK_OUT;
            }

            battleCtx->abilityCheckState++;
            break;

        case IMMUNITY_ABILITY_STATE_END:
            battleCtx->abilityCheckState = IMMUNITY_ABILITY_STATE_START;
            result = STATE_DONE;
            break;
        }
    } while (result == STATE_PROCESSING);

    return result != STATE_DONE;
}

/**
 * @brief Load the Quick Claw effect subroutine sequence.
 *
 * Activation checks are all handled within the loaded subroutine sequence.
 *
 * @param battleSys
 * @param battleCtx
 * @return Always TRUE.
 */
static BOOL BattleControllerPlayer_LoadQuickClawCheck(BattleSystem *battleSys, BattleContext *battleCtx)
{
    LOAD_SUBSEQ(subscript_check_quick_claw);

    battleCtx->commandNext = battleCtx->command;
    battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;

    return TRUE;
}

#include "data/hit_rate_stages.h"

static inline int CalcMoveType(BattleContext *battleCtx, int attacker, int move)
{
    if (Battler_Ability(battleCtx, attacker) == ABILITY_NORMALIZE) {
        return TYPE_NORMAL;
    } else if (battleCtx->moveType) {
        return battleCtx->moveType;
    }

    return MOVE_DATA(move).type;
}

/**
 * @brief Check if an attacker's specified move will hit a defender.
 *
 * This is the basic Accuracy formula. It does NOT handle special cases such as:
 * - OHKO moves
 * - perfectly-accurate moves (e.g. Aerial Ace, Vital Throw)
 * - moves which become perfectly-accurate in certain weather conditions
 * - effects which override the standard accuracy formula (e.g. No Guard)
 *
 * If the move is deemed to miss its target, then the move status flags will be
 * updated with MOVE_STATUS_MISSED.
 *
 * @param battleSys
 * @param battleCtx
 * @param attacker  The attacking battler
 * @param defender  The defending battler
 * @param move      The attacker's move
 * @return Always 0.
 */
static int BattleControllerPlayer_CheckMoveHitAccuracy(BattleSystem *battleSys, BattleContext *battleCtx, int attacker, int defender, int move)
{
    if (BattleSystem_GetBattleType(battleSys) & BATTLE_TYPE_CATCH_TUTORIAL) {
        return 0;
    }

    u8 moveType = CalcMoveType(battleCtx, attacker, move);
    u8 moveClass = MOVE_DATA(move).class;
    s8 accStages = battleCtx->battleMons[attacker].statBoosts[BATTLE_STAT_ACCURACY] - 6;
    s8 evaStages = 6 - battleCtx->battleMons[defender].statBoosts[BATTLE_STAT_EVASION];

    if (Battler_Ability(battleCtx, attacker) == ABILITY_SIMPLE) {
        accStages *= 2;
    }
    if (Battler_IgnorableAbility(battleCtx, attacker, defender, ABILITY_SIMPLE) == TRUE) {
        evaStages *= 2;
    }
    if (Battler_IgnorableAbility(battleCtx, attacker, defender, ABILITY_UNAWARE) == TRUE) {
        accStages = 0;
    }
    if (Battler_Ability(battleCtx, attacker) == ABILITY_UNAWARE) {
        evaStages = 0;
    }
    if (MON_IS_IDENTIFIED(defender) && evaStages < 0) {
        evaStages = 0;
    }

    s8 sumStages = 6 + evaStages + accStages;
    if (sumStages < 0) {
        sumStages = 0;
    }
    if (sumStages > 12) {
        sumStages = 12;
    }

    u16 hitRate = MOVE_DATA(move).accuracy;
    if (hitRate == 0) {
        return 0;
    }

    // Charge-up moves don't consider accuracy on their first turn
    if (battleCtx->battleStatusMask & SYSCTL_FIRST_OF_MULTI_TURN) {
        return 0;
    }

    // These moves shouldn't use this formula
    if (battleCtx->battleStatusMask & SYSCTL_NONSTANDARD_ACC_CHECK) {
        return 0;
    }

    if (NO_CLOUD_NINE && WEATHER_IS_SUN
        && (MOVE_DATA(move).effect == BATTLE_EFFECT_THUNDER || MOVE_DATA(move).effect == BATTLE_EFFECT_HURRICANE)) {
        hitRate = 50;
    }

    hitRate *= HitRateByStage[sumStages].numerator;
    hitRate /= HitRateByStage[sumStages].denominator;

    if (Battler_Ability(battleCtx, attacker) == ABILITY_COMPOUND_EYES) {
        hitRate = hitRate * 130 / 100;
    }

    if (NO_CLOUD_NINE) {
        if (WEATHER_IS_SAND && Battler_IgnorableAbility(battleCtx, attacker, defender, ABILITY_SAND_VEIL) == TRUE) {
            hitRate = hitRate * 80 / 100;
        }

        if ((WEATHER_IS_HAIL || WEATHER_IS_SNOW) && Battler_IgnorableAbility(battleCtx, attacker, defender, ABILITY_SNOW_CLOAK) == TRUE) {
            hitRate = hitRate * 80 / 100;
        }

        if (battleCtx->fieldConditionsMask & FIELD_CONDITION_DEEP_FOG) {
            hitRate = hitRate * 6 / 10;
        }
    }

    if (Battler_Ability(battleCtx, attacker) == ABILITY_HUSTLE && moveClass == CLASS_PHYSICAL) {
        hitRate = hitRate * 80 / 100;
    }

    if (Battler_IgnorableAbility(battleCtx, attacker, defender, ABILITY_TANGLED_FEET) == TRUE
        && (battleCtx->battleMons[defender].statusVolatile & VOLATILE_CONDITION_CONFUSION)) {
        hitRate = hitRate * 50 / 100;
    }

    int itemEffect = Battler_HeldItemEffect(battleCtx, defender);
    int itemPower = Battler_HeldItemPower(battleCtx, defender, 0);

    if (itemEffect == HOLD_EFFECT_ACC_REDUCE) {
        hitRate = hitRate * (100 - itemPower) / 100;
    }

    itemEffect = Battler_HeldItemEffect(battleCtx, attacker);
    itemPower = Battler_HeldItemPower(battleCtx, attacker, 0);

    if (itemEffect == HOLD_EFFECT_ACCURACY_UP) {
        hitRate = hitRate * (100 + itemPower) / 100;
    }

    if (itemEffect == HOLD_EFFECT_ACCURACY_UP_SLOWER && Battler_MovedThisTurn(battleCtx, defender) == TRUE) {
        hitRate = hitRate * (100 + itemPower) / 100;
    }

    if (battleCtx->battleMons[attacker].moveEffectsData.micleBerry) {
        battleCtx->battleMons[attacker].moveEffectsData.micleBerry = FALSE;
        hitRate = hitRate * 120 / 100;
    }

    if (battleCtx->fieldConditionsMask & FIELD_CONDITION_GRAVITY) {
        hitRate = hitRate * 10 / 6;
    }

    if ((BattleSystem_RandNext(battleSys) % 100) + 1 > hitRate) {
        battleCtx->moveStatusFlags |= MOVE_STATUS_MISSED;
    }

    return 0;
}

/**
 * @brief Check if any effects will override an attacker's move hitting its
 * target.
 *
 * This is where the following effects are checked:
 * - Protect
 * - Lock-On / Mind Reader
 * - No Guard
 * - Thunder / Blizzard (in rain / hail, respectively)
 * - Semi-invulnerability (Fly, Bounce, Dig, Dive, Shadow Force)
 *
 * @param battleSys
 * @param battleCtx
 * @param attacker  The attacking battler
 * @param defender  The defending battler
 * @param move      The attacker's move
 * @return Always 0.
 */
/**
 * @brief Expansion (hg-engine CheckProtectedBySelf/ByAlly): whether the
 * protection the defender has this turn stops the given move.
 */
static BOOL Expansion_ProtectionBlocksMove(BattleSystem *battleSys, BattleContext *battleCtx, int attacker, int defender, int move)
{
    int protectMove = battleCtx->moveProtect[defender];

    if (battleCtx->turnFlags[defender].protectedByAlly) {
        protectMove = battleCtx->moveProtect[BattleSystem_GetPartner(battleSys, defender)];
    }

    switch (protectMove) {
    case MOVE_KINGS_SHIELD:
    case MOVE_OBSTRUCT:
    case MOVE_SILK_TRAP:
    case MOVE_BURNING_BULWARK:
    case MOVE_MAT_BLOCK:
        // damaging moves only
        return (MOVE_DATA(move).flags & MOVE_FLAG_CAN_PROTECT) && MOVE_DATA(move).class != CLASS_STATUS;

    case MOVE_WIDE_GUARD:
        return MOVE_DATA(move).range == RANGE_ADJACENT_OPPONENTS || MOVE_DATA(move).range == RANGE_ALL_ADJACENT;

    case MOVE_QUICK_GUARD:
        return attacker != defender && MOVE_DATA(move).priority > 0;

    case MOVE_CRAFTY_SHIELD:
        return attacker != defender && MOVE_DATA(move).class == CLASS_STATUS;

    default:
        return (MOVE_DATA(move).flags & MOVE_FLAG_CAN_PROTECT) != 0;
    }
}

static BOOL Expansion_IsPureType(BattleContext *battleCtx, int battler, int type)
{
    return battleCtx->battleMons[battler].type1 == type
        && battleCtx->battleMons[battler].type2 == type
        && (battleCtx->battlerType3[battler] == TYPE3_NONE || battleCtx->battlerType3[battler] == type);
}

/**
 * @brief Expansion: the move-specific failures hg-engine checks before the move
 * (BattleController_BeforeMove.c). The move just fails ("But it failed!").
 */
static BOOL Expansion_MoveFails(BattleSystem *battleSys, BattleContext *battleCtx, int attacker, int defender, int move)
{
    BattleMon *user = &battleCtx->battleMons[attacker];
    BattleMon *target = &battleCtx->battleMons[defender];
    BOOL doubles = (BattleSystem_GetBattleType(battleSys) & BATTLE_TYPE_DOUBLES) != FALSE;
    int ally = BattleSystem_GetPartner(battleSys, attacker);

    switch (move) {
    // signature moves
    case MOVE_DARK_VOID:
        return user->species != SPECIES_DARKRAI;
    case MOVE_HYPERSPACE_FURY:
        return user->species != SPECIES_HOOPA || user->formNum == 0; // Hoopa Unbound only
    case MOVE_AURA_WHEEL:
        return user->species != SPECIES_MORPEKO;

    case MOVE_BELCH:
        return *Battler_BelchBerryEaten(battleSys, battleCtx, attacker) == FALSE;

    case MOVE_MIND_BLOWN:
        return BattleSystem_CountAbility(battleSys, battleCtx, COUNT_ALIVE_BATTLERS, 0, ABILITY_DAMP)
            && Battler_Ability(battleCtx, attacker) != ABILITY_MOLD_BREAKER;

    // type changes
    case MOVE_SOAK:
        return Expansion_IsPureType(battleCtx, defender, TYPE_WATER) || target->ability == ABILITY_MULTITYPE;
    case MOVE_MAGIC_POWDER:
        return Expansion_IsPureType(battleCtx, defender, TYPE_PSYCHIC) || target->ability == ABILITY_MULTITYPE;
    case MOVE_FORESTS_CURSE:
        return MON_HAS_TYPE(defender, TYPE_GRASS);
    case MOVE_TRICK_OR_TREAT:
        return MON_HAS_TYPE(defender, TYPE_GHOST);

    case MOVE_STRENGTH_SAP:
        return target->statBoosts[BATTLE_STAT_ATTACK] == 0;
    case MOVE_STUFF_CHEEKS:
        return Item_IsBerry(user->heldItem) == FALSE;

    // need a partner
    case MOVE_HOLD_HANDS:
        return doubles == FALSE || ally == attacker || battleCtx->battleMons[ally].curHP == 0;
    case MOVE_FOLLOW_ME:
    case MOVE_RAGE_POWDER:
        return doubles == FALSE;

    // Heal Block
    case MOVE_HEAL_PULSE:
        return target->moveEffectsData.healBlockTurns != 0;
    case MOVE_POLLEN_PUFF:
        if (defender == ally && defender != attacker && target->moveEffectsData.healBlockTurns) {
            return TRUE;
        }
        break;
    }

    return FALSE;
}

static int BattleControllerPlayer_CheckMoveHitOverrides(BattleSystem *battleSys, BattleContext *battleCtx, int attacker, int defender, int move)
{
    if (battleCtx->battleStatusMask & SYSCTL_FIRST_OF_MULTI_TURN) {
        return 0;
    }

    if (Expansion_MoveFails(battleSys, battleCtx, attacker, defender, move)) {
        battleCtx->moveStatusFlags |= MOVE_STATUS_FAILED;
        return 0;
    }

    // Expansion: Upper Hand fails unless the target is about to use a priority attack
    if (move == MOVE_UPPER_HAND) {
        int targetMove = Battler_SelectedMove(battleCtx, defender);
        if (battleCtx->battlerActions[defender][BATTLE_ACTION_PICK_COMMAND] == BATTLE_CONTROL_MOVE_END
            || MOVE_DATA(targetMove).class == CLASS_STATUS
            || MOVE_DATA(targetMove).priority <= 0) {
            battleCtx->moveStatusFlags |= MOVE_STATUS_FAILED;
            return 0;
        }
    }

    if (battleCtx->turnFlags[defender].protecting
        && Expansion_ProtectionBlocksMove(battleSys, battleCtx, attacker, defender, move)
        && (move != MOVE_CURSE || Move_IsGhostCurse(battleCtx, move, attacker) == TRUE) // Ghost-Curse can be Protected
        && (Move_IsMultiTurn(battleCtx, move) == FALSE || (battleCtx->battleStatusMask & SYSCTL_LAST_OF_MULTI_TURN))) {
        Battler_UnlockMoveChoice(battleSys, battleCtx, attacker);
        battleCtx->moveStatusFlags |= MOVE_STATUS_PROTECTED;
        return 0;
    }

    if ((battleCtx->battleStatusMask & SYSCTL_NONSTANDARD_ACC_CHECK) == FALSE
        && (MON_IS_LOCKED_ONTO(attacker, defender)
            || Battler_Ability(battleCtx, attacker) == ABILITY_NO_GUARD
            || Battler_Ability(battleCtx, defender) == ABILITY_NO_GUARD
            || battleCtx->battleMons[defender].moveEffectsData.glaiveRush
            || (move == MOVE_TOXIC && MON_HAS_TYPE(attacker, TYPE_POISON)) // Expansion: Poison types never miss with Toxic
            || (battleCtx->battleMons[defender].moveEffectsData.telekinesisTurns // Expansion: Telekinesis
                && (battleCtx->fieldConditionsMask & FIELD_CONDITION_GRAVITY) == FALSE))) {
        battleCtx->moveStatusFlags &= ~MOVE_STATUS_MISSED;
        return 0;
    }

    if (NO_CLOUD_NINE) {
        if (WEATHER_IS_RAIN
            && (MOVE_DATA(move).effect == BATTLE_EFFECT_THUNDER || MOVE_DATA(move).effect == BATTLE_EFFECT_HURRICANE)) {
            battleCtx->moveStatusFlags &= ~MOVE_STATUS_MISSED;
        }

        if ((WEATHER_IS_HAIL || WEATHER_IS_SNOW) && MOVE_DATA(move).effect == BATTLE_EFFECT_BLIZZARD) {
            battleCtx->moveStatusFlags &= ~MOVE_STATUS_MISSED;
        }
    }

    if ((battleCtx->moveStatusFlags & MOVE_STATUS_BYPASSED_ACCURACY) == FALSE
        && CURRENT_MOVE_DATA.range != RANGE_OPPONENT_SIDE
        && (((battleCtx->battleStatusMask & SYSCTL_HIT_DURING_FLY) == FALSE && (battleCtx->battleMons[defender].moveEffectsMask & MOVE_EFFECT_AIRBORNE))
            || ((battleCtx->battleStatusMask & SYSCTL_HIT_DURING_SHADOW_FORCE) == FALSE && (battleCtx->battleMons[defender].moveEffectsMask & MOVE_EFFECT_SHADOW_FORCE))
            || ((battleCtx->battleStatusMask & SYSCTL_HIT_DURING_DIG) == FALSE && (battleCtx->battleMons[defender].moveEffectsMask & MOVE_EFFECT_UNDERGROUND))
            || ((battleCtx->battleStatusMask & SYSCTL_HIT_DURING_DIVE) == FALSE && (battleCtx->battleMons[defender].moveEffectsMask & MOVE_EFFECT_UNDERWATER)))) {
        battleCtx->moveStatusFlags |= MOVE_STATUS_SEMI_INVULNERABLE;
    }

    return 0;
}

/**
 * @brief Check if the attacker's move for the turn has been stolen.
 *
 * A move can be stolen either by targeting a battler which used Magic Coat
 * or by using a move which can be affected by Snatch. If a move is stolen
 * in this way, then an interjecting subroutine will be loaded into the
 * sequence buffer for execution.
 *
 * @param battleSys
 * @param battleCtx
 * @return TRUE if the move should be stolen and its targets updated, FALSE
 * otherwise.
 */
static BOOL BattleControllerPlayer_MoveStolen(BattleSystem *battleSys, BattleContext *battleCtx)
{
    int i, battler; // must declare up here to match
    int maxBattlers = BattleSystem_GetMaxBattlers(battleSys);

    if (battleCtx->defender == BATTLER_NONE) {
        return FALSE;
    }

    if ((battleCtx->moveStatusFlags & MOVE_STATUS_NO_EFFECTS) == FALSE
        && DEFENDER_TURN_FLAGS.magicCoat
        && (CURRENT_MOVE_DATA.flags & MOVE_FLAG_CAN_MAGIC_COAT)) {
        DEFENDER_TURN_FLAGS.magicCoat = FALSE;

        battleCtx->moveProtect[battleCtx->attacker] = FALSE;
        battleCtx->movePrevByBattler[battleCtx->attacker] = battleCtx->moveTemp;
        battleCtx->movePrev = battleCtx->moveTemp;

        battleCtx->battleStatusMask |= SYSCTL_REUSE_LAST_MOVE;

        LOAD_SUBSEQ(subscript_magic_coat);
        battleCtx->commandNext = battleCtx->command;
        battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;

        BattleSystem_DecPPForPressure(battleCtx, battleCtx->defender, battleCtx->attacker);
        return TRUE;
    }

    for (i = 0; i < maxBattlers; i++) {
        battler = battleCtx->monSpeedOrder[i];
        if ((battleCtx->moveStatusFlags & MOVE_STATUS_NO_EFFECTS) == FALSE
            && battleCtx->turnFlags[battler].snatching
            && (CURRENT_MOVE_DATA.flags & MOVE_FLAG_CAN_SNATCH)) {
            battleCtx->msgBattlerTemp = battler;
            battleCtx->turnFlags[battler].snatching = FALSE;

            if ((battleCtx->battleStatusMask & SYSCTL_REUSE_LAST_MOVE) == FALSE) {
                battleCtx->moveProtect[battleCtx->attacker] = 0;
                battleCtx->movePrevByBattler[battleCtx->attacker] = battleCtx->moveTemp;
                battleCtx->movePrev = battleCtx->moveTemp;

                battleCtx->battleStatusMask |= SYSCTL_REUSE_LAST_MOVE;
            }

            LOAD_SUBSEQ(subscript_snatch);
            battleCtx->commandNext = battleCtx->command;
            battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;

            BattleSystem_DecPPForPressure(battleCtx, battler, battleCtx->attacker);
            return TRUE;
        }
    }

    return FALSE;
}

static void BattleControllerPlayer_ExecScript(BattleSystem *battleSys, BattleContext *battleCtx)
{
    if (BattleScript_Exec(battleSys, battleCtx) == TRUE) {
        battleCtx->scriptCursor = 0;
        battleCtx->command = battleCtx->commandNext;
    }
}

enum BeforeMoveState {
    BEFORE_MOVE_START = 0,

    BEFORE_MOVE_STATE_QUICK_CLAW = BEFORE_MOVE_START,
    BEFORE_MOVE_STATE_STATUS_DISRUPTION,
    BEFORE_MOVE_STATE_CHECK_OBEDIENCE,
    BEFORE_MOVE_STATE_DECREMENT_PP,
    BEFORE_MOVE_STATE_CHECK_TARGET_EXISTS,
    BEFORE_MOVE_STATE_CHECK_STOLEN,
    BEFORE_MOVE_STATE_REDIRECT_TARGET,

    BEFORE_MOVE_END,
};

/**
 * @brief Expansion: Pledge. If the ally chose a different Pledge and hasn't moved yet, the user just
 * waits for it (no attack message), and the ally acts right after with the combined move.
 */
static BOOL BattleControllerPlayer_PledgeWaitsForAlly(BattleSystem *battleSys, BattleContext *battleCtx)
{
    int attacker = battleCtx->attacker;
    int ally = BattleSystem_GetPartner(battleSys, attacker);
    int maxBattlers = BattleSystem_GetMaxBattlers(battleSys);
    int pos, i;

    if (Move_IsPledge(battleCtx->moveCur) == FALSE
        || battleCtx->pledgeCombo[attacker] != MOVE_NONE
        || (BattleSystem_GetBattleType(battleSys) & BATTLE_TYPE_DOUBLES) == FALSE
        || ally == attacker
        || battleCtx->battleMons[ally].curHP == 0
        || battleCtx->battlerActions[ally][BATTLE_ACTION_PICK_COMMAND] != BATTLE_CONTROL_FIGHT
        || Pledge_Combination(battleCtx->moveCur, Battler_SelectedMove(battleCtx, ally)) == PLEDGE_COMBO_NONE) {
        return FALSE;
    }

    for (pos = 0; pos < maxBattlers; pos++) {
        if (battleCtx->battlerActionOrder[pos] == ally) {
            break;
        }
    }

    if (pos >= maxBattlers || pos <= battleCtx->turnOrderCounter) {
        return FALSE; // the ally has already moved
    }

    // the ally moves right after the user, like After You
    for (i = pos; i > battleCtx->turnOrderCounter + 1; i--) {
        battleCtx->battlerActionOrder[i] = battleCtx->battlerActionOrder[i - 1];
    }
    battleCtx->battlerActionOrder[battleCtx->turnOrderCounter + 1] = ally;

    battleCtx->pledgeCombo[ally] = battleCtx->moveCur;
    battleCtx->msgBattlerTemp = ally;
    LOAD_SUBSEQ(subscript_pledge_waiting);
    battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;
    battleCtx->commandNext = BATTLE_CONTROL_UPDATE_MOVE_BUFFERS;
    return TRUE;
}

/**
 * @brief Expansion: a combined Pledge that hit starts Rainbow on the user's side, or Sea of Fire /
 * Swamp on the target's side, for 4 turns (nothing if it is already there).
 */
static BOOL BattleControllerPlayer_PledgeCombinationEffect(BattleSystem *battleSys, BattleContext *battleCtx)
{
    int combo = Battler_PledgeCombination(battleCtx, battleCtx->attacker, battleCtx->moveTemp);
    int side, script;
    u8 *turns;

    if (combo == PLEDGE_COMBO_NONE) {
        return FALSE;
    }

    battleCtx->pledgeCombo[battleCtx->attacker] = MOVE_NONE; // only once

    if ((battleCtx->battleStatusMask2 & SYSCTL_ATTACK_MESSAGE_SHOWN) == FALSE
        || (battleCtx->moveStatusFlags & MOVE_STATUS_NO_EFFECTS)) {
        return FALSE;
    }

    side = BattleSystem_GetBattlerSide(battleSys, battleCtx->attacker);

    switch (combo) {
    case PLEDGE_COMBO_RAINBOW:
        turns = &battleCtx->rainbowTurns[side];
        script = subscript_rainbow_start;
        break;
    case PLEDGE_COMBO_SEA_OF_FIRE:
        side ^= 1;
        turns = &battleCtx->seaOfFireTurns[side];
        script = subscript_sea_of_fire_start;
        break;
    default:
        side ^= 1;
        turns = &battleCtx->swampTurns[side];
        script = subscript_swamp_start;
        break;
    }

    if (*turns) {
        return FALSE;
    }

    *turns = 4;
    battleCtx->msgBattlerTemp = BattleSystem_SideToBattler(battleSys, battleCtx, side);
    LOAD_SUBSEQ(script);
    battleCtx->commandNext = battleCtx->command;
    battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;
    return TRUE;
}

static u32 BattleControllerPlayer_StagedStat(u32 stat, int stage)
{
    if (stage >= 6) {
        return stat * (2 + stage - 6) / 2;
    }
    return stat * 2 / (2 + 6 - stage);
}

/**
 * @brief Expansion: Shell Side Arm is physical (and makes contact) when that deals more damage to the target.
 * The choice is written into the move table, so everything that reads the class or the contact flag agrees.
 */
static void BattleControllerPlayer_ShellSideArmSplit(BattleSystem *battleSys, BattleContext *battleCtx)
{
    int attacker = battleCtx->attacker;
    int defender = battleCtx->defender;

    if (battleCtx->moveCur != MOVE_SHELL_SIDE_ARM || defender == BATTLER_NONE) {
        return;
    }
    u32 atk = BattleControllerPlayer_StagedStat(BattleMon_Get(battleCtx, attacker, BATTLEMON_ATTACK, NULL), BattleMon_Get(battleCtx, attacker, BATTLEMON_ATTACK_STAGE, NULL));
    u32 spAtk = BattleControllerPlayer_StagedStat(BattleMon_Get(battleCtx, attacker, BATTLEMON_SP_ATTACK, NULL), BattleMon_Get(battleCtx, attacker, BATTLEMON_SP_ATTACK_STAGE, NULL));
    u32 def = BattleControllerPlayer_StagedStat(BattleMon_Get(battleCtx, defender, BATTLEMON_DEFENSE, NULL), BattleMon_Get(battleCtx, defender, BATTLEMON_DEFENSE_STAGE, NULL));
    u32 spDef = BattleControllerPlayer_StagedStat(BattleMon_Get(battleCtx, defender, BATTLEMON_SP_DEFENSE, NULL), BattleMon_Get(battleCtx, defender, BATTLEMON_SP_DEFENSE_STAGE, NULL));
    u32 physical = atk * (spDef ? spDef : 1);
    u32 special = spAtk * (def ? def : 1);

    if (physical > special || (physical == special && (BattleSystem_RandNext(battleSys) & 1))) {
        MOVE_DATA(MOVE_SHELL_SIDE_ARM).class = CLASS_PHYSICAL;
        MOVE_DATA(MOVE_SHELL_SIDE_ARM).flags |= MOVE_FLAG_MAKES_CONTACT;
    } else {
        MOVE_DATA(MOVE_SHELL_SIDE_ARM).class = CLASS_SPECIAL;
        MOVE_DATA(MOVE_SHELL_SIDE_ARM).flags &= ~MOVE_FLAG_MAKES_CONTACT;
    }
}

/**
 * @brief Expansion: Sky Drop's second turn drops the held target (Flying types are unaffected).
 */
static void BattleControllerPlayer_SkyDropRelease(BattleSystem *battleSys, BattleContext *battleCtx)
{
    int attacker = battleCtx->attacker;

    if (battleCtx->moveCur != MOVE_SKY_DROP
        || (ATTACKING_MON.statusVolatile & VOLATILE_CONDITION_MOVE_LOCKED) == FALSE
        || battleCtx->skyDropTarget[attacker] == 0) {
        return;
    }
    int target = battleCtx->skyDropTarget[attacker] - 1;
    battleCtx->skyDropTarget[attacker] = 0;
    battleCtx->skyDropHolder[target] = 0;
    battleCtx->battleMons[target].moveEffectsMask &= ~MOVE_EFFECT_AIRBORNE;
    battleCtx->defender = target;
    if (MON_HAS_TYPE(target, TYPE_FLYING)) {
        // the user comes back down too: it reappears with the target at the end of the move
        ATTACKING_MON.moveEffectsMask &= ~MOVE_EFFECT_SEMI_INVULNERABLE;
        battleCtx->moveStatusFlags |= MOVE_STATUS_INEFFECTIVE;
    }
}

static void BattleControllerPlayer_BeforeMove(BattleSystem *battleSys, BattleContext *battleCtx)
{
    // Expansion: a Pokémon held in the sky by Sky Drop can't move
    if (battleCtx->beforeMoveCheckState == BEFORE_MOVE_STATE_QUICK_CLAW && battleCtx->skyDropHolder[battleCtx->attacker]) {
        battleCtx->command = BATTLE_CONTROL_MOVE_END;
        return;
    }

    switch (battleCtx->beforeMoveCheckState) {
    case BEFORE_MOVE_STATE_QUICK_CLAW:
        BattleControllerPlayer_LoadQuickClawCheck(battleSys, battleCtx);
        battleCtx->beforeMoveCheckState++;
        return;

    case BEFORE_MOVE_STATE_STATUS_DISRUPTION:
        if ((battleCtx->multiHitCheckFlags & SYSCTL_SKIP_STATUS_CHECK) == FALSE
            && BattleControllerPlayer_CheckStatusDisruption(battleSys, battleCtx) == TRUE) {
            return;
        }
        battleCtx->beforeMoveCheckState++;

        // Expansion: Shell Trap does nothing unless a physical move from an opponent hit the user this turn
        if (battleCtx->moveCur == MOVE_SHELL_TRAP && ATTACKER_TURN_FLAGS.shellTrapTriggered == FALSE) {
            ATTACKER_TURN_FLAGS.shellTrapSet = FALSE;
            LOAD_SUBSEQ(subscript_shell_trap_fail);
            battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;
            battleCtx->commandNext = BATTLE_CONTROL_MOVE_END;
            battleCtx->beforeMoveCheckState = BEFORE_MOVE_START;
            return;
        }

    case BEFORE_MOVE_STATE_CHECK_OBEDIENCE:
        int result;
        int nextSeq;

        if ((battleCtx->multiHitCheckFlags & SYSCTL_SKIP_OBEDIENCE_CHECK) == FALSE) {
            result = BattleControllerPlayer_CheckObedience(battleSys, battleCtx, &nextSeq);

            if (result) {
                switch (result) {
                case OBEY_CHECK_DO_NOTHING:
                    battleCtx->commandNext = BATTLE_CONTROL_UPDATE_MOVE_BUFFERS;
                    break;
                case OBEY_CHECK_DIFFERENT_MOVE:
                    battleCtx->commandNext = battleCtx->command;
                    break;
                case OBEY_CHECK_HIT_SELF:
                    battleCtx->commandNext = BATTLE_CONTROL_LOOP_FAINTED;
                    break;
                }

                battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;
                LOAD_SUBSEQ(nextSeq);

                return;
            }
        }

        battleCtx->beforeMoveCheckState++;

    case BEFORE_MOVE_STATE_DECREMENT_PP:
        if ((battleCtx->multiHitCheckFlags & SYSCTL_SKIP_PP_DECREMENT) == FALSE
            && BattleControllerPlayer_DecrementPP(battleSys, battleCtx) == TRUE) {
            return;
        }

        battleCtx->beforeMoveCheckState++;

        if (BattleControllerPlayer_PledgeWaitsForAlly(battleSys, battleCtx) == TRUE) {
            battleCtx->beforeMoveCheckState = BEFORE_MOVE_START;
            return;
        }

    case BEFORE_MOVE_STATE_CHECK_TARGET_EXISTS:
        if (BattleControllerPlayer_HasNoTarget(battleSys, battleCtx) == TRUE) {
            return;
        }

        battleCtx->beforeMoveCheckState++;

    case BEFORE_MOVE_STATE_CHECK_STOLEN:
        if ((battleCtx->multiHitCheckFlags & SYSCTL_SKIP_STOLEN_CHECK) == FALSE
            && BattleControllerPlayer_MoveStolen(battleSys, battleCtx) == 1) {
            return;
        }

        battleCtx->beforeMoveCheckState++;

    case BEFORE_MOVE_STATE_REDIRECT_TARGET:
        BattleSystem_CheckRedirectionAbilities(battleSys, battleCtx, battleCtx->attacker, battleCtx->moveCur);
        battleCtx->beforeMoveCheckState = BEFORE_MOVE_START;
        Expansion_DragonDartsTarget(battleSys, battleCtx, TRUE);

        // expansion: Psychic Terrain
        if (battleCtx->terrain == PSYCHIC_TERRAIN
            && MOVE_DATA(battleCtx->moveCur).priority > 0
            && battleCtx->defender != BATTLER_NONE
            && BattleSystem_GetBattlerSide(battleSys, battleCtx->defender) != BattleSystem_GetBattlerSide(battleSys, battleCtx->attacker)
            && Battler_IsGrounded(battleCtx, battleCtx->defender)) {
            battleCtx->msgBattlerTemp = battleCtx->defender;
            LOAD_SUBSEQ(subscript_handle_psychic_terrain_protection);
            battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;
            battleCtx->commandNext = BATTLE_CONTROL_UPDATE_MOVE_BUFFERS;
            return;
        }
    }

    BattleControllerPlayer_SkyDropRelease(battleSys, battleCtx);
    BattleControllerPlayer_ShellSideArmSplit(battleSys, battleCtx);

    if (battleCtx->moveStatusFlags & MOVE_STATUS_NO_EFFECTS) {
        battleCtx->command = BATTLE_CONTROL_MOVE_FAILED;
    } else {
        battleCtx->battleStatusMask2 |= SYSCTL_MOVE_SUCCEEDED;

        if (battleCtx->moveCur == MOVE_TERRAIN_PULSE
            && battleCtx->terrain != TERRAIN_NONE
            && Battler_IsGrounded(battleCtx, battleCtx->attacker)) {
            static const u8 sTerrainPulseTypes[] = {
                [GRASSY_TERRAIN] = TYPE_GRASS,
                [MISTY_TERRAIN] = TYPE_FAIRY,
                [ELECTRIC_TERRAIN] = TYPE_ELECTRIC,
                [PSYCHIC_TERRAIN] = TYPE_PSYCHIC,
            };
            battleCtx->moveType = sTerrainPulseTypes[battleCtx->terrain];
        }

        if ((battleCtx->fieldConditionsMask & FIELD_CONDITION_ION_DELUGE)
            && battleCtx->moveType == TYPE_NORMAL
            && CURRENT_MOVE_DATA.type == TYPE_NORMAL) {
            battleCtx->moveType = TYPE_ELECTRIC;
        }

        // Expansion: a combined Pledge takes the type of the combination
        if (Battler_PledgeCombination(battleCtx, battleCtx->attacker, battleCtx->moveCur) != PLEDGE_COMBO_NONE) {
            battleCtx->moveType = Pledge_CombinationType(Battler_PledgeCombination(battleCtx, battleCtx->attacker, battleCtx->moveCur));
        }

        // Electrify overrides every other type change
        if (ATTACKING_MON.moveEffectsData.electrified) {
            battleCtx->moveType = TYPE_ELECTRIC;
        }

        BattleSystem_LoadScript(battleCtx, NARC_INDEX_BATTLE__SKILL__WAZA_SEQ, battleCtx->moveCur);
        battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;
        battleCtx->commandNext = BATTLE_CONTROL_TRY_MOVE;

        BattleSystem_UpdateLastResort(battleSys, battleCtx);
    }

    BattleSystem_UpdateMetronomeCount(battleSys, battleCtx);
}

enum TryMoveState {
    TRY_MOVE_START = 0,

    TRY_MOVE_STATE_CHECK_VALID_TARGET = TRY_MOVE_START,
    TRY_MOVE_STATE_TRIGGER_REDIRECTION_ABILITIES,
    TRY_MOVE_STATE_CHECK_MOVE_HITS,
    TRY_MOVE_STATE_CHECK_MOVE_HIT_OVERRIDES,
    TRY_MOVE_STATE_CHECK_TYPE_CHART,
    TRY_MOVE_STATE_TRIGGER_IMMUNITY_ABILITIES,

    TRY_MOVE_END,
};

static void BattleControllerPlayer_TryMove(BattleSystem *battleSys, BattleContext *battleCtx)
{
    switch (battleCtx->tryMoveCheckState) {
    case TRY_MOVE_STATE_CHECK_VALID_TARGET:
        battleCtx->tryMoveCheckState++;

        if (BattleControllerPlayer_HasNoTarget(battleSys, battleCtx) == TRUE) {
            return;
        }

    case TRY_MOVE_STATE_TRIGGER_REDIRECTION_ABILITIES:
        battleCtx->tryMoveCheckState++;

        if (BattleSystem_TriggerRedirectionAbilities(battleSys, battleCtx) == TRUE) {
            return;
        }

    case TRY_MOVE_STATE_CHECK_MOVE_HITS:
        if ((battleCtx->multiHitCheckFlags & SYSCTL_SKIP_ACCURACY_CHECK) == FALSE
            && battleCtx->defender != BATTLER_NONE
            && BattleControllerPlayer_CheckMoveHitAccuracy(battleSys, battleCtx, battleCtx->attacker, battleCtx->defender, battleCtx->moveCur) == 1) {
            return;
        }

        battleCtx->tryMoveCheckState++;

    case TRY_MOVE_STATE_CHECK_MOVE_HIT_OVERRIDES:
        if ((battleCtx->multiHitCheckFlags & SYSCTL_SKIP_ACCURACY_OVERRIDES) == FALSE
            && battleCtx->defender != BATTLER_NONE
            && BattleControllerPlayer_CheckMoveHitOverrides(battleSys, battleCtx, battleCtx->attacker, battleCtx->defender, battleCtx->moveCur) == 1) {
            return;
        }

        battleCtx->tryMoveCheckState++;

    case TRY_MOVE_STATE_CHECK_TYPE_CHART:
        if ((battleCtx->multiHitCheckFlags & SYSCTL_SKIP_TYPE_CHART_CHECK) == FALSE
            && battleCtx->defender != BATTLER_NONE
            && BattleControllerPlayer_CheckTypeChart(battleSys, battleCtx) == 1) {
            return;
        }

        battleCtx->tryMoveCheckState++;

    case TRY_MOVE_STATE_TRIGGER_IMMUNITY_ABILITIES:
        if ((battleCtx->multiHitCheckFlags & SYSCTL_SKIP_IMMUNITY_TRIGGERS) == FALSE
            && battleCtx->defender != BATTLER_NONE
            && BattleControllerPlayer_TriggerImmunityAbilities(battleSys, battleCtx) == 1) {
            return;
        }

        battleCtx->tryMoveCheckState++;

    case TRY_MOVE_END:
        battleCtx->tryMoveCheckState = TRY_MOVE_START;
        break;
    }

    battleCtx->command = BATTLE_CONTROL_PRIMARY_EFFECT;
}

static void BattleControllerPlayer_PrimaryEffect(BattleSystem *battleSys, BattleContext *battleCtx)
{
    int nextSeq;
    if (BattleSystem_TriggerPrimaryEffect(battleSys, battleCtx, &nextSeq) == TRUE) {
        LOAD_SUBSEQ(nextSeq);
        battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;
        battleCtx->commandNext = BATTLE_CONTROL_MOVE_FAILED;

        return;
    }

    battleCtx->command = BATTLE_CONTROL_MOVE_FAILED;
}

static void BattleControllerPlayer_CheckMoveFailure(BattleSystem *battleSys, BattleContext *battleCtx)
{
    if (battleCtx->moveStatusFlags & MOVE_STATUS_NO_MORE_WORK) {
        battleCtx->command = BATTLE_CONTROL_LOOP_SPREAD_MOVES;
    } else if (battleCtx->moveStatusFlags & MOVE_STATUS_NO_PP) {
        LOAD_SUBSEQ(subscript_no_pp);
        battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;
        battleCtx->commandNext = BATTLE_CONTROL_UPDATE_MOVE_BUFFERS;
    } else if (battleCtx->multiHitLoop && (battleCtx->moveStatusFlags & MOVE_STATUS_MISSED)) {
        // Thrashing moves have a special status flag.
        battleCtx->moveStatusFlags &= ~MOVE_STATUS_MISSED;
        battleCtx->moveStatusFlags |= MOVE_STATUS_MULTI_HIT_DISRUPTED;
        battleCtx->command = BATTLE_CONTROL_AFTER_MOVE_MESSAGE;
    } else if (battleCtx->moveStatusFlags & MOVE_STATUS_DID_NOT_HIT) {
        LOAD_SUBSEQ(subscript_missed);
        battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;
        battleCtx->commandNext = BATTLE_CONTROL_LOOP_FAINTED; // crash damage can kill
    } else if (battleCtx->moveCur == MOVE_SKY_DROP
        && (battleCtx->battleStatusMask & SYSCTL_LAST_OF_MULTI_TURN) == FALSE // set on the second turn by the effect script
        && battleCtx->defender != BATTLER_NONE) {
        // Expansion: Sky Drop's first turn lifts the target instead of hitting it
        if (DEFENDING_MON.weight >= 2000) {
            LOAD_SUBSEQ(subscript_sky_drop_too_heavy);
            battleCtx->commandNext = BATTLE_CONTROL_UPDATE_MOVE_BUFFERS;
        } else if (DEFENDING_MON.statusVolatile & VOLATILE_CONDITION_SUBSTITUTE) {
            battleCtx->moveStatusFlags |= MOVE_STATUS_FAILED;
            LOAD_SUBSEQ(subscript_missed);
            battleCtx->commandNext = BATTLE_CONTROL_LOOP_FAINTED;
        } else {
            battleCtx->skyDropHolder[battleCtx->defender] = battleCtx->attacker + 1;
            battleCtx->skyDropTarget[battleCtx->attacker] = battleCtx->defender + 1;
            LOAD_SUBSEQ(subscript_sky_drop_lift);
            battleCtx->commandNext = BATTLE_CONTROL_UPDATE_MOVE_BUFFERS;
        }
        battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;
    } else {
        battleCtx->command = BATTLE_CONTROL_USE_MOVE;
    }
}

static void BattleControllerPlayer_UseMove(BattleSystem *battleSys, BattleContext *battleCtx)
{
    LOAD_SUBSEQ(subscript_use_move);
    battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;
    battleCtx->commandNext = BATTLE_CONTROL_UPDATE_HP;
}

static void BattleControllerPlayer_UpdateHP(BattleSystem *battleSys, BattleContext *battleCtx)
{
    if (battleCtx->moveStatusFlags & MOVE_STATUS_ONE_HIT_KO) {
        battleCtx->damage = DEFENDING_MON.maxHP * -1;
    }

    if (battleCtx->damage) {
        int itemEffect = Battler_HeldItemEffect(battleCtx, battleCtx->defender);
        int itemPower = Battler_HeldItemPower(battleCtx, battleCtx->defender, 0);

        GF_ASSERT(battleCtx->damage < 0);

        if (BattleSystem_GetBattlerSide(battleSys, battleCtx->attacker) == BattleSystem_GetBattlerSide(battleSys, battleCtx->defender)) {
            BattleController_EmitIncrementRecord(battleSys, battleCtx->attacker, 0, RECORD_ATTACKED_ALLY);
        }

        battleCtx->lastHitByBattler[battleCtx->defender] = battleCtx->attacker;

        if ((DEFENDING_MON.statusVolatile & VOLATILE_CONDITION_SUBSTITUTE) && battleCtx->damage < 0) {
            if (DEFENDING_MON.moveEffectsData.substituteHP + battleCtx->damage <= 0) {
                ATTACKER_SELF_TURN_FLAGS.shellBellDamageDealt += DEFENDING_MON.moveEffectsData.substituteHP * -1;
                DEFENDING_MON.statusVolatile &= ~VOLATILE_CONDITION_SUBSTITUTE;
                battleCtx->hitDamage = DEFENDING_MON.moveEffectsData.substituteHP * -1;
                DEFENDING_MON.moveEffectsData.substituteHP = 0;
            } else {
                ATTACKER_SELF_TURN_FLAGS.shellBellDamageDealt += battleCtx->damage;
                DEFENDING_MON.moveEffectsData.substituteHP += battleCtx->damage;
                battleCtx->hitDamage = battleCtx->damage;
            }

            DEFENDER_SELF_TURN_FLAGS.statusFlags |= SELF_TURN_FLAG_SUBSTITUTE_HIT;
            battleCtx->msgBattlerTemp = battleCtx->defender;

            LOAD_SUBSEQ(subscript_hit_substitute);
            battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;
            battleCtx->commandNext = BATTLE_CONTROL_AFTER_MOVE_MESSAGE;

            return;
        }

        if (CURRENT_MOVE_DATA.effect == BATTLE_EFFECT_LEAVE_WITH_1_HP
            && DEFENDING_MON.curHP + battleCtx->damage <= 0) {
            battleCtx->damage = (DEFENDING_MON.curHP - 1) * -1;
        }

        if (DEFENDER_TURN_FLAGS.enduring == 0) {
            if (itemEffect == HOLD_EFFECT_MAYBE_ENDURE && (BattleSystem_RandNext(battleSys) % 100) < itemPower) {
                DEFENDER_SELF_TURN_FLAGS.focusItemActivated = TRUE;
            }

            if (itemEffect == HOLD_EFFECT_ENDURE && DEFENDING_MON.curHP == DEFENDING_MON.maxHP) {
                DEFENDER_SELF_TURN_FLAGS.focusItemActivated = TRUE;
            }
        }

        if ((DEFENDER_TURN_FLAGS.enduring || DEFENDER_SELF_TURN_FLAGS.focusItemActivated)
            && DEFENDING_MON.curHP + battleCtx->damage <= 0) {
            battleCtx->damage = (DEFENDING_MON.curHP - 1) * -1;

            if (DEFENDER_TURN_FLAGS.enduring) {
                battleCtx->moveStatusFlags |= MOVE_STATUS_ENDURED;
            } else {
                battleCtx->moveStatusFlags |= MOVE_STATUS_ENDURED_ITEM;
            }
        }

        battleCtx->storedDamage[battleCtx->defender] += battleCtx->damage;

        if (battleCtx->battleMons[battleCtx->defender].timesDamaged < 0xFF) {
            battleCtx->battleMons[battleCtx->defender].timesDamaged++;
        }

        if (CURRENT_MOVE_DATA.class == CLASS_PHYSICAL) {
            // Expansion: Shell Trap goes off, its user acts right after this move
            if (DEFENDER_TURN_FLAGS.shellTrapSet
                && DEFENDER_TURN_FLAGS.shellTrapTriggered == FALSE
                && BattleSystem_GetBattlerSide(battleSys, battleCtx->defender) != BattleSystem_GetBattlerSide(battleSys, battleCtx->attacker)) {
                int maxBattlers = BattleSystem_GetMaxBattlers(battleSys);
                int insert = battleCtx->turnOrderCounter + 1;

                DEFENDER_TURN_FLAGS.shellTrapTriggered = TRUE;
                for (int pos = insert + 1; pos < maxBattlers; pos++) {
                    if (battleCtx->battlerActionOrder[pos] == battleCtx->defender) {
                        for (int k = pos; k > insert; k--) {
                            battleCtx->battlerActionOrder[k] = battleCtx->battlerActionOrder[k - 1];
                        }
                        battleCtx->battlerActionOrder[insert] = battleCtx->defender;
                        break;
                    }
                }
            }
            DEFENDER_TURN_FLAGS.physicalDamageTakenFrom[battleCtx->attacker] = battleCtx->damage;
            DEFENDER_TURN_FLAGS.physicalDamageLastAttacker = battleCtx->attacker;
            DEFENDER_TURN_FLAGS.physicalDamageAttackerMask |= FlagIndex(battleCtx->attacker);
            DEFENDER_SELF_TURN_FLAGS.physicalDamageTaken = battleCtx->damage;
            DEFENDER_SELF_TURN_FLAGS.physicalDamageLastAttacker = battleCtx->attacker;
        } else if (CURRENT_MOVE_DATA.class == CLASS_SPECIAL) {
            DEFENDER_TURN_FLAGS.specialDamageTakenFrom[battleCtx->attacker] = battleCtx->damage;
            DEFENDER_TURN_FLAGS.specialDamageLastAttacker = battleCtx->attacker;
            DEFENDER_TURN_FLAGS.specialDamageAttackerMask |= FlagIndex(battleCtx->attacker);
            DEFENDER_SELF_TURN_FLAGS.specialDamageTaken = battleCtx->damage;
            DEFENDER_SELF_TURN_FLAGS.specialDamageLastAttacker = battleCtx->attacker;
        }

        if (DEFENDING_MON.curHP + battleCtx->damage <= 0) {
            ATTACKER_SELF_TURN_FLAGS.shellBellDamageDealt += DEFENDING_MON.curHP * -1;
        } else {
            ATTACKER_SELF_TURN_FLAGS.shellBellDamageDealt += battleCtx->damage;
        }

        DEFENDER_TURN_FLAGS.lastDamageTaken = battleCtx->damage;
        DEFENDER_TURN_FLAGS.lastAttacker = battleCtx->attacker;
        battleCtx->msgBattlerTemp = battleCtx->defender;
        battleCtx->hpCalcTemp = battleCtx->damage;

        LOAD_SUBSEQ(subscript_update_hp);
        battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;
        battleCtx->commandNext = BATTLE_CONTROL_AFTER_MOVE_MESSAGE;
        battleCtx->battleStatusMask |= SYSCTL_MOVE_HIT;
    } else {
        battleCtx->command = BATTLE_CONTROL_AFTER_MOVE_MESSAGE;
    }
}

enum AfterMoveMessageState {
    AFTER_MOVE_MESSAGE_START = 0,

    ONE_HIT_CRITICAL = 0,
    ONE_HIT_STATUS,
    ONE_HIT_TRIGGER_SECONDARY,
    ONE_HIT_FORM_CHANGE,
    ONE_HIT_RAGE,
    ONE_HIT_EERIE_SPELL,
    ONE_HIT_BATCH_L,
    ONE_HIT_BATCH_M,
    ONE_HIT_PARITY,
    ONE_HIT_TRIGGER_ABILITY,
    ONE_HIT_EXTRA_FLINCH,

    MULTI_HIT_CRITICAL = 0,
    MULTI_HIT_TRIGGER_SECONDARY,
    MULTI_HIT_FORM_CHANGE,
    MULTI_HIT_RAGE,
    MULTI_HIT_TRIGGER_ABILITY,
    MULTI_HIT_STATUS,
    MULTI_HIT_EXTRA_FLINCH,
    MULTI_HIT_PARITY,
};

static void BattleControllerPlayer_AfterMoveMessage(BattleSystem *battleSys, BattleContext *battleCtx)
{
    switch (battleCtx->afterMoveMessageType) {
    case AFTER_MOVE_MESSAGE_ONE_HIT:
        switch (battleCtx->afterMoveMessageState) {
        case ONE_HIT_CRITICAL:
            battleCtx->afterMoveMessageState++;
            if (BattleControllerPlayer_CriticalMessage(battleSys, battleCtx) == TRUE) {
                return;
            }

        case ONE_HIT_STATUS:
            battleCtx->afterMoveMessageState++;
            if (BattleControllerPlayer_FollowupMessage(battleSys, battleCtx) == TRUE) {
                return;
            }

        case ONE_HIT_TRIGGER_SECONDARY:
            int secondaryEffSeq;

            battleCtx->afterMoveMessageState++;
            if (BattleSystem_TriggerSecondaryEffect(battleSys, battleCtx, &secondaryEffSeq) == TRUE
                && (battleCtx->moveStatusFlags & MOVE_STATUS_DID_NOT_HIT) == FALSE) {
                LOAD_SUBSEQ(secondaryEffSeq);
                battleCtx->commandNext = battleCtx->command;
                battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;

                return;
            }

        case ONE_HIT_FORM_CHANGE:
            battleCtx->afterMoveMessageState++;

            // Shaymin changes forms from Sky to Land whenever it is Frozen.
            LOAD_SUBSEQ(subscript_check_shaymin_form);
            battleCtx->commandNext = battleCtx->command;
            battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;

            return;

        case ONE_HIT_RAGE:
            battleCtx->afterMoveMessageState++;
            BattleControllerPlayer_CountRageFistHit(battleSys, battleCtx);
            if (BattleControllerPlayer_RageBuilding(battleSys, battleCtx) == TRUE) {
                return;
            }

        case ONE_HIT_EERIE_SPELL:
            battleCtx->afterMoveMessageState++;
            if (BattleControllerPlayer_EerieSpell(battleSys, battleCtx) == TRUE) {
                return;
            }

        case ONE_HIT_BATCH_L:
            battleCtx->afterMoveMessageState++;
            if (BattleControllerPlayer_BatchLAfterHit(battleSys, battleCtx) == TRUE) {
                return;
            }

        case ONE_HIT_BATCH_M:
            battleCtx->afterMoveMessageState++;
            if (BattleControllerPlayer_BatchMAfterHit(battleSys, battleCtx) == TRUE) {
                return;
            }

        case ONE_HIT_PARITY:
            battleCtx->afterMoveMessageState++;
            if (BattleControllerPlayer_ParityAfterHit(battleSys, battleCtx) == TRUE) {
                return;
            }

        case ONE_HIT_TRIGGER_ABILITY:
            int abilitySeq;

            battleCtx->afterMoveMessageState++;
            if (BattleSystem_TriggerAbilityOnHit(battleSys, battleCtx, &abilitySeq) == TRUE) {
                LOAD_SUBSEQ(abilitySeq);
                battleCtx->commandNext = battleCtx->command;
                battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;

                return;
            }

        case ONE_HIT_EXTRA_FLINCH:
            battleCtx->afterMoveMessageState++;
            if (BattleControllerPlayer_CheckExtraFlinch(battleSys, battleCtx) == TRUE) {
                return;
            }

        default:
            break;
        }
        break;

    case AFTER_MOVE_MESSAGE_MULTI_HIT:
        switch (battleCtx->afterMoveMessageState) {
        case MULTI_HIT_CRITICAL:
            battleCtx->afterMoveMessageState++;
            if (BattleControllerPlayer_CriticalMessage(battleSys, battleCtx) == TRUE) {
                return;
            }

        case MULTI_HIT_TRIGGER_SECONDARY:
            int secondaryEffSeq;

            battleCtx->afterMoveMessageState++;
            if (BattleSystem_TriggerSecondaryEffect(battleSys, battleCtx, &secondaryEffSeq) == TRUE
                && (battleCtx->moveStatusFlags & MOVE_STATUS_DID_NOT_HIT) == FALSE) {
                LOAD_SUBSEQ(secondaryEffSeq);
                battleCtx->commandNext = battleCtx->command;
                battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;

                return;
            }

        case MULTI_HIT_FORM_CHANGE:
            battleCtx->afterMoveMessageState++;

            // Shaymin changes forms from Sky to Land whenever it is Frozen.
            LOAD_SUBSEQ(subscript_check_shaymin_form);
            battleCtx->commandNext = battleCtx->command;
            battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;

            return;

        case MULTI_HIT_RAGE:
            battleCtx->afterMoveMessageState++;
            BattleControllerPlayer_CountRageFistHit(battleSys, battleCtx);
            if (BattleControllerPlayer_RageBuilding(battleSys, battleCtx) == TRUE) {
                return;
            }

        case MULTI_HIT_TRIGGER_ABILITY:
            int abilitySeq;

            battleCtx->afterMoveMessageState++;
            if (BattleSystem_TriggerAbilityOnHit(battleSys, battleCtx, &abilitySeq) == TRUE) {
                LOAD_SUBSEQ(abilitySeq);
                battleCtx->commandNext = battleCtx->command;
                battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;

                return;
            }

        case MULTI_HIT_STATUS:
            battleCtx->afterMoveMessageState++;
            if (BattleControllerPlayer_FollowupMessage(battleSys, battleCtx) == TRUE) {
                return;
            }

        case MULTI_HIT_EXTRA_FLINCH:
            battleCtx->afterMoveMessageState++;
            if (BattleControllerPlayer_CheckExtraFlinch(battleSys, battleCtx) == TRUE) {
                return;
            }

        case MULTI_HIT_PARITY:
            battleCtx->afterMoveMessageState++;
            if (BattleControllerPlayer_ParityAfterHit(battleSys, battleCtx) == TRUE) {
                return;
            }

        default:
            break;
        }
        break;
    }

    battleCtx->afterMoveMessageState = AFTER_MOVE_MESSAGE_START;
    battleCtx->command = BATTLE_CONTROL_AFTER_MOVE_EFFECT;
}

static void BattleControllerPlayer_LeftoverState29(BattleSystem *battleSys, BattleContext *battleCtx)
{
    return;
}

static inline int CalcCurrentMoveType(BattleContext *battleCtx)
{
    if (Battler_Ability(battleCtx, battleCtx->attacker) == ABILITY_NORMALIZE) {
        return TYPE_NORMAL;
    } else if (battleCtx->moveType) {
        return battleCtx->moveType;
    }

    return CURRENT_MOVE_DATA.type;
}

enum AfterMoveEffectState {
    AFTER_MOVE_EFFECT_START = 0,

    AFTER_MOVE_EFFECT_TOGGLE_VANISH_FLAG = AFTER_MOVE_EFFECT_START,
    AFTER_MOVE_EFFECT_SYNCHRONIZE_STATUS,
    AFTER_MOVE_EFFECT_TRIGGER_SWITCH_IN_EFFECTS,
    AFTER_MOVE_EFFECT_ATTACKER_ITEM,
    AFTER_MOVE_EFFECT_DEFENDER_ITEM,
    AFTER_MOVE_EFFECT_TRIGGER_ITEMS_ON_HIT,
    AFTER_MOVE_EFFECT_THAW_DEFENDER,
    AFTER_MOVE_EFFECT_HELD_ITEM_STATUS,

    AFTER_MOVE_EFFECT_END
};

static void BattleControllerPlayer_AfterMoveEffects(BattleSystem *battleSys, BattleContext *battleCtx)
{
    switch (battleCtx->afterMoveEffectState) {
    case AFTER_MOVE_EFFECT_TOGGLE_VANISH_FLAG:
        BOOL anyFlipped = FALSE;
        while (battleCtx->afterMoveEffectTemp < BattleSystem_GetMaxBattlers(battleSys)) {
            if ((battleCtx->battleMons[battleCtx->afterMoveEffectTemp].moveEffectsMask & MOVE_EFFECT_SEMI_INVULNERABLE) == FALSE
                && (battleCtx->battleMons[battleCtx->afterMoveEffectTemp].moveEffectsTemp & MOVE_EFFECT_SEMI_INVULNERABLE)) {
                battleCtx->battleMons[battleCtx->afterMoveEffectTemp].moveEffectsTemp &= ~MOVE_EFFECT_SEMI_INVULNERABLE;

                LOAD_SUBSEQ(subscript_vanish_off);
                battleCtx->msgBattlerTemp = battleCtx->afterMoveEffectTemp;
                battleCtx->commandNext = battleCtx->command;
                battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;
                anyFlipped = TRUE;
            }

            battleCtx->afterMoveEffectTemp++;

            if (anyFlipped) {
                return;
            }
        }

        battleCtx->afterMoveEffectState++;
        battleCtx->afterMoveEffectTemp = 0;

    case AFTER_MOVE_EFFECT_SYNCHRONIZE_STATUS:
        battleCtx->afterMoveEffectState++;

        if (BattleSystem_SynchronizeStatus(battleSys, battleCtx, battleCtx->command) == TRUE) {
            return;
        }

    case AFTER_MOVE_EFFECT_TRIGGER_SWITCH_IN_EFFECTS:
        int switchinSeq = BattleSystem_TriggerEffectOnSwitch(battleSys, battleCtx);
        if (switchinSeq) {
            LOAD_SUBSEQ(switchinSeq);
            battleCtx->commandNext = battleCtx->command;
            battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;

            return;
        }

        battleCtx->afterMoveEffectState++;

    case AFTER_MOVE_EFFECT_ATTACKER_ITEM:
        battleCtx->afterMoveEffectState++;

        if (BattleSystem_TriggerHeldItem(battleSys, battleCtx, battleCtx->attacker) == TRUE) {
            return;
        }

    case AFTER_MOVE_EFFECT_DEFENDER_ITEM:
        battleCtx->afterMoveEffectState++;

        if (battleCtx->defender != BATTLER_NONE && BattleSystem_TriggerHeldItem(battleSys, battleCtx, battleCtx->defender) == TRUE) {
            return;
        }

    case AFTER_MOVE_EFFECT_TRIGGER_ITEMS_ON_HIT:
        battleCtx->afterMoveEffectState++;

        int itemSeq;
        if (BattleSystem_TriggerHeldItemOnHit(battleSys, battleCtx, &itemSeq) == TRUE) {
            LOAD_SUBSEQ(itemSeq);
            battleCtx->commandNext = battleCtx->command;
            battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;

            return;
        }

    case AFTER_MOVE_EFFECT_THAW_DEFENDER:
        int moveType = CalcCurrentMoveType(battleCtx);
        battleCtx->afterMoveEffectState++;

        if (battleCtx->defender != BATTLER_NONE
            && (DEFENDING_MON.status & MON_CONDITION_FREEZE)
            && (battleCtx->moveStatusFlags & MOVE_STATUS_MULTI_HIT_DISRUPTED) == FALSE
            && battleCtx->defender != battleCtx->attacker
            && (DEFENDER_SELF_TURN_FLAGS.physicalDamageTaken || DEFENDER_SELF_TURN_FLAGS.specialDamageTaken)
            && DEFENDING_MON.curHP
            && (moveType == TYPE_FIRE
                // Expansion: these thaw the target too (hg-engine gMovesThatThawFrozenMons)
                || battleCtx->moveCur == MOVE_SCALD || battleCtx->moveCur == MOVE_STEAM_ERUPTION
                || battleCtx->moveCur == MOVE_SCORCHING_SANDS || battleCtx->moveCur == MOVE_MATCHA_GOTCHA)) {
            battleCtx->msgBattlerTemp = battleCtx->defender;

            LOAD_SUBSEQ(subscript_thaw_out);
            battleCtx->commandNext = battleCtx->command;
            battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;

            return;
        }

    case AFTER_MOVE_EFFECT_HELD_ITEM_STATUS:
        int battler;
        BOOL result = FALSE;
        int nextSeq;

        while (battleCtx->afterMoveEffectTemp < BattleSystem_GetMaxBattlers(battleSys)) {
            battler = battleCtx->monSpeedOrder[battleCtx->afterMoveEffectTemp];

            if (battleCtx->battlersSwitchingMask & FlagIndex(battler)) {
                battleCtx->afterMoveEffectTemp++;
                continue;
            }

            battleCtx->afterMoveEffectTemp++;

            if (BattleSystem_TriggerHeldItemOnStatus(battleSys, battleCtx, battler, &nextSeq) == TRUE) {
                battleCtx->msgBattlerTemp = battler;

                LOAD_SUBSEQ(nextSeq);
                battleCtx->commandNext = battleCtx->command;
                battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;

                result = TRUE;
                break;
            }
        }

        if (result == FALSE) {
            battleCtx->afterMoveEffectState++;
            battleCtx->afterMoveEffectTemp = 0;
        }
        break;

    default:
        break;
    }

    battleCtx->afterMoveEffectState = AFTER_MOVE_EFFECT_START;
    battleCtx->afterMoveEffectTemp = 0;
    battleCtx->command = BATTLE_CONTROL_LOOP_MULTI_HIT;
}

static void BattleControllerPlayer_LeftoverState32(BattleSystem *battleSys, BattleContext *battleCtx)
{
    return;
}

static void BattleControllerPlayer_LoopMultiHit(BattleSystem *battleSys, BattleContext *battleCtx)
{
    if (battleCtx->multiHitNumHits) {
        // Expansion: Dragon Darts goes on to the target's ally even when the first target fainted
        BOOL dartsGoOn = battleCtx->moveCur == MOVE_DRAGON_DARTS
            && battleCtx->dragonDartsStatus == DRAGON_DARTS_CAN_DIVERT
            && battleCtx->defender != BATTLER_NONE
            && battleCtx->battleMons[BattleSystem_GetPartner(battleSys, battleCtx->defender)].curHP
            && BattleSystem_GetPartner(battleSys, battleCtx->defender) != battleCtx->attacker;
        if (dartsGoOn && battleCtx->faintedMon != BATTLER_NONE) {
            battleCtx->faintedMon = BATTLER_NONE; // its faint is still handled after the move (SYSCTL_MON_FAINTED)
        }

        if (battleCtx->faintedMon == BATTLER_NONE
            && (ATTACKING_MON.status & MON_CONDITION_SLEEP) == FALSE // e.g., Effect Spore
            && (battleCtx->moveStatusFlags & MOVE_STATUS_MULTI_HIT_DISRUPTED) == FALSE) {
            if (--battleCtx->multiHitCounter) {
                battleCtx->multiHitLoop = TRUE;
                BattleSystem_SetupLoop(battleSys, battleCtx);

                battleCtx->battleStatusMask &= ~SYSCTL_PLAYED_MOVE_ANIMATION; // force the animation to play again
                battleCtx->multiHitCheckFlags = battleCtx->multiHitAccuracyCheck;

                int dartsTarget = battleCtx->defender;
                Expansion_DragonDartsTarget(battleSys, battleCtx, FALSE);
                if (battleCtx->defender != dartsTarget) {
                    battleCtx->multiHitCheckFlags = SYSCTL_HIT_MULTIPLE_TARGETS; // a new target: check accuracy again
                }

                BattleSystem_LoadScript(battleCtx, NARC_INDEX_BATTLE__SKILL__WAZA_SEQ, battleCtx->moveCur); // reload the move's script
                battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;
                battleCtx->commandNext = BATTLE_CONTROL_TRY_MOVE;
            } else if (battleCtx->moveCur == MOVE_DRAGON_DARTS && battleCtx->dragonDartsStatus != DRAGON_DARTS_NO_DIVERTING) {
                battleCtx->command = BATTLE_CONTROL_LOOP_FAINTED; // Expansion: no "Hit 2 times!" in doubles (hg-engine)
            } else {
                battleCtx->msgTemp = battleCtx->multiHitNumHits;

                LOAD_SUBSEQ(subscript_hit_x_times);
                battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;
                battleCtx->commandNext = BATTLE_CONTROL_LOOP_FAINTED;
            }
        } else {
            if (battleCtx->faintedMon != BATTLER_NONE || (ATTACKING_MON.status & MON_CONDITION_SLEEP)) {
                // If an effect (such as Effect Spore) puts the attacker to sleep or the target faints
                // during the multi-hit loop, immediately terminate it.
                battleCtx->msgTemp = battleCtx->multiHitNumHits - battleCtx->multiHitCounter + 1;
            } else {
                battleCtx->msgTemp = battleCtx->multiHitNumHits - battleCtx->multiHitCounter;
            }

            LOAD_SUBSEQ(subscript_hit_x_times);
            battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;
            battleCtx->commandNext = BATTLE_CONTROL_LOOP_FAINTED;
        }

        BattleController_EmitClearMessageBox(battleSys);
    } else {
        battleCtx->command = BATTLE_CONTROL_LOOP_FAINTED;
    }
}

static void BattleControllerPlayer_LoopWhileFainted(BattleSystem *battleSys, BattleContext *battleCtx)
{
    if (battleCtx->battleStatusMask & SYSCTL_MON_FAINTED) {
        BattleControllerPlayer_AnyFainted(battleCtx, BATTLE_CONTROL_LOOP_FAINTED, BATTLE_CONTROL_LOOP_FAINTED, FALSE);
    } else {
        battleCtx->command = BATTLE_CONTROL_LOOP_SPREAD_MOVES;
    }
}

static void BattleControllerPlayer_LoopSpreadMoves(BattleSystem *battleSys, BattleContext *battleCtx)
{
    if (battleCtx->battleStatusMask2 & SYSCTL_MAGIC_COAT_REFLECTED) {
        battleCtx->battleStatusMask2 &= ~SYSCTL_MAGIC_COAT_REFLECTED;
        battleCtx->defender = battleCtx->attacker;
        battleCtx->attacker = battleCtx->magicCoatMon;
    }

    BattleControllerPlayer_UpdateFlagsWhenHit(battleSys, battleCtx);

    if (CURRENT_MOVE_DATA.range == RANGE_ADJACENT_OPPONENTS
        && (battleCtx->battleStatusMask & SYSCTL_CHECK_LOOP_ONLY_ONCE) == FALSE
        && battleCtx->battlerCounter < BattleSystem_GetMaxBattlers(battleSys)) {
        battleCtx->multiHitCheckFlags = SYSCTL_HIT_MULTIPLE_TARGETS;

        int maxBattlers = BattleSystem_GetMaxBattlers(battleSys); // unused, but must stay to match
        BattlerData *battlerData = BattleSystem_GetBattlerData(battleSys, battleCtx->attacker);
        u8 battlerType = BattlerData_GetBattlerType(battlerData);

        do {
            int battler = battleCtx->monSpeedOrder[battleCtx->battlerCounter++];
            if ((battleCtx->battlersSwitchingMask & FlagIndex(battler)) == FALSE && battleCtx->battleMons[battler].curHP) {
                battlerData = BattleSystem_GetBattlerData(battleSys, battler);

                // Loop back to the start of the move if battlers are on opposite sides
                if (((battlerType & BATTLER_THEM) && (BattlerData_GetBattlerType(battlerData) & BATTLER_THEM) == FALSE)
                    || ((battlerType & BATTLER_THEM) == FALSE && (BattlerData_GetBattlerType(battlerData) & BATTLER_THEM))) {
                    BattleSystem_SetupLoop(battleSys, battleCtx);
                    battleCtx->defender = battler;
                    battleCtx->command = BATTLE_CONTROL_BEFORE_MOVE;
                    break;
                }
            }
        } while (battleCtx->battlerCounter < BattleSystem_GetMaxBattlers(battleSys));

        BattleController_EmitClearMessageBox(battleSys);
    } else if (CURRENT_MOVE_DATA.range == RANGE_ALL_ADJACENT
        && (battleCtx->battleStatusMask & SYSCTL_CHECK_LOOP_ONLY_ONCE) == FALSE
        && battleCtx->battlerCounter < BattleSystem_GetMaxBattlers(battleSys)) {
        battleCtx->multiHitCheckFlags = SYSCTL_HIT_MULTIPLE_TARGETS;
        int maxBattlers = BattleSystem_GetMaxBattlers(battleSys); // unused, but must stay to match.

        do {
            int battler = battleCtx->monSpeedOrder[battleCtx->battlerCounter++];
            if ((battleCtx->battlersSwitchingMask & FlagIndex(battler)) == FALSE
                && battleCtx->battleMons[battler].curHP
                && battler != battleCtx->attacker) {
                BattleSystem_SetupLoop(battleSys, battleCtx);
                battleCtx->defender = battler;
                battleCtx->command = BATTLE_CONTROL_BEFORE_MOVE;
                break;
            }
        } while (battleCtx->battlerCounter < BattleSystem_GetMaxBattlers(battleSys));

        BattleController_EmitClearMessageBox(battleSys);
    } else {
        battleCtx->command = BATTLE_CONTROL_FAINT_AFTER_SELFDESTRUCT;
    }
}

static void BattleControllerPlayer_FaintAfterSelfdestruct(BattleSystem *battleSys, BattleContext *battleCtx)
{
    if (battleCtx->battleStatusMask & SYSCTL_MON_SELFDESTRUCTED) {
        battleCtx->faintedMon = LowestBit((battleCtx->battleStatusMask & SYSCTL_MON_SELFDESTRUCTED) >> SYSCTL_MON_SELFDESTRUCTED_SHIFT);
        battleCtx->battleStatusMask &= ~SYSCTL_MON_SELFDESTRUCTED;

        LOAD_SUBSEQ(subscript_after_selfdestruct);
        battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;
        battleCtx->commandNext = BATTLE_CONTROL_TRIGGER_AFTER_HIT_EFFECTS;
    } else {
        battleCtx->command = BATTLE_CONTROL_TRIGGER_AFTER_HIT_EFFECTS;
    }
}

static void BattleControllerPlayer_TriggerAfterHitEffects(BattleSystem *battleSys, BattleContext *battleCtx)
{
    if (BattleControllerPlayer_TriggerAfterMoveHitEffects(battleSys, battleCtx) == TRUE) {
        return;
    }

    battleCtx->command = BATTLE_CONTROL_UPDATE_MOVE_BUFFERS;
}

static void BattleControllerPlayer_LeftoverState37(BattleSystem *battleSys, BattleContext *battleCtx)
{
    return;
}

/**
 * @brief Expansion: Round. Every other Pokémon that chose Round this turn and hasn't moved yet acts
 * right after the user (keeping their order), and its Round has doubled power.
 */
static void BattleControllerPlayer_RoundMoveUpOtherUsers(BattleSystem *battleSys, BattleContext *battleCtx)
{
    int maxBattlers = BattleSystem_GetMaxBattlers(battleSys);
    int insert = battleCtx->turnOrderCounter + 1;

    battleCtx->roundUsedThisTurn = TRUE;
    for (int pos = insert; pos < maxBattlers; pos++) {
        int battler = battleCtx->battlerActionOrder[pos];

        if (battleCtx->battleMons[battler].curHP == 0
            || battleCtx->battlerActions[battler][BATTLE_ACTION_PICK_COMMAND] != BATTLE_CONTROL_FIGHT
            || Battler_SelectedMove(battleCtx, battler) != MOVE_ROUND) {
            continue;
        }

        for (int k = pos; k > insert; k--) {
            battleCtx->battlerActionOrder[k] = battleCtx->battlerActionOrder[k - 1];
        }
        battleCtx->battlerActionOrder[insert++] = battler;
    }
}

static void BattleControllerPlayer_UpdateMoveBuffers(BattleSystem *battleSys, BattleContext *battleCtx)
{
    // Expansion (hg-engine HEAVY_RECOIL): Steel Beam / Mind Blown cost half the user's max HP (rounded up)
    if (battleCtx->steelBeamRecoilDone) {
        battleCtx->steelBeamRecoilDone = FALSE;
    } else if ((battleCtx->moveCur == MOVE_STEEL_BEAM || battleCtx->moveCur == MOVE_MIND_BLOWN)
        && (battleCtx->battleStatusMask2 & SYSCTL_ATTACK_MESSAGE_SHOWN)
        && ATTACKING_MON.curHP
        && Battler_Ability(battleCtx, battleCtx->attacker) != ABILITY_MAGIC_GUARD) {
        battleCtx->steelBeamRecoilDone = TRUE;
        LOAD_SUBSEQ(subscript_recoil_half_max_hp);
        battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;
        battleCtx->commandNext = BATTLE_CONTROL_UPDATE_MOVE_BUFFERS;
        return;
    }

    if (BattleControllerPlayer_PledgeCombinationEffect(battleSys, battleCtx) == TRUE) {
        return;
    }

    u8 itemEffect = Battler_HeldItemEffect(battleCtx, battleCtx->attacker);

    if ((battleCtx->battleStatusMask & SYSCTL_FIRST_OF_MULTI_TURN)
        || (battleCtx->battleStatusMask2 & SYSCTL_ATTACK_MESSAGE_SHOWN)) {
        if (itemEffect == HOLD_EFFECT_CHOICE_ATK
            || itemEffect == HOLD_EFFECT_CHOICE_SPEED
            || itemEffect == HOLD_EFFECT_CHOICE_SPATK) {
            if (battleCtx->moveTemp != MOVE_STRUGGLE
                && (battleCtx->moveTemp != MOVE_U_TURN || (battleCtx->battleStatusMask2 & SYSCTL_UTURN_ACTIVE) == FALSE)
                && (battleCtx->moveTemp != MOVE_BATON_PASS || (battleCtx->battleStatusMask2 & SYSCTL_MOVE_SUCCEEDED) == FALSE)) {
                ATTACKING_MON.moveEffectsData.choiceLockedMove = battleCtx->moveTemp;
            }
        } else {
            ATTACKING_MON.moveEffectsData.choiceLockedMove = MOVE_NONE;
        }
    }

    if ((battleCtx->battleStatusMask & SYSCTL_REUSE_LAST_MOVE) == FALSE) {
        if (battleCtx->battleStatusMask2 & SYSCTL_ATTACK_MESSAGE_SHOWN) {
            battleCtx->moveProtect[battleCtx->attacker] = battleCtx->moveCur;
            battleCtx->movePrev = battleCtx->moveTemp;
        } else {
            battleCtx->moveProtect[battleCtx->attacker] = MOVE_NONE;
            battleCtx->movePrev = MOVE_NONE;
        }

        if (battleCtx->battleStatusMask2 & SYSCTL_MOVE_SUCCEEDED) {
            battleCtx->movePrevByBattler[battleCtx->attacker] = battleCtx->moveTemp;
        } else {
            battleCtx->movePrevByBattler[battleCtx->attacker] = MOVE_NONE;
        }
    }

    if (battleCtx->battleStatusMask2 & SYSCTL_ATTACK_MESSAGE_SHOWN) {
        battleCtx->moveSketched[battleCtx->attacker] = battleCtx->moveTemp;
    }

    if (battleCtx->defender != BATTLER_NONE) { // Expansion: for Instruct
        ATTACKING_MON.moveEffectsData.lastTargetBattler = battleCtx->defender;
    }

    // Expansion: Stomping Tantrum / Temper Flare double after a move that failed or missed
    ATTACKING_MON.moveEffectsData.lastMoveFailed = (battleCtx->battleStatusMask2 & SYSCTL_MOVE_SUCCEEDED) == FALSE
        || (battleCtx->moveStatusFlags & MOVE_STATUS_NO_EFFECTS) != FALSE;

    // Expansion: Fusion Flare / Fusion Bolt look at the last move that worked this turn;
    // Round and Echoed Voice count as soon as they are used, even if they miss
    if (battleCtx->battleStatusMask2 & SYSCTL_MOVE_SUCCEEDED) {
        battleCtx->lastSuccessfulMoveThisTurn = battleCtx->moveTemp;
    }
    if (battleCtx->battleStatusMask2 & SYSCTL_ATTACK_MESSAGE_SHOWN) {
        if (battleCtx->moveTemp == MOVE_ECHOED_VOICE) {
            battleCtx->echoedVoiceUsedThisTurn = TRUE;
        }
        if (battleCtx->moveTemp == MOVE_ROUND) {
            BattleControllerPlayer_RoundMoveUpOtherUsers(battleSys, battleCtx);
        }
    }

    BattleControllerPlayer_UpdateFlagsWhenHit(battleSys, battleCtx);
    BattleSystem_VerifyMetronomeCount(battleSys, battleCtx);

    battleCtx->command = BATTLE_CONTROL_MOVE_END;
}

static void BattleControllerPlayer_MoveEnd(BattleSystem *battleSys, BattleContext *battleCtx)
{
    // Expansion: Beak Blast stops burning and Shell Trap stops waiting once the move is used
    ATTACKER_TURN_FLAGS.beakBlastCharging = FALSE;
    ATTACKER_TURN_FLAGS.shellTrapSet = FALSE;

    if ((BattleSystem_GetBattleType(battleSys) & BATTLE_TYPE_NO_MOVES) == FALSE) {
        if (BattleSystem_RecoverStatusByAbility(battleSys, battleCtx, battleCtx->attacker, FALSE) == TRUE
            || (battleCtx->defender != BATTLER_NONE
                && BattleSystem_RecoverStatusByAbility(battleSys, battleCtx, battleCtx->defender, FALSE) == TRUE)
            || BattleControllerPlayer_AnyExpPayout(battleCtx, battleCtx->command, battleCtx->command) == TRUE
            || BattleControllerPlayer_CheckBattleOver(battleSys, battleCtx) == TRUE) {
            return;
        }

        int nextSeq = BattleSystem_TriggerEffectOnSwitch(battleSys, battleCtx);
        if (nextSeq) {
            LOAD_SUBSEQ(nextSeq);
            battleCtx->commandNext = battleCtx->command;
            battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;

            return;
        }

        if (BattleControllerPlayer_ToggleSemiInvulnMons(battleSys, battleCtx) == TRUE) {
            return;
        }

        BattleControllerPlayer_ClearFlags(battleSys, battleCtx);
        battleCtx->pledgeCombo[battleCtx->attacker] = MOVE_NONE; // Expansion: Pledge

        // Expansion: Instruct, the target uses its last move again (PP included) before the
        // turn goes on; the Instruct user's action ends after that move
        if (battleCtx->moveTemp == MOVE_INSTRUCT
            && battleCtx->defender != BATTLER_NONE
            && DEFENDING_MON.moveEffectsData.instructed) {
            int target = battleCtx->defender;
            BattleMon *mon = &battleCtx->battleMons[target];
            u16 move = battleCtx->movePrevByBattler[target];

            mon->moveEffectsData.instructed = FALSE;
            BattleContext_Init(battleCtx);

            if (mon->curHP && move != MOVE_NONE) {
                battleCtx->attacker = target;
                battleCtx->moveTemp = move;
                battleCtx->moveCur = move;
                battleCtx->turnFlags[target].ppDecremented = FALSE;

                if (MOVE_DATA(move).range == RANGE_SINGLE_TARGET
                    && battleCtx->battleMons[mon->moveEffectsData.lastTargetBattler].curHP) {
                    battleCtx->defender = mon->moveEffectsData.lastTargetBattler;
                } else {
                    battleCtx->defender = BattleSystem_Defender(battleSys, battleCtx, target, move, TRUE, 0);
                }

                BattleController_EmitClearMessageBox(battleSys);
                battleCtx->command = BATTLE_CONTROL_BEFORE_MOVE;
                return;
            }
        }
    }

    battleCtx->battlerActions[battleCtx->battlerActionOrder[battleCtx->turnOrderCounter]][BATTLE_ACTION_PICK_COMMAND] = BATTLE_CONTROL_MOVE_END;
    if (ATTACKER_SELF_TURN_FLAGS.trickRoomActivated) {
        BattleSystem_SortMonActionOrder(battleSys, battleCtx);
        BattleSystem_SortMonSpeedOrder(battleSys, battleCtx);
        battleCtx->turnOrderCounter = 0;
    } else {
        battleCtx->turnOrderCounter++;
    }

    BattleContext_Init(battleCtx);
    battleCtx->command = BATTLE_CONTROL_BRANCH_ACTIONS;
}

static void BattleControllerPlayer_CheckAnyFainted(BattleSystem *battleSys, BattleContext *battleCtx)
{
    if (BattleControllerPlayer_AnyFainted(battleCtx, battleCtx->command, battleCtx->command, TRUE) == TRUE) {
        return;
    }

    battleCtx->command = BATTLE_CONTROL_MOVE_END;
}

static void BattleControllerPlayer_HandleResult(BattleSystem *battleSys, BattleContext *battleCtx)
{
    if (BattleSystem_GetResultMask(battleSys) & BATTLE_RESULT_TRY_FLEE) {
        battleCtx->command = BATTLE_CONTROL_FIGHT_END;
    } else if (BattleSystem_GetResultMask(battleSys) == BATTLE_RESULT_LOSE
        || BattleSystem_GetResultMask(battleSys) == BATTLE_RESULT_DRAW) {
        LOAD_SUBSEQ(subscript_battle_lost);
        battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;
        battleCtx->commandNext = BATTLE_CONTROL_FIGHT_END;
    } else if (BattleSystem_GetResultMask(battleSys) == BATTLE_RESULT_WIN) {
        LOAD_SUBSEQ(subscript_battle_won);
        battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;
        battleCtx->commandNext = BATTLE_CONTROL_FIGHT_END;
    } else if (BattleSystem_GetResultMask(battleSys) == BATTLE_RESULT_CAPTURED_MON) {
        battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;
        battleCtx->commandNext = BATTLE_CONTROL_FIGHT_END;
    } else if (BattleSystem_GetResultMask(battleSys) == BATTLE_RESULT_PLAYER_FLED) {
        battleCtx->command = BATTLE_CONTROL_FIGHT_END;
    }

    battleCtx->battleEndFlag = TRUE;
}

static void BattleControllerPlayer_ScreenWipe(BattleSystem *battleSys, BattleContext *battleCtx)
{
    if (IsScreenFadeDone() == TRUE) {
        battleCtx->command = BATTLE_CONTROL_FIGHT_END;
    }
}

static void BattleControllerPlayer_EndFight(BattleSystem *battleSys, BattleContext *battleCtx)
{
    u32 battleType = BattleSystem_GetBattleType(battleSys);

    if ((battleType & BATTLE_TYPE_LINK) == FALSE) {
        Party *playerParty = BattleSystem_GetParty(battleSys, BATTLER_US);
        Pokemon_ApplyPokerus(playerParty);
        Pokemon_ValidatePokerus(playerParty);
    }

    if (battleType & BATTLE_TYPE_LINK) {
        CommSys_SendMessage(22);
    }

    battleCtx->command = BATTLE_CONTROL_END_WAIT;
}

static void BattleControllerPlayer_EndWait(BattleSystem *battleSys, BattleContext *battleCtx)
{
    return;
}

/**
 * @brief Try to replace any and all fainted battlers.
 *
 * @param battleSys
 * @param battleCtx
 * @return TRUE if an interjecting subroutine should be executed.
 */
static BOOL BattleControllerPlayer_ReplaceFainted(BattleSystem *battleSys, BattleContext *battleCtx)
{
    BOOL result = FALSE;
    int i; // must be declared here to match
    int maxBattlers = BattleSystem_GetMaxBattlers(battleSys);
    u32 battleType = BattleSystem_GetBattleType(battleSys);
    int retCommand = battleCtx->command;

    for (i = 0; i < maxBattlers; i++) {
        battleCtx->battlerStatusFlags[i] &= ~BATTLER_STATUS_SWITCHING;

        if (((battleType & BATTLE_TYPE_DOUBLES) && (battleType & BATTLE_TYPE_2vs2_TAG) == FALSE)
            || ((battleType & BATTLE_TYPE_TAG) && BattleSystem_GetBattlerSide(battleSys, i) == FALSE)) {
            // If both of this side's mons have been defeated, replace slot 1 first.
            if (battleCtx->battleMons[i].curHP == 0 && battleCtx->battleMons[i ^ 2].curHP == 0 && (i & 2)) {
                continue;
            }

            if (battleCtx->battleMons[i].curHP == 0) {
                int j;
                int curHP;
                int totalHP = 0;
                int monsAlive = 0;
                Party *party = BattleSystem_GetParty(battleSys, i);
                BattlerData *battlerData = BattleSystem_GetBattlerData(battleSys, i); // this has to go here, even though it's unused

                // Check that there are still living mons in the party.
                for (j = 0; j < Party_GetCurrentCount(party); j++) {
                    Pokemon *mon = Party_GetPokemonBySlotIndex(party, j);
                    if (Pokemon_GetValue(mon, MON_DATA_SPECIES_OR_EGG, NULL) != FALSE
                        && Pokemon_GetValue(mon, MON_DATA_SPECIES_OR_EGG, NULL) != SPECIES_EGG
                        && (curHP = Pokemon_GetValue(mon, MON_DATA_HP, NULL))) {
                        monsAlive++;
                        if (battleCtx->selectedPartySlot[i ^ 2] != j) {
                            totalHP += curHP;
                        }
                    }
                }

                if (totalHP == 0) {
                    battleCtx->battlersSwitchingMask |= FlagIndex(i); // TODO: rename this field
                    battleCtx->selectedPartySlot[i] = 6;
                } else {
                    battleCtx->commandNext = retCommand;
                    battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;
                    battleCtx->battlerStatusFlags[i] |= BATTLER_STATUS_SWITCHING;
                }
            }
        } else if (battleCtx->battleMons[i].curHP == 0) {
            int j;
            int curHP = 0;
            Party *party = BattleSystem_GetParty(battleSys, i);
            BattlerData *battlerData = BattleSystem_GetBattlerData(battleSys, i);

            for (j = 0; j < Party_GetCurrentCount(party); j++) {
                Pokemon *mon = Party_GetPokemonBySlotIndex(party, j);

                if (Pokemon_GetValue(mon, MON_DATA_SPECIES_OR_EGG, NULL) != FALSE
                    && Pokemon_GetValue(mon, MON_DATA_SPECIES_OR_EGG, NULL) != SPECIES_EGG) {
                    curHP += Pokemon_GetValue(mon, MON_DATA_HP, NULL);
                }
            }

            if (curHP == 0) {
                battleCtx->battlersSwitchingMask |= FlagIndex(i);
                battleCtx->selectedPartySlot[i] = 6;
            } else {
                battleCtx->commandNext = retCommand;
                battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;
                battleCtx->battlerStatusFlags[i] |= BATTLER_STATUS_SWITCHING;
            }
        }
    }

    if (battleCtx->command == BATTLE_CONTROL_EXEC_SCRIPT) {
        if ((battleType & BATTLE_TYPE_FORCED_SET_MODE) == FALSE
            && BattleSystem_GetBattleStyle(battleSys) == OPTIONS_BATTLE_STYLE_SHIFT
            && ((battleCtx->battlerStatusFlags[0] & BATTLER_STATUS_SWITCHING) == FALSE
                || (battleCtx->battlerStatusFlags[1] & BATTLER_STATUS_SWITCHING) == FALSE)
            && BattleSystem_AnyReplacementMons(battleSys, battleCtx, BATTLER_US)) {
            // If the player is flagged as replacing a fainted mon, then inform the script
            // to skip ahead to showing the party list without prompt.
            if (battleCtx->battlerStatusFlags[0] & BATTLER_STATUS_SWITCHING) {
                battleCtx->scriptTemp = FALSE;
            } else {
                battleCtx->scriptTemp = TRUE;
            }

            LOAD_SUBSEQ(subscript_replace_fainted);
        } else {
            LOAD_SUBSEQ(subscript_show_party_list);
        }

        result = TRUE;
    }

    return result;
}

/**
 * @brief Check if the battle is over.
 *
 * Battle result flags will be updated as part of this routine according to the
 * final state. Additionally, victory music will be loaded according to the
 * defeated trainer's class.
 *
 * @param battleSys
 * @param battleCtx
 * @return TRUE if the battle is over (regardless of the result); FALSE if the
 * battle is still in-progress.
 */
static BOOL BattleControllerPlayer_CheckBattleOver(BattleSystem *battleSys, BattleContext *battleCtx)
{
    int i;
    int maxBattlers = BattleSystem_GetMaxBattlers(battleSys);
    u32 battleType = BattleSystem_GetBattleType(battleSys);
    u8 battleResult = BATTLE_IN_PROGRESS;

    for (i = 0; i < maxBattlers; i++) {
        if ((battleType == BATTLE_TYPE_TRAINER_WITH_AI_PARTNER || battleType == BATTLE_TYPE_AI_PARTNER)
            && BattleSystem_GetBattlerSide(battleSys, i) == BATTLER_US) {
            // If the player has no more usable Pokemon in a tag battle with an AI-controlled partner,
            // flag the battle as lost.
            if (BattleSystem_GetBattlerType(battleSys, i) == BATTLER_TYPE_PLAYER_SIDE_SLOT_1
                && battleCtx->battleMons[i].curHP == 0) {
                int totalPartyHP = 0;
                Party *party = BattleSystem_GetParty(battleSys, i);
                BattlerData *battlerData = BattleSystem_GetBattlerData(battleSys, i);

                for (int j = 0; j < Party_GetCurrentCount(party); j++) {
                    Pokemon *mon = Party_GetPokemonBySlotIndex(party, j);
                    if (Pokemon_GetValue(mon, MON_DATA_SPECIES_OR_EGG, NULL) != SPECIES_NONE
                        && Pokemon_GetValue(mon, MON_DATA_SPECIES_OR_EGG, NULL) != SPECIES_EGG) {
                        totalPartyHP += Pokemon_GetValue(mon, MON_DATA_HP, NULL);
                    }
                }

                if (totalPartyHP == 0) {
                    battleResult |= BATTLE_RESULT_LOSE;
                }
            }
        } else if ((battleType & BATTLE_TYPE_2vs2) || ((battleType & BATTLE_TYPE_TAG) && BattleSystem_GetBattlerSide(battleSys, i))) {
            if (battleCtx->battleMons[i].curHP == 0) {
                int totalPartyHP = 0;
                Party *party = BattleSystem_GetParty(battleSys, i);
                Party *partnerParty = BattleSystem_GetParty(battleSys, BattleSystem_GetPartner(battleSys, i));
                BattlerData *battlerData = BattleSystem_GetBattlerData(battleSys, i);

                for (int j = 0; j < Party_GetCurrentCount(party); j++) {
                    Pokemon *mon = Party_GetPokemonBySlotIndex(party, j);
                    if (Pokemon_GetValue(mon, MON_DATA_SPECIES_OR_EGG, NULL) != SPECIES_NONE
                        && Pokemon_GetValue(mon, MON_DATA_SPECIES_OR_EGG, NULL) != SPECIES_EGG) {
                        totalPartyHP += Pokemon_GetValue(mon, MON_DATA_HP, NULL);
                    }
                }

                for (int j = 0; j < Party_GetCurrentCount(partnerParty); j++) {
                    Pokemon *mon = Party_GetPokemonBySlotIndex(partnerParty, j);
                    if (Pokemon_GetValue(mon, MON_DATA_SPECIES_OR_EGG, NULL) != SPECIES_NONE
                        && Pokemon_GetValue(mon, MON_DATA_SPECIES_OR_EGG, NULL) != SPECIES_EGG) {
                        totalPartyHP += Pokemon_GetValue(mon, MON_DATA_HP, NULL);
                    }
                }

                if (totalPartyHP == 0) {
                    if (BattlerData_GetBattlerType(battlerData) & BATTLER_THEM) {
                        battleResult |= BATTLE_RESULT_WIN;
                    } else {
                        battleResult |= BATTLE_RESULT_LOSE;
                    }
                }
            }
        } else if (battleCtx->battleMons[i].curHP == 0) {
            int totalPartyHP = 0;
            Party *party = BattleSystem_GetParty(battleSys, i);
            BattlerData *battlerData = BattleSystem_GetBattlerData(battleSys, i);

            for (int j = 0; j < Party_GetCurrentCount(party); j++) {
                Pokemon *mon = Party_GetPokemonBySlotIndex(party, j);
                if (Pokemon_GetValue(mon, MON_DATA_SPECIES_OR_EGG, NULL) != SPECIES_NONE
                    && Pokemon_GetValue(mon, MON_DATA_SPECIES_OR_EGG, NULL) != SPECIES_EGG) {
                    totalPartyHP += Pokemon_GetValue(mon, MON_DATA_HP, NULL);
                }
            }

            if (totalPartyHP == 0) {
                if (BattlerData_GetBattlerType(battlerData) & BATTLER_THEM) {
                    battleResult |= BATTLE_RESULT_WIN;
                } else {
                    battleResult |= BATTLE_RESULT_LOSE;
                }
            }
        }
    }

    // Have to keep this ugly double-chain in order to match. Simplified: we win a trainer/frontier battle and it's not
    // a link battle.
    if ((battleResult == BATTLE_RESULT_WIN && (battleType & BATTLE_TYPE_TRAINER) && (battleType & BATTLE_TYPE_LINK) == FALSE)
        || (battleResult == BATTLE_RESULT_WIN && (battleType & BATTLE_TYPE_FRONTIER) && (battleType & BATTLE_TYPE_LINK) == FALSE)) {
        Trainer *trainer = BattleSystem_GetTrainer(battleSys, BATTLER_ENEMY_1);

        switch (trainer->header.trainerType) {
        case TRAINER_CLASS_LEADER_ROARK:
        case TRAINER_CLASS_LEADER_GARDENIA:
        case TRAINER_CLASS_LEADER_WAKE:
        case TRAINER_CLASS_LEADER_MAYLENE:
        case TRAINER_CLASS_LEADER_FANTINA:
        case TRAINER_CLASS_LEADER_CANDICE:
        case TRAINER_CLASS_LEADER_BYRON:
        case TRAINER_CLASS_LEADER_VOLKNER:
            Sound_PlayBGM(VICTORY_GYM_LEADER_sseq);
            break;

        case TRAINER_CLASS_TOWER_TYCOON:
        case TRAINER_CLASS_HALL_MATRON:
        case TRAINER_CLASS_FACTORY_HEAD:
        case TRAINER_CLASS_ARCADE_STAR:
        case TRAINER_CLASS_CASTLE_VALET:
            Sound_PlayBGM(VICTORY_FRONTIER_BRAIN_sseq);
            break;

        case TRAINER_CLASS_CHAMPION_CYNTHIA:
            Sound_PlayBGM(VICTORY_CHAMPION_sseq);
            break;

        case TRAINER_CLASS_COMMANDER_MARS:
        case TRAINER_CLASS_COMMANDER_JUPITER:
        case TRAINER_CLASS_COMMANDER_SATURN:
        case TRAINER_CLASS_GALACTIC_GRUNT_MALE:
        case TRAINER_CLASS_GALACTIC_GRUNT_FEMALE:
            Sound_PlayBGM(VICTORY_GALACTIC_GRUNT_sseq);
            break;

        case TRAINER_CLASS_GALACTIC_BOSS:
            Sound_PlayBGM(VICTORY_CYRUS_sseq);
            break;

        case TRAINER_CLASS_ELITE_FOUR_AARON:
        case TRAINER_CLASS_ELITE_FOUR_BERTHA:
        case TRAINER_CLASS_ELITE_FOUR_FLINT:
        case TRAINER_CLASS_ELITE_FOUR_LUCIAN:
            Sound_PlayBGM(VICTORY_ELITE_FOUR_sseq);
            break;

        default:
            Sound_PlayBGM(VICTORY_TRAINER_sseq);
            break;
        }

        BattleSystem_SetRedHPSoundFlag(battleSys, 2);
    }

    if (battleResult) {
        BattleSystem_SetResultMask(battleSys, battleResult);
    }

    return battleResult != 0;
}

/**
 * @brief Determine if the battler must select its target according to the move
 * selected.
 *
 * @param battleSys
 * @param battleCtx
 * @param battler       The battler choosing its move.
 * @param battleType
 * @param[out] range    Outputs the range of the move being used.
 * @param moveSlot      The slot in the battler's move-pool.
 * @param[out] target   Outputs where to initialize the target selection cursor.
 * @return TRUE if the user must select a target for its move; FALSE otherwise.
 */
static BOOL BattleControllerPlayer_MustSelectTarget(BattleSystem *battleSys, BattleContext *battleCtx, u8 battler, u32 battleType, int *range, int moveSlot, u32 *target)
{
    if (battleCtx->battleMons[battler].moves[moveSlot] == MOVE_CURSE
        && Move_IsGhostCurse(battleCtx, battleCtx->battleMons[battler].moves[moveSlot], battler) == FALSE) {
        *range = RANGE_USER;
    } else {
        *range = MOVE_DATA(battleCtx->battleMons[battler].moves[moveSlot]).range;
    }

    if (battleType & BATTLE_TYPE_DOUBLES) {
        if (*range == RANGE_ALLY) {
            if ((battleCtx->battlersSwitchingMask & FlagIndex(BattleSystem_GetPartner(battleSys, battler))) == FALSE) {
                return TRUE;
            }

            return FALSE;
        }

        return TRUE;
    }

    if (*range & RANGE_MY_SIDE) {
        *target = battler;
    } else {
        *target = battler ^ 1;
    }

    return FALSE;
}

/**
 * @brief Clear flags which dissipate at the end of the turn and any volatile
 * condition flags as requested.
 *
 * @param battleSys
 * @param battleCtx
 */
static void BattleControllerPlayer_ClearFlags(BattleSystem *battleSys, BattleContext *battleCtx)
{
    int i;
    int maxBattlers = BattleSystem_GetMaxBattlers(battleSys);

    for (i = 0; i < maxBattlers; i++) {
        battleCtx->battleMons[i].statusVolatile &= (battleCtx->clearVolatileStatus[i] ^ 0xFFFFFFFF);
        battleCtx->clearVolatileStatus[i] = VOLATILE_CONDITION_NONE;
    }

    battleCtx->moveHit[battleCtx->attacker] = MOVE_NONE;
    battleCtx->conversion2Move[battleCtx->attacker] = MOVE_NONE;
}

/**
 * @brief Check if there are any fainted battlers and load the appropriate
 * subroutine.
 *
 * If a battler is fainted, then its command will be re-assigned so as to flag
 * it as functionally done for the turn.
 *
 * @param battleCtx
 * @param nextCmd           The next command to queue if a battler has fainted.
 * @param nextCmdNoFainted  The next command to queue if no battler has fainted.
 * @param onlyFaint         If TRUE, then standard FAINT_MON subroutine will be
 *                          loaded if any battler has fainted. If FALSE, then the
 *                          subroutine which checks for on-faint triggers will be
 *                          loaded instead (e.g., Destiny Bond, Grudge).
 * @return TRUE if any battler has fainted; FALSE if none have fainted.
 */
static BOOL BattleControllerPlayer_AnyFainted(BattleContext *battleCtx, int nextCmd, int nextCmdNoFainted, BOOL onlyFaint)
{
    int i = 0;
    int battlerBit = FlagIndex(battleCtx->monSpeedOrder[i]) << SYSCTL_MON_FAINTED_SHIFT;
    if (battleCtx->battleStatusMask & SYSCTL_MON_FAINTED) {
        // Faint battlers in speed order
        while ((battleCtx->battleStatusMask & battlerBit) == FALSE) {
            i++;
            battlerBit = FlagIndex(battleCtx->monSpeedOrder[i]) << SYSCTL_MON_FAINTED_SHIFT;
        }

        battleCtx->battleStatusMask &= (battlerBit ^ 0xFFFFFFFF);
        battleCtx->faintedMon = LowestBit(battlerBit >> SYSCTL_MON_FAINTED_SHIFT);

        if (onlyFaint == TRUE) {
            LOAD_SUBSEQ(subscript_faint_mon);
        } else {
            LOAD_SUBSEQ(subscript_faint_check_destiny_bond);
        }

        battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;
        battleCtx->commandNext = nextCmd;
        battleCtx->battlerActions[battleCtx->faintedMon][BATTLE_ACTION_PICK_COMMAND] = BATTLE_CONTROL_MOVE_END;

        return TRUE;
    }

    battleCtx->command = nextCmdNoFainted;
    return FALSE;
}

/**
 * @brief Check if any battlers should be paid experience points and load the
 * appropriate subroutine.
 *
 * @param battleCtx
 * @param nextCmd       The next command to queue if a battler has fainted.
 * @param nextCmdNoExp  The next command to queue if no battler has fainted.
 * @return TRUE if the exp payout subroutine should be invoked; FALSE otherwise.
 */
static BOOL BattleControllerPlayer_AnyExpPayout(BattleContext *battleCtx, int nextCmd, int nextCmdNoExp)
{
    if (battleCtx->battleStatusMask2 & SYSCTL_PAYOUT_EXP) {
        int battler = 1 << SYSCTL_PAYOUT_EXP_SHIFT;
        while ((battleCtx->battleStatusMask2 & battler) == FALSE) {
            battler = battler << 1;
        }

        battleCtx->battleStatusMask2 &= (battler ^ 0xFFFFFFFF);
        battleCtx->faintedMon = LowestBit(battler >> SYSCTL_PAYOUT_EXP_SHIFT);

        LOAD_SUBSEQ(subscript_grant_exp);
        battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;
        battleCtx->commandNext = nextCmd;

        return TRUE;
    }

    battleCtx->command = nextCmdNoExp;
    return FALSE;
}

/**
 * @brief Update any and all flags appropriate to being hit by a move.
 *
 * @param battleSys
 * @param battleCtx
 */
static void BattleControllerPlayer_UpdateFlagsWhenHit(BattleSystem *battleSys, BattleContext *battleCtx)
{
    int moveType = CalcCurrentMoveType(battleCtx);
    if ((MOVE_DATA(battleCtx->moveTemp).flags & MOVE_FLAG_CAN_MIRROR_MOVE)
        && (battleCtx->battleStatusMask & SYSCTL_REUSE_LAST_MOVE) == FALSE
        && battleCtx->defender != BATTLER_NONE
        && battleCtx->battleStatusMask2 & SYSCTL_ATTACK_MESSAGE_SHOWN) {
        battleCtx->moveCopied[battleCtx->defender] = battleCtx->moveTemp;
        battleCtx->moveCopiedHit[battleCtx->defender][battleCtx->attacker] = battleCtx->moveTemp;
    }

    if (battleCtx->defender != BATTLER_NONE) {
        u8 itemEffect = Battler_HeldItemEffect(battleCtx, battleCtx->defender);
        if (((battleCtx->battleStatusMask & SYSCTL_FIRST_OF_MULTI_TURN)
                || (battleCtx->battleStatusMask2 & SYSCTL_ATTACK_MESSAGE_SHOWN))
            && (itemEffect != HOLD_EFFECT_CHOICE_ATK
                && itemEffect != HOLD_EFFECT_CHOICE_SPEED
                && itemEffect != HOLD_EFFECT_CHOICE_SPATK)) {
            DEFENDING_MON.moveEffectsData.choiceLockedMove = MOVE_NONE;
        }

        if ((battleCtx->battleStatusMask & SYSCTL_REUSE_LAST_MOVE) == FALSE) {
            if (battleCtx->battleStatusMask2 & SYSCTL_ATTACK_MESSAGE_SHOWN) {
                battleCtx->moveHit[battleCtx->defender] = battleCtx->moveCur;
                battleCtx->moveHitBattler[battleCtx->defender] = battleCtx->attacker;
                battleCtx->moveHitType[battleCtx->defender] = moveType;
                battleCtx->movePrev = battleCtx->moveTemp;
            } else {
                battleCtx->moveHit[battleCtx->defender] = MOVE_NONE;
                battleCtx->moveHitBattler[battleCtx->defender] = BATTLER_NONE;
                battleCtx->moveHitType[battleCtx->defender] = TYPE_NORMAL;
                battleCtx->movePrev = MOVE_NONE;
            }

            if ((battleCtx->battleStatusMask2 & SYSCTL_MOVE_SUCCEEDED)
                && (battleCtx->moveStatusFlags & MOVE_STATUS_NO_EFFECTS) == FALSE) {
                switch (CURRENT_MOVE_DATA.range) {
                case RANGE_USER:
                case RANGE_USER_SIDE:
                case RANGE_FIELD:
                case RANGE_OPPONENT_SIDE:
                case RANGE_ALLY:
                case RANGE_USER_OR_ALLY:
                    battleCtx->conversion2Move[battleCtx->defender] = MOVE_NONE;
                    battleCtx->conversion2Battler[battleCtx->defender] = BATTLER_NONE;
                    battleCtx->conversion2Type[battleCtx->defender] = TYPE_NORMAL;
                    break;

                default:
                    battleCtx->conversion2Move[battleCtx->defender] = battleCtx->moveCur;
                    battleCtx->conversion2Battler[battleCtx->defender] = battleCtx->attacker;
                    battleCtx->conversion2Type[battleCtx->defender] = moveType;
                    break;
                }
            } else {
                battleCtx->conversion2Move[battleCtx->defender] = MOVE_NONE;
                battleCtx->conversion2Battler[battleCtx->defender] = BATTLER_NONE;
                battleCtx->conversion2Type[battleCtx->defender] = TYPE_NORMAL;
            }
        }
    }
}

/**
 * @brief Load the Critical Hit message subroutine.
 *
 * @param battleSys
 * @param battleCtx
 * @return Always TRUE.
 */
static BOOL BattleControllerPlayer_CriticalMessage(BattleSystem *battleSys, BattleContext *battleCtx)
{
    LOAD_SUBSEQ(subscript_critical_hit);
    battleCtx->commandNext = battleCtx->command;
    battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;

    return TRUE;
}

/**
 * @brief Load the follow-up message subroutine.
 *
 * This subroutine is responsible for displaying messages such as the "But
 * nothing happened!" message for Splash, "It's a one-hit KO!" for OHKO moves,
 * and the effectiveness-messages that display after a move hits.
 *
 * @param battleSys
 * @param battleCtx
 * @return TRUE if the follow-up subroutine should be executed; FALSE otherwise.
 */
static BOOL BattleControllerPlayer_FollowupMessage(BattleSystem *battleSys, BattleContext *battleCtx)
{
    BOOL result = FALSE;
    if (battleCtx->moveStatusFlags) {
        if (battleCtx->multiHitNumHits) {
            if (battleCtx->faintedMon != BATTLER_NONE
                || battleCtx->multiHitCounter == 1
                || (battleCtx->moveStatusFlags & MOVE_STATUS_MULTI_HIT_DISRUPTED)) {
                result = TRUE;
            }
        } else {
            result = TRUE;
        }
    }

    if (result == TRUE) {
        LOAD_SUBSEQ(subscript_move_followup_message);
        battleCtx->commandNext = battleCtx->command;
        battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;
    }

    return result;
}

/**
 * @brief Load the Rage Is Building subroutine sequence, if applicable.
 *
 * @param battleSys
 * @param battleCtx
 * @return TRUE if the subroutine was loaded for execution; FALSE otherwise.
 */
/**
 * @brief Expansion: Rage Fist counts every hit an attack lands on the Pokémon itself (not its substitute).
 */
static void BattleControllerPlayer_CountRageFistHit(BattleSystem *battleSys, BattleContext *battleCtx)
{
    if (battleCtx->defender == BATTLER_NONE
        || battleCtx->defender == battleCtx->attacker
        || (DEFENDER_SELF_TURN_FLAGS.physicalDamageTaken == 0 && DEFENDER_SELF_TURN_FLAGS.specialDamageTaken == 0)
        || Battler_SubstituteWasHit(battleCtx, battleCtx->defender)) {
        return;
    }

    u8 *hits = Battler_RageFistHits(battleSys, battleCtx, battleCtx->defender);
    if (*hits < 6) {
        (*hits)++;
    }
}

/**
 * @brief Expansion: Eerie Spell, the target's last move loses 3 PP (a secondary effect).
 */
static BOOL BattleControllerPlayer_EerieSpell(BattleSystem *battleSys, BattleContext *battleCtx)
{
    if (battleCtx->moveCur != MOVE_EERIE_SPELL
        || battleCtx->defender == BATTLER_NONE
        || (battleCtx->moveStatusFlags & MOVE_STATUS_DID_NOT_HIT)
        || DEFENDING_MON.curHP == 0
        || Battler_SubstituteWasHit(battleCtx, battleCtx->defender)
        || Battler_Ability(battleCtx, battleCtx->attacker) == ABILITY_SHEER_FORCE
        || DEFENDER_LAST_MOVE == MOVE_NONE) {
        return FALSE;
    }

    int slot = Battler_SlotForMove(&DEFENDING_MON, DEFENDER_LAST_MOVE);
    if (slot == LEARNED_MOVES_MAX || DEFENDING_MON.ppCur[slot] == 0) {
        return FALSE;
    }

    int dec = DEFENDING_MON.ppCur[slot] < 3 ? DEFENDING_MON.ppCur[slot] : 3;
    battleCtx->msgMoveTemp = DEFENDER_LAST_MOVE;
    battleCtx->msgTemp = dec;
    DEFENDING_MON.ppCur[slot] -= dec;
    BattleMon_CopyToParty(battleSys, battleCtx, battleCtx->defender);

    LOAD_SUBSEQ(subscript_eerie_spell);
    battleCtx->commandNext = battleCtx->command;
    battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;
    return TRUE;
}

/**
 * @brief Expansion: whether a dart would hit this Pokémon (hg-engine CheckDragonDartsDiverting: semi-invulnerable,
 * protected, type immunity, accuracy). The checks are rolled here and again on the real hit, as in hg-engine.
 */
static BOOL Expansion_DragonDartsCanHit(BattleSystem *battleSys, BattleContext *battleCtx, int defender)
{
    int attacker = battleCtx->attacker;
    u32 savedStatus = battleCtx->moveStatusFlags;
    u32 typeStatus = 0;
    int moveType = battleCtx->moveType ? battleCtx->moveType : CURRENT_MOVE_DATA.type;
    BOOL canHit;

    if (battleCtx->battleMons[defender].curHP == 0) {
        return FALSE;
    }

    battleCtx->moveStatusFlags = 0;
    BattleControllerPlayer_CheckMoveHitAccuracy(battleSys, battleCtx, attacker, defender, battleCtx->moveCur);
    BattleControllerPlayer_CheckMoveHitOverrides(battleSys, battleCtx, attacker, defender, battleCtx->moveCur);
    canHit = (battleCtx->moveStatusFlags & (MOVE_STATUS_MISSED | MOVE_STATUS_SEMI_INVULNERABLE | MOVE_STATUS_PROTECTED | MOVE_STATUS_FAILED)) == FALSE;
    battleCtx->moveStatusFlags = savedStatus;

    BattleSystem_ApplyTypeChart(battleSys, battleCtx, battleCtx->moveCur, moveType, attacker, defender, 1, &typeStatus);
    if (typeStatus & MOVE_STATUS_INEFFECTIVE) {
        canHit = FALSE;
    }

    return canHit;
}

static void Expansion_DragonDartsDivert(BattleSystem *battleSys, BattleContext *battleCtx, int defender)
{
    int ally = BattleSystem_GetPartner(battleSys, defender);

    if (Expansion_DragonDartsCanHit(battleSys, battleCtx, defender) == FALSE
        && ally != defender
        && ally != battleCtx->attacker
        && battleCtx->battleMons[ally].curHP) {
        battleCtx->defender = ally;
        battleCtx->dragonDartsStatus = DRAGON_DARTS_DIVERTING; // both darts go to the ally
    }
}

/**
 * @brief Expansion (hg-engine BattlerController_RedirectTarget): in doubles Dragon Darts hits the target and then
 * its ally; a dart that would fail on its target (fainted, protected, immune, semi-invulnerable, missed) goes to
 * the other Pokémon instead.
 */
static void Expansion_DragonDartsTarget(BattleSystem *battleSys, BattleContext *battleCtx, BOOL firstHit)
{
    if (battleCtx->moveCur != MOVE_DRAGON_DARTS
        || (BattleSystem_GetBattleType(battleSys) & BATTLE_TYPE_DOUBLES) == FALSE
        || battleCtx->defender == BATTLER_NONE) {
        if (firstHit) {
            battleCtx->dragonDartsStatus = DRAGON_DARTS_NO_DIVERTING;
        }
        return;
    }

    if (firstHit) {
        battleCtx->dragonDartsStatus = DRAGON_DARTS_CAN_DIVERT;
        Expansion_DragonDartsDivert(battleSys, battleCtx, battleCtx->defender);
    } else if (battleCtx->dragonDartsStatus == DRAGON_DARTS_CAN_DIVERT) {
        int ally = BattleSystem_GetPartner(battleSys, battleCtx->defender);
        if (ally != battleCtx->defender && ally != battleCtx->attacker && battleCtx->battleMons[ally].curHP) {
            battleCtx->defender = ally;
            Expansion_DragonDartsDivert(battleSys, battleCtx, ally);
        }
    }
}

/**
 * @brief Expansion (hg-engine ServerDoPostMoveEffects): Flame Burst hurts the target's ally for 1/16
 * of its max HP; Scale Shot lowers the user's Defense and raises its Speed after the last hit.
 */
static BOOL BattleControllerPlayer_ParityAfterHit(BattleSystem *battleSys, BattleContext *battleCtx)
{
    int attacker = battleCtx->attacker;
    int defender = battleCtx->defender;

    if (defender == BATTLER_NONE || (battleCtx->moveStatusFlags & MOVE_STATUS_DID_NOT_HIT)) {
        return FALSE;
    }

    if (battleCtx->moveCur == MOVE_FLAME_BURST) {
        if ((BattleSystem_GetBattleType(battleSys) & BATTLE_TYPE_DOUBLES) == FALSE
            || (DEFENDER_SELF_TURN_FLAGS.physicalDamageTaken == 0 && DEFENDER_SELF_TURN_FLAGS.specialDamageTaken == 0)) {
            return FALSE;
        }
        int ally = BattleSystem_GetPartner(battleSys, defender);
        if (ally == defender
            || battleCtx->battleMons[ally].curHP == 0
            || Battler_Ability(battleCtx, ally) == ABILITY_MAGIC_GUARD
            || (battleCtx->battleMons[ally].moveEffectsMask & MOVE_EFFECT_SEMI_INVULNERABLE)) {
            return FALSE;
        }
        battleCtx->msgBattlerTemp = ally;
        battleCtx->hpCalcTemp = battleCtx->battleMons[ally].maxHP / 16;
        if (battleCtx->hpCalcTemp == 0) {
            battleCtx->hpCalcTemp = 1;
        }
        battleCtx->hpCalcTemp *= -1;
        LOAD_SUBSEQ(subscript_handle_flame_burst_hit);
    } else if (battleCtx->moveCur == MOVE_SCALE_SHOT) {
        if (ATTACKING_MON.curHP == 0
            || (ATTACKING_MON.statBoosts[BATTLE_STAT_DEFENSE] == 0 && ATTACKING_MON.statBoosts[BATTLE_STAT_SPEED] == 12)) {
            return FALSE;
        }
        battleCtx->sideEffectType = SIDE_EFFECT_TYPE_INDIRECT;
        battleCtx->sideEffectMon = attacker;
        LOAD_SUBSEQ(subscript_user_def_down_1_speed_up_1);
    } else {
        return FALSE;
    }

    battleCtx->commandNext = battleCtx->command;
    battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;
    return TRUE;
}

/**
 * @brief Expansion: after the hit of Spectral Thief (steals the target's boosts), Core Enforcer
 * (suppresses the ability of a target that already acted, also through a substitute), Salt Cure and
 * Syrup Bomb (secondary effects).
 */
static BOOL BattleControllerPlayer_BatchLAfterHit(BattleSystem *battleSys, BattleContext *battleCtx)
{
    int defender = battleCtx->defender;
    int move = battleCtx->moveCur;

    if ((move != MOVE_SPECTRAL_THIEF && move != MOVE_CORE_ENFORCER && move != MOVE_SALT_CURE && move != MOVE_SYRUP_BOMB)
        || defender == BATTLER_NONE
        || (battleCtx->moveStatusFlags & MOVE_STATUS_DID_NOT_HIT)) {
        return FALSE;
    }

    if (move == MOVE_SPECTRAL_THIEF) {
        BOOL stolen = FALSE;
        for (int stat = BATTLE_STAT_ATTACK; stat < NUM_BOOSTABLE_STATS; stat++) {
            int boost = battleCtx->battleMons[defender].statBoosts[stat] - 6;
            if (boost > 0) {
                battleCtx->battleMons[battleCtx->attacker].statBoosts[stat] += boost;
                if (battleCtx->battleMons[battleCtx->attacker].statBoosts[stat] > 12) {
                    battleCtx->battleMons[battleCtx->attacker].statBoosts[stat] = 12;
                }
                battleCtx->battleMons[defender].statBoosts[stat] = 6;
                stolen = TRUE;
            }
        }
        if (stolen == FALSE) {
            return FALSE;
        }
        battleCtx->statRaisedThisTurn |= FlagIndex(battleCtx->attacker);
        LOAD_SUBSEQ(subscript_spectral_thief);
    } else if (move == MOVE_CORE_ENFORCER) {
        if (DEFENDING_MON.curHP == 0
            || (DEFENDING_MON.moveEffectsMask & MOVE_EFFECT_ABILITY_SUPPRESSED)
            || DEFENDING_MON.ability == ABILITY_MULTITYPE
            || DEFENDER_ACTION[BATTLE_ACTION_PICK_COMMAND] != BATTLE_CONTROL_MOVE_END) {
            return FALSE;
        }
        LOAD_SUBSEQ(subscript_core_enforcer);
    } else {
        if (DEFENDING_MON.curHP == 0
            || (DEFENDER_SELF_TURN_FLAGS.physicalDamageTaken == 0 && DEFENDER_SELF_TURN_FLAGS.specialDamageTaken == 0)
            || Battler_SubstituteWasHit(battleCtx, defender)
            || Battler_Ability(battleCtx, battleCtx->attacker) == ABILITY_SHEER_FORCE
            || Battler_IgnorableAbility(battleCtx, battleCtx->attacker, defender, ABILITY_SHIELD_DUST)) {
            return FALSE;
        }
        if (move == MOVE_SALT_CURE) {
            if (DEFENDING_MON.moveEffectsData.saltCured) {
                return FALSE;
            }
            DEFENDING_MON.moveEffectsData.saltCured = TRUE;
            LOAD_SUBSEQ(subscript_salt_cure_start);
        } else {
            if (battleCtx->syrupBombTurns[defender]) {
                return FALSE;
            }
            battleCtx->syrupBombTurns[defender] = 3;
            battleCtx->syrupBombBy[defender] = battleCtx->attacker;
            LOAD_SUBSEQ(subscript_syrup_bomb_start);
        }
    }

    battleCtx->commandNext = battleCtx->command;
    battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;
    return TRUE;
}

/**
 * @brief Expansion: Beak Blast burns a Pokémon that makes contact with the heating user; Order Up raises a stat
 * of its user when the ally is a Tatsugiri with Commander (Curly: Attack, Droopy: Defense, Stretchy: Speed).
 */
static BOOL BattleControllerPlayer_BatchMAfterHit(BattleSystem *battleSys, BattleContext *battleCtx)
{
    int attacker = battleCtx->attacker;
    int defender = battleCtx->defender;

    if (defender == BATTLER_NONE
        || (battleCtx->moveStatusFlags & MOVE_STATUS_DID_NOT_HIT)
        || (DEFENDER_SELF_TURN_FLAGS.physicalDamageTaken == 0 && DEFENDER_SELF_TURN_FLAGS.specialDamageTaken == 0)) {
        return FALSE;
    }

    if (DEFENDER_TURN_FLAGS.beakBlastCharging
        && attacker != defender
        && ATTACKING_MON.curHP
        && ATTACKING_MON.status == MON_CONDITION_NONE
        && (CURRENT_MOVE_DATA.flags & MOVE_FLAG_MAKES_CONTACT)) {
        battleCtx->sideEffectType = SIDE_EFFECT_TYPE_INDIRECT;
        battleCtx->sideEffectMon = attacker;
        battleCtx->msgBattlerTemp = defender;
        LOAD_SUBSEQ(subscript_burn);
    } else if (battleCtx->moveCur == MOVE_ORDER_UP && ATTACKING_MON.curHP
        && (BattleSystem_GetBattleType(battleSys) & BATTLE_TYPE_DOUBLES)) {
        int ally = attacker ^ 2;
        if (battleCtx->battleMons[ally].curHP == 0
            || battleCtx->battleMons[ally].species != SPECIES_TATSUGIRI
            || battleCtx->battleMons[ally].formNum > 2
            || Battler_Ability(battleCtx, ally) != ABILITY_COMMANDER) {
            return FALSE;
        }
        switch (battleCtx->battleMons[ally].formNum) {
        case 0:
            LOAD_SUBSEQ(subscript_order_up_attack);
            break;
        case 1:
            LOAD_SUBSEQ(subscript_order_up_defense);
            break;
        default:
            LOAD_SUBSEQ(subscript_order_up_speed);
            break;
        }
    } else {
        return FALSE;
    }

    battleCtx->commandNext = battleCtx->command;
    battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;
    return TRUE;
}

static BOOL BattleControllerPlayer_RageBuilding(BattleSystem *battleSys, BattleContext *battleCtx)
{
    BOOL result = FALSE;
    if (battleCtx->defender == BATTLER_NONE) {
        return result;
    }

    if ((DEFENDING_MON.statusVolatile & VOLATILE_CONDITION_RAGE)
        && (battleCtx->moveStatusFlags & MOVE_STATUS_MULTI_HIT_DISRUPTED) == FALSE
        && battleCtx->defender != battleCtx->attacker
        && DEFENDING_MON.curHP
        && (DEFENDER_SELF_TURN_FLAGS.physicalDamageTaken || DEFENDER_SELF_TURN_FLAGS.specialDamageTaken)
        && DEFENDING_MON.statBoosts[BATTLE_STAT_ATTACK] < 12) {
        DEFENDING_MON.statBoosts[BATTLE_STAT_ATTACK]++;

        LOAD_SUBSEQ(subscript_rage_is_building);
        battleCtx->commandNext = battleCtx->command;
        battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;
        result = TRUE;
    }

    return result;
}

/**
 * @brief Check if an additional flinch effect should be applied due to King's
 * Rock.
 *
 * @param battleSys
 * @param battleCtx
 * @return TRUE if the flinch should be applied; FALSE otherwise.
 */
static BOOL BattleControllerPlayer_CheckExtraFlinch(BattleSystem *battleSys, BattleContext *battleCtx)
{
    BOOL result = FALSE;
    int itemEffect = Battler_HeldItemEffect(battleCtx, battleCtx->attacker);
    int itemPower = Battler_HeldItemPower(battleCtx, battleCtx->attacker, 0);

    if (battleCtx->defender != BATTLER_NONE
        && itemEffect == HOLD_EFFECT_SOMETIMES_FLINCH
        && (battleCtx->moveStatusFlags & MOVE_STATUS_NO_EFFECTS) == FALSE
        && (DEFENDER_SELF_TURN_FLAGS.physicalDamageTaken || DEFENDER_SELF_TURN_FLAGS.specialDamageTaken)
        && (BattleSystem_RandNext(battleSys) % 100) < itemPower
        && (CURRENT_MOVE_DATA.flags & MOVE_FLAG_TRIGGERS_KINGS_ROCK)
        && DEFENDING_MON.curHP) {
        battleCtx->sideEffectMon = battleCtx->defender;
        battleCtx->sideEffectType = SIDE_EFFECT_TYPE_INDIRECT;

        LOAD_SUBSEQ(subscript_flinch_mon);
        battleCtx->commandNext = battleCtx->command;
        battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;

        result = TRUE;
    } else if (battleCtx->defender != BATTLER_NONE // Expansion: Triple Arrows, 30% chance to flinch (a secondary effect)
        && battleCtx->moveCur == MOVE_TRIPLE_ARROWS
        && (battleCtx->moveStatusFlags & MOVE_STATUS_NO_EFFECTS) == FALSE
        && (DEFENDER_SELF_TURN_FLAGS.physicalDamageTaken || DEFENDER_SELF_TURN_FLAGS.specialDamageTaken)
        && Battler_SubstituteWasHit(battleCtx, battleCtx->defender) == FALSE
        && Battler_Ability(battleCtx, battleCtx->attacker) != ABILITY_SHEER_FORCE
        && Battler_IgnorableAbility(battleCtx, battleCtx->attacker, battleCtx->defender, ABILITY_SHIELD_DUST) == FALSE
        && (BattleSystem_RandNext(battleSys) % 100) < (Battler_Ability(battleCtx, battleCtx->attacker) == ABILITY_SERENE_GRACE ? 60 : 30)
        && DEFENDING_MON.curHP) {
        battleCtx->sideEffectMon = battleCtx->defender;
        battleCtx->sideEffectType = SIDE_EFFECT_TYPE_INDIRECT;

        LOAD_SUBSEQ(subscript_flinch_mon);
        battleCtx->commandNext = battleCtx->command;
        battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;

        result = TRUE;
    }

    return result;
}

/**
 * @brief Toggles the visibility of a semi-invulnerable battler off.
 *
 * @param battleSys
 * @param battleCtx
 * @return TRUE if a semi-invulnerable battler should be made visible; FALSE
 * otherwise.
 */
static BOOL BattleControllerPlayer_ToggleSemiInvulnMons(BattleSystem *battleSys, BattleContext *battleCtx)
{
    BOOL result = FALSE;
    while (battleCtx->vanishedCheckTemp < BattleSystem_GetMaxBattlers(battleSys)) {
        if ((battleCtx->battleMons[battleCtx->vanishedCheckTemp].moveEffectsMask & MOVE_EFFECT_SEMI_INVULNERABLE) == FALSE
            && (battleCtx->battleMons[battleCtx->vanishedCheckTemp].moveEffectsTemp & MOVE_EFFECT_SEMI_INVULNERABLE)) {
            battleCtx->battleMons[battleCtx->vanishedCheckTemp].moveEffectsTemp &= ~MOVE_EFFECT_SEMI_INVULNERABLE;

            LOAD_SUBSEQ(subscript_vanish_off);
            battleCtx->msgBattlerTemp = battleCtx->vanishedCheckTemp;
            battleCtx->commandNext = battleCtx->command;
            battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;

            result = TRUE;
        }

        battleCtx->vanishedCheckTemp++;
        if (result == TRUE) {
            break;
        }
    }

    if (result == FALSE) {
        battleCtx->vanishedCheckTemp = 0;
    }

    return result;
}

enum AfterMoveHitState {
    AFTER_MOVE_HIT_START = 0,

    AFTER_MOVE_HIT_STATE_RAGE = AFTER_MOVE_HIT_START,
    AFTER_MOVE_HIT_STATE_SHELL_BELL,
    AFTER_MOVE_HIT_STATE_LIFE_ORB,

    AFTER_MOVE_HIT_STATE_END
};

/**
 * @brief Trigger effects which apply after a move hits its target.
 *
 * This handles:
 * - turning off the Rage flag if the attacker did not use Rage again
 * - granting Shell Bell HP restoration
 * - deducting HP due to Life Orb
 *
 * @param battleSys
 * @param battleCtx
 * @return TRUE if any interjecting subroutine must be executed; FALSE otherwise.
 */
static BOOL BattleControllerPlayer_TriggerAfterMoveHitEffects(BattleSystem *battleSys, BattleContext *battleCtx)
{
    int machineState = STATE_PROCESSING;
    int maxBattlers = BattleSystem_GetMaxBattlers(battleSys); // unused, but must remain to match
    int itemEffect = Battler_HeldItemEffect(battleCtx, battleCtx->attacker);
    int itemPower = Battler_HeldItemPower(battleCtx, battleCtx->attacker, 0);

    if (BattleControllerPlayer_AnyFainted(battleCtx, battleCtx->command, battleCtx->command, TRUE) == TRUE) {
        return TRUE;
    }

    do {
        switch (battleCtx->afterMoveHitCheckState) {
        case AFTER_MOVE_HIT_STATE_RAGE:
            if ((ATTACKING_MON.statusVolatile & VOLATILE_CONDITION_RAGE) && battleCtx->moveCur != MOVE_RAGE) {
                ATTACKING_MON.statusVolatile &= ~VOLATILE_CONDITION_RAGE;
            }

            if (battleCtx->moveCur != MOVE_GLAIVE_RUSH) {
                ATTACKING_MON.moveEffectsData.glaiveRush = FALSE;
            }

            battleCtx->afterMoveHitCheckState++;
            break;

        case AFTER_MOVE_HIT_STATE_SHELL_BELL:
            if (battleCtx->defender != BATTLER_NONE
                && itemEffect == HOLD_EFFECT_HP_RESTORE_ON_DMG
                && (battleCtx->battleStatusMask2 & SYSCTL_UTURN_ACTIVE) == FALSE
                && (battleCtx->battleStatusMask & SYSCTL_MOVE_HIT)
                && ATTACKER_SELF_TURN_FLAGS.shellBellDamageDealt
                && battleCtx->attacker != battleCtx->defender
                && ATTACKING_MON.curHP < ATTACKING_MON.maxHP
                && ATTACKING_MON.curHP) {
                battleCtx->hpCalcTemp = BattleSystem_Divide(ATTACKER_SELF_TURN_FLAGS.shellBellDamageDealt * -1, itemPower);
                battleCtx->msgBattlerTemp = battleCtx->attacker;

                LOAD_SUBSEQ(subscript_restore_a_little_hp);
                battleCtx->commandNext = battleCtx->command;
                battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;

                machineState = STATE_BREAK_OUT;
            }

            battleCtx->afterMoveHitCheckState++;
            break;

        case AFTER_MOVE_HIT_STATE_LIFE_ORB:
            if (itemEffect == HOLD_EFFECT_HP_DRAIN_ON_ATK
                && Battler_Ability(battleCtx, battleCtx->attacker) != ABILITY_MAGIC_GUARD
                && (battleCtx->battleStatusMask2 & SYSCTL_UTURN_ACTIVE) == FALSE
                && (battleCtx->battleStatusMask & SYSCTL_MOVE_HIT)
                && CURRENT_MOVE_DATA.class != CLASS_STATUS
                && ATTACKING_MON.curHP) {
                battleCtx->hpCalcTemp = BattleSystem_Divide(battleCtx->battleMons[battleCtx->attacker].maxHP * -1, 10);
                battleCtx->msgBattlerTemp = battleCtx->attacker;

                LOAD_SUBSEQ(subscript_lose_hp_from_item);
                battleCtx->commandNext = battleCtx->command;
                battleCtx->command = BATTLE_CONTROL_EXEC_SCRIPT;

                machineState = STATE_BREAK_OUT;
            }

            battleCtx->afterMoveHitCheckState++;
            break;

        case AFTER_MOVE_HIT_STATE_END:
            battleCtx->afterMoveHitCheckState = 0;
            battleCtx->afterMoveHitCheckTemp = 0;
            machineState = STATE_DONE;
            break;
        }
    } while (machineState == STATE_PROCESSING);

    return machineState == STATE_BREAK_OUT;
}

/**
 * @brief Initialize the battle AI with appropriate items from loaded trainer
 * data.
 *
 * @param battleSys
 * @param battleCtx
 */
static void BattleControllerPlayer_InitAI(BattleSystem *battleSys, BattleContext *battleCtx)
{
    u32 battleType = BattleSystem_GetBattleType(battleSys);
    MI_CpuClear32(&battleCtx->aiContext, sizeof(AIContext));

    if ((battleType & BATTLE_TYPE_TRAINER) && (battleType & BATTLE_TYPE_NO_AI_ITEMS) == FALSE) {
        for (int battler = 0; battler < MAX_BATTLERS; battler++) {
            if (battler & BATTLER_THEM) {
                // Only enemy AI can use items
                for (int i = 0; i < MAX_TRAINER_ITEMS; i++) {
                    u16 item = BattleSystem_GetTrainerItem(battleSys, battler, i);
                    if (item != ITEM_NONE) {
                        battleCtx->aiContext.trainerItems[battler >> 1][battleCtx->aiContext.trainerItemCounts[battler >> 1]] = item;
                        battleCtx->aiContext.trainerItemCounts[battler >> 1]++;
                    }
                }
            }
        }
    }

    battleCtx->aiScriptTemp = gTrainerAITable;
}

static void BattleSystem_RecordCommand(BattleSystem *battleSys, BattleContext *battleCtx)
{
    int battler;
    int maxBattlers = BattleSystem_GetMaxBattlers(battleSys);
    u8 recordedAction;

    for (battler = 0; battler < maxBattlers; battler++) {
        if (battleCtx->battlerActions[battler][0] != BATTLE_CONTROL_MOVE_END) {
            if (battleCtx->recordedCommandFlags[battler] & RECORDED_CMD_FLAG_ACTION) {
                recordedAction = (battleCtx->battlerActions[battler][0] - BATTLE_CONTROL_FIGHT) + 1;
                BattleSystem_Record(battleSys, battler, recordedAction);
            }

            switch (battleCtx->battlerActions[battler][0]) {
            case BATTLE_CONTROL_FIGHT:
                if (battleCtx->recordedCommandFlags[battler] & RECORDED_CMD_FLAG_TARGET) {
                    recordedAction = battleCtx->battlerActions[battler][2];
                    BattleSystem_Record(battleSys, battler, recordedAction);
                }

                if (battleCtx->recordedCommandFlags[battler] & RECORDED_CMD_FLAG_MOVE_SLOT) {
                    recordedAction = battleCtx->battlerActions[battler][1] + 1;
                    BattleSystem_Record(battleSys, battler, recordedAction);
                }
                break;
            case BATTLE_CONTROL_ITEM:
                recordedAction = battleCtx->battlerActions[battler][2] & 0xff;
                BattleSystem_Record(battleSys, battler, recordedAction);
                recordedAction = (battleCtx->battlerActions[battler][2] & 0xff00) >> 16;
                BattleSystem_Record(battleSys, battler, recordedAction);
                break;
            case BATTLE_CONTROL_PARTY:
                recordedAction = battleCtx->battlerActions[battler][2] + 1;
                BattleSystem_Record(battleSys, battler, recordedAction);
                break;
            case BATTLE_CONTROL_RUN:
                BattleSystem_Record(battleSys, battler, 1);
                break;
            default:
                break;
            }
        }
    }
}
