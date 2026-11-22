#include "macros/btlcmd.inc"

@ Expansion: written by hand from hg-engine HANDLE_INCINERATE. TryIncinerate also jumps
@ when the item is not a Berry (scriptTemp = 0) and when Sticky Hold keeps it (scriptTemp = 1).
_000:
    TryIncinerate _kept
    // {0}'s {1} was burned up!
    PrintBufferedMessage
    Wait
    WaitButtonABTime 30
    End

_kept:
    CompareVarToValue OPCODE_EQU, BTLVAR_SCRIPT_TEMP, 0, _end
    AbilityPopup BTLSCR_DEFENDER
    // {0}'s item cannot be removed!
    PrintBufferedMessage
    Wait
    WaitButtonABTime 30

_end:
    End
