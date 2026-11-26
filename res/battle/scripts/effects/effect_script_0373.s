@ BATTLE_EFFECT_FIRST_TURN_ONLY: MOVE_FIRST_IMPRESSION
@ Expansion: written by hand. hg-engine fails it in C (BeforeMove) after the user's first turn out;
@ the same check as Fake Out.
#include "macros/btlcmd.inc"

_000:
    CompareMonDataToVar OPCODE_NEQ, BTLSCR_ATTACKER, BATTLEMON_FAKE_OUT_TURN_NUMBER, BTLVAR_TOTAL_TURNS, _failed
    CalcCrit
    CalcDamage
    End
_failed:
    UpdateVar OPCODE_FLAG_ON, BTLVAR_MOVE_STATUS_FLAGS, MOVE_STATUS_FAILED
    End
