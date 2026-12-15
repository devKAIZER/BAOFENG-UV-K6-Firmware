#include "includes.h"

static U8 allPatternIdx = 0;
static U8 lastPatternIdx = 0xFF;
static U16 allPatternTimer = 0;
static U8 allPatternPause = 0;
static U8 allPatternAdvancePending = 0;

static U8 AlarmPatternSanitize(U8 pattern)
{
    return pattern < ALARM_PATTERN_COUNT ? pattern : ALARM_PAT_WAIL;
}

static U16 AlarmPatternCadence(U8 pattern)
{
    switch (pattern)
    {
        case 0: return 32;  // Wail
        case 1: return 5;   // Yelp
        case 2: return 100; // Hi-Lo
        case 3: return 1000; // Air Horn
        case 4: return 8;   // Whoop
        default: return 5;
    }
}

STR_ALARM alarmDat;

extern void CheckAlarmDelay(void)
{
    if (alarmDat.freqSwTime)
    {
        alarmDat.freqSwTime--;
    }
    if (alarmDat.alarmTime)
    {
        alarmDat.alarmTime--;
    }
    if (alarmDat.ledFlashTime)
    {
        alarmDat.ledFlashTime--;
    }

    if (AlarmPatternSanitize(g_radioInform.alarmPattern) == ALARM_PAT_ALL && alarmDat.alarmStates == ON)
    {
        if (allPatternPause > 0)
        {
            allPatternPause--;
            if (allPatternPause == 0)
            {
                allPatternAdvancePending = 1;
                allPatternTimer = 200;
            }
        }
        else if (allPatternTimer > 0)
        {
            allPatternTimer--;
            if (allPatternTimer == 0)
            {
                allPatternPause = 50;
                alarmDat.freqSwTime = 65535;
                alarmDat.ledFlashTime = 65535;
            }
        }
    }
}

void AlarmOut(ENUM_ONOFF flag)
{
    if (flag == ON)
    {
        alarmDat.alarmFreq = 150;
        Rfic_SetToneFreq(alarmDat.alarmFreq);
        if ((g_radioInform.alarmMode == ALARM_TONE || g_radioInform.alarmMode == ALARM_BOTH) && g_rfState == RF_TX)
        {
            Rfic_TxSingleTone_On(1);
        }
        else
        {
            Rfic_TxSingleTone_On(0);
        }
    }
    else
    {
        alarmDat.alarmFreq = 0;
        // 
        Rfic_TxSingleTone_Off();
    }
}

Boolean SetAlarmCode(void)
{
    if (alarmDat.alarmStates == ON)
    {
        if (g_radioInform.alarmMode == ALARM_CODE)
        {
            DtmfSendCodeOn(DTMF_ALARMCODE);
            g_rfTxState = ALARM_TXID;
        }
        else
        {
            AlarmOut(ON);
        }
        return TRUE;
    }
    return FALSE;
}

extern void AlarmTask(void)
{
    // 
    if (alarmDat.alarmStates == ON)
    {
        if (AlarmPatternSanitize(g_radioInform.alarmPattern) == ALARM_PAT_ALL && allPatternPause > 0)
        {
            SpeakerSwitch(OFF);
            LightSwitch(LED_OFF);
        }

        if (allPatternAdvancePending)
        {
            allPatternAdvancePending = 0;
            allPatternIdx = (allPatternIdx + 1) % ALARM_PAT_ALL;
            lastPatternIdx = 0xFF;
            alarmDat.freqSwTime = 0;
            alarmDat.ledFlashTime = 0;
            alarmDat.toneFlag = 1;
        }

        if (alarmDat.freqSwTime == 0 && !(AlarmPatternSanitize(g_radioInform.alarmPattern) == ALARM_PAT_ALL && allPatternPause > 0))
        {
            U8 pat = AlarmPatternSanitize(g_radioInform.alarmPattern);
            if (pat == ALARM_PAT_ALL) pat = allPatternIdx;

            if (pat != lastPatternIdx)
            {
                lastPatternIdx = pat;
                alarmDat.toneFlag = 1;
                alarmDat.alarmFreq = 150;
            }

            alarmDat.freqSwTime = AlarmPatternCadence(pat);

            switch (pat)
                {
                    case 0: // Wail
                        if (alarmDat.toneFlag)
                        {
                            alarmDat.alarmFreq += 30;
                            if (alarmDat.alarmFreq > 300) alarmDat.toneFlag = 0;
                        }
                        else
                        {
                            alarmDat.alarmFreq -= 30;
                            if (alarmDat.alarmFreq < 60) alarmDat.toneFlag = 1;
                        }
                        break;
                    case 1: // Yelp
                        if (alarmDat.toneFlag)
                        {
                            alarmDat.alarmFreq += 25;
                            if (alarmDat.alarmFreq > 250) alarmDat.toneFlag = 0;
                        }
                        else
                        {
                            alarmDat.alarmFreq -= 25;
                            if (alarmDat.alarmFreq < 150) alarmDat.toneFlag = 1;
                        }
                        break;
                    case 2: // Hi-Lo
                        if (alarmDat.toneFlag)
                        {
                            alarmDat.alarmFreq = 250;
                            alarmDat.toneFlag = 0;
                        }
                        else
                        {
                            alarmDat.alarmFreq = 150;
                            alarmDat.toneFlag = 1;
                        }
                        break;
                    case 3: // Air Horn
                        if (alarmDat.toneFlag)
                        {
                            alarmDat.alarmFreq = 600;
                            alarmDat.toneFlag = 0;
                        }
                        else
                        {
                            alarmDat.alarmFreq = 300;
                            alarmDat.toneFlag = 1;
                        }
                        break;
                    case 4: // Whoop
                        if (alarmDat.toneFlag)
                        {
                            alarmDat.alarmFreq += 20;
                            if (alarmDat.alarmFreq > 220) alarmDat.toneFlag = 0;
                        }
                        else
                        {
                            alarmDat.alarmFreq -= 20;
                            if (alarmDat.alarmFreq < 100) alarmDat.toneFlag = 1;
                        }
                        break;
                    default:
                        alarmDat.alarmFreq = 150;
                        break;
                }

            if (!(g_rfState == RF_TX && g_radioInform.alarmMode == ALARM_CODE))
            { // 
                if (alarmDat.ledFlashTime == 0)
                {
                    alarmDat.ledFlashTime = AlarmPatternCadence(pat);
                    LedTxSwitch(LED_FLASH);
                    LightSwitch(LED_FLASH);
                }
                Rfic_SetToneFreq(alarmDat.alarmFreq);

                if (g_rfState == RF_TX && (g_radioInform.alarmMode == ALARM_TONE || g_radioInform.alarmMode == ALARM_BOTH))
                {
                    Rfic_TxSingleTone_On(1);
                }

                // 
                if ((g_radioInform.alarmMode == 0) || g_radioInform.alarmMode == ALARM_BOTH || g_radioInform.alarmLocal)
                {
                    SpeakerSwitch(ON);
                }
            }
        }

        // 
        if (g_radioInform.alarmMode)
        {
            if (alarmDat.alarmTime == 0)
            {
                if (g_rfState == RF_RX)
                {
                    Radio_EnterTxMode();
                    if (g_radioInform.alarmMode == ALARM_CODE)
                    {
                        AlarmOut(OFF);
                    }
                    ResetTimeKeyLockAndPowerSave();
                }
                else
                {
                    RF_TxRoger();
                    Rfic_SetPA(0);
                    Rfic_RxTxOnOffSetup(RFIC_IDLE);
                    RF_PowerSet(g_ChannelVfoInfo.BandFlag, PWR_OFF);
                    LedRxSwitch(LED_ON);
                    AlarmOut(ON);
                }
                alarmDat.alarmTime = 65535;
            }
        }
    }
}

extern void AlarmFuncSwitch(ENUM_ONOFF flag)
{
    DualStandbyWorkOFF();

    if (flag == ON)
    {
        /*AM*/
        if (g_ChannelVfoInfo.chVfoInfo[g_ChannelVfoInfo.switchAB].freqRx.frequency >= 10800000 && g_ChannelVfoInfo.chVfoInfo[g_ChannelVfoInfo.switchAB].freqRx.frequency < 13600000)
        {
            if (g_radioInform.alarmMode != ALARM_LOCAL)
            {
                BeepOut(BEEP_ERROR);
                return;
            }
        }

        ExitAllFunction(1);

        // 
        g_sysRunPara.rfTxFlag.totTime = 65535;

        allPatternIdx = 0;
        lastPatternIdx = 0xFF;
        allPatternTimer = 200;
        allPatternPause = 0;
        allPatternAdvancePending = 0;
        {
            U8 pat = AlarmPatternSanitize(g_radioInform.alarmPattern);
            if (pat == ALARM_PAT_ALL) pat = allPatternIdx;
            alarmDat.freqSwTime = AlarmPatternCadence(pat);
            alarmDat.ledFlashTime = AlarmPatternCadence(pat);
        }
        alarmDat.alarmTime = 65535;
        alarmDat.toneFlag = 1;
        Rfic_TxSingleTone_Off(); //    

        if (g_radioInform.alarmMode)
        {
            if (g_radioInform.alarmLocal == OFF)
            {
                SpeakerSwitch(OFF);
            }

            Radio_EnterTxMode();
            Rfic_RxTxOnOffSetup(RFIC_IDLE);
            if (g_radioInform.alarmMode != ALARM_CODE)
            {
                AlarmOut(ON);
            }
        }
        else
        {
            AlarmOut(ON);
        }

        if (g_radioInform.alarmMode != ALARM_CODE)
        {
            LedRxSwitch(LED_ON);
        }
        LedTxSwitch(LED_OFF);

        LightSwitch(LED_ON);
        alarmDat.alarmStates = ON;
    }
    else
    {
        alarmDat.freqSwTime = 0;
        alarmDat.ledFlashTime = 0;
        alarmDat.alarmTime = 0;

        LedRxSwitch(LED_OFF);
        LedTxSwitch(LED_OFF);
        LightSwitch(LED_OFF);

        AlarmOut(OFF);

        if (g_radioInform.alarmMode)
        {
            RF_TxEnd();
            DisplayRadioHome();
        }

        alarmDat.alarmStates = OFF;
        SpeakerSwitch(OFF);
    }
}