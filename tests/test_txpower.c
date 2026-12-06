/*
 * Host-side unit test for the TX power helpers in src/Core/Functions.c:
 *
 *     U8   Radio_TxPowerNext(U8 current);
 *     U8   Radio_TxPowerSanitize(U8 value);
 *     char Radio_TxPowerChar(U8 value);
 *
 * Build and run (any host C compiler, no radio needed):
 *
 *     cc -Wall -Wextra -o /tmp/test_txpower tests/test_txpower.c
 *     /tmp/test_txpower
 *
 * The firmware copies are mirrored here line for line because the real ones
 * live in a file that only compiles for the KD32 target. If Functions.c is
 * changed, change it here too.
 *
 * Stored encoding (do not renumber): 0 = High, 1 = Low, 2 = Mid.
 * Cycle/display order: L -> M -> H -> L.
 */

#include <stdio.h>

typedef unsigned char U8;

static int failures;

static void check(const char *name, long got, long want)
{
    if (got == want)
    {
        printf("ok   %-46s = %ld\n", name, got);
    }
    else
    {
        printf("FAIL %-46s = %ld (want %ld)\n", name, got, want);
        failures++;
    }
}

/* --- mirrored from src/Core/Functions.c --- */

static U8 Radio_TxPowerSanitize(U8 value)
{
    return (value <= 2) ? value : 0;
}

static char Radio_TxPowerChar(U8 value)
{
    switch (Radio_TxPowerSanitize(value))
    {
    case 1:
        return 'L';
    case 2:
        return 'M';
    default:
        return 'H';
    }
}

static U8 Radio_TxPowerNext(U8 current)
{
    switch (Radio_TxPowerSanitize(current))
    {
    case 1:
        return 2;
    case 2:
        return 0;
    default:
        return 1;
    }
}

int main(void)
{
    static const U8 inputs[] = {0, 1, 2, 3, 255};
    unsigned int i;

    /* 1. Sanitize: only 0/1/2 survive, everything else falls back to High. */
    check("sanitize(0)", Radio_TxPowerSanitize(0), 0);
    check("sanitize(1)", Radio_TxPowerSanitize(1), 1);
    check("sanitize(2)", Radio_TxPowerSanitize(2), 2);
    check("sanitize(3)", Radio_TxPowerSanitize(3), 0);
    check("sanitize(255)", Radio_TxPowerSanitize(255), 0);

    /* 2. Char: L / M / H, garbage reads as High. */
    check("char(0) = H", Radio_TxPowerChar(0), 'H');
    check("char(1) = L", Radio_TxPowerChar(1), 'L');
    check("char(2) = M", Radio_TxPowerChar(2), 'M');
    check("char(3) = H", Radio_TxPowerChar(3), 'H');
    check("char(255) = H", Radio_TxPowerChar(255), 'H');

    /* 3. Next: L -> M -> H -> L for valid values. */
    check("next(1) = 2 (Low->Mid)", Radio_TxPowerNext(1), 2);
    check("next(2) = 0 (Mid->High)", Radio_TxPowerNext(2), 0);
    check("next(0) = 1 (High->Low)", Radio_TxPowerNext(0), 1);

    /* 4. Next: an out-of-range value is treated as 0 (High) then advanced,
          so it lands on 1 (Low) instead of producing 3 or wrapping. */
    check("next(3) = 1", Radio_TxPowerNext(3), 1);
    check("next(255) = 1", Radio_TxPowerNext(255), 1);

    /* 5. Every start value reaches all three levels within 3 presses and
          never leaves 0..2. */
    for (i = 0; i < sizeof(inputs) / sizeof(inputs[0]); i++)
    {
        U8 seen[3] = {0, 0, 0};
        U8 v = inputs[i];
        int step;
        int leavesRange = 0;

        for (step = 0; step < 3; step++)
        {
            v = Radio_TxPowerNext(v);
            if (v > 2)
            {
                leavesRange = 1;
                break;
            }
            seen[v] = 1;
        }
        check("cycle from input stays in 0..2", leavesRange, 0);
        check("cycle from input hits L, M and H",
              seen[0] + seen[1] + seen[2], 3);
        /* After 3 presses we are back where a valid value started. */
        check("cycle from input returns to start", v,
              Radio_TxPowerSanitize(inputs[i]));
    }

    if (failures)
    {
        printf("%d test(s) FAILED\n", failures);
        return 1;
    }

    printf("all tests passed\n");
    return 0;
}
