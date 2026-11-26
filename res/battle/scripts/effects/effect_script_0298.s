@ Expansion: edited by hand from hg-engine HIT_THREE_TIMES_INCREMENT_BASE_POWER_20 (20, 40, 60: hg-engine sets the power in C).
@ BATTLE_EFFECT_HIT_THREE_TIMES_INCREMENT_BASE_POWER_20: MOVE_TRIPLE_AXEL
#include "macros/btlcmd.inc"

_000:
    SetMultiHit 3, SYSCTL_TRIPLE_KICK
    UpdateVar OPCODE_SET, BTLVAR_AFTER_MOVE_MESSAGE_TYPE, AFTER_MOVE_MESSAGE_MULTI_HIT
    UpdateVar OPCODE_ADD, BTLVAR_MOVE_POWER, 20
    CalcCrit
    CalcDamage
    End
