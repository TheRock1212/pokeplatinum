@ BATTLE_EFFECT_INSTRUCT: MOVE_INSTRUCT
@ Expansion: written by hand. hg-engine checks the target's last move in C (BeforeMove).
#include "macros/btlcmd.inc"

_000:
    TryInstruct _fail
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_FLAGS_DIRECT, MOVE_SIDE_EFFECT_ON_HIT|MOVE_SUBSCRIPT_PTR_INSTRUCT
    End

_fail:
    UpdateVar OPCODE_FLAG_ON, BTLVAR_MOVE_STATUS_FLAGS, MOVE_STATUS_FAILED
    End
