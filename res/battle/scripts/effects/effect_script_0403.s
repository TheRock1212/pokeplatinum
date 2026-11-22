@ BATTLE_EFFECT_RECOIL_HALF_MAX_HP: MOVE_CHLOROBLAST
@ Expansion: written by hand. The user loses half its max HP after the hit (Magic Guard prevents it).
#include "macros/btlcmd.inc"

_000:
    CheckAbility CHECK_HAVE, BTLSCR_ATTACKER, ABILITY_MAGIC_GUARD, _hit
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_FLAGS_INDIRECT, MOVE_SIDE_EFFECT_ON_HIT|MOVE_SUBSCRIPT_PTR_RECOIL_HALF_MAX_HP

_hit:
    CalcCrit
    CalcDamage
    End
