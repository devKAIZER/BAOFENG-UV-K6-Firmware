#include "includes.h"

STR_DUAL dualStandby;

static U8 DualStandbyChannelCount(void)
{
    if (g_radioInform.dualRxFlag == MONITOR_MODE_TRI)
    {
        return 3;
    }
    if (g_radioInform.dualRxFlag >= MONITOR_MODE_QUAD)
    {
        return 4;
    }
    return 2;
}

extern U8 DualStandbyGetPriorityTxIndex(void)
{
    U8 count = DualStandbyChannelCount();

    if (dualStandby.priorityTxIndex >= count ||
        !Radio_MonitorChannelAvailable(dualStandby.priorityTxIndex))
    {
        dualStandby.priorityTxIndex = g_ChannelVfoInfo.switchAB & 0x01U;
    }

    return dualStandby.priorityTxIndex;
}

extern void DualStandbyMonitorModeChanged(U8 previousMode)
{
    if (g_radioInform.dualRxFlag >= MONITOR_MODE_TRI &&
        (previousMode < MONITOR_MODE_TRI ||
         dualStandby.priorityTxIndex >= DualStandbyChannelCount() ||
         !Radio_MonitorChannelAvailable(dualStandby.priorityTxIndex)))
    {
        dualStandby.priorityTxIndex = g_ChannelVfoInfo.switchAB & 0x01U;
    }
}

static U8 DualStandbyNextAvailable(U8 current, U8 count)
{
    U8 i;
    U8 candidate;

    candidate = current;
    for (i = 0; i < count; i++)
    {
        candidate = (U8)((candidate + 1U) % count);
        if (Radio_MonitorChannelAvailable(candidate))
        {
            return candidate;
        }
    }
    return current;
}

static void DualStandbySelectChannel(U8 monitorIndex)
{
    STR_CH_VFO_INFO *channel;

    channel = Radio_GetMonitorChannel(monitorIndex);
    if (channel == NULL)
    {
        return;
    }

    dualStandby.monitorIndex = monitorIndex;
    dualStandby.dualRxFlag = (monitorIndex == g_ChannelVfoInfo.switchAB) ? OFF : ON;
    g_ChannelVfoInfo.dualAB = monitorIndex & 0x01U;
    g_CurrentVfo = channel;
    Radio_SetBandFlagForFrequency(g_CurrentVfo->rx->frequency);
    ResetSqlLevel();
    DisplayDualWatchResetMeter();
}

extern void DualChannelSwitch2Main(void)
{
    g_CurrentVfo = &g_ChannelVfoInfo.chVfoInfo[g_ChannelVfoInfo.switchAB];
    g_ChannelVfoInfo.dualAB = g_ChannelVfoInfo.switchAB;
    dualStandby.dualRxFlag = OFF;
    dualStandby.monitorIndex = g_ChannelVfoInfo.switchAB;
}

extern void DualStandbyWorkON(void)
{
    if ((g_radioInform.dualRxFlag != MONITOR_MODE_SINGLE) &&
        (alarmDat.alarmStates == 0))
    {
        dualStandby.dualOnFlag = ON;
        dualStandby.UpdateFalg = OFF;
        if (g_radioInform.dualRxFlag >= MONITOR_MODE_TRI)
        {
            DualStandbySelectChannel(g_ChannelVfoInfo.switchAB);
        }
    }
}

extern void DualStandbyWorkOFF(void)
{
    if (dualStandby.dualRxFlag == ON)
    {
        dualStandby.UpdateFalg = OFF;
    }
    // 
    DualChannelSwitch2Main();
    g_ChannelVfoInfo.currentChannelNum = g_ChannelVfoInfo.channelNum[g_ChannelVfoInfo.switchAB];

    // 
    dualStandby.dualOnFlag = OFF;
    g_rfRxState = RX_READY;
}

extern void DualStandbySelectPriorityTxChannel(void)
{
    STR_CH_VFO_INFO *channel;

    if (g_radioInform.dualRxFlag < MONITOR_MODE_TRI)
    {
        return;
    }

    channel = Radio_GetMonitorChannel(DualStandbyGetPriorityTxIndex());
    if (channel != NULL)
    {
        g_CurrentVfo = channel;
        Radio_SetBandFlagForFrequency(channel->tx->frequency);
    }
}

extern void ResetDualRxTime(void)
{
    dualStandby.dualRxTime = 100;
}

extern void DualStandbyTask(void)
{
    if (dualStandby.dualOnFlag == OFF || dualStandby.dualRxTime)
    {
        return;
    }
    if (DtmfGetMatchStatue())
    {
        return;
    }
    /* While the receiver sleeps (SAVE), do not consume the 100 ms dwell
       and do not switch channels: the wake in PowerSaveTask restores
       RX on the currently monitored channel and resets the squelch
       filter, and the switch happens on the next awake tick with a
       full dwell. The old "return after dualRxTime=100" meant the
       dwell could expire entirely asleep and a channel could be
       skipped as if it had been checked. */
    if (CheckPowerBusy() == ON)
    {
        return;
    }

    dualStandby.dualRxTime = 100;

    if (g_rfRxState != GET_CALL)
    { // Wait Rx Mode
        return;
    }
    if (g_radioInform.dualRxFlag == MONITOR_MODE_DUAL)
    {
        if (dualStandby.dualRxFlag == ON)
        {
            dualStandby.dualRxFlag = OFF;
            g_ChannelVfoInfo.dualAB = g_ChannelVfoInfo.switchAB;
        }
        else
        {
            dualStandby.dualRxFlag = ON;
            g_ChannelVfoInfo.dualAB = (g_ChannelVfoInfo.switchAB + 1U) & 1U;
        }
        dualStandby.monitorIndex = g_ChannelVfoInfo.dualAB;
        g_CurrentVfo = Radio_GetMonitorChannel(dualStandby.monitorIndex);
    }
    else
    {
        U8 count = DualStandbyChannelCount();
        U8 next = DualStandbyNextAvailable(dualStandby.monitorIndex, count);
        DualStandbySelectChannel(next);
    }
    ResetSqlLevel();
    if (g_radioInform.dualRxFlag == MONITOR_MODE_DUAL)
    {
        DisplayDualWatchRxIndicator();
        DisplayDualWatchResetMeter();
    }
    g_rfRxState = RX_READY;
}

extern Boolean DualStandbyNextPriorityTxChannel(void)
{
    U8 count;
    U8 next;

    if (g_radioInform.dualRxFlag < MONITOR_MODE_TRI ||
        g_sysRunPara.sysRunMode != MODE_MAIN)
    {
        return FALSE;
    }

    count = DualStandbyChannelCount();
    next = DualStandbyNextAvailable(DualStandbyGetPriorityTxIndex(), count);
    dualStandby.priorityTxIndex = next;
    DisplayStateBar();
    DisplayMonitorPriorityIndicator();
    return TRUE;
}
