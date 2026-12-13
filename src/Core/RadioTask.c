#include "includes.h"

#define RSSI_DBM_S1_REFERENCE (-121)
#define RSSI_DBM_S9_REFERENCE (-73)

static U8 periodSqlLevel = 0xff;
static S16 periodSqlDbm = SIGNAL_DBM_INVALID;
static U8 periodSqlChannel = 0xff;
static U8 sqCnt = 0;
static U8 rogerToneStage = 0;
static U8 rogerToneTicks = 0;
static U8 rogerPatternIndex = 0;
static U8 rogerPatternCount = 0;
static U8 rogerPatternInGap = 0;
static U8 rogerPatternMode = 0;
static U8 totEndPending = 0;

typedef struct
{
    U16 frequency;
    U8 durationTicks;
    U8 gapTicks;
} STR_ROGER_TONE;

static const STR_ROGER_TONE RogerClassic[] =
{
    {F800HZ, 10, 3},
    {F600HZ, 15, 0}
};
static const STR_ROGER_TONE RogerPulse[] =
{
    {F600HZ, 8, 4},
    {F800HZ, 8, 0}
};
static const STR_ROGER_TONE RogerPlungeSkip[] =
{
    {F820HZ, 5, 2},
    {F470HZ, 5, 2},
    {F750HZ, 5, 2},
    {F420HZ, 11, 0}
};
static const STR_ROGER_TONE RogerPinball[] =
{
    {F590HZ, 3, 2},
    {F420HZ, 3, 2},
    {F720HZ, 3, 2},
    {F630HZ, 3, 2},
    {F950HZ, 9, 0}
};
static const STR_ROGER_TONE RogerSwoopCheck[] =
{
    {F470HZ, 4, 3},
    {F930HZ, 3, 2},
    {F590HZ, 4, 5},
    {F750HZ, 3, 2},
    {F850HZ, 9, 0}
};
static const STR_ROGER_TONE RogerTrident[] =
{
    {F660HZ, 7, 3},
    {F750HZ, 7, 3},
    {F660HZ, 7, 3},
    {F800HZ, 12, 0}
};
static const STR_ROGER_TONE RogerRadio[] =
{
    {F700HZ, 8, 5},
    {F900HZ, 8, 5},
    {F700HZ, 15, 0}
};
static const STR_ROGER_TONE RogerSwing[] =
{
    {F560HZ, 7, 1},
    {F820HZ, 3, 4},
    {F660HZ, 8, 2},
    {F860HZ, 6, 0}
};
static const STR_ROGER_TONE RogerEchoTap[] =
{
    {F900HZ, 4, 2},
    {F720HZ, 4, 7},
    {F900HZ, 2, 3},
    {F720HZ, 2, 3},
    {F600HZ, 10, 0}
};
static const STR_ROGER_TONE RogerStagger[] =
{
    {F620HZ, 2, 2},
    {F850HZ, 7, 3},
    {F530HZ, 3, 6},
    {F780HZ, 9, 0}
};
static const STR_ROGER_TONE RogerOctaveFlip[] =
{
    {F440HZ, 5, 2},
    {F800HZ, 5, 6},
    {F480HZ, 4, 2},
    {F930HZ, 10, 0}
};
static const STR_ROGER_TONE RogerTag[] =
{
    {F900HZ, 6, 2},
    {F600HZ, 6, 2},
    {F800HZ, 6, 2},
    {F530HZ, 12, 0}
};
static const STR_ROGER_TONE RogerSonar[] =
{
    {F950HZ, 3, 10},
    {F470HZ, 14, 0}
};
static const STR_ROGER_TONE RogerDoubleTap[] =
{
    {F660HZ, 3, 4},
    {F660HZ, 3, 8},
    {F900HZ, 10, 0}
};
static const STR_ROGER_TONE RogerTrill[] =
{
    {F860HZ, 3, 2},
    {F620HZ, 3, 2},
    {F860HZ, 3, 2},
    {F620HZ, 3, 2},
    {F860HZ, 8, 0}
};
static const STR_ROGER_TONE RogerKnock[] =
{
    {F420HZ, 3, 5},
    {F420HZ, 3, 5},
    {F420HZ, 3, 5},
    {F720HZ, 9, 0}
};
static const STR_ROGER_TONE RogerSiren[] =
{
    {F1000HZ, 4, 2},
    {F620HZ, 4, 2},
    {F1000HZ, 4, 2},
    {F620HZ, 4, 2},
    {F470HZ, 12, 0}
};
static const STR_ROGER_TONE RogerMorseV[] =
{
    {F800HZ, 3, 2},
    {F800HZ, 3, 2},
    {F800HZ, 3, 5},
    {F950HZ, 11, 0}
};

static const STR_ROGER_TONE *RF_GetRogerPattern(U8 mode, U8 *count);

extern void GetHardWorkBand(U16 freq)
{
    if ((freq >= bandRang.bandFreq.vhfL) &&
        (freq < bandRang.bandFreq.vhfH))
    {
        g_ChannelVfoInfo.BandFlag = FREQ_BAND_VHF;
    }
    else if ((freq >= bandRang.bandFreq.vhf2L) && (freq < bandRang.bandFreq.vhf2H))
    {
        g_ChannelVfoInfo.BandFlag = FREQ_BAND_200M;
    }
    else if ((freq >= bandRang.bandFreq.B350ML) && (freq < bandRang.bandFreq.B350MH))
    {
        g_ChannelVfoInfo.BandFlag = FREQ_BAND_350M;
    }
    else if ((freq >= bandRang.bandFreq.uhfL) && (freq < bandRang.bandFreq.uhfH))
    {
        g_ChannelVfoInfo.BandFlag = FREQ_BAND_UHF;
    }
}
const U16 TxCheckFreq[][6] =
    {
        {1360, 1740, 4000, 4800, 2200, 2550}, // 
        {1440, 1480, 2220, 2250, 4200, 4500}, //  FCC 
        {1440, 1480, 4300, 4500, 4300, 4500}, //  IC  02
        {1440, 1460, 4300, 4400, 4300, 4400}, //  CE     03
        {1360, 1740, 4000, 4800, 4000, 4800}, // 04 IAN Amateur
        {1440, 1480, 4300, 4400, 4300, 4400}, //  05
};

Boolean CheckCanTxOverRange(U32 freq)
{
    U32 tempFreq;

    if (g_rfMoudel.txEn520M && (freq >= 48000000 && freq <= 52000000))
    {
        return TRUE;
    }

    if (g_sysRunPara.moduleType <= 1)
    {
        tempFreq = freq / 10000;

        if (g_rfMoudel.txEn220M && (tempFreq >= TxCheckFreq[g_sysRunPara.moduleType][4] && tempFreq < TxCheckFreq[g_sysRunPara.moduleType][5]))
        {
            return TRUE;
        }
    }

    return FALSE;
}
Boolean CheckFreqInTxFreqRange(U32 freq)
{
    U32 tempFreq;

    tempFreq = freq / 10000;

    if ((tempFreq >= 1080UL) && (tempFreq < 1360UL))
    {
        return FALSE;
    }

    if ((tempFreq >= bandRang.bandFreq.vhfL) &&
        (tempFreq < bandRang.bandFreq.vhfH) &&
        (g_radioInform.txBandVhfEnable == 0))
    {
        return FALSE;
    }
    if ((tempFreq >= bandRang.bandFreq.vhf2L) &&
        (tempFreq < bandRang.bandFreq.vhf2H) &&
        (g_radioInform.txBand200Enable == 0))
    {
        return FALSE;
    }
    if ((tempFreq >= bandRang.bandFreq.B350ML) &&
        (tempFreq < bandRang.bandFreq.B350MH) &&
        (g_radioInform.txBand350Enable == 0))
    {
        return FALSE;
    }
    if ((tempFreq >= bandRang.bandFreq.uhfL) &&
        (tempFreq < bandRang.bandFreq.uhfH) &&
        (g_radioInform.txBandUhfEnable == 0))
    {
        return FALSE;
    }

    // 
    GetHardWorkBand(tempFreq);

    if (CheckCanTxOverRange(freq) == TRUE)
    {
        return TRUE;
    }

    if (g_sysRunPara.moduleType <= 1)
    {
        if ((g_rfMoudel.txEn220M == 0) && (tempFreq >= TxCheckFreq[g_sysRunPara.moduleType][4] && tempFreq < TxCheckFreq[g_sysRunPara.moduleType][5]))
        { // 220M
            return FALSE;
        }
    }

    // 
    if (((tempFreq >= TxCheckFreq[g_sysRunPara.moduleType][0]) && (tempFreq < TxCheckFreq[g_sysRunPara.moduleType][1])) || ((tempFreq >= TxCheckFreq[g_sysRunPara.moduleType][2]) && (tempFreq < TxCheckFreq[g_sysRunPara.moduleType][3])) || ((tempFreq >= TxCheckFreq[g_sysRunPara.moduleType][4]) && (tempFreq < TxCheckFreq[g_sysRunPara.moduleType][5])))
    {
        return TRUE;
    }

    if ((tempFreq >= bandRang.bandFreq.uhfL) && (tempFreq < bandRang.bandFreq.uhfH))
    {
        return TRUE;
    }

    if ((tempFreq >= bandRang.bandFreq.B350ML) && (tempFreq < bandRang.bandFreq.B350MH))
    {
        return TRUE;
    }
    if ((tempFreq >= bandRang.bandFreq.vhf2L) && (tempFreq < bandRang.bandFreq.vhf2H))
    {
        return TRUE;
    }
    if ((tempFreq >= bandRang.bandFreq.vhfL) && (tempFreq < bandRang.bandFreq.vhfH))
    {
        return TRUE;
    }

    return FALSE;
}

Boolean Radio_IsTxAuthorized(U32 freq)
{
    U8 band;

    if (g_radioInform.txForbid ||
        (g_CurrentVfo->busyLock && (g_sysRunPara.rfRxFlag.rxReceiveOn == ON)) ||
        (CheckBatteryCanTx() != TRUE) ||
        (CheckFreqInTxFreqRange(freq) != TRUE))
    {
        return FALSE;
    }

    band = g_ChannelVfoInfo.BandFlag;
    if (band >= FREQ_BAND_AM)
    {
        return FALSE;
    }

    /* The 350 MHz menu toggle is its gate; the legacy txEnable[3] is not loaded. */
    if ((band != FREQ_BAND_350M) &&
        (g_sysRunPara.rfTxFlag.txEnable[band] != 1))
    {
        return FALSE;
    }

    return TRUE;
}

void WaitPttRelease(void)
{
    Rfic_RxTxOnOffSetup(RFIC_RXON);

    Rfic_SetToneFreq(F480HZ);
    Rfic_TxSingleTone_On(0);
    SpeakerSwitch(ON);
    beepDat.beepTime = 260;
    beepDat.beepCnt = 1;

    while (PTT_GetKeyVal() == 0)
    {
        if (beepDat.beepTime == 0)
        {
            if (beepDat.beepCnt == 1)
            {
                beepDat.beepCnt = 0;
                Rfic_SetToneFreq(0);
            }
            else
            {
                beepDat.beepCnt = 1;
                Rfic_SetToneFreq(F480HZ);
            }
            beepDat.beepTime = 260;
        }
    }
    SpeakerSwitch(OFF);
    DelayMs(30);
    Rfic_TxSingleTone_Off();
    Rfic_RxTxOnOffSetup(RFIC_IDLE);
}

extern void Radio_EnterTxMode(void)
{
    U8 beepFlag = 0;

    ClearDisANIFlag();
    GetDtmfEditCode();

    ExitAllFunction(0);
    if (g_sysRunPara.sysRunMode == MODE_SCAN)
    {
        if (g_radioInform.dualRxFlag >= MONITOR_MODE_TRI)
        {
            VfoFreqSave();
        }
        if (g_scanInfo.state != WAIT_RECALL)
        {
            ChannelNumChangeRead(0, 1);
            g_scanInfo.state = SCAN_IDLE;
            g_scanInfo.scanTime = 0;
            g_sysRunPara.sysRunMode = MODE_MAIN;
        }
    }

    if (g_sysRunPara.moniFlag)
    {
        ExitMoniMode();
    }

    DualStandbyWorkOFF();
    DualStandbySelectPriorityTxChannel();

    if (Radio_IsTxAuthorized(g_CurrentVfo->tx->frequency) == TRUE)
    {
        g_rfState = RF_TX;
        g_rfTxState = TX_READY;
    }
    else
    {
        beepFlag = 1;
    }

    if (beepFlag)
    {
        WaitPttRelease();
        if (g_radioInform.dualRxFlag >= MONITOR_MODE_TRI)
        {
            DualChannelSwitch2Main();
        }
        ResetTimeKeyLockAndPowerSave();
        ResetDtmfEditCode();
        return;
    }

    DisplayTxMode();
}

extern void RxReset(void)
{
    LedRxSwitch(LED_OFF);
    Rfic_SetAfout(OFF);
    SpeakerSwitch(OFF);

    g_rfRxState = RX_READY;
    g_sysRunPara.rfRxFlag.rxReceived = OFF;
    g_sysRunPara.rfRxFlag.rxReceiveOn = OFF;
    ResetTimeKeyLockAndPowerSave();
}

extern void Radio_SwitchBand(void)
{
    U32 freqBand;
    U8 nextBand;
    U8 monitorIndex;
    STR_CH_VFO_INFO *source;

    if (g_radioInform.dualRxFlag >= MONITOR_MODE_TRI)
    {
        monitorIndex = Radio_GetOperationMonitorIndex();
        source = Radio_GetMonitorChannel(monitorIndex);
        if (source == NULL || source->chVfoMode == CHAN_MODE)
        {
            return;
        }
    }
    else
    {
        monitorIndex = g_ChannelVfoInfo.switchAB;
        source = g_CurrentVfo;
        if (g_ChannelVfoInfo.chVfoInfo[g_ChannelVfoInfo.switchAB].chVfoMode ==
                CHAN_MODE ||
            source == NULL)
        {
            return;
        }
    }

    freqBand = source->freqRx.frequency / 10000UL;

    if (freqBand >= bandRang.bandFreq.vhfL && freqBand < bandRang.bandFreq.vhfH)
    {
        nextBand = VFO_BAND_200;
    }
    else if (freqBand >= bandRang.bandFreq.vhf2L &&
             freqBand < bandRang.bandFreq.vhf2H)
    {
        nextBand = VFO_BAND_350;
    }
    else if (freqBand >= bandRang.bandFreq.B350ML &&
             freqBand < bandRang.bandFreq.B350MH)
    {
        nextBand = VFO_BAND_UHF;
    }
    else if (freqBand >= bandRang.bandFreq.uhfL &&
             freqBand < bandRang.bandFreq.uhfH)
    {
        nextBand = VFO_BAND_VHF;
    }
    else
    {
        return;
    }

    if (Radio_SetVfoScanBand(nextBand) == FALSE)
    {
        return;
    }

    Radio_ReverseOff();
    switch (nextBand)
    {
    case VFO_BAND_200:
        source->freqRx.frequency = bandRang.bandFreq.freqV2L;
        break;
    case VFO_BAND_350:
        source->freqRx.frequency = bandRang.bandFreq.freq350ML;
        break;
    case VFO_BAND_UHF:
        source->freqRx.frequency = bandRang.bandFreq.freqUL;
        break;
    case VFO_BAND_VHF:
        source->freqRx.frequency = bandRang.bandFreq.freqVL;
        break;
    default:
        return;
    }

    CalculateVfoTxFreq();
    VfoFreqSave();
    if (g_radioInform.dualRxFlag < MONITOR_MODE_TRI ||
        (dualStandby.dualOnFlag != OFF &&
         dualStandby.monitorIndex == monitorIndex))
    {
        g_CurrentVfo = source;
        Radio_SetBandFlagForFrequency(source->freqRx.frequency);
        RxReset();
    }
    Flash_SaveRadioImfosData();

    DisplayRadioHome();

    BeepOut(BEEP_FASTSW);
}

extern void RfOff(void)
{
    LedTxSwitch(LED_OFF);
    LedRxSwitch(LED_OFF);
    RF_PowerSet(g_ChannelVfoInfo.BandFlag, PWR_OFF);
    SpeakerSwitch(OFF);
    Rfic_SetAfout(OFF);
}

extern void RF_TxEnd(void)
{
    LedTxSwitch(LED_OFF);

    if (g_CurrentVfo->pttIdMode != 0)
    {
        DtmfRstMatchTimer(1);
    }

    if (g_radioInform.dualRxFlag >= MONITOR_MODE_TRI)
    {
        DualChannelSwitch2Main();
    }

    g_rfTxState = TX_STOP;
    g_sysRunPara.rfTxFlag.totTime = 0;
    g_sysRunPara.rfTxFlag.voxDetDly = 10;
    g_sysRunPara.rfTxFlag.voxWorkDly = 0;
    g_rfRxState = RX_READY;

    if (g_radioInform.rptrl)
    {
        g_sysRunPara.rfTxFlag.relayTailSetTime = g_radioInform.rptrl + 2;
    }
}

extern void RF_TxRoger(void)
{
    Rfic_MicIn_Disable();

    if (g_radioInform.txOffTone == 1)
    {
        if (alarmDat.alarmStates)
        {
            DtmfSendTxOver();
        }
        else
        {
            rogerToneStage = 1;
            rogerToneTicks = 8;
            Rfic_TxRogerTone_On(1);
            Rfic_SetToneFreq(F1000HZ);
            g_rfTxState = TX_ROGER_BEEP;
            return;
        }
    }
    else if (g_radioInform.txOffTone >= 2 && g_radioInform.txOffTone <= 19)
    {
        const STR_ROGER_TONE *pattern;

        rogerPatternMode = g_radioInform.txOffTone;
        pattern = RF_GetRogerPattern(rogerPatternMode, &rogerPatternCount);
        if (pattern != NULL && rogerPatternCount != 0)
        {
            rogerPatternIndex = 0;
            rogerPatternInGap = 0;
            rogerToneTicks = pattern[0].durationTicks;
            Rfic_TxRogerPattern_On(1);
            Rfic_SetToneFreq(pattern[0].frequency);
            g_rfTxState = TX_ROGER_PATTERN;
            return;
        }
    }

    if (g_radioInform.tailSwitch)
    {
        RF_SendTail(ON);
        DelayMs(300);
    }
    RF_TxEnd();
}

static const STR_ROGER_TONE *RF_GetRogerPattern(U8 mode, U8 *count)
{
    switch (mode)
    {
    case 2:
        *count = sizeof(RogerClassic) / sizeof(RogerClassic[0]);
        return RogerClassic;
    case 3:
        *count = sizeof(RogerPulse) / sizeof(RogerPulse[0]);
        return RogerPulse;
    case 4:
        *count = sizeof(RogerPlungeSkip) / sizeof(RogerPlungeSkip[0]);
        return RogerPlungeSkip;
    case 5:
        *count = sizeof(RogerPinball) / sizeof(RogerPinball[0]);
        return RogerPinball;
    case 6:
        *count = sizeof(RogerSwoopCheck) / sizeof(RogerSwoopCheck[0]);
        return RogerSwoopCheck;
    case 7:
        *count = sizeof(RogerTrident) / sizeof(RogerTrident[0]);
        return RogerTrident;
    case 8:
        *count = sizeof(RogerRadio) / sizeof(RogerRadio[0]);
        return RogerRadio;
    case 9:
        *count = sizeof(RogerSwing) / sizeof(RogerSwing[0]);
        return RogerSwing;
    case 10:
        *count = sizeof(RogerEchoTap) / sizeof(RogerEchoTap[0]);
        return RogerEchoTap;
    case 11:
        *count = sizeof(RogerStagger) / sizeof(RogerStagger[0]);
        return RogerStagger;
    case 12:
        *count = sizeof(RogerOctaveFlip) / sizeof(RogerOctaveFlip[0]);
        return RogerOctaveFlip;
    case 13:
        *count = sizeof(RogerTag) / sizeof(RogerTag[0]);
        return RogerTag;
    case 14:
        *count = sizeof(RogerSonar) / sizeof(RogerSonar[0]);
        return RogerSonar;
    case 15:
        *count = sizeof(RogerDoubleTap) / sizeof(RogerDoubleTap[0]);
        return RogerDoubleTap;
    case 16:
        *count = sizeof(RogerTrill) / sizeof(RogerTrill[0]);
        return RogerTrill;
    case 17:
        *count = sizeof(RogerKnock) / sizeof(RogerKnock[0]);
        return RogerKnock;
    case 18:
        *count = sizeof(RogerSiren) / sizeof(RogerSiren[0]);
        return RogerSiren;
    case 19:
        *count = sizeof(RogerMorseV) / sizeof(RogerMorseV[0]);
        return RogerMorseV;
    default:
        *count = 0;
        return NULL;
    }
}

static void RF_TxRogerPatternTask(void)
{
    const STR_ROGER_TONE *pattern;

    pattern = RF_GetRogerPattern(rogerPatternMode, &rogerPatternCount);
    if (pattern == NULL || rogerPatternCount == 0)
    {
        Rfic_TxSingleTone_Off();
        RF_TxEnd();
        return;
    }

    if (rogerToneTicks != 0)
    {
        rogerToneTicks--;
        if (rogerToneTicks != 0)
        {
            return;
        }
    }

    if (rogerPatternInGap == 0 && pattern[rogerPatternIndex].gapTicks != 0)
    {
        Rfic_SetToneFreq(0);
        rogerPatternInGap = 1;
        rogerToneTicks = pattern[rogerPatternIndex].gapTicks;
        return;
    }

    rogerPatternInGap = 0;
    rogerPatternIndex++;
    if (rogerPatternIndex >= rogerPatternCount)
    {
        Rfic_TxSingleTone_Off();
        rogerToneStage = 0;
        if (g_radioInform.tailSwitch)
        {
            RF_SendTail(ON);
            DelayMs(300);
        }
        RF_TxEnd();
        return;
    }

    Rfic_SetToneFreq(pattern[rogerPatternIndex].frequency);
    rogerToneTicks = pattern[rogerPatternIndex].durationTicks;
}

static void RF_TxRogerBeepTask(void)
{
    if (rogerToneTicks != 0)
    {
        rogerToneTicks--;
        if (rogerToneTicks != 0)
        {
            return;
        }
    }

    if (rogerToneStage == 1)
    {
        Rfic_SetToneFreq(F850HZ);
        rogerToneStage = 2;
        rogerToneTicks = 8;
        return;
    }

    Rfic_TxSingleTone_Off();
    rogerToneStage = 0;
    if (g_radioInform.tailSwitch)
    {
        RF_SendTail(ON);
        DelayMs(300);
    }
    RF_TxEnd();
}

void TotTimeWarning(void)
{
    static U8 flashFlag = 0;

    if (g_radioInform.totLevel == 0)
    { // 
        return;
    }
    if (g_sysRunPara.rfTxFlag.totTime < (g_radioInform.toa * 10))
    {
        if (g_sysRunPara.rfTxFlag.totTime % 3 == 0)
        { // LED,0.3S
            if (flashFlag == 0)
            {
                LedTxSwitch(LED_FLASH);
                flashFlag = 1;
            }
        }
        else
        {
            flashFlag = 0;
        }
    }

    if (g_sysRunPara.rfTxFlag.totTime == 0)
    { // 
        Rfic_MicIn_Disable();
        if (g_sysRunPara.dtmfToneFlag == 1)
        { // 
            Rfic_SetDtmfFreq(0, 0);
            Rfic_EnterDTMFMode(0);
            Rfic_TxSingleTone_Off();
            Rfic_SetAfout(0);

            SpeakerSwitch(OFF);
            g_sysRunPara.dtmfToneFlag = 0;
            KeyScanReset();
        }
        totEndPending = 1;
        RF_TxRoger();
        return;
    }
}

extern void RF_TxTask(void)
{
    switch (g_rfTxState)
    {
    case TX_READY:
        RfOff();
        Rfic_ConfigTxMode();

        g_sysRunPara.rfTxFlag.totTime = g_radioInform.totLevel * 150;
        g_rfTxState = WAIT_PTT_RELEASE;
        if (SetAlarmCode() == FALSE)
        {
            if (g_sysRunPara.txDtmfCode.codeLen)
            {
                DtmfSendCodeOn(DTMF_TYPEIN);
            }
            else if (g_CurrentVfo->spMute == 1)
            {
                DtmfSendCodeOn(DTMF_ANI);
            }
        }
        break;
    case WAIT_PTT_RELEASE:
        TotTimeWarning();

        if (g_rfTxState != WAIT_PTT_RELEASE)
        {
            return;
        }

        if (alarmDat.alarmStates || g_sysRunPara.rfTxFlag.voxWorkDly)
        {
            return;
        }
        if (PTT_GetKeyVal() == 0)
        {
            return;
        }
        Rfic_MicIn_Disable();
        // DtmfRstMatchTimer(0);

        if (g_CurrentVfo->pttIdMode & BIT1)
        {
            DtmfSendCodeOn(g_dtmfStore.dtmfFlag & BIT1);
        }

        RF_TxRoger();
        break;
    case TX_ROGER_BEEP:
        RF_TxRogerBeepTask();
        break;
    case TX_ROGER_PATTERN:
        RF_TxRogerPatternTask();
        break;
    case ALARM_TXID:
        DtmfSendCodeOn(DTMF_ALARMID);
        g_rfTxState = WAIT_PTT_RELEASE;
        break;

    case TX_STOP:
        if (g_sysRunPara.rfTxFlag.relayTailSetTime)
        {
            return;
        }
        Rfic_SetPA(0);
        Rfic_RxTxOnOffSetup(RFIC_IDLE);
        ResetTimeKeyLockAndPowerSave();
        RF_PowerSet(g_ChannelVfoInfo.BandFlag, PWR_OFF);
        g_rfTxState = TX_READY;
        g_rfState = RF_RX;
        DisplayHomePage();
        if (totEndPending)
        {
            totEndPending = 0;
            WaitPttRelease();
            DisplayRadioHome();
        }
        break;

    default:
        break;
    }
}

/*   instead of S0 / -121 dBm. */
const U8 RssiLevel[5][4] =
    {
        {135, 128, 124, 46}, // V
        {101, 94, 90, 46},   // U
        {108, 101, 97, 50},  // 220-260
        {85, 78, 74, 50},    // 350-390
        {132, 128, 124, 64}  // AM
};

static U8 RadioSignalLevel(U16 rssi, U8 band)
{
    U16 low;
    U16 high;

    if (band >= 5 || rssi == 0)
    {
        return 0;
    }

    low = RssiLevel[band][3];
    high = RssiLevel[band][0];
    if (high <= low)
    {
        return 0;
    }
    /* Called only while squelch is open and audio is playing, so a nonzero
       RSSI below S1 still floors at S1 rather than S0. */
    if (rssi < low)
    {
        return 1;
    }
    if (rssi >= high)
    {
        return 9;
    }

    return 1 + ((rssi - low) * 8) / (high - low);
}

static S16 RadioSignalDbm(U16 rssi, U8 band)
{
    U16 low;
    U16 high;
    U32 span;
    U32 delta;

    if (band >= 5 || rssi == 0)
    {
        return SIGNAL_DBM_INVALID;
    }

    low = RssiLevel[band][3];
    high = RssiLevel[band][0];
    if (high <= low)
    {
        return SIGNAL_DBM_INVALID;
    }
    if (rssi > high)
    {
        return RSSI_DBM_S9_REFERENCE;
    }

    /* This S1-to-S9 reference mapping is an estimate, not handset calibration.
       Extrapolate a little below S1 for RSSI under the floor, clamped at
       -127 dBm, so a weak audible signal does not stick at -121 dBm. */
    span = (U32)high - low;
    if (rssi < low)
    {
        S32 dbm = (S32)RSSI_DBM_S1_REFERENCE -
                  (S32)(((U32)(low - rssi) *
                        (U32)(RSSI_DBM_S9_REFERENCE - RSSI_DBM_S1_REFERENCE) +
                         span / 2U) / span);

        return (S16)(dbm < -127 ? -127 : dbm);
    }
    delta = ((U32)rssi - low) *
            (U32)(RSSI_DBM_S9_REFERENCE - RSSI_DBM_S1_REFERENCE);
    return (S16)(RSSI_DBM_S1_REFERENCE +
                 (S16)((delta + span / 2U) / span));
}

static void ResetDisplayedSignalLevel(void)
{
    if (periodSqlLevel == 0xff)
    {
        return;
    }

    if (g_radioInform.dualRxFlag)
    {
        DisplayDualWatchResetMeter();
    }
    else
    {
        DisplaySingleWatchSignal(0);
    }
    periodSqlLevel = 0xff;
    periodSqlDbm = SIGNAL_DBM_INVALID;
}

extern void ResetSqlLevel(void)
{
    periodSqlLevel = 0xff;
    periodSqlDbm = SIGNAL_DBM_INVALID;
    periodSqlChannel = 0xff;
}

extern void CalculateSqlLevel(void)
{
    U16 rssi;
    U8 receiverChannel;
    U8 receiverBand;

    if (g_rfState != RF_RX ||
        (g_rfRxState != GET_CALL && g_rfRxState != WAIT_RXEND))
    {
        ResetDisplayedSignalLevel();
        return;
    }

    if (g_sysRunPara.rfRxFlag.rxReceiveOn != ON ||
        Rfic_GetSQLinkState() == FALSE)
    {
        ResetDisplayedSignalLevel();
        return;
    }

    if (g_radioInform.dualRxFlag >= MONITOR_MODE_TRI)
    {
        receiverChannel = dualStandby.monitorIndex;
    }
    else
    {
        receiverChannel = g_radioInform.dualRxFlag != MONITOR_MODE_SINGLE ?
                              g_ChannelVfoInfo.dualAB :
                              g_ChannelVfoInfo.switchAB;
    }
    Radio_SetBandFlagForFrequency(g_CurrentVfo->rx->frequency);
    receiverBand = g_ChannelVfoInfo.BandFlag;
    rssi = Rfic_GetSqlRssiVal();

    if (g_radioInform.dualRxFlag == MONITOR_MODE_SINGLE)
    {
        U8 signalLevel = RadioSignalLevel(rssi, receiverBand);
        S16 dbm = RadioSignalDbm(rssi, receiverBand);
        periodSqlChannel = 0xfe;

        if (periodSqlLevel != signalLevel || periodSqlDbm != dbm)
        {
            DisplaySingleWatchSignalDbm(signalLevel, dbm);
            periodSqlLevel = signalLevel;
            periodSqlDbm = dbm;
        }
        return;
    }

    {
        U8 signalLevel;
        if (periodSqlChannel != receiverChannel)
        {
            periodSqlChannel = receiverChannel;
            periodSqlLevel = 0xff;
            DisplayDualWatchResetMeter();
        }
        signalLevel = RadioSignalLevel(rssi, receiverBand);
        {
            S16 dbm = RadioSignalDbm(rssi, receiverBand);
            if (periodSqlLevel != signalLevel || periodSqlDbm != dbm)
            {
                DisplayDualWatchSignalDbm(signalLevel, dbm);
                periodSqlLevel = signalLevel;
                periodSqlDbm = dbm;
            }
        }
    }
}

extern void RF_RxEnd(void)
{
    LedRxSwitch(LED_OFF);

    Rfic_SetAfout(OFF);
    SpeakerSwitch(OFF);

    g_rfRxState = RX_READY;
    g_sysRunPara.rfRxFlag.rxReceived = OFF;
    g_sysRunPara.rfRxFlag.rxReceiveOn = OFF;
    ResetSqlLevel();
    DisplayDualWatchResetMeter();
    g_sysRunPara.rfTxFlag.voxDetDly = 10;

    if (DtmfGetMatchStatue() == 0)
    {
        DualStandbyWorkOFF();
    }

    if (g_sysRunPara.sysRunMode == MODE_SCAN_QT)
    {
        return;
    }
    ResetTimeKeyLockAndPowerSave();

    DisplayHomePage();
}

extern Boolean Rfic_CheckCtsState(void)
{
    static U8 ctsCnt = 0;

    if (g_CurrentVfo->rx->dcsCtsType == SUBAUDIO_NONE && g_CurrentVfo->fhssFlag == 0)
    {
        return TRUE;
    }

    if (Rfic_SubaudioDetect() == 0)
    {
        ctsCnt = 0;
        return FALSE;
    }

    ctsCnt++;
    if (ctsCnt > 2)
    {
        ctsCnt = 0;
        return TRUE;
    }

    return FALSE;
}

extern void RF_RxTask(void)
{
    static U8 ctcsDetFlag, tailDetFlag;

    if (g_sysRunPara.sysRunMode == MODE_MENU)
    {
        Rfic_RxTxOnOffSetup(RFIC_IDLE);
        RF_PowerSet(g_ChannelVfoInfo.BandFlag, PWR_OFF);
        Rfic_SetAfout(OFF);
        LedRxSwitch(LED_OFF);
        g_sysRunPara.rfRxFlag.rxReceived = OFF;
        g_sysRunPara.rfRxFlag.rxReceiveOn = OFF;
        g_rfRxState = RX_READY;
        return;
    }

    if (g_sysRunPara.sysRunMode == MODE_SPECTRUM)
    {
        return;
    }

    /* Tone Scan owns the RF setup (Rfic_ScanQT_Enable). Re-running
       Rfic_ConfigRxMode() from RX_READY would program the channel's own
       tone over the scan mode and stop detection, so leave the RF alone
       while the scan is active. */
    if (g_sysRunPara.sysRunMode == MODE_SCAN_QT)
    {
        return;
    }

    if (Audio_CheckBusy() || alarmDat.alarmStates)
    {
        return;
    }

    switch (g_rfRxState)
    {
    case RX_READY:
        Rfic_ConfigRxMode();
        if (g_sysRunPara.moniFlag)
        {
            LedRxSwitch(LED_ON);
            Rfic_TxSingleTone_Off();
            Rfic_SetAfout(ON);
            SpeakerSwitch(ON);
            g_rfRxState = RX_MONI;
            break;
        }
        else
        {
            if (dualStandby.dualOnFlag == OFF && (g_sysRunPara.sysRunMode == MODE_MAIN))
            {
                DualStandbyWorkON();
            }
            ResetDualRxTime();
            g_sysRunPara.rfRxFlag.rxReceived = OFF;
            g_sysRunPara.rfRxFlag.rxReceiveOn = OFF;
            g_sysRunPara.rfRxFlag.relayTailDetTime = 0;
            sqCnt = 0;
            g_rfRxState = GET_CALL;
        }
    case GET_CALL:
        if (Rfic_GetSQLinkState() == TRUE)
        {
            sqCnt++;
            if (sqCnt < 3)
            {
                return;
            }
            ResetTimeKeyLockAndPowerSave();
            ResetDualRxTime();
            g_sysRunPara.rfRxFlag.rxReceived = ON;
            LedRxSwitch(LED_ON);

            {
                /* Tone scan puts the sub-audio block into detection mode, so the
                   decoded tone no longer matches the programmed one. Gating on it
                   would keep the receiver muted for the whole scan. */
                if (g_sysRunPara.sysRunMode != MODE_SCAN_QT &&
                    Rfic_CheckCtsState() == FALSE)
                {
                    return;
                }
                if (g_CurrentVfo->spMute == 1)
                {
                    if (dtmfInfo.matchTime[g_ChannelVfoInfo.dualAB] == 0)
                    {
                        if (dtmfInfo.callType == CALLTYPE_NONE)
                        {
                            return;
                        }

                        DtmfRstMatchTimer(1);
                    }
                }
            }

            sqCnt = 0;

            if (g_sysRunPara.sysRunMode == MODE_MAIN)
            {
                DisplayRxMode();
            }
            LCD_BackLightSetOn();
            Rfic_SetAfout(ON);
            SpeakerSwitch(ON);
            g_sysRunPara.rfRxFlag.relayTailDetTime = 20;

            g_sysRunPara.rfRxFlag.rxReceiveOn = ON;
            g_sysRunPara.rfRxFlag.rxReceived = ON;
            periodSqlLevel = 0xff;
            ctcsDetFlag = 0;
            tailDetFlag = 0;
            g_rfRxState = WAIT_RXEND;
            DisplayMonitorRxIndicator();
            CalculateSqlLevel();
        }
        else
        {
            sqCnt = 0;
            if (g_sysRunPara.rfRxFlag.rxReceived == ON)
            {
                g_sysRunPara.rfRxFlag.rxReceived = OFF;
                LedRxSwitch(LED_OFF);
            }

            if (g_sysRunPara.sysRunMode == MODE_SCAN || g_sysRunPara.sysRunMode == MODE_SCAN_QT)
            {
                return;
            }
            PowerSaveTask();
            DualStandbyTask();
        }
        break;

    case WAIT_RXEND:
        if (Rfic_GetSQLinkState() == FALSE)
        {
            if (sqCnt > 0)
            {
                sqCnt--;
                return;
            }
            if (g_sysRunPara.rfTxFlag.relayTailSetTime == 0)
            {
                RF_RxEnd();
            }
            ResetTimeKeyLockAndPowerSave();
        }
        else
        {
            sqCnt = 1;
            DtmfRstMatchTimer(0);

            if (g_CurrentVfo->rx->dcsCtsType &&
                g_sysRunPara.sysRunMode != MODE_SCAN_QT)
            {
                if (Rfic_GetTail())
                { // 
                    ctcsDetFlag = 1;
                    if (tailDetFlag == 0)
                    {
                        g_sysRunPara.rfRxFlag.relayTailDetTime = 10;
                        tailDetFlag = 1;
                        if (g_sysRunPara.rfTxFlag.relayTailSetTime == 0)
                        {
                            SpeakerSwitch(OFF);
                        }
                        return;
                    }
                }
                else
                {
                    if (Rfic_CheckCtsState() == TRUE && dtmfInfo.matchTime[g_ChannelVfoInfo.dualAB] == 0)
                    {
                        if (g_sysRunPara.rfRxFlag.relayTailDetTime == 0 && ctcsDetFlag == 0)
                        { // 

                            ctcsDetFlag = 1;
                            // 
                            g_sysRunPara.rfRxFlag.relayTailDetTime = 8;
                            if (g_sysRunPara.rfTxFlag.relayTailSetTime == 0)
                            {
                                SpeakerSwitch(OFF);
                            }
                        }
                    }
                    else
                    {
                        ctcsDetFlag = 0;
                        // 
                        g_sysRunPara.rfRxFlag.relayTailDetTime = 20;
                    }
                }
            }
            else
            {
                if (Rfic_GetTail())
                {
                    ctcsDetFlag = 1;
                    if (tailDetFlag == 0)
                    {
                        tailDetFlag = 1;
                        g_sysRunPara.rfRxFlag.relayTailDetTime = 8;
                        if (g_sysRunPara.rfTxFlag.relayTailSetTime == 0)
                        {
                            SpeakerSwitch(OFF);
                        }
                        return;
                    }
                }

                if (ctcsDetFlag != 1)
                {
                    SpeakerSwitch(ON);
                }

                if ((g_sysRunPara.rfRxFlag.relayTailDetTime == 0) && (ctcsDetFlag == 1))
                {
                    RF_RxEnd();
                }
            }
        }
        break;

    case RX_MONI:
        break;

    default:
        break;
    }
}

extern void RF_Task(void)
{
    switch (g_rfState)
    {
    case RF_TX:
        RF_TxTask();
        break;
    case RF_RX:
        RF_RxTask();
        break;
    case RF_NONE:
    default:
        break;
    }
}
