#include "includes.h"

STR_SCAN g_scanInfo;

void ScanNextChannel(void)
{
    U8 monitorIndex;
    STR_CH_VFO_INFO *source;

    if (g_scanInfo.scanTime)
    {
        return;
    }

    Rfic_SetAfout(OFF);
    SpeakerSwitch(OFF);
    monitorIndex = Radio_GetOperationMonitorIndex();
    source = Radio_GetMonitorChannel(monitorIndex);
    if (source == NULL)
    {
        ScanOff();
        return;
    }

    if (g_scanInfo.direction == SCAN_UP)
    {
        if (source->chVfoMode == CHAN_MODE)
        {
            ChannelUp(1, 0);
            if (g_radioInform.dualRxFlag < MONITOR_MODE_TRI)
            {
                DisplayChannelNum(g_ChannelVfoInfo.currentChannelNum,
                                  g_ChannelVfoInfo.switchAB);
            }
        }
        else
        {
            VfoFreqUp(1);
        }
    }
    else
    {
        if (source->chVfoMode == CHAN_MODE)
        {
            ChannelDown(1, 0);
            if (g_radioInform.dualRxFlag < MONITOR_MODE_TRI)
            {
                DisplayChannelNum(g_ChannelVfoInfo.currentChannelNum,
                                  g_ChannelVfoInfo.switchAB);
            }
        }
        else
        {
            VfoFreqDown(1);
        }
    }

    ResetTimeKeyLockAndPowerSave();

    g_scanInfo.state = SCANNING;
    g_scanInfo.scanTime = 2;
}

extern void ScanStart(void)
{
    U8 monitorIndex = Radio_GetOperationMonitorIndex();
    STR_CH_VFO_INFO *source = Radio_GetMonitorChannel(monitorIndex);

    if (source == NULL)
    {
        BeepOut(BEEP_ERROR);
        return;
    }
    if (source->chVfoMode == CHAN_MODE)
    { // 
        if (g_ChannelVfoInfo.haveScan == 0)
        {
            BeepOut(BEEP_ERROR);
            return;
        }
    }
    DualStandbyWorkOFF();
    if (g_radioInform.dualRxFlag >= MONITOR_MODE_TRI)
    {
        source = Radio_GetMonitorChannel(monitorIndex);
        if (source == NULL)
        {
            BeepOut(BEEP_ERROR);
            return;
        }
        g_CurrentVfo = source;
        Radio_SetBandFlagForFrequency(source->rx->frequency);
    }
    LCD_BackLightSetOn();
    ResetInputBuf();
    g_sysRunPara.sysRunMode = MODE_SCAN;
    g_scanInfo.state = SCANNING;
    g_scanInfo.scanTime = 4;
    g_scanInfo.direction = SCAN_UP;

    DisplayRadioHome();

    VoiceBroadcastWithBeepLock(vo_scanbegin, BEEP_FMSW1);
    ScanNextChannel();
}

extern void ScanOff(void)
{
    if (g_radioInform.dualRxFlag >= MONITOR_MODE_TRI)
    {
        VfoFreqSave();
        ChannelNumChangeRead(0, 1);
    }
    g_scanInfo.state = SCAN_IDLE;
    g_scanInfo.scanTime = 0;
    g_sysRunPara.sysRunMode = MODE_MAIN;
    if (g_radioInform.dualRxFlag >= MONITOR_MODE_TRI)
    {
        DualChannelSwitch2Main();
    }
    g_rfRxState = RX_READY;

    DisplayRadioHome();
    VoiceBroadcastWithBeepLock(vo_scanstop, BEEP_FASTSW);
}

extern void ScanTask(void)
{
    static U8 sqCnt = 0;

    if (g_sysRunPara.sysRunMode != MODE_SCAN)
    { // 
        return;
    }

    switch (g_scanInfo.state)
    {
    case SCANNING:
        if (Rfic_GetSQLinkState() == TRUE)
        {
            if (sqCnt < 3)
            {
                sqCnt++;
                return;
            }

            // Signal confirmed - wake backlight
            LCD_BackLightSetOn();

            switch (g_radioInform.scanMode)
            {
            case TIME_MODE:
                g_scanInfo.state = WAIT_TIME;
                g_scanInfo.scanTime = SCAN_LOST_TIME;
                break;

            case FREQ_MODE:
                g_scanInfo.state = WAIT_LOST;
                g_scanInfo.scanTime = SCAN_LOST_TIME;
                break;

            case FINE_MODE:
                g_scanInfo.state = SCAN_STOP;
                g_scanInfo.scanTime = SCAN_FIND_TIME;
                break;

            default:
                break;
            }

            return;
        }

        ScanNextChannel();
        sqCnt = 0;

        break;
    case WAIT_TIME:
        if (g_radioInform.scanMode == FREQ_MODE)
        {
            if (Rfic_GetSQLinkState() == TRUE)
            {
                g_scanInfo.scanTime = 50;
            }
        }
        // 
        ScanNextChannel();
        sqCnt = 0;

        break;
    case WAIT_LOST:
        if (Rfic_GetSQLinkState() == FALSE)
        {
            if (g_scanInfo.scanTime == 0)
            {
                g_scanInfo.state = WAIT_RECALL;
            }
        }
        else
        {
            g_scanInfo.scanTime = SCAN_LOST_TIME;
        }
        break;
    case WAIT_RECALL:
        // 
        ScanNextChannel();
        sqCnt = 0;

        break;
    case SCAN_STOP:
        if (g_radioInform.dualRxFlag >= MONITOR_MODE_TRI)
        {
            VfoFreqSave();
        }
        g_scanInfo.state = SCAN_IDLE;
        g_scanInfo.scanTime = 0;
        g_sysRunPara.sysRunMode = MODE_MAIN;
        if (g_radioInform.dualRxFlag >= MONITOR_MODE_TRI)
        {
            DualChannelSwitch2Main();
        }
        g_rfRxState = RX_READY;
        ChannelNumChangeRead(0, 1);
        sqCnt = 0;

        DisplayRadioHome();
        break;
    default:
        break;
    }
}

extern void KeyProcess_Scan(U8 keyEvent)
{
    switch (keyEvent)
    {
    case KEYID_UP:
        g_scanInfo.direction = SCAN_UP;
        BeepOut(BEEP_FMUP);
        g_scanInfo.scanTime = 0;
        ScanNextChannel();
        DisplayResetRxFlag();
        break;
    case KEYID_DOWN:
        g_scanInfo.direction = SCAN_DOWN;
        BeepOut(BEEP_FMDOWN);
        g_scanInfo.scanTime = 0;
        ScanNextChannel();
        DisplayResetRxFlag();
        break;

    case KEYID_EXIT:
    case KEYID_SCAN:
        ScanOff();
        break;

    case KEYID_SIDEKEY1:
    case KEYID_SIDEKEY2:
    case KEYID_SIDEKEYL1:
        keyEvent = Sidekey_GetRemapEvent(keyEvent);
        if (keyEvent != KEYID_SCAN && keyEvent != KEYID_LIGHT)
        {
            keyEvent = KEYID_NONE;
        }
        SideKey_Process(keyEvent);
        break;

    default:
        BeepOut(BEEP_NULL);
        break;
    }
}
