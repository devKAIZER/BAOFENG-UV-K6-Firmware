/*
 * Host-side unit test for the squelch / S-Meter RSSI filter
 * (Rfic_UpdateSignalFilter() + SqlRssiEmaRead() in src/Driver/DevFD6818.c).
 *
 * Build and run (any host C compiler, no radio needed):
 *
 *     cc -Wall -Wextra -o /tmp/test_sql_ema tests/test_sql_ema.c && /tmp/test_sql_ema
 *
 * The firmware algorithm is mirrored here line for line because the real one
 * lives in a driver that only compiles for the KD32 target. If DevFD6818.c is
 * changed, change it here too.
 *
 * Why Q4: the old filter was
 *     ema = (ema * 3 + rssi) / 4;
 * with integer division, so every step that is not an exact multiple of 4
 * loses the fraction. Starting from a low seed the filter parks below the
 * real input (73 in this test) and never climbs again - about 1 to 2
 * squelch steps of sensitivity were thrown away.
 */

#include <stdint.h>
#include <stdio.h>

typedef int32_t S32;
typedef uint32_t U32;
typedef uint16_t U16;

static int failures;

static void check(const char *name, long got, long want)
{
    if (got == want)
    {
        printf("ok   %-52s = %ld\n", name, got);
    }
    else
    {
        printf("FAIL %-52s = %ld (want %ld)\n", name, got, want);
        failures++;
    }
}

/* ---------------------------------------------------------------------- */
/* Old firmware filter (integer truncation) - kept here to document the bug */
/* ---------------------------------------------------------------------- */

static U16 oldEma;

static void OldReset(U16 seed)
{
    oldEma = seed;
}

static U16 OldStep(U16 rssi)
{
    oldEma = (U16)(((U32)oldEma * 3U + rssi) / 4U);
    return oldEma;
}

/* ---------------------------------------------------------------------- */
/* New firmware filter, Q4 fixed point                                     */
/* ---------------------------------------------------------------------- */

static S32 ema16;

static void NewReset(void)
{
    ema16 = 0;
}

static void NewSeed(U16 rssi)
{
    ema16 = (S32)rssi << 4;
}

static void NewStep(U16 rssi)
{
    ema16 += (((S32)rssi << 4) - ema16) / 4;
}

static U16 NewRead(void)
{
    return (U16)((ema16 + 8) >> 4);
}

/* ---------------------------------------------------------------------- */
/* Whole filter: settle window (SQL_FILTER_SETTLE_SAMPLES = 2) + rssi == 0 */
/* ---------------------------------------------------------------------- */

static int mSettle;
static int mValid;

static void ModelReset(void)
{
    NewReset();
    mValid = 0;
    mSettle = 2;                        /* SQL_FILTER_SETTLE_SAMPLES */
}

/* Returns what Rfic_GetSqlRssiVal() returns for this sample. */
static U16 ModelSample(U16 rssi)
{
    if (rssi == 0)
    {
        mValid = 0;                     /* invalid: no seed, no update */
        return rssi;                    /* raw, meter keeps showing it */
    }

    if (mSettle > 0)
    {
        mSettle--;
        return rssi;                    /* raw while settling: no blanking */
    }

    if (!mValid)
    {
        NewSeed(rssi);                  /* first valid sample seeds */
        mValid = 1;
    }
    else
    {
        NewStep(rssi);
    }
    return mValid ? NewRead() : rssi;
}

/* Feed `count` samples of `rssi` and return the value the meter/gate sees. */
static U16 RunNew(U16 seed, U16 rssi, int count)
{
    int i;

    NewReset();
    NewSeed(seed);
    for (i = 0; i < count; i++)
    {
        NewStep(rssi);
    }
    return NewRead();
}

int main(void)
{
    int i;
    int mismatches;
    int reachedAt;
    int overshoot;
    U16 settleRaw1;
    U16 settleRaw2;
    U16 settled;
    U16 zero1;
    U16 zero2;
    U16 lowRaw;
    U16 afterLow;
    U16 seeded;
    U16 last;

    /* 1. The old filter stalls 3 counts below a constant input of 73. */
    OldReset(60);
    for (i = 0; i < 500; i++)
    {
        OldStep(73);
    }
    check("old integer EMA, seed 60, input 73", oldEma, 70);

    /* 2. The Q4 filter converges to the input, from any seed. */
    check("Q4 EMA, seed 60, input 73", RunNew(60, 73, 500), 73);
    check("Q4 EMA, seed 0,   input 73", RunNew(0, 73, 500), 73);
    check("Q4 EMA, seed 1,   input 73", RunNew(1, 73, 500), 73);
    check("Q4 EMA, seed 100, input 73", RunNew(100, 73, 500), 73);
    check("Q4 EMA, seed 200, input 73", RunNew(200, 73, 500), 73);
    check("Q4 EMA, seed 255, input 73", RunNew(255, 73, 500), 73);

    /* 3. No drift: a constant input reads back as itself for every level. */
    mismatches = 0;
    for (i = 0; i <= 255; i++)
    {
        if (RunNew((U16)i, (U16)i, 200) != (U16)i)
        {
            mismatches++;
        }
    }
    check("Q4 EMA round trip, input 0..255", mismatches, 0);

    /* 4. It reaches the input quickly and never overshoots it. */
    NewReset();
    NewSeed(60);
    reachedAt = -1;
    overshoot = 0;
    for (i = 0; i < 500; i++)
    {
        NewStep(73);
        last = NewRead();
        if (last > 73)
        {
            overshoot++;
        }
        if (last == 73 && reachedAt < 0)
        {
            reachedAt = i;
        }
    }
    check("Q4 EMA reaches 73 within 500 samples", reachedAt >= 0 ? 1 : 0, 1);
    printf("     (first reaches 73 after %d sample(s))\n", reachedAt);
    check("Q4 EMA overshoot count", overshoot, 0);
    check("Q4 EMA final value", last, 73);

    /* 5. The squelch gate sees the same rounded value as the meter. */
    NewReset();
    NewSeed(60);
    for (i = 0; i < 500; i++)
    {
        NewStep(73);
    }
    check("gate value (open threshold 72)", (NewRead() >= 72) ? 1 : 0, 1);
    check("gate value (close threshold 71)", (NewRead() < 71) ? 1 : 0, 0);

    /* 6. After a reset the first SQL_FILTER_SETTLE_SAMPLES valid samples are
          returned raw, so the meter is never blanked while settling. */
    ModelReset();
    settleRaw1 = ModelSample(100);
    settleRaw2 = ModelSample(73);
    settled = ModelSample(73);
    check("settle sample 1 returned raw", settleRaw1, 100);
    check("settle sample 2 returned raw (EMA would be 93)", settleRaw2, 73);
    check("first sample after settle seeds the EMA", settled, 73);

    /* 7. rssi == 0 neither seeds nor counts as a settle sample, and a low
          first reading after a reset cannot become the seed. */
    ModelReset();
    zero1 = ModelSample(0);
    zero2 = ModelSample(0);
    lowRaw = ModelSample(40);
    afterLow = ModelSample(73);
    seeded = ModelSample(73);
    check("rssi 0 sample 1 (invalid)", zero1, 0);
    check("rssi 0 sample 2 (invalid, no seed)", zero2, 0);
    check("low sample returned raw during settle", lowRaw, 40);
    check("still raw on the last settle sample", afterLow, 73);
    check("seeded from the first valid sample", seeded, 73);

    /* 8. Settle + Q4 still converges to a constant input. */
    ModelReset();
    (void)ModelSample(60);
    for (i = 0; i < 500; i++)
    {
        (void)ModelSample(73);
    }
    check("settle + Q4 EMA, input 73", NewRead(), 73);

    if (failures)
    {
        printf("%d test(s) FAILED\n", failures);
        return 1;
    }

    printf("all tests passed\n");
    return 0;
}
