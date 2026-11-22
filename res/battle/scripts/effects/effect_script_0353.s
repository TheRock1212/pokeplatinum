@ BATTLE_EFFECT_STEALTH_ROCK_HIT: MOVE_STONE_AXE
@ Expansion: written by hand. Stealth Rock is set on the target's side after the hit.
#include "macros/btlcmd.inc"

_000:
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_FLAGS_INDIRECT, MOVE_SIDE_EFFECT_ON_HIT|MOVE_SUBSCRIPT_PTR_SET_STEALTH_ROCK
    CalcCrit
    CalcDamage
    End
