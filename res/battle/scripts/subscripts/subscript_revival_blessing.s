@ Expansion: written by hand from hg-engine REVIVAL_BLESSING (batch H).
#include "macros/btlcmd.inc"

_000:
    // fails without a fainted Pokémon in the party (not counting the ones still on the field)
    TryRevivalBlessing _fail
    Call BATTLE_SUBSCRIPT_ATTACK_MESSAGE_AND_ANIMATION
    // the player picks one on the party screen; the AI takes the first one
    RevivalBlessingPick
    // {0} was revived and is ready to fight again!
    PrintMessage BattleStrings_Text_HgEngine1849, TAG_NICKNAME, BTLSCR_SWITCHED_MON_AFTER
    Wait
    WaitButtonABTime 30
    RevivalBlessingEnd
    End

_fail:
    UpdateVar OPCODE_FLAG_ON, BTLVAR_MOVE_STATUS_FLAGS, MOVE_STATUS_FAILED
    End
