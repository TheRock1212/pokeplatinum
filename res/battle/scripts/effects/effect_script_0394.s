@ BATTLE_EFFECT_REMOVE_USER_ELECTRIC_TYPE_HIT: MOVE_DOUBLE_SHOCK
@ Expansion: written by hand. hg-engine fails the move in C (BeforeMove) when the user
@ does not have the type; the type is removed after the hit (subscript_remove_user_*_type).
#include "macros/btlcmd.inc"

_000:
    CompareMonDataToValue OPCODE_EQU, BTLSCR_ATTACKER, BATTLEMON_TYPE_1, TYPE_ELECTRIC, _hit
    CompareMonDataToValue OPCODE_EQU, BTLSCR_ATTACKER, BATTLEMON_TYPE_2, TYPE_ELECTRIC, _hit
    CompareMonDataToValue OPCODE_EQU, BTLSCR_ATTACKER, BATTLEMON_TYPE_3, TYPE_ELECTRIC, _hit
    UpdateVar OPCODE_FLAG_ON, BTLVAR_MOVE_STATUS_FLAGS, MOVE_STATUS_FAILED
    End

_hit:
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_FLAGS_INDIRECT, MOVE_SIDE_EFFECT_ON_HIT|MOVE_SUBSCRIPT_PTR_REMOVE_USER_ELECTRIC_TYPE
    CalcCrit
    CalcDamage
    End
