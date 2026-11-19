@ BATTLE_EFFECT_WONDER_ROOM: MOVE_WONDER_ROOM (hg-engine does not implement it; written by hand)
#include "macros/btlcmd.inc"

_000:
    IsFieldCondition2On FIELD_CONDITION_2_WONDER_ROOM, _alreadyActive
    SetFieldCondition2 OPCODE_FLAG_ON, FIELD_CONDITION_2_WONDER_ROOM
    Call BATTLE_SUBSCRIPT_ATTACK_MESSAGE_AND_ANIMATION
    PrintMessage BattleStrings_Text_WonderRoomStart, TAG_NONE, 0, 0, 0, 0, 0, 0
    Wait
    WaitButtonABTime 30
    End

_alreadyActive:
    Call BATTLE_SUBSCRIPT_ATTACK_MESSAGE_AND_ANIMATION
    Call BATTLE_SUBSCRIPT_WONDER_ROOM_END
    End
