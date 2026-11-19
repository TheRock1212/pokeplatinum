#include "macros/btlcmd.inc"

_000:
    SetFieldCondition2 OPCODE_FLAG_OFF, FIELD_CONDITION_2_WONDER_ROOM
    PrintMessage BattleStrings_Text_WonderRoomEnd, TAG_NONE, 0, 0, 0, 0, 0, 0
    Wait
    WaitButtonABTime 30
    End
