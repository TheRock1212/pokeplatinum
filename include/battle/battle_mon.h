#ifndef POKEPLATINUM_BATTLE_BATTLE_MON_H
#define POKEPLATINUM_BATTLE_BATTLE_MON_H

#include "constants/moves.h"
#include "constants/pokemon.h"
#include "constants/string.h"

typedef struct MoveEffectsData {
    u32 disabledTurns : 3;
    u32 encoredTurns : 3;
    u32 chargedTurns : 2;
    u32 tauntedTurns : 3;
    u32 protectSuccessTurns : 2;
    u32 perishSongTurns : 2;
    u32 rolloutCount : 3;
    u32 furyCutterCount : 3;
    u32 stockpileCount : 3;
    u32 stockpileDefBoosts : 3;
    u32 stockpileSpDefBoosts : 3;
    u32 truant : 1;
    u32 flashFire : 1;

    u32 lockOnTarget : 2;
    u32 mimickedMoveSlot : 4;
    u32 bindTarget : 2;
    u32 meanLookTarget : 2;
    u32 lastResortCount : 3;
    u32 magnetRiseTurns : 3;
    u32 healBlockTurns : 3;
    u32 embargoTurns : 3;
    u32 canUnburden : 1;
    u32 metronomeTurns : 4;
    u32 micleBerry : 1;
    u32 custapBerry : 1;
    u32 quickClaw : 1;
    u32 meFirst : 1;
    u32 padding0004_1F : 1;

    int rechargeTurnNumber;
    int fakeOutTurnNumber;
    int slowStartTurnNumber;
    int meFirstTurnNumber;
    int substituteHP;
    u32 transformedPID;

    u16 disabledMove;
    u16 bindingMove;
    u16 encoredMove;
    u16 encoredMoveSlot;
    u16 lastResortMoves[4];
    u16 choiceLockedMove;
    u16 transformedGender;

    int itemHPRecovery;

    // Expansion (ported from hg-engine)
    u8 throatChopTurns; // sound moves fail while nonzero
    u8 glaiveRush; // moves against this battler always hit and deal double damage
    u8 tarShot : 1; // Fire moves are twice as effective
    u8 electrified : 1; // its moves are Electric type for the rest of the turn
    u8 dragonCheer : 1; // critical-hit stage +1 (+2 for Dragon types)
    u8 octolocked : 1; // trapped, Def and Sp. Def -1 at the end of each turn
    u8 octolockedBy : 2; // battler that used Octolock
    u8 smackedDown : 1; // grounded by Smack Down / Thousand Arrows until it switches out
    u8 saltCured : 1; // Salt Cure: loses 1/8 max HP (1/4 for Water / Steel) at the end of each turn
    u8 laserFocusTurns : 2; // next move is a critical hit (set to 2, counts down at the end of each turn)
    u8 powdered : 1; // Powder: a Fire move this turn explodes instead
    u8 telekinesisTurns : 2; // Telekinesis: Ground moves miss it and every other move hits (3 turns)
    u8 instructed : 1; // Instruct: uses its last move again right after the Instruct user
    u8 lastTargetBattler : 2; // target of the last move it used (for Instruct)
    u8 lastMoveFailed : 1; // Stomping Tantrum / Temper Flare: the last move it used failed or missed
} MoveEffectsData;

typedef struct BattleMon {
    u16 species;
    u16 attack;
    u16 defense;
    u16 speed;
    u16 spAttack;
    u16 spDefense;
    u16 moves[LEARNED_MOVES_MAX];

    u32 hpIV : 5;
    u32 attackIV : 5;
    u32 defenseIV : 5;
    u32 speedIV : 5;
    u32 spAttackIV : 5;
    u32 spDefenseIV : 5;
    u32 isEgg : 1;
    u32 hasNickname : 1;

    s8 statBoosts[NUM_BOOSTABLE_STATS];

    int weight;

    u8 type1;
    u8 type2;
    u8 formNum : 5;
    u8 isShiny : 1;
    u8 padding0026_06 : 2;
    u8 padding0027; // expansion: ability moved to 0x7A as u16, like hg-engine

    u32 weatherAbilityAnnounced : 1;
    u32 intimidateAnnounced : 1;
    u32 traceAnnounced : 1;
    u32 downloadAnnounced : 1;
    u32 anticipationAnnounced : 1;
    u32 forewarnAnnounced : 1;
    u32 slowStartAnnounced : 1;
    u32 slowStartFinished : 1;
    u32 friskAnnounced : 1;
    u32 moldBreakerAnnounced : 1;
    u32 pressureAnnounced : 1;
    u32 padding0028_0B : 2;

    u8 ppCur[LEARNED_MOVES_MAX];
    u8 ppUps[LEARNED_MOVES_MAX];

    u8 level;
    u8 friendship;

    u16 nickname[MON_NAME_LEN + 1];

    s32 curHP;
    u32 maxHP;

    u16 OTName[TRAINER_NAME_LEN + 1];

    u32 exp;
    u32 personality;
    u32 status;
    u32 statusVolatile;
    u32 OTId;

    u16 heldItem;
    u16 ability; // expansion: was u8 at 0x27

    u8 timesDamaged;
    u8 trainerMessageFlags;
    u8 gender : 4;
    u8 OTGender : 4;
    u8 capturedBall;

    u32 moveEffectsMask;
    u32 moveEffectsTemp;
    MoveEffectsData moveEffectsData;
} BattleMon;

#endif // POKEPLATINUM_BATTLE_BATTLE_MON_H
