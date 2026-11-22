#include "macros/btlcmd.inc"


_000:
    CompareVarToValue OPCODE_FLAG_SET, BTLVAR_BATTLE_CTX_STATUS, SYSCTL_MULTI_HIT_SKIP_MESSAGE, _011
    // Hit {0} time(s)!
    PrintMessage BattleStrings_Text_HitXTimes, TAG_NUMBER, BTLSCR_MSG_TEMP
    Wait 
    WaitButtonABTime 30

_011:
    // expansion: Scale Shot lowers Defense and raises Speed once, after all the hits
    CompareVarToValue OPCODE_NEQ, BTLVAR_CURRENT_MOVE, MOVE_SCALE_SHOT, _end
    CompareMonDataToValue OPCODE_EQU, BTLSCR_ATTACKER, BATTLEMON_CUR_HP, 0, _end
    UpdateVarFromVar OPCODE_SET, BTLVAR_SIDE_EFFECT_MON, BTLVAR_ATTACKER
    UpdateVar OPCODE_SET, BTLVAR_SIDE_EFFECT_TYPE, SIDE_EFFECT_TYPE_MOVE_EFFECT
    Call BATTLE_SUBSCRIPT_USER_DEF_DOWN_1_SPEED_UP_1
_end:
    End 
