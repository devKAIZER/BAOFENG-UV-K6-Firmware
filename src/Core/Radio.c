#include "includes.h"

const U16 stepList[9] = {250,500,625,1000,1250,2000,2500,5000,10000};
//
const U8 MOD_LIST[10] = {0,25,50,75,100,0,25,50,75,25};

#define BAND_CONTROL_VERSION 0xA7
#define AIRBAND_MIN_FREQ     10800000UL
#define AIRBAND_MAX_FREQ     13600000UL

static STR_CH_VFO_INFO monitorVfoInfo[2];
static Boolean monitorAvailable[2];

extern U8 Radio_GetOperationMonitorIndex(void)
{
    if (g_radioInform.dualRxFlag >= MONITOR_MODE_TRI)
    {
        return DualStandbyGetPriorityTxIndex();
    }

    return g_ChannelVfoInfo.switchAB;
}

static Boolean Radio_GetVfoBandLimits(U8 band, U32 *minFreq, U32 *maxFreq)
{
    switch (band)
    {
    case VFO_BAND_200:
        *minFreq = bandRang.bandFreq.freqV2L;
        *maxFreq = bandRang.bandFreq.freqV2H;
        break;
    case VFO_BAND_350:
        *minFreq = bandRang.bandFreq.freq350ML;
        *maxFreq = bandRang.bandFreq.freq350MH;
        break;
    case VFO_BAND_UHF:
        *minFreq = bandRang.bandFreq.freqUL;
        *maxFreq = bandRang.bandFreq.freqUH;
        break;
    case VFO_BAND_VHF:
        *minFreq = bandRang.bandFreq.freqVL;
        *maxFreq = bandRang.bandFreq.freqVH;
        break;
    case VFO_BAND_AIRBAND:
        if (g_rfMoudel.amRxEn == 0)
        {
            return FALSE;
        }
        *minFreq = AIRBAND_MIN_FREQ;
        *maxFreq = AIRBAND_MAX_FREQ;
        break;
    default:
        return FALSE;
    }

    return (*minFreq < *maxFreq);
}

static U8 Radio_GetVfoBandForFrequency(U32 freq);

static Boolean Radio_GetVfoTuneLimits(Boolean isScan, U32 frequency,
                                      U32 *minFreq, U32 *maxFreq)
{
    U8 band;

    if (isScan)
    {
        band = g_radioInform.vfoScanBand;
    }
    else
    {
        band = Radio_GetVfoBandForFrequency(frequency);
    }

    return Radio_GetVfoBandLimits(band, minFreq, maxFreq);
}

static U8 Radio_GetVfoBandForFrequency(U32 freq)
{
    U32 tempFreq = freq / 10000UL;

    if ((tempFreq >= 1080UL) && (tempFreq < 1360UL) && (g_rfMoudel.amRxEn != 0))
    {
        return VFO_BAND_AIRBAND;
    }
    if ((tempFreq >= bandRang.bandFreq.vhf2L) && (tempFreq < bandRang.bandFreq.vhf2H))
    {
        return VFO_BAND_200;
    }
    if ((tempFreq >= bandRang.bandFreq.B350ML) && (tempFreq < bandRang.bandFreq.B350MH))
    {
        return VFO_BAND_350;
    }
    if ((tempFreq >= bandRang.bandFreq.uhfL) && (tempFreq < bandRang.bandFreq.uhfH))
    {
        return VFO_BAND_UHF;
    }

    return VFO_BAND_VHF;
}

void Radio_SetBandFlagForFrequency(U32 frequency)
{
    U8 band;

    band = Radio_GetVfoBandForFrequency(frequency);
    if (band == VFO_BAND_AIRBAND)
    {
        g_ChannelVfoInfo.BandFlag = FREQ_BAND_AM;
    }
    else if (band == VFO_BAND_200)
    {
        g_ChannelVfoInfo.BandFlag = FREQ_BAND_200M;
    }
    else if (band == VFO_BAND_350)
    {
        g_ChannelVfoInfo.BandFlag = FREQ_BAND_350M;
    }
    else if (band == VFO_BAND_UHF)
    {
        g_ChannelVfoInfo.BandFlag = FREQ_BAND_UHF;
    }
    else
    {
        g_ChannelVfoInfo.BandFlag = FREQ_BAND_VHF;
    }
}

void Radio_UpdateVfoBandFlag(void)
{
    if (g_ChannelVfoInfo.chVfoInfo[g_ChannelVfoInfo.switchAB].chVfoMode != VFO_MODE)
    {
        return;
    }

    Radio_SetBandFlagForFrequency(g_CurrentVfo->freqRx.frequency);
}

Boolean Radio_SetVfoScanBand(U8 band)
{
    U32 minFreq;
    U32 maxFreq;

    if (!Radio_GetVfoBandLimits(band, &minFreq, &maxFreq))
    {
        return FALSE;
    }

    g_radioInform.vfoScanBand = band;
    return TRUE;
}

static void Radio_InitBandControls(void)
{
    U8 changed = 0;
    U32 minFreq;
    U32 maxFreq;

    if (g_radioInform.bandControlVersion != BAND_CONTROL_VERSION)
    {
        g_radioInform.vfoScanBand = Radio_GetVfoBandForFrequency(g_CurrentVfo->freqRx.frequency);
        g_radioInform.txBand200Enable = 1;
        g_radioInform.txBand350Enable = 0;
        g_radioInform.txBandUhfEnable = 1;
        g_radioInform.txBandVhfEnable = 1;
        g_radioInform.bandControlVersion = BAND_CONTROL_VERSION;
        changed = 1;
    }
    else
    {
        if (g_radioInform.vfoScanBand >= VFO_BAND_COUNT ||
            !Radio_GetVfoBandLimits(g_radioInform.vfoScanBand, &minFreq, &maxFreq))
        {
            g_radioInform.vfoScanBand = Radio_GetVfoBandForFrequency(g_CurrentVfo->freqRx.frequency);
            changed = 1;
        }
        if (g_radioInform.txBand200Enable > 1)
        {
            g_radioInform.txBand200Enable = 0;
            changed = 1;
        }
        if (g_radioInform.txBand350Enable > 1)
        {
            g_radioInform.txBand350Enable = 0;
            changed = 1;
        }
        if (g_radioInform.txBandUhfEnable > 1)
        {
            g_radioInform.txBandUhfEnable = 0;
            changed = 1;
        }
        if (g_radioInform.txBandVhfEnable > 1)
        {
            g_radioInform.txBandVhfEnable = 0;
            changed = 1;
        }
    }

    Radio_UpdateVfoBandFlag();
    if (changed)
    {
        Flash_SaveRadioImfosData();
    }
}

extern void RadioConfig_Init(void)
{
    Flash_ReadSystemRunData();
    Flash_ReadRadioImfosData();
    if (g_radioInform.dualRxFlag >= MONITOR_MODE_COUNT)
    {
        g_radioInform.dualRxFlag = 0;
    }
    Flash_ReadDebugImfosData();
    DtmfInfoInit();
    Flash_ReadFmData();
    FmCheckChannelActive();
}

void ListFlagSet(U8  *listbuf,U16 Data,U8  val)
{
    if(val)
    {
        listbuf[Data>>3]|= (1<<(Data&0x07));
    }
    else
    {
        listbuf[Data>>3]&= ~(1<<(Data&0x07));
    }
}

U8 GetCTSDCSType(U16 CTSDCSNum)
{
    if( CTSDCSNum > 250 )
	{
	    return SUBAUDIO_CTS;
	}
	else if( CTSDCSNum >= 1 )
	{
	    if( CTSDCSNum <= 105 )
	    {
            return SUBAUDIO_DCS_N;
		}
		else
		{
            return SUBAUDIO_DCS_I;
		}
	}
	else
	{
        return SUBAUDIO_NONE;
	}
}

Boolean CheckFreqInRange(U32 freq)
{
    U32 tempFreq;

    tempFreq = freq / 10000;

    if((tempFreq >= 1080) && (tempFreq < 1360))
    {
        if(g_rfMoudel.amRxEn == 0)
        {//
            return FALSE;
        }
        return TRUE;
    }
    else if((tempFreq >= bandRang.bandFreq.vhf2L) && (tempFreq < bandRang.bandFreq.vhf2H))
    { 
        return TRUE;
    }
    else if((tempFreq >= bandRang.bandFreq.B350ML) && (tempFreq < bandRang.bandFreq.B350MH))
    { 
        return TRUE;
    }
    else if((tempFreq >= bandRang.bandFreq.vhfL) && (tempFreq < bandRang.bandFreq.vhfH))
    { 
        return TRUE;
    }
    else if((tempFreq >= bandRang.bandFreq.uhfL) && (tempFreq < bandRang.bandFreq.uhfH))
    { 
        return TRUE;
    }

    return FALSE;
}

Boolean CheckChannelActive(U16 curChanNum,U8  isScan)
{
    if(isScan)
    {
        return g_ChannelVfoInfo.scanList[curChanNum/8]&(1<<(curChanNum%8));
    }
    else
    {
        return g_ChannelVfoInfo.chanActiveList[curChanNum/8]&(1<<(curChanNum%8));
    }
}

U16 SeekActiveChannel_Up(U16 curChanNum, U8  isScan)
{
    U16 i,bufChanNum;

    bufChanNum = (curChanNum+1) % 999;

    for(i=0;i<999;i++)
    {
        if(CheckChannelActive(bufChanNum,isScan))
        {
            return bufChanNum;
        }
        else
        {
            bufChanNum = (bufChanNum + 1) % 999;
        }
    }
    return 0xFFFF;
}

U16 SeekActiveChannel_Down(U16 curChanNum, U8  isScan)
{
    U16 i;
    U16 bufChanNum = 0;

    if( curChanNum == 0 )
    {
        bufChanNum = 998;
    }
    else
    {
        bufChanNum = curChanNum - 1;
    }

    for(i=0;i<999;i++)
    {
        if(CheckChannelActive(bufChanNum,isScan))
        {
            return bufChanNum;
        }
        else
        {
            if( bufChanNum == 0 )
            {
                bufChanNum = 998;
            }
            else
            {
                bufChanNum = bufChanNum - 1;
            }
        }
    }
    return 0xFFFF;
}

extern void ChannelCheckActiveAll(void)
{
    U16  i;
    U16 addr=CHAN_ADDR;
    U8  readData[4];
    U32 bufFreq;
    U8  j;

    memset(g_ChannelVfoInfo.chanActiveList,0x00,sizeof(g_ChannelVfoInfo.chanActiveList));
    memset(g_ChannelVfoInfo.scanList,0x00,sizeof(g_ChannelVfoInfo.scanList));

    g_ChannelVfoInfo.haveChannel = 0;
    g_ChannelVfoInfo.haveScan = 0;
    for(i=0;i<999;i++)
    {
        SpiFlash_ReadBytes(addr, readData, 4);

        if((readData[0]  != 0xff) && (readData[3] != 0))
        {
            bufFreq = 0;
            for(j = 4; j > 0; j--)
            {
                readData[j-1] = changeHexToInt(readData[j-1]);
                bufFreq = (bufFreq * 100) + readData[j-1];
            }

            if( CheckFreqInRange(bufFreq) == TRUE)
            {
                ListFlagSet(g_ChannelVfoInfo.chanActiveList,i,1);
                g_ChannelVfoInfo.haveChannel = 1;
                SpiFlash_ReadBytes(addr+15, readData, 1);

                if(readData[0]&BIT2)
                {
                    ListFlagSet(g_ChannelVfoInfo.scanList,i,1);
                    g_ChannelVfoInfo.haveScan = 1;
                }
            }
        }
        addr += CHAN_SIZE;
    }

    if( g_ChannelVfoInfo.haveChannel == 1 )
    {
        if(g_ChannelVfoInfo.channelNum[0] > 999)
        {
            g_ChannelVfoInfo.channelNum[0] = 0;
        }
        if(g_ChannelVfoInfo.channelNum[1] > 999)
        {
            g_ChannelVfoInfo.channelNum[1] = 0;
        }

        //
        if( CheckChannelActive(g_ChannelVfoInfo.channelNum[0], 0) == CHAN_DISABLE )
        {
            g_ChannelVfoInfo.channelNum[0] = SeekActiveChannel_Up(g_ChannelVfoInfo.channelNum[0], 0);
        }

        if( CheckChannelActive(g_ChannelVfoInfo.channelNum[1], 0) == CHAN_DISABLE )
        {
            g_ChannelVfoInfo.channelNum[1] = SeekActiveChannel_Up(g_ChannelVfoInfo.channelNum[1], 0);
        }
    }
}

static U16 Radio_GetMonitorMemoryChannel(U8 monitorIndex)
{
    if (monitorIndex < 2U)
    {
        return g_ChannelVfoInfo.channelNum[monitorIndex];
    }

    return g_monitorConfig.channelNum[monitorIndex - 2U];
}

static void Radio_SetMonitorMemoryChannel(U8 monitorIndex, U16 channelNum)
{
    if (monitorIndex < 2U)
    {
        g_ChannelVfoInfo.channelNum[monitorIndex] = channelNum;
        if (monitorIndex == g_ChannelVfoInfo.switchAB)
        {
            g_ChannelVfoInfo.currentChannelNum = channelNum;
        }
        ChannleVfoDataInit(monitorIndex, 1);
    }
    else
    {
        g_monitorConfig.channelNum[monitorIndex - 2U] = channelNum;
        Radio_MonitorConfigRefresh();
    }
}

static void Radio_MonitorChannelChanged(U8 monitorIndex, U8 isScan,
                                        U8 broadcast)
{
    STR_CH_VFO_INFO *source = Radio_GetMonitorChannel(monitorIndex);

    if (source == NULL)
    {
        return;
    }

    if (g_radioInform.dualRxFlag < MONITOR_MODE_TRI)
    {
        g_CurrentVfo = source;
        Radio_UpdateVfoBandFlag();
        RxReset();
    }
    else if (g_sysRunPara.sysRunMode == MODE_SCAN ||
             (dualStandby.dualOnFlag != OFF &&
              dualStandby.monitorIndex == monitorIndex))
    {
        g_CurrentVfo = source;
        Radio_SetBandFlagForFrequency(source->rx->frequency);
        RxReset();
    }

    if (isScan == 0)
    {
        if (monitorIndex < 2U)
        {
            Flash_SaveSystemRunData();
        }
        else
        {
            Flash_SaveRadioImfosData();
        }
        if (broadcast == 0)
        {
            Audio_PlayChanNum(Radio_GetMonitorMemoryChannel(monitorIndex) + 1U);
        }
    }

    DisplayHomePage();
    DtmfClrMatchTimer();
}

void ChannelNumChangeRead(U8  isScan,U8  isTypeIn)
{
    if (g_radioInform.dualRxFlag >= MONITOR_MODE_TRI)
    {
        U8 monitorIndex = Radio_GetOperationMonitorIndex();
        STR_CH_VFO_INFO *source = Radio_GetMonitorChannel(monitorIndex);

        if (isTypeIn)
        {
            ResetInputBuf();
        }
        if (source != NULL && source->chVfoMode == CHAN_MODE)
        {
            if (isScan == 0)
            {
                if (monitorIndex < 2U)
                {
                    Flash_SaveSystemRunData();
                }
                else
                {
                    Flash_SaveRadioImfosData();
                }
            }
        }
        return;
    }

    g_ChannelVfoInfo.channelNum[g_ChannelVfoInfo.switchAB] = g_ChannelVfoInfo.currentChannelNum;

    if(isTypeIn)
    {//buf
        ResetInputBuf();
    }

    ChannleVfoDataInit(g_ChannelVfoInfo.switchAB,1);
    if(isScan == 0)
    {
        if(!isTypeIn)
        {
            Audio_PlayChanNum(g_ChannelVfoInfo.currentChannelNum+1);
        }

        Flash_SaveSystemRunData();
    }
    RxReset();
}

extern void ChannelUp(U8  isScan, U8  brocast)
{
    if (g_radioInform.dualRxFlag >= MONITOR_MODE_TRI)
    {
        U8 monitorIndex = Radio_GetOperationMonitorIndex();
        U16 nextChannel = SeekActiveChannel_Up(
            Radio_GetMonitorMemoryChannel(monitorIndex), isScan);

        if (nextChannel == 0xFFFFU)
        {
            return;
        }
        Radio_SetMonitorMemoryChannel(monitorIndex, nextChannel);
        Radio_MonitorChannelChanged(monitorIndex, isScan, brocast);
        return;
    }

    g_ChannelVfoInfo.currentChannelNum = SeekActiveChannel_Up(g_ChannelVfoInfo.currentChannelNum, isScan);

    if(g_ChannelVfoInfo.currentChannelNum == 0xFFFF)
    {//
        g_ChannelVfoInfo.haveChannel =  0;
        return;
    }
    ChannelNumChangeRead(isScan,brocast);
    DisplayHomePage();
    DtmfClrMatchTimer();
}

extern void ChannelDown(U8  isScan, U8  brocast)
{
    if (g_radioInform.dualRxFlag >= MONITOR_MODE_TRI)
    {
        U8 monitorIndex = Radio_GetOperationMonitorIndex();
        U16 nextChannel = SeekActiveChannel_Down(
            Radio_GetMonitorMemoryChannel(monitorIndex), isScan);

        if (nextChannel == 0xFFFFU)
        {
            return;
        }
        g_ChannelVfoInfo.currentChannelNum = nextChannel;
        Radio_SetMonitorMemoryChannel(monitorIndex, nextChannel);
        Radio_MonitorChannelChanged(monitorIndex, isScan, brocast);
        return;
    }

    g_ChannelVfoInfo.currentChannelNum = SeekActiveChannel_Down(g_ChannelVfoInfo.currentChannelNum, isScan);

    if(g_ChannelVfoInfo.currentChannelNum == 0xFFFF)
    {//
        g_ChannelVfoInfo.haveChannel =  0;
        return;
    }
    ChannelNumChangeRead(isScan,brocast);  
    DisplayHomePage();
    DtmfClrMatchTimer();
}

extern void ChannelNumTypeIn(STR_INPUTBOX *input)
{
    U8  temp;
    U16 tempNum;

    DisplayInputChNum();

    //
    temp = input->buf[input->len-1] - 0x30;
    if(g_radioInform.voiceSw == 0)
	{
	    BeepOut(BEEP_NULL);
	}
	else
	{
        Audio_PlayNumInQueue(temp);
	}

    if(input->len == 3)
    {
        if (g_radioInform.dualRxFlag >= MONITOR_MODE_TRI)
        {
            U8 monitorIndex = Radio_GetOperationMonitorIndex();
            U16 requestedNumber;
            U16 requestedChannel;
            U16 previousChannel;
            STR_CH_VFO_INFO *source;

            input->buf[input->len] = 0;
            requestedNumber = (U16)atoi(input->buf);
            previousChannel = Radio_GetMonitorMemoryChannel(monitorIndex);

            if (requestedNumber == 0U || requestedNumber > 999U)
            {
                BeepOut(BEEP_NULL);
                ResetInputBuf();
                DisplayHomePage();
                return;
            }

            requestedChannel = requestedNumber - 1U;
            if (!CheckChannelActive(requestedChannel, 0))
            {
                BeepOut(BEEP_NULL);
                ResetInputBuf();
                DisplayHomePage();
                return;
            }

            Radio_SetMonitorMemoryChannel(monitorIndex, requestedChannel);
            source = Radio_GetMonitorChannel(monitorIndex);
            if (source == NULL || source->chVfoMode != CHAN_MODE)
            {
                Radio_SetMonitorMemoryChannel(monitorIndex, previousChannel);
                BeepOut(BEEP_ERROR);
                ResetInputBuf();
                DisplayHomePage();
                return;
            }

            ResetInputBuf();
            Radio_MonitorChannelChanged(monitorIndex, 0, 1);
            return;
        }

        DualStandbyWorkOFF();

        input->buf[input->len] = 0;
        tempNum = atoi(input->buf);

        if(tempNum == 0 || tempNum > 999 || CheckChannelActive((tempNum-1),0) == CHAN_DISABLE) 
        {
            BeepOut(BEEP_NULL);
            ResetInputBuf();
            tempNum = g_ChannelVfoInfo.currentChannelNum;
        }
        else
        {
            g_ChannelVfoInfo.currentChannelNum = tempNum-1;   
            ChannelNumChangeRead(0,1);
        }
        DisplayHomePage();
    }
}

extern void VfoFrequency2Buf(U32 freq,U8  *dest,U8  len)
{   
    String buf[11];
    U8  i;

    snprintf(buf, sizeof(buf), "%06lu", (unsigned long)freq);

    for(i=0;i<len;i++)
    {//ASChex
        dest[i] = buf[i] - 0x30;
    }
}

extern U8  GetCurWorkBand(U16 freq)
{
    U8  i;

    for(i=0;i<BAND_BUF_CNT;i++)
    {
        if(freq >= bandRang.bandbuf.freq[2*i] && freq < bandRang.bandbuf.freq[2*i+1])
        {
            return i;
        }
    }

    return 0;
}

static void Radio_CalculateVfoTxFreqForIndex(U8 monitorIndex)
{
    STR_CH_VFO_INFO *vfo = Radio_GetMonitorChannel(monitorIndex);

    if (vfo == NULL)
    {
        return;
    }

    if (vfo->freqDir == 1)
    {
        vfo->freqTx.frequency = vfo->freqRx.frequency + vfo->freqOffset;
    }
    else if (vfo->freqDir == 2)
    {
        vfo->freqTx.frequency = vfo->freqRx.frequency - vfo->freqOffset;
    }
    else
    {
        vfo->freqTx.frequency = vfo->freqRx.frequency;
    }
}

extern void CalculateVfoTxFreq(void)
{
    Radio_CalculateVfoTxFreqForIndex(Radio_GetOperationMonitorIndex());
}

extern void Radio_SynchronizeFrequencyPair(U8 flagAB)
{
    STR_CH_VFO_INFO *chVfo = &g_ChannelVfoInfo.chVfoInfo[flagAB];
    U32 offset;
    U32 offsetInMenuUnits;
    U8 i;
    U8 offsetDigit;
    String offsetBuf[7];

    if (chVfo->freqTx.frequency > chVfo->freqRx.frequency)
    {
        chVfo->freqDir = 1;
        offset = chVfo->freqTx.frequency - chVfo->freqRx.frequency;
    }
    else if (chVfo->freqTx.frequency < chVfo->freqRx.frequency)
    {
        chVfo->freqDir = 2;
        offset = chVfo->freqRx.frequency - chVfo->freqTx.frequency;
    }
    else
    {
        chVfo->freqDir = 0;
        offset = 0;
    }

    chVfo->freqOffset = offset;

    if (chVfo->chVfoMode != VFO_MODE)
    {
        return;
    }

    // VFO offset storage is in 10 Hz menu units; frequencies are in 100 Hz units.
    VfoFrequency2Buf(chVfo->freqRx.frequency,
                      g_ChannelVfoInfo.vfoInfo[flagAB].freq, 8);
    offsetInMenuUnits = offset / 10;
    // Offset[] stores seven 10 Hz digits, not a null-terminated string.
    for (i = 7; i != 0; i--)
    {
        offsetDigit = offsetInMenuUnits % 10;
        offsetInMenuUnits /= 10;
        offsetBuf[i - 1] = (String)('0' + offsetDigit);
    }
    for (i = 0; i < 7; i++)
    {
        g_ChannelVfoInfo.vfoInfo[flagAB].Offset[i] = offsetBuf[i] - '0';
    }
    g_ChannelVfoInfo.vfoInfo[flagAB].dtmfgroup =
        (g_ChannelVfoInfo.vfoInfo[flagAB].dtmfgroup & 0x1F) |
        (chVfo->freqDir << 5);
}

static void Radio_VfoFreqSaveForIndex(U8 monitorIndex)
{
    STR_CH_VFO_INFO *vfo;
    U8  *buf;
    U32 tempFreq;

    vfo = Radio_GetMonitorChannel(monitorIndex);
    if (vfo == NULL || vfo->chVfoMode != VFO_MODE)
    {
        return;
    }

    if (monitorIndex >= 2U)
    {
        g_monitorConfig.frequency[monitorIndex - 2U] = vfo->freqRx.frequency;
        Flash_SaveRadioImfosData();
        return;
    }

    buf = g_ChannelVfoInfo.vfoInfo[monitorIndex].freq;
    if (vfo->reverseFlag)
    {
        tempFreq = vfo->freqTx.frequency;
    }
    else
    {
        tempFreq = vfo->freqRx.frequency;
    }

    VfoFrequency2Buf(tempFreq,buf,8);

    Flash_SaveVfoData(monitorIndex);
}

extern void VfoFreqSave(void)
{
    Radio_VfoFreqSaveForIndex(Radio_GetOperationMonitorIndex());
}

static void Radio_MonitorVfoFreqStep(U8 monitorIndex, U8 isScan, U8 stepUp)
{
    STR_CH_VFO_INFO *vfo;
    U32 minFreq;
    U32 maxFreq;
    U32 freq;
    U32 step;

    vfo = Radio_GetMonitorChannel(monitorIndex);
    if (vfo == NULL || vfo->chVfoMode != VFO_MODE)
    {
        return;
    }

    Radio_ReverseOff();

    if (!Radio_GetVfoTuneLimits(isScan, vfo->freqRx.frequency,
                                &minFreq, &maxFreq))
    {
        return;
    }

    freq = vfo->freqRx.frequency;
    step = stepList[vfo->freqStep < 9U ? vfo->freqStep : 0U];
    if (stepUp)
    {
        if ((freq < minFreq) || (freq >= maxFreq))
        {
            freq = minFreq;
        }
        else
        {
            freq += step;
            if (freq >= maxFreq)
            {
                freq = minFreq;
            }
        }
    }
    else
    {
        if ((freq < minFreq) || (freq >= maxFreq))
        {
            freq = minFreq;
        }
        else if (freq < (minFreq + step))
        {
            freq = maxFreq - step;
        }
        else
        {
            freq -= step;
        }
    }

    vfo->freqRx.frequency = freq;
    Radio_CalculateVfoTxFreqForIndex(monitorIndex);
    if (isScan == 0 || monitorIndex < 2U)
    {
        Radio_VfoFreqSaveForIndex(monitorIndex);
    }

    if (g_radioInform.dualRxFlag < MONITOR_MODE_TRI ||
        g_sysRunPara.sysRunMode == MODE_SCAN ||
        (dualStandby.dualOnFlag != OFF &&
         dualStandby.monitorIndex == monitorIndex))
    {
        g_CurrentVfo = vfo;
        Radio_SetBandFlagForFrequency(vfo->freqRx.frequency);
        RxReset();
    }

    DisplayRadioHome();
    DtmfClrMatchTimer();
}

extern void VfoFreqUp(U8 isScan)
{
    Radio_MonitorVfoFreqStep(Radio_GetOperationMonitorIndex(), isScan, TRUE);
}

extern void VfoFreqDown(U8 isScan)
{
    Radio_MonitorVfoFreqStep(Radio_GetOperationMonitorIndex(), isScan, FALSE);
}

extern void VfoFreqTypeIn(STR_INPUTBOX *input)
{
    U8 monitorIndex;
    STR_CH_VFO_INFO *vfo;
    U32 tempFreq;
    U8  temp;
    U8  i;

    monitorIndex = Radio_GetOperationMonitorIndex();
    vfo = Radio_GetMonitorChannel(monitorIndex);
    if (vfo == NULL || vfo->chVfoMode != VFO_MODE)
    {
        return;
    }

    Radio_ReverseOff();

    if(input->len == 1)
    {
        if(input->buf[0] == '0')
        {
            ResetInputBuf();
            BeepOut(BEEP_NULL);
            return;
        }
    }

    //
    DisplayInputVfoFreq();

    //
    temp = input->buf[input->len-1] - 0x30;

    if(g_radioInform.voiceSw == 0)
	{
	    BeepOut(BEEP_NULL);
	}
	else
	{
        Audio_PlayNumInQueue(temp);  
	}

    if(input->len == 6)
    {
        if (g_radioInform.dualRxFlag < MONITOR_MODE_TRI)
        {
            DualStandbyWorkOFF();
        }

        input->buf[input->len] = 0;
        //tempFreq = atol(input->buf);
        tempFreq = 0;
        for(i = 0; i < 6; i++)
        {
            tempFreq *= 10;
            tempFreq += (input->buf[i] - 0x30);
        }

        input->len = 0;

        tempFreq = tempFreq * 100; 

        if(temp == 9)
        {
            tempFreq -= MOD_LIST[temp];
        }
        else
        {
            tempFreq += MOD_LIST[temp];
        }

        if(CheckFreqInRange(tempFreq))
        {
            vfo->freqRx.frequency = tempFreq;
            Radio_CalculateVfoTxFreqForIndex(monitorIndex);
            Radio_VfoFreqSaveForIndex(monitorIndex);
        }
        else
        {
            VoiceBroadcastWithBeepLock(vo_Cancel,BEEP_EXITMENU);
        }

        if (g_radioInform.dualRxFlag < MONITOR_MODE_TRI ||
            (dualStandby.dualOnFlag != OFF &&
             dualStandby.monitorIndex == monitorIndex))
        {
            g_CurrentVfo = vfo;
            Radio_SetBandFlagForFrequency(vfo->freqRx.frequency);
            RxReset();
        }

        DisplayHomePage();

        DtmfClrMatchTimer();
    }
}

extern void Radio_SwitchChannelOrVfo(void)
{
    if (g_radioInform.dualRxFlag >= MONITOR_MODE_TRI)
    {
        U8 monitorIndex = DualStandbyGetPriorityTxIndex();
        STR_CH_VFO_INFO *source;

        if (monitorIndex < 2)
        {
            if (g_ChannelVfoInfo.chVfoInfo[monitorIndex].chVfoMode == VFO_MODE &&
                (g_ChannelVfoInfo.channelNum[monitorIndex] >= 999U ||
                 !CheckChannelActive(g_ChannelVfoInfo.channelNum[monitorIndex], 0)))
            {
                BeepOut(BEEP_ERROR);
                return;
            }

            g_ChannelVfoInfo.chVfoInfo[monitorIndex].chVfoMode =
                g_ChannelVfoInfo.chVfoInfo[monitorIndex].chVfoMode == VFO_MODE ?
                    CHAN_MODE : VFO_MODE;
            if (monitorIndex == 0)
            {
                g_radioInform.chOrVfoMode.Bit.chVofA =
                    g_ChannelVfoInfo.chVfoInfo[monitorIndex].chVfoMode;
            }
            else
            {
                g_radioInform.chOrVfoMode.Bit.chVofB =
                    g_ChannelVfoInfo.chVfoInfo[monitorIndex].chVfoMode;
            }
            ChannleVfoDataInit(monitorIndex, 1);
            source = &g_ChannelVfoInfo.chVfoInfo[monitorIndex];
        }
        else
        {
            U8 configIndex = (U8)(monitorIndex - 2U);
            U8 previousMode = g_monitorConfig.sourceMode[configIndex];

            if (previousMode == VFO_MODE &&
                (g_monitorConfig.channelNum[configIndex] >= 999U ||
                 !CheckChannelActive(g_monitorConfig.channelNum[configIndex], 0)))
            {
                BeepOut(BEEP_ERROR);
                return;
            }

            g_monitorConfig.sourceMode[configIndex] =
                previousMode == VFO_MODE ? CHAN_MODE : VFO_MODE;
            Radio_MonitorConfigRefresh();
            source = Radio_GetMonitorChannel(monitorIndex);
            if (source == NULL)
            {
                g_monitorConfig.sourceMode[configIndex] = previousMode;
                Radio_MonitorConfigRefresh();
                BeepOut(BEEP_ERROR);
                return;
            }
            Flash_SaveRadioImfosData();
        }

        if (dualStandby.dualOnFlag != OFF &&
            dualStandby.monitorIndex == monitorIndex)
        {
            g_CurrentVfo = source;
            Radio_SetBandFlagForFrequency(source->rx->frequency);
            RxReset();
        }
        DisplayHomePage();
        if (source->chVfoMode == VFO_MODE)
        {
            Audio_PlayVoice(vo_Freqmode);
        }
        else
        {
            Audio_PlayVoice(vo_Channelmode);
        }
        return;
    }

    DualStandbyWorkOFF();

    if(g_ChannelVfoInfo.chVfoInfo[g_ChannelVfoInfo.switchAB].chVfoMode == VFO_MODE)
    {
        g_ChannelVfoInfo.chVfoInfo[g_ChannelVfoInfo.switchAB].chVfoMode = CHAN_MODE;
    }
    else
    {
        g_ChannelVfoInfo.chVfoInfo[g_ChannelVfoInfo.switchAB].chVfoMode = VFO_MODE;
    }
    if(g_ChannelVfoInfo.switchAB)
    {
        g_radioInform.chOrVfoMode.Bit.chVofB = g_ChannelVfoInfo.chVfoInfo[1].chVfoMode;
    }
    else
    {
        g_radioInform.chOrVfoMode.Bit.chVofA = g_ChannelVfoInfo.chVfoInfo[0].chVfoMode;
    }
    ChannleVfoDataInit(g_ChannelVfoInfo.switchAB,1);
    Radio_UpdateVfoBandFlag();
    DisplayRadioHome();
    RxReset();
    if(g_ChannelVfoInfo.chVfoInfo[g_ChannelVfoInfo.switchAB].chVfoMode == VFO_MODE)
    {
        Audio_PlayVoice(vo_Freqmode);
    }
    else
    {
        Audio_PlayVoice(vo_Channelmode);
    }
}

extern void Radio_SwitchAOrB(void)
{
    DualStandbyWorkOFF();

    if(g_ChannelVfoInfo.switchAB)
    {
        g_ChannelVfoInfo.switchAB = 0;
    }
    else
    {
        g_ChannelVfoInfo.switchAB = 1;
    }
    g_CurrentVfo = &g_ChannelVfoInfo.chVfoInfo[g_ChannelVfoInfo.switchAB];
    Radio_UpdateVfoBandFlag();
    DisplayRadioHome();
    DisplayStateBar();
    RxReset();
}

extern void Radio_ReverseSwitch(void)
{
    U8 monitorIndex = Radio_GetOperationMonitorIndex();
    STR_CH_VFO_INFO *source = Radio_GetMonitorChannel(monitorIndex);
    U8 reverse;

    ResetInputBuf();
    if (source == NULL)
    {
        BeepOut(BEEP_ERROR);
        return;
    }

    if (g_radioInform.dualRxFlag < MONITOR_MODE_TRI)
    {
        DualStandbyWorkOFF();
    }

    if (source->freqDir == 0)
    {
        BeepOut(BEEP_ERROR);
        return;
    }

    reverse = source->reverseFlag;
    if (CheckFreqInRange(source->freqTx.frequency) == TRUE)
    {
        reverse = (U8)((reverse + 1U) % 3U);
        BeepOut(BEEP_FASTSW);

        source->reverseFlag = reverse;

        if (reverse == 1U)
        {
            source->rx = &source->freqTx;
            source->tx = &source->freqRx;
        }
        else if (reverse == 2U)
        {
            source->rx = &source->freqRx;
            source->tx = &source->freqRx;
        }
        else
        {
            source->rx = &source->freqRx;
            source->tx = &source->freqTx;
        }
    }
    else
    {
        Radio_ReverseOff(); 
        BeepOut(BEEP_NULL);
    }

    if (g_radioInform.dualRxFlag < MONITOR_MODE_TRI ||
        (dualStandby.dualOnFlag != OFF &&
         dualStandby.monitorIndex == monitorIndex))
    {
        g_CurrentVfo = source;
        Radio_SetBandFlagForFrequency(source->rx->frequency);
        RxReset();
    }
    DisplayHomePage();
}

extern void Radio_ReverseOff(void)
{
    STR_CH_VFO_INFO *vfo = Radio_GetMonitorChannel(
        Radio_GetOperationMonitorIndex());

    if (vfo != NULL)
    {
        vfo->reverseFlag = 0;
        vfo->rx = &vfo->freqRx;
        vfo->tx = &vfo->freqTx;
    }
}

U32 VfoFreqCalculate(U8 *buf)
{
   U8 i;
   U32 freq;

   freq = 0;
   for(i = 0; i < 8; i++)
   {
       freq = (freq * 10) +  buf[i];
   }

   if(!CheckFreqInRange(freq))
   {
       freq = bandRang.bandFreq.freqVL;
   }

   return freq;
}

U32 VfoOffsetCalculate(U8 *buf)
{
    U8 i;
    U32 freq;

    freq = 0;
    for(i = 0; i < 7; i++)
    {
        freq = (freq * 10) +  buf[i];
    }
    return freq *10;
}

//
extern void ChannleVfoDataInit(U8 flagAB,U8 readFlag)
{
    U16 chNum = 0;
    U8 *buf;
    U8 calcBuf[8];
    U8 i;

    g_ChannelVfoInfo.chVfoInfo[flagAB].reverseFlag = 0;

    if(g_ChannelVfoInfo.haveChannel == 0)
    {
        g_ChannelVfoInfo.chVfoInfo[flagAB].chVfoMode = VFO_MODE;
    }
    else
    {
        if(flagAB)
        {
            g_ChannelVfoInfo.chVfoInfo[1].chVfoMode = g_radioInform.chOrVfoMode.Bit.chVofB;
            chNum = g_ChannelVfoInfo.channelNum[1];
        }
        else
        {
            g_ChannelVfoInfo.chVfoInfo[0].chVfoMode = g_radioInform.chOrVfoMode.Bit.chVofA;
            chNum = g_ChannelVfoInfo.channelNum[0];
        }
    }

    if(g_ChannelVfoInfo.chVfoInfo[flagAB].chVfoMode == CHAN_MODE)
    {
        if(readFlag)
        {
            Flash_ReadVfoData(flagAB);
            SpiFlash_ReadBytes(chNum*CHAN_SIZE , (U8 *)&g_ChannelVfoInfo.channelInfo[flagAB], sizeof(STR_CHANNEL));
            SpiFlash_ReadBytes(chNum*CHAN_SIZE + NAME_ADDR_SHIFT,g_ChannelVfoInfo.chVfoInfo[flagAB].channelName,NAME_SIZE);
        }

        buf = (U8 *)&g_ChannelVfoInfo.channelInfo[flagAB].rxFreq;

        for(i = 0; i < 8; i++)
        {
            calcBuf[i] = changeHexToInt(buf[i]);
        }
        g_ChannelVfoInfo.chVfoInfo[flagAB].freqRx.frequency = 0;
        g_ChannelVfoInfo.chVfoInfo[flagAB].freqTx.frequency = 0;
        for(i = 4; i > 0; i--)
        {
            g_ChannelVfoInfo.chVfoInfo[flagAB].freqRx.frequency = (g_ChannelVfoInfo.chVfoInfo[flagAB].freqRx.frequency * 100) + calcBuf[i-1];
            g_ChannelVfoInfo.chVfoInfo[flagAB].freqTx.frequency = (g_ChannelVfoInfo.chVfoInfo[flagAB].freqTx.frequency * 100) + calcBuf[i+3];
        }
        g_ChannelVfoInfo.chVfoInfo[flagAB].freqRx.dcsCtsType = GetCTSDCSType(g_ChannelVfoInfo.channelInfo[flagAB].rxDCSCTSNum);
        g_ChannelVfoInfo.chVfoInfo[flagAB].freqRx.dcsCtsNum = g_ChannelVfoInfo.channelInfo[flagAB].rxDCSCTSNum;

        g_ChannelVfoInfo.chVfoInfo[flagAB].freqTx.dcsCtsType = GetCTSDCSType(g_ChannelVfoInfo.channelInfo[flagAB].txDCSCTSNum);
        g_ChannelVfoInfo.chVfoInfo[flagAB].freqTx.dcsCtsNum = g_ChannelVfoInfo.channelInfo[flagAB].txDCSCTSNum;

        g_ChannelVfoInfo.chVfoInfo[flagAB].wideNarrow = g_ChannelVfoInfo.channelInfo[flagAB].chFlag3.Bit.b6;
        g_ChannelVfoInfo.chVfoInfo[flagAB].txPower = g_ChannelVfoInfo.channelInfo[flagAB].txPower&0x0F;
        g_ChannelVfoInfo.chVfoInfo[flagAB].fhssFlag = g_ChannelVfoInfo.channelInfo[flagAB].chFlag3.Byte&0x01;
        g_ChannelVfoInfo.chVfoInfo[flagAB].scarmble = (g_ChannelVfoInfo.channelInfo[flagAB].txPower&0xF0) >> 4;
        g_ChannelVfoInfo.chVfoInfo[flagAB].spMute = g_ChannelVfoInfo.channelInfo[flagAB].chFlag3.Bit.spMute;
        g_ChannelVfoInfo.chVfoInfo[flagAB].busyLock = g_ChannelVfoInfo.channelInfo[flagAB].chFlag3.Bit.b3;
        g_ChannelVfoInfo.chVfoInfo[flagAB].dtmfgroup = g_ChannelVfoInfo.channelInfo[flagAB].dtmfgroup;
        g_ChannelVfoInfo.chVfoInfo[flagAB].pttIdMode = g_ChannelVfoInfo.channelInfo[flagAB].pttID;

        Radio_SynchronizeFrequencyPair(flagAB);
    }
    else
    {
        if(readFlag)
        {
            Flash_ReadVfoData(flagAB);
        }

        g_ChannelVfoInfo.chVfoInfo[flagAB].freqRx.frequency = VfoFreqCalculate(g_ChannelVfoInfo.vfoInfo[flagAB].freq);
        g_ChannelVfoInfo.chVfoInfo[flagAB].freqRx.dcsCtsType = GetCTSDCSType(g_ChannelVfoInfo.vfoInfo[flagAB].rxDCSCTSNum);
        g_ChannelVfoInfo.chVfoInfo[flagAB].freqRx.dcsCtsNum = g_ChannelVfoInfo.vfoInfo[flagAB].rxDCSCTSNum;
        g_ChannelVfoInfo.chVfoInfo[flagAB].freqDir = g_ChannelVfoInfo.vfoInfo[flagAB].dtmfgroup>>5;
        g_ChannelVfoInfo.chVfoInfo[flagAB].freqOffset = VfoOffsetCalculate(g_ChannelVfoInfo.vfoInfo[flagAB].Offset);

        if(g_ChannelVfoInfo.chVfoInfo[flagAB].freqDir == 1)
        {
            g_ChannelVfoInfo.chVfoInfo[flagAB].freqTx.frequency = g_ChannelVfoInfo.chVfoInfo[flagAB].freqRx.frequency + g_ChannelVfoInfo.chVfoInfo[flagAB].freqOffset;
        }
        else if(g_ChannelVfoInfo.chVfoInfo[flagAB].freqDir == 2)
        {
            g_ChannelVfoInfo.chVfoInfo[flagAB].freqTx.frequency = g_ChannelVfoInfo.chVfoInfo[flagAB].freqRx.frequency - g_ChannelVfoInfo.chVfoInfo[flagAB].freqOffset;
        }
        else
        {
            g_ChannelVfoInfo.chVfoInfo[flagAB].freqTx.frequency = g_ChannelVfoInfo.chVfoInfo[flagAB].freqRx.frequency ;
        }
        g_ChannelVfoInfo.chVfoInfo[flagAB].freqTx.dcsCtsType = GetCTSDCSType(g_ChannelVfoInfo.vfoInfo[flagAB].txDCSCTSNum);
        g_ChannelVfoInfo.chVfoInfo[flagAB].freqTx.dcsCtsNum = g_ChannelVfoInfo.vfoInfo[flagAB].txDCSCTSNum;

        g_ChannelVfoInfo.chVfoInfo[flagAB].wideNarrow = g_ChannelVfoInfo.vfoInfo[flagAB].vfoFlag.Bit.b6;
        g_ChannelVfoInfo.chVfoInfo[flagAB].txPower = g_ChannelVfoInfo.vfoInfo[flagAB].txPower&0x0F;
        g_ChannelVfoInfo.chVfoInfo[flagAB].fhssFlag = g_ChannelVfoInfo.vfoInfo[flagAB].vfoFlag.Byte&0x01;
        g_ChannelVfoInfo.chVfoInfo[flagAB].scarmble = (g_ChannelVfoInfo.vfoInfo[flagAB].txPower&0xF0) >> 4;
        g_ChannelVfoInfo.chVfoInfo[flagAB].spMute = g_ChannelVfoInfo.vfoInfo[flagAB].spMute&0x03;
        g_ChannelVfoInfo.chVfoInfo[flagAB].busyLock = g_radioInform.txBusyLock;
        g_ChannelVfoInfo.chVfoInfo[flagAB].dtmfgroup = g_ChannelVfoInfo.vfoInfo[flagAB].dtmfgroup&0x1f;
        g_ChannelVfoInfo.chVfoInfo[flagAB].pttIdMode = g_radioInform.pttIdMode;
    }
    g_ChannelVfoInfo.chVfoInfo[flagAB].freqStep = g_ChannelVfoInfo.vfoInfo[flagAB].STEP;
    g_ChannelVfoInfo.chVfoInfo[flagAB].rx = &g_ChannelVfoInfo.chVfoInfo[flagAB].freqRx;
    g_ChannelVfoInfo.chVfoInfo[flagAB].tx = &g_ChannelVfoInfo.chVfoInfo[flagAB].freqTx;
}

extern void RadioVfoInfo_Init(void)
{
    ChannleVfoDataInit(0,1);
    ChannleVfoDataInit(1,1);
    g_CurrentVfo = &g_ChannelVfoInfo.chVfoInfo[g_ChannelVfoInfo.switchAB];
    Radio_InitBandControls();
    Radio_MonitorConfigInit();
    dualStandby.priorityTxIndex = g_ChannelVfoInfo.switchAB & 0x01U;
    DisplayHomePage();
}

static U32 Radio_GetDefaultMonitorFrequency(U8 vfoIndex)
{
    U32 frequency;

    frequency = VfoFreqCalculate(g_ChannelVfoInfo.vfoInfo[vfoIndex].freq);
    if (CheckFreqInRange(frequency) != TRUE)
    {
        frequency = g_ChannelVfoInfo.chVfoInfo[vfoIndex].freqRx.frequency;
    }
    if (CheckFreqInRange(frequency) != TRUE)
    {
        frequency = bandRang.bandFreq.freqVL;
    }

    return frequency;
}

static void Radio_InitMonitorVfo(U8 monitorIndex, U8 vfoIndex)
{
    STR_CH_VFO_INFO *monitor;
    STR_VFOMODE *vfo;
    U32 frequency;

    monitor = &monitorVfoInfo[monitorIndex];
    vfo = &g_ChannelVfoInfo.vfoInfo[vfoIndex];
    frequency = g_monitorConfig.frequency[monitorIndex];
    if (CheckFreqInRange(frequency) != TRUE)
    {
        frequency = Radio_GetDefaultMonitorFrequency(vfoIndex);
        g_monitorConfig.frequency[monitorIndex] = frequency;
    }

    memset(monitor, 0, sizeof(*monitor));
    monitor->chVfoMode = VFO_MODE;
    monitor->freqRx.frequency = frequency;
    monitor->freqRx.dcsCtsNum = vfo->rxDCSCTSNum;
    monitor->freqRx.dcsCtsType = GetCTSDCSType(vfo->rxDCSCTSNum);
    /* The TX frequency follows the offset stored in the VFO settings record,
       exactly like the A/B VFO path, so a menu edit of SFTD/OFFSE/TXFREQ for
       this entry survives a re-init. */
    monitor->freqDir = (U8)(vfo->dtmfgroup >> 5);
    monitor->freqOffset = VfoOffsetCalculate(vfo->Offset);
    if (monitor->freqDir == 1U)
    {
        monitor->freqTx.frequency = frequency + monitor->freqOffset;
    }
    else if (monitor->freqDir == 2U)
    {
        monitor->freqTx.frequency = frequency - monitor->freqOffset;
    }
    else
    {
        monitor->freqTx.frequency = frequency;
    }
    monitor->freqTx.dcsCtsNum = vfo->txDCSCTSNum;
    monitor->freqTx.dcsCtsType = GetCTSDCSType(vfo->txDCSCTSNum);
    monitor->wideNarrow = vfo->vfoFlag.Bit.b6;
    monitor->txPower = vfo->txPower & 0x0FU;
    monitor->fhssFlag = vfo->vfoFlag.Byte & 0x01U;
    monitor->scarmble = (vfo->txPower & 0xF0U) >> 4;
    monitor->spMute = vfo->spMute & 0x03U;
    monitor->busyLock = g_radioInform.txBusyLock;
    monitor->dtmfgroup = vfo->dtmfgroup & 0x1FU;
    monitor->pttIdMode = g_radioInform.pttIdMode;
    monitor->freqStep = g_monitorConfig.step[monitorIndex];
    monitor->rx = &monitor->freqRx;
    monitor->tx = &monitor->freqTx;
    monitorAvailable[monitorIndex] = TRUE;
}

static void Radio_InitMonitorMemory(U8 monitorIndex)
{
    STR_CH_VFO_INFO *monitor;
    STR_CHANNEL channel;
    U8 frequencyData[8];
    U8 i;

    monitor = &monitorVfoInfo[monitorIndex];
    if (g_monitorConfig.channelNum[monitorIndex] >= 999U ||
        CheckChannelActive(g_monitorConfig.channelNum[monitorIndex], 0) == FALSE)
    {
        monitorAvailable[monitorIndex] = FALSE;
        return;
    }

    SpiFlash_ReadBytes((U32)g_monitorConfig.channelNum[monitorIndex] * CHAN_SIZE,
                       (U8 *)&channel, sizeof(channel));
    memcpy(frequencyData, &channel.rxFreq, sizeof(frequencyData));
    for (i = 0; i < sizeof(frequencyData); i++)
    {
        frequencyData[i] = changeHexToInt(frequencyData[i]);
    }

    memset(monitor, 0, sizeof(*monitor));
    SpiFlash_ReadBytes((U32)g_monitorConfig.channelNum[monitorIndex] * CHAN_SIZE +
                           NAME_ADDR_SHIFT,
                       monitor->channelName, NAME_SIZE);
    monitor->channelName[NAME_SIZE] = '\0';
    monitor->chVfoMode = CHAN_MODE;
    for (i = 4; i > 0; i--)
    {
        monitor->freqRx.frequency =
            (monitor->freqRx.frequency * 100U) + frequencyData[i - 1U];
        monitor->freqTx.frequency =
            (monitor->freqTx.frequency * 100U) + frequencyData[i + 3U];
    }
    if (CheckFreqInRange(monitor->freqRx.frequency) != TRUE)
    {
        monitorAvailable[monitorIndex] = FALSE;
        return;
    }

    monitor->freqRx.dcsCtsNum = channel.rxDCSCTSNum;
    monitor->freqRx.dcsCtsType = GetCTSDCSType(channel.rxDCSCTSNum);
    monitor->freqTx.dcsCtsNum = channel.txDCSCTSNum;
    monitor->freqTx.dcsCtsType = GetCTSDCSType(channel.txDCSCTSNum);
    monitor->wideNarrow = channel.chFlag3.Bit.b6;
    monitor->txPower = channel.txPower & 0x0FU;
    monitor->fhssFlag = channel.chFlag3.Byte & 0x01U;
    monitor->scarmble = (channel.txPower & 0xF0U) >> 4;
    monitor->spMute = channel.chFlag3.Bit.spMute;
    monitor->busyLock = channel.chFlag3.Bit.b3;
    monitor->dtmfgroup = channel.dtmfgroup;
    monitor->pttIdMode = channel.pttID;
    monitor->freqStep = g_monitorConfig.step[monitorIndex];
    monitor->rx = &monitor->freqRx;
    monitor->tx = &monitor->freqTx;
    monitorAvailable[monitorIndex] = TRUE;
}

void Radio_MonitorConfigRefresh(void)
{
    U8 i;

    for (i = 0; i < 2; i++)
    {
        if (g_monitorConfig.sourceMode[i] == CHAN_MODE)
        {
            Radio_InitMonitorMemory(i);
        }
        else
        {
            g_monitorConfig.sourceMode[i] = VFO_MODE;
            Radio_InitMonitorVfo(i, i);
        }
    }
}

void Radio_MonitorConfigInit(void)
{
    U8 i;

    if (g_monitorConfig.valid == 0)
    {
        for (i = 0; i < 2; i++)
        {
            g_monitorConfig.sourceMode[i] = VFO_MODE;
            g_monitorConfig.channelNum[i] = 0;
            g_monitorConfig.frequency[i] = Radio_GetDefaultMonitorFrequency(i);
            g_monitorConfig.step[i] = g_ChannelVfoInfo.vfoInfo[i].STEP;
        }
    }
    else if (g_monitorConfig.valid == 1)
    {
        for (i = 0; i < 2; i++)
        {
            g_monitorConfig.step[i] = g_ChannelVfoInfo.vfoInfo[i].STEP;
        }
    }

    for (i = 0; i < 2; i++)
    {
        if (g_monitorConfig.step[i] >= 9U)
        {
            g_monitorConfig.step[i] = g_ChannelVfoInfo.vfoInfo[i].STEP < 9U ?
                                          g_ChannelVfoInfo.vfoInfo[i].STEP : 0U;
        }
    }

    g_monitorConfig.valid = 2;
    Radio_MonitorConfigRefresh();
    Flash_SaveRadioImfosData();
}

STR_CH_VFO_INFO *Radio_GetMonitorChannel(U8 monitorIndex)
{
    if (monitorIndex < 2)
    {
        return &g_ChannelVfoInfo.chVfoInfo[monitorIndex];
    }
    if (monitorIndex < 4 && monitorAvailable[monitorIndex - 2U])
    {
        return &monitorVfoInfo[monitorIndex - 2U];
    }

    return NULL;
}

extern void Radio_SetMonitorFrequencyStep(U8 monitorIndex, U8 step)
{
    STR_CH_VFO_INFO *source = Radio_GetMonitorChannel(monitorIndex);

    if (source == NULL || step >= 9U)
    {
        return;
    }

    source->freqStep = step;
    if (monitorIndex < 2U)
    {
        g_ChannelVfoInfo.vfoInfo[monitorIndex].STEP = step;
        Flash_SaveVfoData(monitorIndex);
    }
    else
    {
        g_monitorConfig.step[monitorIndex - 2U] = step;
        Flash_SaveRadioImfosData();
    }
}

Boolean Radio_MonitorChannelAvailable(U8 monitorIndex)
{
    if (monitorIndex < 2)
    {
        return TRUE;
    }
    if (monitorIndex < 4)
    {
        return monitorAvailable[monitorIndex - 2U];
    }

    return FALSE;
}

/*
 * Menu context.
 *
 * The entry the user navigated to in Tri/Quad watch is the priority entry
 * (the one marked with the TX arrow), not the A/B work channel. The menu is
 * opened while dual watch is off, so the selected entry is captured when the
 * menu is entered and every menu read/write is resolved through it. This
 * keeps the selected monitor entry, the receiving entry and the priority/TX
 * entry as three independent things.
 */
#define MENU_CONTEXT_NONE   0xFFU

static U8 menuContextIndex = MENU_CONTEXT_NONE;

static U8 Radio_MonitorIndexCount(void)
{
    if (g_radioInform.dualRxFlag == MONITOR_MODE_TRI)
    {
        return 3U;
    }
    if (g_radioInform.dualRxFlag >= MONITOR_MODE_QUAD)
    {
        return 4U;
    }

    return 2U;
}

static U8 Radio_MonitorIndexValid(U8 monitorIndex)
{
    if (g_radioInform.dualRxFlag < MONITOR_MODE_TRI)
    {
        return (U8)(g_ChannelVfoInfo.switchAB & 0x01U);
    }

    if (monitorIndex < Radio_MonitorIndexCount() &&
        Radio_MonitorChannelAvailable(monitorIndex))
    {
        return monitorIndex;
    }

    monitorIndex = Radio_GetOperationMonitorIndex();
    if (monitorIndex < Radio_MonitorIndexCount() &&
        Radio_MonitorChannelAvailable(monitorIndex))
    {
        return monitorIndex;
    }

    return (U8)(g_ChannelVfoInfo.switchAB & 0x01U);
}

extern void Radio_MenuContextEnter(void)
{
    menuContextIndex = Radio_MonitorIndexValid(Radio_GetOperationMonitorIndex());
}

extern U8 Radio_MenuContextIndex(void)
{
    return Radio_MonitorIndexValid(menuContextIndex);
}

extern STR_CH_VFO_INFO *Radio_MenuContextGet(void)
{
    STR_CH_VFO_INFO *context = Radio_GetMonitorChannel(Radio_MenuContextIndex());

    if (context == NULL)
    {
        context = &g_ChannelVfoInfo.chVfoInfo[g_ChannelVfoInfo.switchAB];
    }

    return context;
}

extern U16 Radio_MenuContextChannelNumber(void)
{
    U16 channelNum;
    U8 monitorIndex = Radio_MenuContextIndex();

    if (monitorIndex < 2U)
    {
        channelNum = g_ChannelVfoInfo.channelNum[monitorIndex];
    }
    else
    {
        channelNum = g_monitorConfig.channelNum[monitorIndex - 2U];
    }

    return channelNum < 999U ? channelNum : 0U;
}

extern void Radio_MenuContextUpdateFrequencyPair(void)
{
    STR_CH_VFO_INFO *context = Radio_MenuContextGet();

    if (context->freqTx.frequency > context->freqRx.frequency)
    {
        context->freqDir = 1U;
        context->freqOffset = context->freqTx.frequency - context->freqRx.frequency;
    }
    else if (context->freqTx.frequency < context->freqRx.frequency)
    {
        context->freqDir = 2U;
        context->freqOffset = context->freqRx.frequency - context->freqTx.frequency;
    }
    else
    {
        context->freqDir = 0U;
        context->freqOffset = 0U;
    }
}

extern void Radio_MenuContextUpdateTxFrequency(void)
{
    STR_CH_VFO_INFO *context = Radio_MenuContextGet();

    if (context->freqDir == 1U)
    {
        context->freqTx.frequency = context->freqRx.frequency + context->freqOffset;
    }
    else if (context->freqDir == 2U)
    {
        context->freqTx.frequency = context->freqRx.frequency - context->freqOffset;
    }
    else
    {
        context->freqTx.frequency = context->freqRx.frequency;
    }
}

/* Frequency digits are stored as four two-digit BCD pairs, least
   significant pair first - the same layout used by LongIntoI2C(). */
static void Radio_EncodeFrequencyData(U32 frequency, U8 *dest)
{
    U8 i;
    U8 decimal;

    for (i = 0; i < 4U; i++)
    {
        decimal = (U8)(frequency % 100U);
        frequency /= 100U;
        dest[i] = (U8)changeIntToHex(decimal);
    }
}

/* Offset is stored as seven 10 Hz digits, not a null-terminated string. */
static void Radio_EncodeOffsetData(U32 offset, U8 *dest)
{
    U32 value = offset / 10U;
    U8 i;

    for (i = 7U; i != 0U; i--)
    {
        dest[i - 1U] = (U8)(value % 10U);
        value /= 10U;
    }
}

static void Radio_ApplyContextToChannelRecord(STR_CH_VFO_INFO *context,
                                              STR_CHANNEL *channel)
{
    Radio_EncodeFrequencyData(context->freqRx.frequency, (U8 *)&channel->rxFreq);
    Radio_EncodeFrequencyData(context->freqTx.frequency, (U8 *)&channel->txFreq);
    channel->rxDCSCTSNum = context->freqRx.dcsCtsNum;
    channel->txDCSCTSNum = context->freqTx.dcsCtsNum;
    /* The high nibble of txPower holds the scramble setting. */
    channel->txPower = (U8)((channel->txPower & 0xF0U) |
                            (context->txPower & 0x0FU));
    channel->chFlag3.Bit.b6 = context->wideNarrow ? 1 : 0;
    channel->chFlag3.Bit.b3 = context->busyLock ? 1 : 0;
    channel->chFlag3.Bit.spMute = context->spMute & 0x03U;
    channel->chFlag3.Bit.b0 = context->fhssFlag ? 1 : 0;
    channel->dtmfgroup = context->dtmfgroup;
    channel->pttID = context->pttIdMode;
}

extern void Radio_MenuContextReadChannelRecord(STR_CHANNEL *record, U8 *name)
{
    U16 channelNum = Radio_MenuContextChannelNumber();

    memset(record, 0x00, sizeof(*record));
    memset(name, 0x00, NAME_SIZE);

    SpiFlash_ReadBytes((U32)channelNum * CHAN_SIZE + CHAN_ADDR,
                       (U8 *)record, sizeof(STR_CHANNEL));
    SpiFlash_ReadBytes((U32)channelNum * CHAN_SIZE + CHAN_ADDR + NAME_ADDR_SHIFT,
                       name, NAME_SIZE);
    Radio_ApplyContextToChannelRecord(Radio_MenuContextGet(), record);
}

static void Radio_SaveMonitorChannelRecord(U8 monitorIndex)
{
    STR_CH_VFO_INFO *context = Radio_GetMonitorChannel(monitorIndex);
    STR_CHANNEL channel;
    U8 name[NAME_SIZE];
    U16 channelNum;

    if (context == NULL)
    {
        return;
    }

    channelNum = monitorIndex < 2U ? g_ChannelVfoInfo.channelNum[monitorIndex] :
                                     g_monitorConfig.channelNum[monitorIndex - 2U];
    if (channelNum >= 999U)
    {
        return;
    }

    SpiFlash_ReadBytes((U32)channelNum * CHAN_SIZE + CHAN_ADDR,
                       (U8 *)&channel, sizeof(channel));
    SpiFlash_ReadBytes((U32)channelNum * CHAN_SIZE + CHAN_ADDR + NAME_ADDR_SHIFT,
                       name, NAME_SIZE);

    Radio_ApplyContextToChannelRecord(context, &channel);
    memcpy(name, context->channelName, NAME_SIZE);

    Flash_SaveChannelData(channelNum, (U8 *)&channel, name);
}

static void Radio_SaveMonitorVfoRecord(U8 monitorIndex)
{
    STR_CH_VFO_INFO *context = Radio_GetMonitorChannel(monitorIndex);
    STR_VFOMODE *vfo;
    U8 vfoIndex;

    if (context == NULL)
    {
        return;
    }

    vfoIndex = monitorIndex < 2U ? monitorIndex : (U8)(monitorIndex - 2U);
    vfo = &g_ChannelVfoInfo.vfoInfo[vfoIndex];

    if (monitorIndex < 2U)
    {
        /* Monitor C/D keeps its own frequency in g_monitorConfig and only
           inherits the VFO settings record of the same A/B bank. */
        VfoFrequency2Buf(context->reverseFlag ? context->freqTx.frequency :
                                                context->freqRx.frequency,
                         vfo->freq, 8);
        vfo->STEP = context->freqStep;
    }

    vfo->rxDCSCTSNum = context->freqRx.dcsCtsNum;
    vfo->txDCSCTSNum = context->freqTx.dcsCtsNum;
    vfo->txPower = (U8)((vfo->txPower & 0xF0U) | (context->txPower & 0x0FU));
    vfo->vfoFlag.Bit.b6 = context->wideNarrow ? 1 : 0;
    vfo->vfoFlag.Bit.b0 = context->fhssFlag ? 1 : 0;
    vfo->spMute = context->spMute & 0x03U;
    vfo->dtmfgroup = (U8)((vfo->dtmfgroup & 0x1FU) | (context->freqDir << 5));
    Radio_EncodeOffsetData(context->freqOffset, vfo->Offset);

    Flash_SaveVfoData(vfoIndex);
}

extern void Radio_MenuContextSave(void)
{
    U8 monitorIndex = Radio_MenuContextIndex();
    STR_CH_VFO_INFO *context = Radio_MenuContextGet();

    if (context->chVfoMode == CHAN_MODE)
    {
        Radio_SaveMonitorChannelRecord(monitorIndex);
        if (monitorIndex < 2U)
        {
            /* Re-read the saved channel so the RAM copy cannot go stale (the
               power-off path also writes this record back to flash). */
            ChannleVfoDataInit(monitorIndex, 1);
        }
        else
        {
            Radio_MonitorConfigRefresh();
        }
        return;
    }

    if (monitorIndex >= 2U)
    {
        g_monitorConfig.frequency[monitorIndex - 2U] = context->freqRx.frequency;
        g_monitorConfig.step[monitorIndex - 2U] = context->freqStep;
        Flash_SaveRadioImfosData();
    }
    Radio_SaveMonitorVfoRecord(monitorIndex);

    if (monitorIndex >= 2U)
    {
        Radio_MonitorConfigRefresh();
    }
}
