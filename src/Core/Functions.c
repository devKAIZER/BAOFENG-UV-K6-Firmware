#include "includes.h"

const U8 VOX_TH[11]={127,   52,   62,   72,   84,   95,   106,  117,  125,   132,   140};
#define VOX_OFF_DIFF    8

extern void ResetInputBuf(void)
{
    memset((U8 *)&g_inputbuf.time,0x00,sizeof(STR_INPUTBOX));
    inputTypeBack = 0xFF;
}

extern void ExitAllFunction(U8 flag)
{
    ResetInputBuf(); 

    ExitSearchFreqMode(1); 
    ExitWeatherMode();
    ExitStopWatchMode();

    if(g_sysRunPara.sysRunMode == MODE_FM)
    {
        FmEnterSleepMode();
        if(flag)
        {
            FMSwitchExit();
        }
    }

    if(g_sysRunPara.sysRunMode == MODE_MENU)
    {
        Menu_ExitMode();
        return;
    }

    /*if(g_sysRunPara.sysRunMode != MODE_MAIN)
 {
 DisplayHomePage();
 }*/
}

extern void CheckAutoKeyLockTask(void)
{
    if(g_radioInform.keyAutoLock)
    {//
        if(g_sysRunPara.sysRunMode == MODE_MENU || g_sysRunPara.sysRunMode == MODE_SEARCH || g_sysRunPara.sysRunMode == MODE_STOPWATCH)
        {
            //
            return;
        }

        if(g_sysRunPara.keyAutoTime && (g_rfRxState != WAIT_RXEND) && g_rfState == RF_RX && (g_rfRxState != RX_MONI))
        {
            g_sysRunPara.keyAutoTime--;
            if(g_sysRunPara.keyAutoTime == 0)
            {
                if(g_radioInform.keyLock == 0)
                {
                    g_radioInform.keyLock = 1;
                    DisplayUpdateLockFlag(1);
                    Audio_PlayVoice(vo_keylock);
				}
            }
        }
    }
}

extern void KeyLockFunSwitch(void)
{
    if(g_radioInform.keyLock)
    {
        g_radioInform.keyLock = 0;
        Audio_PlayVoice(vo_unlock);
    }
    else
    {
        g_radioInform.keyLock = 1;
        Audio_PlayVoice(vo_keylock);
    }

    DisplayUpdateLockFlag(1);
}

extern void DualModeFastSwitch(void)
{
    U8 previousMode;

    ResetInputBuf();
    DualStandbyWorkOFF();

    previousMode = g_radioInform.dualRxFlag;
    g_radioInform.dualRxFlag =
        (U8)((g_radioInform.dualRxFlag + 1U) % MONITOR_MODE_COUNT);
    DualStandbyMonitorModeChanged(previousMode);
    Flash_SaveRadioImfosData();

    DisplayHomePage();

    BeepOut(BEEP_FMSW1);
}

extern void ChDisModeFastSwitch(void)
{
     ResetInputBuf();
     DualStandbyWorkOFF();

     if(g_ChannelVfoInfo.chVfoInfo[g_ChannelVfoInfo.switchAB].chVfoMode == VFO_MODE)
     {
         BeepOut(BEEP_NULL);
     }
     else
     {
         if(g_ChannelVfoInfo.switchAB == 0)
         {
             g_radioInform.channleDisA = (g_radioInform.channleDisA+1)%3;  
         }
         else
         {
             g_radioInform.channleDisB = (g_radioInform.channleDisB+1)%3;    
         }
         BeepOut(BEEP_FMSW1);
         DisplayRadioHome();
    }
}

extern void VoxSwitchOnOff(void)
{
    if(g_radioInform.voxSwitch == 0)
    {
        g_radioInform.voxSwitch = 1;
    }
    else
    {
        g_radioInform.voxSwitch = 0;
    }
    //
    DisplayStateBar();
    BeepOut(BEEP_FMSW1);
}

extern void VoxCheckTask(void)
{
    U8 voxData,voxLevel;
    //String disbuf[16]={0};

    if(g_radioInform.voxSwitch == 0)
    {//
        return;
    }  

    if(g_rfRxState == WAIT_RXEND || (g_rfState == RF_RX && g_sysRunPara.rfRxFlag.rxReceived == ON))
    {//
        g_sysRunPara.rfTxFlag.voxDetDly = 15;//1.5S
        return;
    }

    if(Audio_CheckBusy() || alarmDat.alarmStates || g_sysRunPara.sysRunMode >= MODE_MENU )
    {
        g_sysRunPara.rfTxFlag.voxDetDly = 15;//1.5S
        return;
    }

    if(g_sysRunPara.rfTxFlag.voxDetDly)
    {//
        return;
    }
    voxData = UserADC_GetValOfVox();
    voxLevel = VOX_TH[g_radioInform.voxLevel+1];

    if(g_rfState == RF_TX)
    {//1.2mv
        voxLevel -= VOX_OFF_DIFF;
    }
    if(voxData > voxLevel)
    {	    
        g_sysRunPara.rfTxFlag.voxWorkDly = 5 + g_radioInform.voxDelay;   //0.5S2S

        if(g_rfState == RF_RX)
        {
            Radio_EnterTxMode();
            if(g_rfState != RF_TX)
            {//
                g_sysRunPara.rfTxFlag.voxDetDly = 12; 
                g_sysRunPara.rfTxFlag.voxWorkDly = 0;
            }
        }
    }
}

extern U8 Radio_TxPowerSanitize(U8 value)
{
    /* Stored encoding: 0 = High, 1 = Low, 2 = Mid. Anything else is
       treated as High, the existing default. */
    return (value <= 2) ? value : 0;
}

extern char Radio_TxPowerChar(U8 value)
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

/* Cycle order is L -> M -> H -> L, independent of the stored value. */
extern U8 Radio_TxPowerNext(U8 current)
{
    switch (Radio_TxPowerSanitize(current))
    {
    case 1:                         /* Low  -> Mid  */
        return 2;
    case 2:                         /* Mid  -> High */
        return 0;
    default:                        /* High -> Low  */
        return 1;
    }
}

extern void Radio_TxPowerSWitch(void)
{
    ResetInputBuf();
    DualStandbyWorkOFF();

    g_ChannelVfoInfo.chVfoInfo[g_ChannelVfoInfo.switchAB].txPower =
        Radio_TxPowerNext(g_ChannelVfoInfo.chVfoInfo[g_ChannelVfoInfo.switchAB].txPower);

    if(g_ChannelVfoInfo.chVfoInfo[g_ChannelVfoInfo.switchAB].chVfoMode == VFO_MODE)
    {
        U8 tempPower;

        tempPower = g_ChannelVfoInfo.vfoInfo[g_ChannelVfoInfo.switchAB].txPower&0x0f;
        tempPower = Radio_TxPowerNext(tempPower);
        g_ChannelVfoInfo.vfoInfo[g_ChannelVfoInfo.switchAB].txPower = (g_ChannelVfoInfo.vfoInfo[g_ChannelVfoInfo.switchAB].txPower & 0xF0) | tempPower;
    }
    DisplayRadioHome();
    DisplayStateBar();
}

extern void Radio_TxKeyTone(U8 event, U8 para)
{
    if(alarmDat.alarmStates)
    {
        return;
    }

    if(g_sysRunPara.dtmfToneFlag == 1 && (para == KEYSTATE_RELEASE))
    {//
        Rfic_SetDtmfFreq(0,0);
        Rfic_ExitDTMFMode();
        Rfic_TxSingleTone_Off();
        SpeakerSwitch(OFF);
        g_sysRunPara.dtmfToneFlag = 0;
        g_keyScan.longPress = KEY_CLICKED;
        g_keyScan.keyEvent = KEYID_NONE;
    }
    else
    {
        if(para == KEYSTATE_RELEASE)
        {
           return;
        }
        if(g_sysRunPara.dtmfToneFlag == 1)
        {
            return;
        }

        switch(event)
        {
            case KEYID_0:
               DtmfSendKeypadCode(0);
               break;
            case KEYID_1:
               DtmfSendKeypadCode(1);
               break;   
            case KEYID_2:
               DtmfSendKeypadCode(2);
               break;    
            case KEYID_3:
               DtmfSendKeypadCode(3);
               break;   
            case KEYID_4:
               DtmfSendKeypadCode(4);
               break;
            case KEYID_5:
               DtmfSendKeypadCode(5);
               break;   
            case KEYID_6:
               DtmfSendKeypadCode(6);
               break;    
            case KEYID_7:
               DtmfSendKeypadCode(7);
               break;    
            case KEYID_8:
               DtmfSendKeypadCode(8);
               break;    
            case KEYID_9:
               DtmfSendKeypadCode(9);
               break;
            case KEYID_BAND:   
            case KEYID_MENU:
               DtmfSendKeypadCode(10);
               break;
            case KEYID_VM:   
            case KEYID_UP:
               DtmfSendKeypadCode(11);
               break;
            case KEYID_DOWN:
               DtmfSendKeypadCode(12);
               break;   
            case KEYID_EXIT:
               DtmfSendKeypadCode(13);
               break;    
            case KEYID_STAR:   
               DtmfSendKeypadCode(14);
               break; 
            case KEYID_WELL:
               DtmfSendKeypadCode(15);
               break; 
            case KEYID_SIDEKEY2:
               if(g_radioInform.rtone > 3)
                {//1750
                    g_radioInform.rtone = 3;
                }
                DtmfSendKeypadCode(g_radioInform.rtone+17);
               break;
            default:
               break;
        }  
    }
}
