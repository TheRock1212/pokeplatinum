#include "macros/btlcmd.inc"

@ Expansion: Smack Down / Thousand Arrows, written by hand (hg-engine Activate_SmackDown + FELL_STRAIGHT_DOWN).
_000:
    TrySmackDown BTLSCR_SIDE_EFFECT_MON, _end
    // it was in the air with Fly or Bounce: the move is cancelled
    CompareVarToValue OPCODE_EQU, BTLVAR_SCRIPT_TEMP, 0, _message
    UnlockMoveChoice BTLSCR_MSG_BATTLER_TEMP
    ToggleVanish BTLSCR_MSG_BATTLER_TEMP, FALSE
    Wait

_message:
    // {0} fell straight down!
    PrintMessage BattleStrings_Text_HgEngine1784, TAG_NICKNAME, BTLSCR_MSG_BATTLER_TEMP
    Wait
    WaitButtonABTime 30

_end:
    End
