@ BATTLE_EFFECT_CLEAR_SMOG: MOVE_CLEAR_SMOG
@ Expansion: written by hand. hg-engine resets the target's stat stages after the hit in C (Activate_Clearsmog);
@ here it is a sure secondary effect that a substitute blocks.
#include "macros/btlcmd.inc"

_000:
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_FLAGS_INDIRECT, MOVE_SIDE_EFFECT_TO_DEFENDER|MOVE_SIDE_EFFECT_CHECK_SUBSTITUTE|MOVE_SUBSCRIPT_PTR_CLEAR_SMOG
    CalcCrit
    CalcDamage
    End
