@ Expansion: written by hand from hg-engine ALLY_SWITCH (batch G).
#include "macros/btlcmd.inc"

_000:
    Call BATTLE_SUBSCRIPT_ATTACK_MESSAGE_AND_ANIMATION
    UpdateVar OPCODE_FLAG_OFF, BTLVAR_BATTLE_CTX_STATUS, SYSCTL_PLAYED_MOVE_ANIMATION
    DeletePokemon BTLSCR_ATTACKER
    Wait
    HealthBoxSlideOut BTLSCR_ATTACKER
    Wait
    DeletePokemon BTLSCR_ATTACKER_PARTNER
    Wait
    HealthBoxSlideOut BTLSCR_ATTACKER_PARTNER
    Wait
    // swaps the two battlers' data; the user is now the attacker in its new position
    AllySwitch
    PokemonSendOut BTLSCR_ATTACKER
    WaitTime 72
    HealthBoxSlideIn BTLSCR_ATTACKER
    Wait
    PokemonSendOut BTLSCR_ATTACKER_PARTNER
    WaitTime 72
    HealthBoxSlideIn BTLSCR_ATTACKER_PARTNER
    Wait
    // {0} and {1} switched places!
    PrintMessage BattleStrings_Text_HgEngine1835, TAG_NICKNAME_NICKNAME, BTLSCR_ATTACKER, BTLSCR_ATTACKER_PARTNER
    Wait
    WaitButtonABTime 30
    End
