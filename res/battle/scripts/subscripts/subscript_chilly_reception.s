@ Expansion: written by hand from hg-engine CHILLY_RECEPTION (batch F). hg-engine's switch-out
@ (SetCurrentMoveSwitchingStatus, Zero to Hero) differs from Platinum: the user leaves as in
@ subscript_attack_then_switch_out (U-turn), without the second animation.
#include "macros/btlcmd.inc"

_000:
    // fails only if it can neither start the snow nor switch the user out
    CompareVarToValue OPCODE_FLAG_NOT, BTLVAR_FIELD_CONDITIONS, FIELD_CONDITION_SNOW, _useMove
    TryReplaceFaintedMon BTLSCR_ATTACKER, TRUE, _fail

_useMove:
    // {0} is preparing to tell a chillingly bad joke!
    PrintMessage BattleStrings_Text_HgEngine1411, TAG_NICKNAME, BTLSCR_ATTACKER, 0, 0, 0, 0, 0
    Wait
    WaitButtonABTime 30
    Call BATTLE_SUBSCRIPT_ATTACK_MESSAGE_AND_ANIMATION
    CompareVarToValue OPCODE_FLAG_SET, BTLVAR_FIELD_CONDITIONS, FIELD_CONDITION_SNOW, _switch
    Call BATTLE_SUBSCRIPT_HANDLE_SNOW_TEMPORARY

_switch:
    TryReplaceFaintedMon BTLSCR_ATTACKER, TRUE, _end
    UpdateVarFromVar OPCODE_SET, BTLVAR_FAINTED_MON, BTLVAR_LAST_BATTLER_ID
    CompareMonDataToValue OPCODE_EQU, BTLSCR_ATTACKER, BATTLEMON_CUR_HP, 0, _end
    UpdateVarFromVar OPCODE_SET, BTLVAR_SWITCHED_MON, BTLVAR_ATTACKER
    // {0} went back to {1}!
    PrintMessage BattleStrings_Text_PokemonWentBackToTrainer_Ally, TAG_NICKNAME_TRNAME, BTLSCR_SWITCHED_MON, BTLSCR_SWITCHED_MON
    Wait
    WaitButtonABTime 30
    Call BATTLE_SUBSCRIPT_PURSUIT
    CompareMonDataToValue OPCODE_EQU, BTLSCR_ATTACKER, BATTLEMON_CUR_HP, 0, _end
    TryRestoreStatusOnSwitch BTLSCR_ATTACKER, _leave
    UpdateMonData OPCODE_SET, BTLSCR_ATTACKER, BATTLEMON_STATUS, MON_CONDITION_NONE

_leave:
    UpdateVar OPCODE_FLAG_OFF, BTLVAR_BATTLE_CTX_STATUS, SYSCTL_PLAYED_MOVE_ANIMATION
    DeletePokemon BTLSCR_ATTACKER
    Wait
    HealthBoxSlideOut BTLSCR_ATTACKER
    Wait
    UpdateVar OPCODE_FLAG_ON, BTLVAR_BATTLE_CTX_STATUS_2, SYSCTL_UTURN_ACTIVE
    UpdateVar OPCODE_FLAG_OFF, BTLVAR_BATTLE_CTX_STATUS, SYSCTL_TRY_SYNCHRONIZE_STATUS
    UpdateVar OPCODE_SET, BTLVAR_ATTACKER_SELF_TURN_STATUS_FLAGS, SELF_TURN_FLAG_CLEAR
    GoToSubscript BATTLE_SUBSCRIPT_SHOW_PARTY_LIST

_end:
    End

_fail:
    UpdateVar OPCODE_FLAG_ON, BTLVAR_MOVE_STATUS_FLAGS, MOVE_STATUS_FAILED
    End
