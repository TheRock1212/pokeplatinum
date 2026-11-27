#include "macros/btlcmd.inc"


_000:
    AbilityPopup BTLSCR_MSG_BATTLER_TEMP
    // {0}’s {1} weakened the {2} of all surrounding Pokémon!
    PrintMessage BattleStrings_Text_PokemonsAbilityWeakenedStatOfAll_Ally, TAG_NICKNAME_ABILITY_STAT, BTLSCR_MSG_BATTLER_TEMP, BTLSCR_MSG_BATTLER_TEMP, BTLSCR_MSG_TEMP, 0, 0, 0
    Wait
    WaitButtonABTime 30
    End
