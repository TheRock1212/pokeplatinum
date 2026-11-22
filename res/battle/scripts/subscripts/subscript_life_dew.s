#include "macros/btlcmd.inc"

@ Expansion: written by hand from hg-engine LIFE_DEW. Gen 9: heals 1/4 of the max HP of the user
@ and of its partner; fails only if neither can be healed.
_000:
    UpdateMonDataFromVar OPCODE_GET, BTLSCR_ATTACKER, BATTLEMON_MAX_HP, BTLVAR_CALC_TEMP
    CompareMonDataToVar OPCODE_NEQ, BTLSCR_ATTACKER, BATTLEMON_CUR_HP, BTLVAR_CALC_TEMP, _heal_user
    CompareVarToValue OPCODE_FLAG_NOT, BTLVAR_BATTLE_TYPE, BATTLE_TYPE_DOUBLES, _failed
    CompareMonDataToValue OPCODE_EQU, BTLSCR_ATTACKER_PARTNER, BATTLEMON_CUR_HP, 0, _failed
    UpdateMonDataFromVar OPCODE_GET, BTLSCR_ATTACKER_PARTNER, BATTLEMON_MAX_HP, BTLVAR_CALC_TEMP
    CompareMonDataToVar OPCODE_EQU, BTLSCR_ATTACKER_PARTNER, BATTLEMON_CUR_HP, BTLVAR_CALC_TEMP, _failed

_heal_user:
    Call BATTLE_SUBSCRIPT_ATTACK_MESSAGE_AND_ANIMATION
    UpdateVarFromVar OPCODE_SET, BTLVAR_MSG_BATTLER_TEMP, BTLVAR_ATTACKER
    UpdateMonDataFromVar OPCODE_GET, BTLSCR_ATTACKER, BATTLEMON_MAX_HP, BTLVAR_CALC_TEMP
    CompareMonDataToVar OPCODE_EQU, BTLSCR_ATTACKER, BATTLEMON_CUR_HP, BTLVAR_CALC_TEMP, _user_full
    UpdateVar OPCODE_FLAG_ON, BTLVAR_BATTLE_CTX_STATUS, SYSCTL_SKIP_SPRITE_BLINK
    UpdateMonDataFromVar OPCODE_GET, BTLSCR_ATTACKER, BATTLEMON_MAX_HP, BTLVAR_HP_CALC_TEMP
    DivideVarByValueRoundUp BTLVAR_HP_CALC_TEMP, 4
    Call BATTLE_SUBSCRIPT_UPDATE_HP
    // {0} had its HP restored.
    PrintMessage BattleStrings_Text_HgEngine1396, TAG_NICKNAME, BTLSCR_MSG_BATTLER_TEMP, 0, 0, 0, 0, 0
    GoTo _partner

_user_full:
    // {0}'s HP is full!
    PrintMessage BattleStrings_Text_PokemonsHPIsFull_Ally, TAG_NICKNAME, BTLSCR_MSG_BATTLER_TEMP

_partner:
    Wait
    WaitButtonABTime 30
    CompareVarToValue OPCODE_FLAG_NOT, BTLVAR_BATTLE_TYPE, BATTLE_TYPE_DOUBLES, _end
    CompareMonDataToValue OPCODE_EQU, BTLSCR_ATTACKER_PARTNER, BATTLEMON_CUR_HP, 0, _end
    UpdateVarFromVar OPCODE_SET, BTLVAR_CALC_TEMP, BTLVAR_ATTACKER
    // the partner of battler n is n ^ 2
    UpdateVar OPCODE_BITWISE_XOR, BTLVAR_CALC_TEMP, 2
    UpdateVarFromVar OPCODE_SET, BTLVAR_MSG_BATTLER_TEMP, BTLVAR_CALC_TEMP
    UpdateMonDataFromVar OPCODE_GET, BTLSCR_MSG_BATTLER_TEMP, BATTLEMON_MAX_HP, BTLVAR_CALC_TEMP
    CompareMonDataToVar OPCODE_EQU, BTLSCR_MSG_BATTLER_TEMP, BATTLEMON_CUR_HP, BTLVAR_CALC_TEMP, _partner_full
    UpdateVar OPCODE_FLAG_ON, BTLVAR_BATTLE_CTX_STATUS, SYSCTL_SKIP_SPRITE_BLINK
    UpdateMonDataFromVar OPCODE_GET, BTLSCR_MSG_BATTLER_TEMP, BATTLEMON_MAX_HP, BTLVAR_HP_CALC_TEMP
    DivideVarByValueRoundUp BTLVAR_HP_CALC_TEMP, 4
    Call BATTLE_SUBSCRIPT_UPDATE_HP
    // {0} had its HP restored.
    PrintMessage BattleStrings_Text_HgEngine1396, TAG_NICKNAME, BTLSCR_MSG_BATTLER_TEMP, 0, 0, 0, 0, 0
    GoTo _partner_wait

_partner_full:
    // {0}'s HP is full!
    PrintMessage BattleStrings_Text_PokemonsHPIsFull_Ally, TAG_NICKNAME, BTLSCR_MSG_BATTLER_TEMP

_partner_wait:
    Wait
    WaitButtonABTime 30

_end:
    End

_failed:
    UpdateVar OPCODE_FLAG_ON, BTLVAR_MOVE_STATUS_FLAGS, MOVE_STATUS_FAILED
    End
