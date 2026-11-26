@ BATTLE_EFFECT_SKY_DROP: MOVE_SKY_DROP
@ Written by hand (from hg-engine SKY_DROP): in Platinum the effect script runs after BeforeMove, where
@ BattleControllerPlayer_SkyDropRelease already freed the target, so it is shown again here before the hit.
#include "macros/btlcmd.inc"

_000:
    // turn 1 (lifting the target) is done in BattleControllerPlayer_CheckMoveFailure once every check passed
    CompareMonDataToValue OPCODE_FLAG_NOT, BTLSCR_ATTACKER, BATTLEMON_VOLATILE_STATUS, VOLATILE_CONDITION_MOVE_LOCKED, _end
    ToggleVanish BTLSCR_DEFENDER, FALSE
    CalcCrit
    CalcDamage
    UpdateMonData OPCODE_FLAG_OFF, BTLSCR_ATTACKER, BATTLEMON_MOVE_EFFECTS_MASK, MOVE_EFFECT_SEMI_INVULNERABLE
    Call BATTLE_SUBSCRIPT_CHARGE_MOVE_CLEANUP

_end:
    End
