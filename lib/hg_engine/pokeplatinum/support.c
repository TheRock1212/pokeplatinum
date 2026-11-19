// pokeplatinum: hg-engine code from outside its battle engine that the engine needs, compiled with hg-engine's
// headers like the rest of lib/hg_engine. Written by hand (tools/expansion/import_hg_engine.py does not touch this
// directory); the functions are copied from the hg-engine files named above each one.
#include "config.h"
#include "types.h"
#include "battle.h"
#include "q412.h"

// src/battle/battle_start.c, src/battle/battle_input.c, src/battle/battle_script_commands.c
struct BattleSystem *gBattleSystem;
struct newBattleStruct newBS;
u32 gKeepStructureCallbackIntact;

// asm/qmath.s: multiply by a Q4.12 value, rounding at 0.5 up or down
static u32 QMul(u32 i, u32 q, u32 rounding)
{
    if (q == UQ412__1_0) {
        return i;
    }
    return (i * q + rounding) >> 12;
}

u32 QMul_RoundUp(u32 i, u32 q)
{
    return QMul(i, q, UQ412__0_5);
}

u32 QMul_RoundDown(u32 i, u32 q)
{
    return QMul(i, q, UQ412__0_5_BUT_LOWER);
}

// src/qmath64.c
u64 QMul64_RoundUp(u64 i, u64 q)
{
    return ((i * q) + UQ412__0_5) >> 12;
}

// src/save.c
BOOL IsElementInArray(const void *array, void *element, u32 len, u32 size)
{
    u32 i, j;
    const u8 *arr = array;
    u8 *elem = element;

    for (i = 0; i < len; i++) {
        for (j = 0; j < size; j++) {
            const u8 *currElem = &arr[i * size];
            if (j[currElem] != elem[j]) {
                break;
            }
        }
        if (j == size) {
            return TRUE;
        }
    }
    return FALSE;
}

// src/save.c, as sqrt: integer square root with the DS's math hardware
#define REG_SQRTCNT      (*(vu16 *)0x040002B0)
#define REG_SQRT_RESULT  (*(vu32 *)0x040002B4)
#define REG_SQRT_PARAM_L (*(vu32 *)0x040002B8)
#define REG_SQRT_PARAM_H (*(vu32 *)0x040002BC)

u32 HgSqrt(u32 num)
{
    REG_SQRT_PARAM_L = num;
    REG_SQRT_PARAM_H = 0;
    REG_SQRTCNT = 0; // 32-bit input

    while (REG_SQRTCNT & (1 << 15)) {
    }
    return REG_SQRT_RESULT;
}
