#include "macros/btlcmd.inc"
@ Expansion: written by hand. Salt Cure hurts BTLSCR_MSG_TEMP by BTLVAR_HP_CALC_TEMP at the end of the turn
@ (negative, set by the controller; Magic Guard is skipped there)

_000:
    // {0} is hurt by Salt Cure!
    PrintMessage BattleStrings_Text_HgEngine1878, TAG_NICKNAME, BTLSCR_MSG_TEMP
    Wait
    WaitButtonABTime 30
    UpdateVar OPCODE_FLAG_ON, BTLVAR_BATTLE_CTX_STATUS, SYSCTL_SKIP_SPRITE_BLINK
    GoToSubscript BATTLE_SUBSCRIPT_UPDATE_HP
    End
