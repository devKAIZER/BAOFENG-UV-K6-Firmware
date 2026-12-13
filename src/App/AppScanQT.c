#include "includes.h"

STR_REMOTESCANQT g_ScanQTInfo;

extern void EnterRemoteScanQTMode(void)
{
    STR_CH_VFO_INFO *source;

    /* Resolve the selected entry (A/B/C/D) before DualStandbyWorkOFF()
       resets g_CurrentVfo to the A/B work channel. Called from the menu,
       so the menu context holds the selected entry; outside the menu,
       fall back to the operation entry. */
    if (g_sysRunPara.sysRunMode == MODE_MENU)
    {
        g_ScanQTInfo.monitorIndex = Radio_MenuContextIndex();
        source = Radio_MenuContextGet();
    }
    else
    {
        g_ScanQTInfo.monitorIndex = Radio_GetOperationMonitorIndex();
        source = Radio_GetMonitorChannel(g_ScanQTInfo.monitorIndex);
        if (source == NULL)
        {
            source = &g_ChannelVfoInfo.chVfoInfo[g_ChannelVfoInfo.switchAB];
        }
    }
    g_ScanQTInfo.context = source;

    DualStandbyWorkOFF();

    if (g_sysRunPara.sysRunMode == MODE_MENU)
    {
        Menu_ExitMode();
    }
    ResetInputBuf();

    /* Menu_ExitMode() refreshes the C/D entries from flash, so re-resolve
       the pointer (same index) and tune the receiver to it, like
       ScanStart() does. */
    source = Radio_GetMonitorChannel(g_ScanQTInfo.monitorIndex);
    if (source == NULL)
    {
        source = g_ScanQTInfo.context;
    }
    g_ScanQTInfo.context = source;
    g_CurrentVfo = source;
    Radio_SetBandFlagForFrequency(source->rx->frequency);
    RxReset();

    g_sysRunPara.sysRunMode = MODE_SCAN_QT;
    g_ScanQTInfo.timeOut = 30;
    g_ScanQTInfo.state = SCANQT_STEPUP;
    g_ScanQTInfo.dcsCtsType = 0;
    g_ScanQTInfo.dcsCtsDat = 0;
    g_ScanQTInfo.dcsIndex = 0;
    g_ScanQTInfo.isStandarDCS = 0;
    g_ScanQTInfo.dcsInverted = 0;

    QTScanDisplayHome();
}

extern void ExitRemoteScanQTMode(void)
{
    Rfic_ScanQT_Disable();
    g_sysRunPara.sysRunMode = MODE_MAIN;
    ResetInputBuf();
    DualStandbyWorkOFF();

    if (g_ScanQTInfo.context != NULL)
    {
        /* Return tuning to the entry the scan ran on; DualStandbyWorkOFF()
           above reset it to the A/B work channel. */
        STR_CH_VFO_INFO *source = Radio_GetMonitorChannel(g_ScanQTInfo.monitorIndex);
        if (source != NULL)
        {
            g_CurrentVfo = source;
            Radio_SetBandFlagForFrequency(source->rx->frequency);
            RxReset();
        }
    }

    DisplayRadioHome();
}

extern void TaskRemoteScanQT(void)
{
    static U8 sqCnt = 0;

    if (g_sysRunPara.sysRunMode != MODE_SCAN_QT)
    {
        return;
    }

    switch (g_ScanQTInfo.state)
    {
    case SCANQT_OFF:
        break;

    case SCANQT_STEPUP:
        if (Rfic_GetSQLinkState() == FALSE)
        {
            sqCnt = 0;
            break;
        }
        else
        {
            if (sqCnt < 5)
            {
                sqCnt++;
                break;
            }
        }

        Rfic_ScanQT_Enable(g_ScanQTInfo.dcsInverted);
        QTScanDisplayStatus(1);
        sqCnt = 0;
        g_ScanQTInfo.state = SCANQT_WAIT;
        break;

    case SCANQT_WAIT:
        if (Rfic_GetSQLinkState() == FALSE)
        {
            if (sqCnt < 5)
            {
                sqCnt++;
                break;
            }
            else
            {
                QTScanDisplayStatus(0);
                g_ScanQTInfo.state = SCANQT_STEPUP;
                break;
            }
        }
        else
        {
            sqCnt = 0;
        }

        if (g_ScanQTInfo.timeOut != 0)
        {
            g_ScanQTInfo.timeOut--;
        }
        else
        {
            g_ScanQTInfo.dcsInverted = !g_ScanQTInfo.dcsInverted;
            g_ScanQTInfo.timeOut = 30;
            g_ScanQTInfo.state = SCANQT_STEPUP;
            break;
        }

        g_ScanQTInfo.dcsCtsDat = Rfic_GetCtsDcsData();
        if (g_ScanQTInfo.dcsCtsDat != 0)
        {
            g_ScanQTInfo.dcsCtsType = Rfic_GetSCtsDcsType();
            if (g_ScanQTInfo.dcsCtsType > SUBAUDIO_CTS &&
                g_ScanQTInfo.dcsInverted)
            {
                g_ScanQTInfo.dcsCtsType = SUBAUDIO_DCS_I;
            }
            if (g_ScanQTInfo.dcsCtsType == SUBAUDIO_CTS)
            {
                g_ScanQTInfo.dcsCtsDat = g_ScanQTInfo.dcsCtsDat * 10 * 10000 / 206489;
                if (g_ScanQTInfo.dcsCtsDat > 600)
                {
                    g_ScanQTInfo.dcsCtsDat =
                        CheckIsStandardCTCSS(g_ScanQTInfo.dcsCtsDat);
                    if (g_ScanQTInfo.dcsCtsDat != 0)
                    {
                        LCD_BackLightSetOn();
                        ResetTimeKeyLockAndPowerSave();
                        QTScanDisplay(SUBAUDIO_CTS,
                                      g_ScanQTInfo.dcsCtsDat, 0);
                    }
                    else
                    {
                        g_ScanQTInfo.dcsCtsType = SUBAUDIO_NONE;
                    }
                }
                else
                {
                    QTScanDisplay(SUBAUDIO_NONE, 0, 0);
                    g_ScanQTInfo.dcsCtsType = SUBAUDIO_NONE;
                }
            }
            else
            {
                U32 tempDCS;

                tempDCS = CheckIsStandardDCS(g_ScanQTInfo.dcsCtsDat);
                if (tempDCS != 0)
                {
                    g_ScanQTInfo.dcsCtsDat = tempDCS;
                    g_ScanQTInfo.dcsIndex = searchFreqImofs.CtsResult;
                    if (g_ScanQTInfo.dcsCtsType == SUBAUDIO_DCS_I)
                    {
                        g_ScanQTInfo.dcsIndex += 105;
                    }
                    g_ScanQTInfo.isStandarDCS = 1;
                    LCD_BackLightSetOn();
                    ResetTimeKeyLockAndPowerSave();
                    QTScanDisplay(g_ScanQTInfo.dcsCtsType,
                                  g_ScanQTInfo.dcsCtsDat, 1);
                    g_ScanQTInfo.state = SCANQT_STOP;
                }
                else
                {
                    g_ScanQTInfo.dcsCtsType = SUBAUDIO_NONE;
                    g_ScanQTInfo.dcsCtsDat = 0;
                    g_ScanQTInfo.dcsIndex = 0;
                    g_ScanQTInfo.isStandarDCS = 0;
                    QTScanDisplay(SUBAUDIO_NONE, 0, 0);
                }
            }

            if (g_ScanQTInfo.dcsCtsType == SUBAUDIO_CTS ||
                g_ScanQTInfo.isStandarDCS == 1)
            {
                g_ScanQTInfo.state = SCANQT_STOP;
            }
        }

        break;

    case SCANQT_STOP:

        break;
    }
}

extern void SaveQTScanResult(void)
{
    STR_CH_VFO_INFO *context = g_ScanQTInfo.context;

    if (context == NULL)
    {
        return;
    }
    /* The C/D pointers are re-created by Radio_MonitorConfigRefresh();
       re-resolve by index so a refresh cannot stale the pointer. */
    {
        STR_CH_VFO_INFO *source = Radio_GetMonitorChannel(g_ScanQTInfo.monitorIndex);
        if (source != NULL)
        {
            context = source;
            g_ScanQTInfo.context = source;
        }
    }

    if (g_ScanQTInfo.dcsCtsType == SUBAUDIO_CTS)
    {
        context->freqRx.dcsCtsNum = (U16)g_ScanQTInfo.dcsCtsDat;
        context->freqRx.dcsCtsType = SUBAUDIO_CTS;
        context->fhssFlag = 0;
    }
    else if (g_ScanQTInfo.dcsCtsType > SUBAUDIO_CTS &&
             g_ScanQTInfo.isStandarDCS == 1 &&
             g_ScanQTInfo.dcsIndex < 211)
    {
        context->freqRx.dcsCtsNum = g_ScanQTInfo.dcsIndex;
        context->freqRx.dcsCtsType = GetCTSDCSType(g_ScanQTInfo.dcsIndex);
        context->fhssFlag = 0;
    }
    else
    {
        return;
    }

    /* Persists the channel record or the VFO record (and, for C/D VFO,
       g_monitorConfig frequency/step) of the entry the scan ran on. */
    Radio_MenuContextSave();
    g_CurrentVfo = context;
}

extern void KeyProcess_ScanQt(U8 keyEvent)
{
    switch (keyEvent)
    {
    case KEYID_MENU:
        if (g_ScanQTInfo.state == SCANQT_STOP)
        {
            SaveQTScanResult();
            ExitRemoteScanQTMode();
            BeepOut(BEEP_FASTSW);
        }
        else
        {
            BeepOut(BEEP_ERROR);
        }
        break;
    case KEYID_UP:
    case KEYID_DOWN:
        QTScanDisplayStatus(0);
        g_ScanQTInfo.state = SCANQT_STEPUP;
        break;

    case KEYID_EXIT:
        ExitRemoteScanQTMode();
        break;

    case KEYID_SIDEKEY1:
    case KEYID_SIDEKEY2:
    case KEYID_SIDEKEYL1:
        keyEvent = Sidekey_GetRemapEvent(keyEvent);
        if (keyEvent != KEYID_LIGHT)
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
