#include "includes.h"

const U16 stepList[9] = {250,500,625,1000,1250,2000,2500,5000,10000};
//
const U8 MOD_LIST[10] = {0,25,50,75,100,0,25,50,75,25};

#define BAND_CONTROL_VERSION 0xA7
#define AIRBAND_MIN_FREQ     10800000UL
#define AIRBAND_MAX_FREQ     13600000UL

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

static Boolean Radio_GetVfoTuneLimits(Boolean isScan, U32 *minFreq, U32 *maxFreq)
{
    U8 band;

    if (isScan)
    {
        band = g_radioInform.vfoScanBand;
    }
    else
    {
        band = Radio_GetVfoBandForFrequency(g_CurrentVfo->freqRx.frequency);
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

void Radio_UpdateVfoBandFlag(void)
{
    U8 band;

    if (g_ChannelVfoInfo.chVfoInfo[g_ChannelVfoInfo.switchAB].chVfoMode != VFO_MODE)
    {
        return;
    }

    band = Radio_GetVfoBandForFrequency(g_CurrentVfo->freqRx.frequency);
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

void ChannelNumChangeRead(U8  isScan,U8  isTypeIn)
{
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

extern void CalculateVfoTxFreq(void)
{
    if(g_ChannelVfoInfo.chVfoInfo[g_ChannelVfoInfo.switchAB].freqDir == 1)
    {
        g_ChannelVfoInfo.chVfoInfo[g_ChannelVfoInfo.switchAB].freqTx.frequency = g_ChannelVfoInfo.chVfoInfo[g_ChannelVfoInfo.switchAB].freqRx.frequency + g_ChannelVfoInfo.chVfoInfo[g_ChannelVfoInfo.switchAB].freqOffset;
    }
    else if(g_ChannelVfoInfo.chVfoInfo[g_ChannelVfoInfo.switchAB].freqDir == 2)
    {
        g_ChannelVfoInfo.chVfoInfo[g_ChannelVfoInfo.switchAB].freqTx.frequency = g_ChannelVfoInfo.chVfoInfo[g_ChannelVfoInfo.switchAB].freqRx.frequency - g_ChannelVfoInfo.chVfoInfo[g_ChannelVfoInfo.switchAB].freqOffset;
    }
    else
    {
        g_ChannelVfoInfo.chVfoInfo[g_ChannelVfoInfo.switchAB].freqTx.frequency = g_ChannelVfoInfo.chVfoInfo[g_ChannelVfoInfo.switchAB].freqRx.frequency;
    }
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

extern void VfoFreqSave(void)
{
    U8  *buf;
    U32 tempFreq;

    buf = g_ChannelVfoInfo.vfoInfo[g_ChannelVfoInfo.switchAB].freq;
    if(g_ChannelVfoInfo.chVfoInfo[g_ChannelVfoInfo.switchAB].reverseFlag) 
    {
        tempFreq = g_ChannelVfoInfo.chVfoInfo[g_ChannelVfoInfo.switchAB].freqTx.frequency;
    }
    else
    {
        tempFreq = g_ChannelVfoInfo.chVfoInfo[g_ChannelVfoInfo.switchAB].freqRx.frequency;
    }

    VfoFrequency2Buf(tempFreq,buf,8);

    Flash_SaveVfoData(g_ChannelVfoInfo.switchAB);
}

extern void VfoFreqUp(U8  isScan)
{
    U32 minFreq;
    U32 maxFreq;
    U32 freq;
    U32 step;

    Radio_ReverseOff();

    if (!Radio_GetVfoTuneLimits(isScan, &minFreq, &maxFreq))
    {
        return;
    }

    freq = g_CurrentVfo->freqRx.frequency;
    step = stepList[g_CurrentVfo->freqStep];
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
    g_CurrentVfo->freqRx.frequency = freq;
    Radio_UpdateVfoBandFlag();

    CalculateVfoTxFreq();

    VfoFreqSave();
    RxReset();

    //
    DisplayRadioHome();

    DtmfClrMatchTimer();
}

extern void VfoFreqDown(U8  isScan)
{
    U32 minFreq;
    U32 maxFreq;
    U32 freq;
    U32 step;

    Radio_ReverseOff();

    if (!Radio_GetVfoTuneLimits(isScan, &minFreq, &maxFreq))
    {
        return;
    }

    freq = g_CurrentVfo->freqRx.frequency;
    step = stepList[g_CurrentVfo->freqStep];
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
    g_CurrentVfo->freqRx.frequency = freq;
    Radio_UpdateVfoBandFlag();

    CalculateVfoTxFreq();

    VfoFreqSave();
    RxReset(); 

    //
    DisplayRadioHome();

    DtmfClrMatchTimer();
}

extern void VfoFreqTypeIn(STR_INPUTBOX *input)
{
    U32 tempFreq;
    U8  temp;
    U8  i;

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
        //
        DualStandbyWorkOFF();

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
            g_ChannelVfoInfo.chVfoInfo[g_ChannelVfoInfo.switchAB].freqRx.frequency = tempFreq;
            Radio_UpdateVfoBandFlag();
            //
            CalculateVfoTxFreq();

            VfoFreqSave();
        }
        else
        {
            VoiceBroadcastWithBeepLock(vo_Cancel,BEEP_EXITMENU);
        }
        RxReset();

        //
        DisplayRadioHome();

        DtmfClrMatchTimer();
    }
}

extern void Radio_SwitchChannelOrVfo(void)
{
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
    U8 reverse;

    ResetInputBuf();
    DualStandbyWorkOFF();

    if( g_ChannelVfoInfo.chVfoInfo[g_ChannelVfoInfo.switchAB].freqDir == 0 )
    {
        BeepOut(BEEP_ERROR);
        return;
    }

    reverse = g_ChannelVfoInfo.chVfoInfo[g_ChannelVfoInfo.switchAB].reverseFlag;
    if(CheckFreqInRange(g_ChannelVfoInfo.chVfoInfo[g_ChannelVfoInfo.switchAB].freqTx.frequency) == TRUE)
    {
        reverse = (reverse + 1)%3;
        BeepOut(BEEP_FASTSW);

        g_ChannelVfoInfo.chVfoInfo[g_ChannelVfoInfo.switchAB].reverseFlag = reverse;   

        if(reverse == 1)
        {
            g_ChannelVfoInfo.chVfoInfo[g_ChannelVfoInfo.switchAB].rx = &g_ChannelVfoInfo.chVfoInfo[g_ChannelVfoInfo.switchAB].freqTx;
            g_ChannelVfoInfo.chVfoInfo[g_ChannelVfoInfo.switchAB].tx = &g_ChannelVfoInfo.chVfoInfo[g_ChannelVfoInfo.switchAB].freqRx;
        }
        else if(reverse == 2)
        {
            g_ChannelVfoInfo.chVfoInfo[g_ChannelVfoInfo.switchAB].rx = &g_ChannelVfoInfo.chVfoInfo[g_ChannelVfoInfo.switchAB].freqRx;
            g_ChannelVfoInfo.chVfoInfo[g_ChannelVfoInfo.switchAB].tx = &g_ChannelVfoInfo.chVfoInfo[g_ChannelVfoInfo.switchAB].freqRx;
        }
        else
        {
            g_ChannelVfoInfo.chVfoInfo[g_ChannelVfoInfo.switchAB].rx = &g_ChannelVfoInfo.chVfoInfo[g_ChannelVfoInfo.switchAB].freqRx;
            g_ChannelVfoInfo.chVfoInfo[g_ChannelVfoInfo.switchAB].tx = &g_ChannelVfoInfo.chVfoInfo[g_ChannelVfoInfo.switchAB].freqTx;
        }
    }
    else
    {
        Radio_ReverseOff(); 
        BeepOut(BEEP_NULL);
    }
    RxReset();
    DisplayHomePage();
}

extern void Radio_ReverseOff(void)
{
    g_ChannelVfoInfo.chVfoInfo[g_ChannelVfoInfo.switchAB].reverseFlag = 0;     
    g_ChannelVfoInfo.chVfoInfo[g_ChannelVfoInfo.switchAB].rx = &g_ChannelVfoInfo.chVfoInfo[g_ChannelVfoInfo.switchAB].freqRx;
    g_ChannelVfoInfo.chVfoInfo[g_ChannelVfoInfo.switchAB].tx = &g_ChannelVfoInfo.chVfoInfo[g_ChannelVfoInfo.switchAB].freqTx;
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
    DisplayHomePage();
}
