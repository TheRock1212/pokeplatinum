@ BATTLE_EFFECT_INCINERATE: MOVE_INCINERATE
@ Expansion: written by hand. hg-engine burns the Berry in C after the hit (Activate_Incinerate).
#include "macros/btlcmd.inc"

_000:
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_FLAGS_INDIRECT, MOVE_SIDE_EFFECT_TO_DEFENDER|MOVE_SIDE_EFFECT_CHECK_SUBSTITUTE|MOVE_SUBSCRIPT_PTR_INCINERATE
    CalcCrit
    CalcDamage
    End
