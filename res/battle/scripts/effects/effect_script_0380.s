@ BATTLE_EFFECT_POLLEN_PUFF: MOVE_POLLEN_PUFF
@ Expansion: edited by hand. On the partner the type chart is skipped (Normalize on a Ghost partner).
#include "macros/btlcmd.inc"

_000:
    CheckTargetIsPartner _015
    CalcCrit
    CalcDamage
    End
_015:
    UpdateVar OPCODE_FLAG_ON, BTLVAR_BATTLE_CTX_STATUS, SYSCTL_IGNORE_IMMUNITIES
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_FLAGS_DIRECT, MOVE_SIDE_EFFECT_ON_HIT|MOVE_SUBSCRIPT_PTR_POLLEN_PUFF_HEAL
    End
