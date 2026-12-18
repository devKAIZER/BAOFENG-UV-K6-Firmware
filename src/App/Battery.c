#include "includes.h"

/* Default battery thresholds in 8-bit ADC counts, low to high.
   Strictly increasing: BATT_low, BATT_0..BATT_4, BATT_high. */
const U8 TH_BATT_TAB[7] = {130, 139, 147, 156, 165, 174, 183};
const U8 *battIcon[] = {iconBatt1, iconBatt2, iconBatt3, iconBattFull, iconBattEmpty};
STR_BATTERY battery;
STR_POWERSAVE powerSave;

extern void BatteryInitLevel(void)
{
    memset(&battery, 0x00, sizeof(STR_BATTERY));

    /* Use the calibrated default thresholds. Do not read from flash:
       the flash slot is not written by any code path, so its contents
       are undefined and previously produced random, unstable levels. */
    memcpy(battery.voltList, TH_BATT_TAB, BAT_LEVEL_NUM);

    BatteryGetLevel();
}

extern Boolean CheckBatteryCanTx(void)
{
    /* BATT_HIGH (7) must not block TX: only LOWSTOP does. The old
       ">= BATT_LOWSTOP" also blocked BATT_HIGH, i.e. a full battery. */
    if (battery.batteryLevel == BATT_LOWSTOP)
    {
        return FALSE;
    }

    return TRUE;
}

static void DrawBatteryPercent(void)
{
    U8 adc;
    U8 lo;
    U8 hi;
    U8 percent;
    U8 fillHeight;
    U8 buf[8];

    adc = battery.batDetDly;
    lo = battery.voltList[0];
    /* Full charge is reached at the BATT_4 threshold, not the
       over-voltage (BATT_high) threshold, so a fully charged battery
       reads 100% instead of being scaled against the higher level. */
    hi = battery.voltList[BATT_4];
    if (hi <= lo)
    {
        lo = 130;
        hi = 174;
    }
    if (adc <= lo)
    {
        percent = 0;
    }
    else if (adc >= hi)
    {
        percent = 100;
    }
    else
    {
        percent = (U8)(((U16)(adc - lo) * 100U + (U16)((hi - lo) / 2U)) / (U16)(hi - lo));
    }

    LCD_ClearArea(0, 96, 32, 8);

    /* Small vertical battery icon to the left of the percentage. */
    LCD_DisplayPicture(0, 96, 5, 7, iconBattVert, LCD_DIS_NORMAL);
    fillHeight = (U8)((U16)percent * 4U / 100U);
    if (fillHeight > 0U)
    {
        SC5260_ClearArea((U8)(6U - fillHeight), 97, 3, fillHeight, 1);
    }

    sprintf((char *)buf, "%u%%", percent);
    LCD_DisplayNumber(0, 104, buf, LCD_DIS_NORMAL);
}

extern void DisplayBattaryFlag(U8 updateFlag)
{
    DrawBatteryPercent();

    if (updateFlag)
    {
        LCD_UpdateStateBar();
    }
}

void BatteryLowFlash(void)
{
    static U8 flash;

    if (flash)
    {
        flash = 0;
        LCD_ClearArea(0, 96, 32, 8);
    }
    else
    {
        flash = 1;
        DrawBatteryPercent();
    }
    LCD_UpdateStateBar();
}

/* Plain level for a filtered count, no hysteresis. */
static ENUM_BATT BatteryLevelForVolt(U8 volt)
{
    if (volt > battery.voltList[BATT_high])
        return BATT_HIGH;
    else if (volt > battery.voltList[BATT_4])
        return BATT_FULL;
    else if (volt > battery.voltList[BATT_3])
        return BATT_LEVEL3;
    else if (volt > battery.voltList[BATT_2])
        return BATT_LEVEL2;
    else if (volt > battery.voltList[BATT_1])
        return BATT_LEVEL1;
    else if (volt > battery.voltList[BATT_0])
        return BATT_LOW;
    else if (volt < battery.voltList[BATT_low])
        return BATT_LOWSTOP;
    else
        return BATT_LOWFLASH;
}

/* Hysteresis band in ADC counts (~2 counts, about 100 mV on the
   existing scale). A level must be crossed by this margin before
   the level changes, so a reading hovering on a threshold does
   not flip the icon, the low-battery beep or the TX gate. Entering
   the low zone is not delayed: warnings stay prompt. */
#define BATT_HYST 2

static ENUM_BATT BatteryLevelWithHysteresis(U8 volt, ENUM_BATT current)
{
    ENUM_BATT want = BatteryLevelForVolt(volt);
    U8 threshold;

    if (want == current)
    {
        return current;
    }
    if (current >= BATT_LOWFLASH && current <= BATT_LOWSTOP)
    {
        /* Recovery from the low zone needs volt above the BATT_0
           threshold plus the band, so TX is not re-enabled on one
           noisy sample. Staying in / entering the low zone is free. */
        if (want > current &&
            volt <= (U8)(battery.voltList[BATT_0] + BATT_HYST))
        {
            return current;
        }
        return want;
    }
    if (want > current)
    {
        switch (current)
        {
        case BATT_LEVEL1: threshold = battery.voltList[BATT_1]; break;
        case BATT_LEVEL2: threshold = battery.voltList[BATT_2]; break;
        case BATT_LEVEL3: threshold = battery.voltList[BATT_3]; break;
        case BATT_FULL:   threshold = battery.voltList[BATT_4]; break;
        case BATT_HIGH:   return current;
        default:          threshold = battery.voltList[BATT_0]; break;
        }
        if (volt <= (U8)(threshold + BATT_HYST))
        {
            return current;
        }
    }
    else
    {
        /* Falling into the low zone (LOWFLASH/LOWSTOP) is exempt from
           the band so the warning and TX block are not delayed. */
        if (want >= BATT_LOWFLASH)
        {
            return want;
        }
        switch (current)
        {
        case BATT_HIGH:   threshold = battery.voltList[BATT_high]; break;
        case BATT_FULL:   threshold = battery.voltList[BATT_4]; break;
        case BATT_LEVEL3: threshold = battery.voltList[BATT_3]; break;
        case BATT_LEVEL2: threshold = battery.voltList[BATT_2]; break;
        case BATT_LEVEL1: threshold = battery.voltList[BATT_1]; break;
        case BATT_LOW:    threshold = battery.voltList[BATT_0]; break;
        default:          threshold = battery.voltList[BATT_low]; break;
        }
        if (volt > (U8)(threshold - BATT_HYST))
        {
            return current;
        }
    }
    return want;
}

extern void BatteryGetLevel(void)
{
    /* UserADC_GetValOfBatt() already discards the first conversion
       after a channel switch, so a single call is enough. */
    battery.CurVolt = UserADC_GetValOfBatt();

    /* Light IIR filter on the averaged ADC count. Small noise (a few
       counts) is smoothed, but a real change larger than the threshold
       snaps immediately, so a fully charged battery no longer shows a
       stale, lower percentage. Sampling only happens outside TX /
       active RX / audio, so a TX dip is never captured. */
    if (battery.batDetDly == 0U)
    {
        battery.batDetDly = battery.CurVolt;
    }
    else
    {
        S16 delta = (S16)battery.CurVolt - (S16)battery.batDetDly;
        if (delta > 4 || delta < -4)
        {
            /* Real change: follow it immediately. */
            battery.batDetDly = battery.CurVolt;
        }
        else
        {
            /* Exponential moving average (75/25) with rounding, so small
               but consistent changes are tracked instead of being lost
               to truncation. */
            battery.batDetDly = (U8)(((U16)battery.batDetDly * 3U +
                                     (U16)battery.CurVolt + 2U) / 4U);
        }
    }

    battery.batteryLevel = BatteryLevelWithHysteresis(battery.batDetDly,
                                                    battery.batteryLevel);
}

extern void BatteryCheckTask(void)
{
    U8 lastBatteryLevel = battery.batteryLevel;
    U8 lastVolt = battery.batDetDly;

    if (g_rfState == RF_TX || alarmDat.alarmStates || g_rfRxState == WAIT_RXEND || Audio_CheckBusy())
    {
        return;
    }

    BatteryGetLevel();

    if (battery.batteryLevel == BATT_LOWFLASH || battery.batteryLevel == BATT_LOWSTOP)
    {
        battery.flashTime = (battery.flashTime + 1) % 20;
        BatteryLowFlash();

        if (battery.flashTime == 0)
        {
            ResetTimeKeyLockAndPowerSave();
            BeepOut(BEEP_LOWBAT);
        }

        return;
    }

    if (lastBatteryLevel != battery.batteryLevel ||
        (lastVolt > battery.batDetDly
             ? (U8)(lastVolt - battery.batDetDly)
             : (U8)(battery.batDetDly - lastVolt)) >= 2U)
    {
        DisplayBattaryFlag(1);
    }
}

extern void ResetTimeKeyLockAndPowerSave(void)
{
    if (powerSave.flag == ON)
    {
        Rfic_WakeUp();
    }
    g_sysRunPara.keyAutoTime = g_radioInform.keyAutoLock * 50;
    powerSave.time = 100;
    powerSave.flag = OFF;
}

extern Boolean CheckPowerBusy(void)
{
    return powerSave.flag;
}

extern void PowerSaveTask(void)
{
    U8 level;

    if (alarmDat.alarmStates || g_sysRunPara.sysRunMode != MODE_MAIN)
    {
        return;
    }

    static const U8 saveRatioDen[] = {0U, 1U, 2U, 3U, 4U, 5U};

    level = g_radioInform.saveLevel;
    if (level == 0)
    {
        return;
    }
    if (level > 5)
    {
        level = 5;
    }

    if (powerSave.time == 0)
    {
        if (powerSave.flag == ON)
        {
            /* Wake: restore RX on the channel that is actually
               monitored now, not g_ChannelVfoInfo.BandFlag, which
               may be stale after a DualStandby channel switch.
               Rfic_RxTxOnOffSetup(RFIC_RXON) resets the RSSI/squelch
               filter (ResetSqlFilter), so no stale RSSI is reused
               and the receiver settles before SQL is evaluated. */
            Radio_SetBandFlagForFrequency(g_CurrentVfo->rx->frequency);
            powerSave.flag = OFF;
            powerSave.time = 3;
            RF_PowerSet(g_ChannelVfoInfo.BandFlag, PWR_RXON);
            Rfic_WakeUp();
            Rfic_RxTxOnOffSetup(RFIC_RXON);
            ResetSqlLevel();
        }
        else
        {
            /* Sleep length follows the SAVE menu ratios documented
               in PublType.h (1: 1:1, 2: 1:2, 3: 1:4) against the
               3-tick (300 ms) wake window: sleep = ratio * 3 ticks
               of 100 ms. 1:4 therefore sleeps 12 ticks (1.2 s),
               making it the most battery-efficient setting.

               Multi Monitor (Dual/Tri/Quad) keeps its ~100 ms dwell:
               sleep at most one extra tick beyond the wake window
               so no monitored source is skipped or starved. The
               DualStandby switch itself is no longer blocked by
               CheckPowerBusy in DualStandbyTask (see DualStandby.c)
               -- it now switches only while awake and defers while
               asleep, instead of consuming the dwell timer asleep. */
            if (g_radioInform.dualRxFlag != MONITOR_MODE_SINGLE)
            {
                U8 multiSleep = saveRatioDen[level];
                if (multiSleep > 2U)
                {
                    multiSleep = 2U;
                }
                if (multiSleep == 0U)
                {
                    multiSleep = 1U;
                }
                powerSave.time = multiSleep;
            }
            else
            {
                powerSave.time = (U16)(saveRatioDen[level] * 3U);
            }

            SpeakerSwitch(OFF);
            Rfic_SetAfout(OFF);
            LedRxSwitch(LED_OFF);
            powerSave.flag = ON;
            RF_PowerSet(g_ChannelVfoInfo.BandFlag, PWR_OFF);
            Rfic_RxTxOnOffSetup(RFIC_IDLE);
            Rfic_Sleep();
        }
    }
}