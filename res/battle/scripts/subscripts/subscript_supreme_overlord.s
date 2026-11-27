#include "macros/btlcmd.inc"


_000:
    AbilityPopup BTLSCR_MSG_BATTLER_TEMP
    // {0} gained strength from the fallen!
    PrintMessage BattleStrings_Text_PokemonGainedStrengthFromTheFallen_Ally, TAG_NICKNAME, BTLSCR_MSG_BATTLER_TEMP, 0, 0, 0, 0, 0
    Wait
    WaitButtonABTime 30
    End
