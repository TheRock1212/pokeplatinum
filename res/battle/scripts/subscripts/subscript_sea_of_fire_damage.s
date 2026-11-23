#include "macros/btlcmd.inc"
@ Expansion: written by hand. Sea of Fire (Fire + Grass Pledge) hurts BTLSCR_MSG_TEMP by BTLVAR_HP_CALC_TEMP
@ (negative, set by the controller; Magic Guard and Fire types are skipped there)

_000:
    // {0} was hurt by the sea of fire!
    PrintMessage BattleStrings_Text_HgEngine1872, TAG_NICKNAME, BTLSCR_MSG_TEMP
    Wait
    WaitButtonABTime 30
    UpdateVar OPCODE_FLAG_ON, BTLVAR_BATTLE_CTX_STATUS, SYSCTL_SKIP_SPRITE_BLINK
    GoToSubscript BATTLE_SUBSCRIPT_UPDATE_HP
    End
