#include "includes.h"

#define DISPLAY_DBM_NOT_RECEIVING ((S16)32766)

const U8 *SignalLevelStr[] = 
{
    iconSingalEmpty,iconSingal1,iconSingal2,iconSingal3,iconSingalFull
};

#define DW_STATUS_Y             0
#define DW_METER_Y              10
#define DW_VFO_A_Y              18
#define DW_VFO_B_Y              42
#define DW_MEM_A_Y              18
#define DW_MEM_A_NAME_Y         26
#define DW_MEM_B_Y              42
#define DW_MEM_B_NAME_Y         50
#define DW_TEXT_AREA_X          8
#define DW_TEXT_AREA_WIDTH      104
#define DW_VFO_CHANNEL_X        13
#define DW_MEM_CHANNEL_X        10
#define DW_VFO_FREQ_X           43
#define DW_MEM_FREQ_X           46
#define DW_META_X               112
#define DW_RX_LABEL_X           112

static void DisplayDualWatchStatus(void)
{
    String mode[4] = "DW";
    String power[2];
    String offset[2];
    U8 tx = g_rfState == RF_TX;
    STR_CH_VFO_INFO *vfo;

    if (g_radioInform.dualRxFlag >= MONITOR_MODE_TRI)
    {
        vfo = Radio_GetMonitorChannel(DualStandbyGetPriorityTxIndex());
    }
    else
    {
        vfo = &g_ChannelVfoInfo.chVfoInfo[g_ChannelVfoInfo.switchAB];
    }
    if (vfo == NULL)
    {
        vfo = &g_ChannelVfoInfo.chVfoInfo[g_ChannelVfoInfo.switchAB];
    }

    if (g_radioInform.dualRxFlag == MONITOR_MODE_TRI)
    {
        memcpy(mode, "TW", 3);
    }
    else if (g_radioInform.dualRxFlag >= MONITOR_MODE_QUAD)
    {
        memcpy(mode, "QW", 3);
    }

    LCD_ClearArea(DW_STATUS_Y, 0, 108, 8);
    LCD_DisplayNumber(DW_STATUS_Y, 1, (U8 *)mode, LCD_DIS_NORMAL);

    power[0] = Radio_TxPowerChar(vfo->txPower);
    power[1] = '\0';
    LCD_DisplayNumber(DW_STATUS_Y, 19, (U8 *)power, LCD_DIS_NORMAL);

    offset[0] = '+';
    offset[1] = '\0';
    if (vfo->tx->frequency < vfo->rx->frequency)
    {
        offset[0] = '-';
    }
    if (vfo->tx->frequency != vfo->rx->frequency)
    {
        LCD_DisplayNumber(DW_STATUS_Y, 31, (U8 *)offset, LCD_DIS_NORMAL);
    }

    {
        U8 toneType = (vfo->rx->dcsCtsType != SUBAUDIO_NONE) ?
                          vfo->rx->dcsCtsType : vfo->tx->dcsCtsType;
        if (toneType == SUBAUDIO_CTS)
        {
            LCD_DisplayNumber(DW_STATUS_Y, 43, (U8 *)"C", LCD_DIS_NORMAL);
        }
        else if (toneType == SUBAUDIO_DCS_N || toneType == SUBAUDIO_DCS_I)
        {
            LCD_DisplayNumber(DW_STATUS_Y, 43, (U8 *)"D", LCD_DIS_NORMAL);
        }
        else if (toneType != SUBAUDIO_NONE)
        {
            LCD_DisplayNumber(DW_STATUS_Y, 43, (U8 *)"T", LCD_DIS_NORMAL);
        }
    }
    if (g_radioInform.voxSwitch)
    {
        LCD_DisplayPicture(DW_STATUS_Y, 55, ICON_VOX_SIZEX,
                           ICON_VOX_SIZEY, iconVox, LCD_DIS_NORMAL);
    }
    if (g_radioInform.dtmfTone)
    {
        LCD_DisplayPicture(DW_STATUS_Y, 67, ICON_DTMF_SIZEX,
                           ICON_DTMF_SIZEY, iconDTMF, LCD_DIS_NORMAL);
    }
    DisplayUpdateLockFlag(0);
}

extern void DisplayProgrom(void)
{
    LCD_ClearFullBuf();
    LCD_DisplayPicture(8,48,ICON_PROG_SIZEX,ICON_PROG_SIZEY,iconProgrom,LCD_DIS_NORMAL);
    LCD_DisplayText(42,24, (U8 *)"Program...", FONTSIZE_16x16,LCD_DIS_NORMAL);
    LCD_UpdateFullScreen();

    //
    LCD_BackLightSetOn();
}

extern void DisplayUpdateLockFlag(U8 UpdateF)
{
    if(g_radioInform.keyLock)
    {
        LCD_DisplayPicture(0,86,ICON_LOCK_SIZEX,ICON_LOCK_SIZEY,iconLock,LCD_DIS_NORMAL);
    }
    else
    {
        LCD_ClearArea(0,86,ICON_LOCK_SIZEX,ICON_LOCK_SIZEY);
    }

    /* Redraw the battery indicator so toggling the lock never erases it. */
    DisplayBattaryFlag(0);

    if(UpdateF)
    {
        LCD_UpdateStateBar();
    }
}

extern void DisplayStateBar(void)
{
    U8 reverse;

    LCD_ClearStateBar();

    reverse = g_ChannelVfoInfo.chVfoInfo[g_ChannelVfoInfo.switchAB].reverseFlag;

    //ʾطͼ
    if(g_radioInform.voxSwitch)
    {
        LCD_DisplayPicture(0,34,ICON_VOX_SIZEX,ICON_VOX_SIZEY,iconVox,LCD_DIS_NORMAL);
    }

    //ʾ˫Ƶغͼ
    if(g_radioInform.dualRxFlag != MONITOR_MODE_SINGLE)
    {
        LCD_DisplayPicture(0,67,ICON_DUAL_SIZEX,ICON_DUAL_SIZEY,iconDual,LCD_DIS_NORMAL);
    }

    //ʾͼ
    DisplayUpdateLockFlag(0);

    //ʾͼ
    if(g_radioInform.dtmfTone)
    {
        LCD_DisplayPicture(0,17,ICON_DTMF_SIZEX,ICON_DTMF_SIZEY,iconDTMF,LCD_DIS_NORMAL);
    }

    /* CTCSS/DCS tone indication on the status bar (single watch). */
    if (g_radioInform.dualRxFlag == MONITOR_MODE_SINGLE)
    {
        STR_CH_VFO_INFO *vfo = &g_ChannelVfoInfo.chVfoInfo[g_ChannelVfoInfo.switchAB];
        U8 toneType = (vfo->rx->dcsCtsType != SUBAUDIO_NONE) ?
                          vfo->rx->dcsCtsType : vfo->tx->dcsCtsType;
        if (toneType == SUBAUDIO_CTS)
        {
            LCD_DisplayNumber(0, 29, (U8 *)"C", LCD_DIS_NORMAL);
        }
        else if (toneType == SUBAUDIO_DCS_N || toneType == SUBAUDIO_DCS_I)
        {
            LCD_DisplayNumber(0, 29, (U8 *)"D", LCD_DIS_NORMAL);
        }
        else if (toneType != SUBAUDIO_NONE)
        {
            LCD_DisplayNumber(0, 29, (U8 *)"T", LCD_DIS_NORMAL);
        }
    }

    /*Ƶܱ־*/
    if(reverse == 2)
    {
        LCD_DisplayPicture(0,1,ICON_UNNET_SIZEX,ICON_UNNET_SIZEY,iconUnNet,LCD_DIS_NORMAL);
    }
    else if(reverse == 1)
    {
        LCD_DisplayPicture(0,1,ICON_REVERSE_SIZEX,ICON_REVERSE_SIZEY,iconReverse,LCD_DIS_NORMAL);
    }
    else
    {
    }    

    if (g_radioInform.dualRxFlag)
    {
        DisplayDualWatchStatus();
    }
    DisplayBattaryFlag(0);

    LCD_UpdateStateBar();
}

extern void TranStrToMiddle(String  *targeBuf,String *sourceBuf,U8 len)
{
    if (strlen(sourceBuf) >= len)
    {
        memcpy(targeBuf,sourceBuf,len);
    }else
    {
        memset(targeBuf,' ',len);
        memcpy(&targeBuf[(len-strlen(sourceBuf))/2],sourceBuf,strlen(sourceBuf));
    }
}

Boolean FillChannelName2Buf(U8 *src,String *dest)
{
    U8 i;
    String buf[13] = {0};

    if(src[0] == 0xFF || src[0] == 0x00)
    {
       return FALSE;
    }

    for(i=0;i<12;i++)
    {
        if(src[i] == 0xFF || src[i] == 0x00)
        {
            break;
        }
        buf[i] = src[i];
    }
    TranStrToMiddle(dest,buf,12);
	dest[12] = '\0';

    return TRUE;
}

extern void DisplayChannelNum(U16 currNum,U8 disAB)
{
    U8 buf[7] = {0},posY;

    if(0XFFFF == currNum)
    {
        sprintf((String *)buf,"VFO");
    }
    else
    {
        sprintf((String *)buf,"M%3u",(unsigned int)currNum+1U);
    }

    if(g_radioInform.dualRxFlag == MONITOR_MODE_SINGLE ||
       g_radioInform.dualRxFlag >= MONITOR_MODE_TRI)
    {
        posY = 47;
    }
    else
    {
        if(disAB == 0)
        {
            posY = 21;
        }
        else
        {
            posY = 49;
        }
    }
    LCD_ClearArea( posY, 24, 5, 7);
    LCD_DisplayBoldNum6X7(posY,1,buf);
}

extern void DisplayCurFreq(U8 posx,U8 posy,U32 freq)
{
    String freqBuf[12] = {0};
    U8 fontBuf[3] ={0};

        sprintf(freqBuf,"%03lu.%05lu",(unsigned long)(freq/100000U),
            (unsigned long)(freq%100000U));

    memcpy(fontBuf,&freqBuf[7],2);
    freqBuf[7] = 0;
    fontBuf[2] = 0;

    LCD_DisplayBoldNum12X13(posy,posx,(U8 *)freqBuf);
    LCD_DisplayBoldNum6X7(posy + 6,posx+85,fontBuf);
}

extern void DisplayCurFreq6X7(U8 posx,U8 posy,U32 freq)
{
    String freqBuf[12] = {0};

        sprintf(freqBuf,"%03lu.%05lu",(unsigned long)(freq/100000U),
            (unsigned long)(freq%100000U));
    freqBuf[9] = 0;

    LCD_DisplayBoldNum6X7(posy,posx,(U8 *)freqBuf);
}

extern void DisplayUpdateChFlag(U8 disAB)
{
    U8 ctsType;
    U8 posY = 0;

    if(g_radioInform.dualRxFlag == MONITOR_MODE_SINGLE ||
       g_radioInform.dualRxFlag >= MONITOR_MODE_TRI)
    {
        posY = 31;
    }
    else
    {
        if(disAB == 0)
        {//ʾڲ
            posY = 29;
        }
        else
        {//Bʱʾͼλ
            posY = 57;
        }
    }

    if(g_ChannelVfoInfo.chVfoInfo[disAB].txPower == 1)
    {
        LCD_DisplayPicture(posY,46,ICON_DTXPWR_SIZEX,ICON_DTXPWR_SIZEY,iconPowerL,0);
    }
    else if(g_ChannelVfoInfo.chVfoInfo[disAB].txPower == 2)
    {
        LCD_DisplayPicture(posY,46,ICON_DTXPWR_SIZEX,ICON_DTXPWR_SIZEY,iconPowerM,0);
    }
    else
    {
        LCD_DisplayPicture(posY,46,ICON_DTXPWR_SIZEX,ICON_DTXPWR_SIZEY,iconPowerH,0);
    }

    /*ʾխ־*/
    if(g_ChannelVfoInfo.chVfoInfo[disAB].wideNarrow)
    {
        LCD_DisplayPicture(posY,65,ICON_NARROW_SIZEX,ICON_NARROW_SIZEY,iconNarrow,LCD_DIS_NORMAL);
    }
    else
    {
        LCD_ClearArea(posY,65,ICON_NARROW_SIZEX,ICON_NARROW_SIZEY);
    }

    /*ʾAM־*/
    if(g_ChannelVfoInfo.chVfoInfo[disAB].rx->frequency >= 10800000 && g_ChannelVfoInfo.chVfoInfo[disAB].rx->frequency < 13600000 )
    {
        LCD_ClearArea(posY,85,ICON_QT_SIZEX,ICON_QT_SIZEY);
        LCD_DisplayPicture(posY,85,ICON_AM_SIZEX,ICON_AM_SIZEY,iconAM,LCD_DIS_NORMAL);

        //AMģʽ Ƶ Ƶ ƵЧ
        LCD_ClearArea(posY,55,ICON_ADDSUB_SIZEX,ICON_ADDSUB_SIZEY);
        return;
    }
    else
    {
        if(g_ChannelVfoInfo.chVfoInfo[disAB].spMute == 1)
        {
            LCD_DisplayPicture(posY,85,ICON_QT_SIZEX,ICON_QT_SIZEY,iconQT_DTMF,LCD_DIS_NORMAL);
        }
        else
        {
            LCD_ClearArea(posY,85,ICON_QT_SIZEX,ICON_QT_SIZEY);
        }
    }

    /*ʾƵ*/
    if(g_rfState == RF_RX)
    {
        ctsType = g_ChannelVfoInfo.chVfoInfo[disAB].rx->dcsCtsType;
    }
    else
    {
        ctsType = g_ChannelVfoInfo.chVfoInfo[disAB].tx->dcsCtsType;
    }

	if(ctsType == SUBAUDIO_NONE)
	{
        LCD_ClearArea(posY,26,ICON_DCS_SIZEX,ICON_DCS_SIZEY);
	}
	else if(ctsType == SUBAUDIO_CTS)
	{
        LCD_DisplayPicture(posY,26,ICON_DCS_SIZEX,ICON_DCS_SIZEY,iconCtcss,LCD_DIS_NORMAL);
	}
	else 
	{
        LCD_DisplayPicture(posY,26,ICON_DCS_SIZEX,ICON_DCS_SIZEY,iconDcs,LCD_DIS_NORMAL);
	}

	/*ʾƵƵ*/
	if(g_ChannelVfoInfo.chVfoInfo[disAB].freqDir == 1)
	{
		LCD_DisplayPicture(posY,55,ICON_ADDSUB_SIZEX,ICON_ADDSUB_SIZEY,iconAdd,LCD_DIS_NORMAL);
	}
	else if(g_ChannelVfoInfo.chVfoInfo[disAB].freqDir == 2)
	{
		LCD_DisplayPicture(posY,55,ICON_ADDSUB_SIZEX,ICON_ADDSUB_SIZEY,iconSub,LCD_DIS_NORMAL);
	}
	else
	{
		LCD_ClearArea(posY,55,ICON_ADDSUB_SIZEX,ICON_ADDSUB_SIZEY);
	}

	/*ʾƵ־*/
	if(g_ChannelVfoInfo.chVfoInfo[disAB].fhssFlag)
	{
		LCD_DisplayPicture(posY,75,ICON_FHSS_SIZEX,ICON_FHSS_SIZEY,iconFhss,LCD_DIS_NORMAL);
	}
	else
	{
		LCD_ClearArea(posY,75,ICON_FHSS_SIZEX,ICON_FHSS_SIZEY);
	}

	if(g_ChannelVfoInfo.chVfoInfo[disAB].scarmble)
	{
		LCD_DisplayPicture(posY,109,ICON_SCR_SIZEX,ICON_SCR_SIZEY,iconScr,LCD_DIS_NORMAL);
	}
	else
	{
		LCD_ClearArea(posY,109,ICON_SCR_SIZEX,ICON_SCR_SIZEY);
	}
}

extern void DisplayChannelMsg(U8 disMode,U8 disAB, U8 txOrRx)
{
    String nameBuf[16] = {0};
    U8 ypox,clrY;
    U16 chNum;

    if(disAB == 0)
    {	
        if(g_radioInform.dualRxFlag == MONITOR_MODE_SINGLE ||
           g_radioInform.dualRxFlag >= MONITOR_MODE_TRI)
        {
            ypox = 39;
            disMode = CH_DISFREQ;
            clrY = 39;
        }
        else     
        {
            if(disMode == CH_DISNAME_FREQ)
			{
			    ypox = 8;
			}
            else if(disMode == CH_DISNAME)
            {
                ypox = 11;
            }
            else
            {
                ypox = 14;
            }
            clrY = 12;
        }
        chNum = g_ChannelVfoInfo.channelNum[0];   
    }
    else
    {
        if(g_radioInform.dualRxFlag == MONITOR_MODE_SINGLE)
        {
            ypox = 39;
            disMode = CH_DISFREQ;
            clrY = 39;
        }
        else
        {
            if(disMode == CH_DISNAME_FREQ)
			{
			    ypox = 36;
			}
            else if(disMode == CH_DISNAME)
            {
                ypox = 39;
            }
            else
            {
                ypox = 42;
            }
            clrY = 40;
        }
        chNum = g_ChannelVfoInfo.channelNum[1];  
    }

    if(g_sysRunPara.sysRunMode == MODE_SCAN)
    {
        chNum = g_ChannelVfoInfo.currentChannelNum;
    }

    LCD_ClearArea(clrY-4, 30, 98,21);

    if(disMode == CH_DISNAME_FREQ)
    {
        if(FillChannelName2Buf(g_ChannelVfoInfo.chVfoInfo[disAB].channelName,nameBuf) == TRUE)
        {
            LCD_DisplayText(ypox,30,(U8 *)nameBuf,FONTSIZE_12x12,LCD_DIS_NORMAL);
        }
        else
        {
            LCD_DisplayText(ypox,30,(U8 *)"   No Name  ",FONTSIZE_12x12,LCD_DIS_NORMAL);
        }

        if(txOrRx == DIS_TX)
        {
            DisplayCurFreq6X7(40,ypox+13,g_ChannelVfoInfo.chVfoInfo[disAB].tx->frequency);
        }
        else
        {
            DisplayCurFreq6X7(40,ypox+13,g_ChannelVfoInfo.chVfoInfo[disAB].rx->frequency);
        }
    }
    else if(disMode == CH_DISNAME && FillChannelName2Buf(g_ChannelVfoInfo.chVfoInfo[disAB].channelName,nameBuf) == TRUE)
    {//ʾŵ
        LCD_DisplayText(ypox,30,(U8 *)nameBuf,FONTSIZE_16x16,LCD_DIS_NORMAL);
    }
    else if(disMode == CH_DISCHNUM)
    {
        //ʾ
        memset(nameBuf, ' ', 12);
		nameBuf[12] = '\0';
        LCD_DisplayText(ypox-2,30,(U8 *)nameBuf,FONTSIZE_16x16,LCD_DIS_NORMAL);

        sprintf((String *)(nameBuf)," CH-%03d",chNum+1);			
	    LCD_DisplayBoldNum12X13(ypox,30,(U8 *)nameBuf);
    }
    else
    {//ʾŵƵ
		if(txOrRx == DIS_TX)
        {
            DisplayCurFreq(30,ypox,g_ChannelVfoInfo.chVfoInfo[disAB].tx->frequency);
        }
        else
        {
            DisplayCurFreq(30,ypox,g_ChannelVfoInfo.chVfoInfo[disAB].rx->frequency);
        }
    }
    //ʾŵ־
    DisplayUpdateChFlag(disAB);
}

extern void DisplayChannelName(U8 disAB)
{
    String nameBuf[16] = {0};

    if(g_ChannelVfoInfo.chVfoInfo[disAB].chVfoMode == VFO_MODE)
    {
        if(disAB)
        {
            sprintf(nameBuf,"   VFO B   ");
        }
        else
        {
            sprintf(nameBuf,"   VFO A   ");
        }
    }
    else
    {
        if(FillChannelName2Buf(g_ChannelVfoInfo.chVfoInfo[disAB].channelName,nameBuf) == FALSE)
        {
            memset(nameBuf,' ',12);
        }
    }

    LCD_DisplayText(14,16,(U8 *)nameBuf,FONTSIZE_16x16,LCD_DIS_NORMAL);
}

static void DisplaySingleWatchMeterDbm(U8 level, U8 tx, U8 update, S16 dbm)
{
    U8 i;
    U8 filled;
    U8 x;
    String label[4];
    String dbmLabel[8];

    if (level > 9)
    {
        level = 9;
    }

    if (tx)
    {
        memcpy(label, "TX", 3);
        filled = 10;
    }
    else
    {
        sprintf(label, "S%u", level);
        filled = level;
    }

    SC5260_ClearArea(DW_METER_Y, 22, 76, 8, 0);
    SC5260_ClearArea(DW_METER_Y, 98, 30, 8, 0);
    LCD_DisplayNumber(DW_METER_Y, 22, (U8 *)label, LCD_DIS_NORMAL);
    if (dbm == DISPLAY_DBM_NOT_RECEIVING)
    {
        dbmLabel[0] = '\0';
    }
    else if (dbm == SIGNAL_DBM_INVALID)
    {
        memcpy(dbmLabel, "---", 4);
    }
    else
    {
        snprintf(dbmLabel, sizeof(dbmLabel), "%d", dbm);
    }
    LCD_DisplayNumber(DW_METER_Y, 98, (U8 *)dbmLabel, LCD_DIS_NORMAL);

    for (i = 0; i < 10; i++)
    {
        x = 38 + i * 6;
        if (i < filled)
        {
            SC5260_ClearArea(DW_METER_Y + 1, x, 5, 5, 1);
        }
        else
        {
            LCD_DrawRectangle(DW_METER_Y + 1, x, 5, 5, 0);
        }
    }

    if (update)
    {
        LCD_UpdateWorkAre();
    }
}

static void DisplaySingleWatchMeter(U8 level, U8 tx, U8 update)
{
    DisplaySingleWatchMeterDbm(level, tx, update, DISPLAY_DBM_NOT_RECEIVING);
}

static U8 CopySingleWatchName(const U8 *source, String *dest)
{
    U8 i = 0;
    U8 j = 0;
    U8 width = 0;

    while (i < 12 && source[i] != 0xFF && source[i] != 0x00)
    {
        if (source[i] >= 0xA1 && i + 1 < 12 &&
            source[i + 1] != 0xFF && source[i + 1] != 0x00)
        {
            dest[j++] = source[i++];
            dest[j++] = source[i++];
            width += 12;
        }
        else
        {
            dest[j++] = source[i++];
            width += 6;
        }
    }
    dest[j] = '\0';
    return width;
}

static void FormatSingleWatchCode(const STR_FREQINFO *freq, String *code)
{
    U32 codeNum = freq->dcsCtsNum;

    if (freq->dcsCtsType == SUBAUDIO_CTS)
    {
        sprintf(code, "CT%lu.%lu", (unsigned long)(codeNum / 10),
                (unsigned long)(codeNum % 10));
    }
    else if (freq->dcsCtsType == SUBAUDIO_DCS_N || freq->dcsCtsType == SUBAUDIO_DCS_I)
    {
        U16 tableIndex;
        if (codeNum >= 1 && codeNum <= 105)
        {
            tableIndex = (U16)(codeNum - 1);
        }
        else if (codeNum >= 106 && codeNum <= 210)
        {
            tableIndex = (U16)(codeNum - 106);
        }
        else
        {
            sprintf(code, "DCS---");
            return;
        }

        sprintf(code, "D%03o%c", DCS_TAB[tableIndex],
            freq->dcsCtsType == SUBAUDIO_DCS_I ? 'I' : 'N');
    }
    else
    {
        sprintf(code, "OFF");
    }
}

static void DisplaySingleWatchConfig(void)
{
    String rxCode[12] = {0};
    String txCode[12] = {0};
    String codeLine[12] = {0};
    String offsetLine[12] = {0};
    U32 rxFrequency = g_CurrentVfo->rx->frequency;
    U32 txFrequency = g_CurrentVfo->tx->frequency;
    U32 offset;
    U8 offsetX;
    U8 sameCode;

    FormatSingleWatchCode(g_CurrentVfo->rx, rxCode);
    FormatSingleWatchCode(g_CurrentVfo->tx, txCode);
    if (g_CurrentVfo->rx->dcsCtsType == SUBAUDIO_CTS)
    {
        memmove(rxCode, rxCode + 2, strlen(rxCode + 2) + 1);
    }
    if (g_CurrentVfo->tx->dcsCtsType == SUBAUDIO_CTS)
    {
        memmove(txCode, txCode + 2, strlen(txCode + 2) + 1);
    }
    sameCode = (g_CurrentVfo->rx->dcsCtsType == g_CurrentVfo->tx->dcsCtsType &&
                g_CurrentVfo->rx->dcsCtsNum == g_CurrentVfo->tx->dcsCtsNum);

    SC5260_ClearArea(40, 0, 128, 16, 0);
    if (sameCode)
    {
        snprintf(txCode, sizeof(txCode), "%s", rxCode);
    }
    snprintf(codeLine, sizeof(codeLine), "RX: %s", rxCode);
    LCD_DisplayNumber(40, 2, (U8 *)codeLine, LCD_DIS_NORMAL);
    snprintf(codeLine, sizeof(codeLine), "TX: %s", txCode);
    LCD_DisplayNumber(48, 2, (U8 *)codeLine, LCD_DIS_NORMAL);
    LCD_DisplayNumber(40, 92, (U8 *)"OFFSET", LCD_DIS_NORMAL);

    if (txFrequency >= rxFrequency)
    {
        offset = txFrequency - rxFrequency;
        sprintf(offsetLine, "+%lu.%03lu", (unsigned long)(offset / 100000),
            (unsigned long)((offset % 100000) / 100));
    }
    else
    {
        offset = rxFrequency - txFrequency;
        sprintf(offsetLine, "-%lu.%03lu", (unsigned long)(offset / 100000),
            (unsigned long)((offset % 100000) / 100));
    }

    if (offset == 0)
    {
        snprintf(offsetLine, sizeof(offsetLine), "SIMPLEX");
        offsetX = 86;
    }
    else
    {
        offsetX = 86;
    }
    LCD_DisplayNumber(48, offsetX, (U8 *)offsetLine, LCD_DIS_NORMAL);
}

extern void DisplaySingleWatchSignal(U8 level)
{
    if (g_radioInform.dualRxFlag == MONITOR_MODE_SINGLE &&
        g_sysRunPara.sysRunMode == MODE_MAIN)
    {
        DisplaySingleWatchMeter(level, 0, 1);
    }
}

extern void DisplaySingleWatchSignalDbm(U8 level, S16 dbm)
{
    if (g_radioInform.dualRxFlag == MONITOR_MODE_SINGLE &&
        g_sysRunPara.sysRunMode == MODE_MAIN)
    {
        DisplaySingleWatchMeterDbm(level, 0, 1, dbm);
    }
}

extern void DisplayDualWatchSignal(U8 level)
{
    if (g_radioInform.dualRxFlag != MONITOR_MODE_SINGLE &&
        g_sysRunPara.sysRunMode == MODE_MAIN)
    {
        if (g_radioInform.dualRxFlag == MONITOR_MODE_DUAL)
        {
            DisplayDualWatchRxIndicator();
        }
        DisplaySingleWatchMeter(level, 0, 1);
    }
}

extern void DisplayDualWatchSignalDbm(U8 level, S16 dbm)
{
    if (g_radioInform.dualRxFlag != MONITOR_MODE_SINGLE &&
        g_sysRunPara.sysRunMode == MODE_MAIN)
    {
        if (g_radioInform.dualRxFlag == MONITOR_MODE_DUAL)
        {
            DisplayDualWatchRxIndicator();
        }
        DisplaySingleWatchMeterDbm(level, 0, 1, dbm);
    }
}

#if SQL_DEBUG_OVERLAY
/*
 * Debug overlay (SQL_DEBUG_OVERLAY = 1), refreshed from App_100msTask():
 *   O = sqlOpenThreshold, C = sqlCloseThreshold   (REG_78H counts)
 *   R = raw Rfic_GetRssiVal(), F = filtered Rfic_GetSqlRssiVal()
 * It is drawn on the bottom line only, so the S Meter / dBm meter rows are
 * never touched, and only on the main screen so menus stay readable.
 */
extern void DisplaySquelchDebugOverlay(void)
{
    String buf[24];

    if (g_sysRunPara.sysRunMode != MODE_MAIN)
    {
        return;
    }

    snprintf(buf, sizeof(buf), "O%u C%u R%u F%u",
             (unsigned int)Rfic_GetSqlThreshold(0),
             (unsigned int)Rfic_GetSqlThreshold(1),
             (unsigned int)Rfic_GetRssiVal(),
             (unsigned int)Rfic_GetSqlRssiVal());

    SC5260_ClearArea(56, 0, 128, 8, 0);
    LCD_DisplayNumber(56, 0, (U8 *)buf, LCD_DIS_NORMAL);
    LCD_UpdateWorkAre();
}
#endif

extern void DisplayDualWatchResetMeter(void)
{
    if (g_radioInform.dualRxFlag != MONITOR_MODE_SINGLE &&
        g_sysRunPara.sysRunMode == MODE_MAIN)
    {
        DisplaySingleWatchMeter(0, 0, 1);
    }
}

static void DisplayDualWatchChannel(U8 channel, U8 row, U8 tx)
{
    String channelBuf[8] = {0};
    String frequencyBuf[12] = {0};
    U8 textWidth;
    U32 frequency;
    STR_CH_VFO_INFO *vfo = &g_ChannelVfoInfo.chVfoInfo[channel];

    if (vfo->chVfoMode == VFO_MODE)
    {
        sprintf(channelBuf, "CH %c", channel ? 'B' : 'A');
    }
    else
    {
        sprintf(channelBuf, "CH%03u",
                (unsigned int)g_ChannelVfoInfo.channelNum[channel] + 1U);
    }
    LCD_ClearArea(row, 0, 8, 7);
    /*
     * switchAB is the channel PTT will use.  The selector must remain
     * visible on the receive/home screen; tx only selects the frequency
     * source used while rendering an active transmission.
     */
    if (channel == g_ChannelVfoInfo.switchAB)
    {
        LCD_DisplayPicture(row, 0, ICON_TX_ARROW_SIZEX, ICON_TX_ARROW_SIZEY,
                           iconTxArrow, LCD_DIS_NORMAL);
    }
    LCD_ClearArea(row, DW_TEXT_AREA_X, DW_TEXT_AREA_WIDTH, 8);
    textWidth = vfo->chVfoMode == VFO_MODE ? 24 : 30;
    textWidth += 6 + 63;
    LCD_DisplayNumber(row,
                     DW_TEXT_AREA_X + (DW_TEXT_AREA_WIDTH - textWidth) / 2,
                     (U8 *)channelBuf, LCD_DIS_NORMAL);

    frequency = (tx && channel == g_ChannelVfoInfo.switchAB) ?
                vfo->tx->frequency : vfo->rx->frequency;
    sprintf(frequencyBuf, "%03lu.%05lu",
            (unsigned long)(frequency / 100000U),
            (unsigned long)(frequency % 100000U));
    LCD_DisplayBoldNum6X7(row,
                          vfo->chVfoMode == VFO_MODE ?
                          DW_VFO_FREQ_X : DW_MEM_FREQ_X,
                          (U8 *)frequencyBuf);

    LCD_ClearArea(row, DW_META_X, 16, 7);
    if (!tx && g_ChannelVfoInfo.dualAB == channel &&
        g_sysRunPara.rfRxFlag.rxReceived == ON)
    {
        LCD_DisplayNumber(row, DW_RX_LABEL_X, (U8 *)"RX", LCD_DIS_NORMAL);
    }
    else if (!tx && vfo->rx->frequency >= 10800000U &&
        vfo->rx->frequency < 13600000U)
    {
        LCD_DisplayPicture(row, DW_META_X, ICON_AM_SIZEX, ICON_AM_SIZEY,
                           iconAM, LCD_DIS_NORMAL);
    }
    else if (!tx && vfo->wideNarrow)
    {
        LCD_DisplayPicture(row, DW_META_X, ICON_NARROW_SIZEX,
                           ICON_NARROW_SIZEY, iconNarrow, LCD_DIS_NORMAL);
    }
}

static void DisplayDualWatchName(U8 channel, U8 row)
{
    String name[13] = {0};
    U8 nameWidth;
    U8 nameX;

    LCD_ClearArea(row, DW_TEXT_AREA_X, DW_TEXT_AREA_WIDTH, 8);
    if (g_ChannelVfoInfo.chVfoInfo[channel].chVfoMode == CHAN_MODE &&
        FillChannelName2Buf(g_ChannelVfoInfo.chVfoInfo[channel].channelName, name))
    {
        nameWidth = strlen((char *)name) * 6;
        nameX = DW_TEXT_AREA_X + (DW_TEXT_AREA_WIDTH - nameWidth) / 2;
        LCD_DisplayNumber(row, nameX, (U8 *)name, LCD_DIS_NORMAL);
    }
}

static U8 DisplayMonitorPriorityIndex(void)
{
    if (g_radioInform.dualRxFlag >= MONITOR_MODE_TRI)
    {
        return DualStandbyGetPriorityTxIndex();
    }
    return g_ChannelVfoInfo.switchAB;
}

static Boolean DisplayMonitorIsReceiving(U8 monitorIndex)
{
    return (g_radioInform.dualRxFlag >= MONITOR_MODE_TRI &&
            g_sysRunPara.sysRunMode == MODE_MAIN &&
            g_rfState == RF_RX &&
            g_rfRxState == WAIT_RXEND &&
            g_sysRunPara.rfRxFlag.rxReceiveOn == ON &&
            dualStandby.monitorIndex == monitorIndex) ? TRUE : FALSE;
}

static U8 DisplayDualWatchInputRow(void)
{
    if (g_ChannelVfoInfo.chVfoInfo[0].chVfoMode == VFO_MODE &&
        g_ChannelVfoInfo.chVfoInfo[1].chVfoMode == VFO_MODE)
    {
        return g_ChannelVfoInfo.switchAB ? DW_VFO_B_Y : DW_VFO_A_Y;
    }

    return g_ChannelVfoInfo.switchAB ? DW_MEM_B_Y : DW_MEM_A_Y;
}

static U8 DisplayDualWatchInputFrequencyX(void)
{
    return g_ChannelVfoInfo.chVfoInfo[g_ChannelVfoInfo.switchAB].chVfoMode ==
                   VFO_MODE ?
               DW_VFO_FREQ_X :
               DW_MEM_FREQ_X;
}

static U8 DisplayDualWatchInputChannelX(void)
{
    return g_ChannelVfoInfo.chVfoInfo[g_ChannelVfoInfo.switchAB].chVfoMode ==
                   VFO_MODE ?
               DW_VFO_CHANNEL_X :
               DW_MEM_CHANNEL_X;
}

static void DisplayDualWatchHome(U8 tx)
{
    SC5260_ClearArea(9, 0, 128, 55, 0);
    DisplayDualWatchStatus();
    DisplaySingleWatchMeter(0, tx, 0);
    if (g_ChannelVfoInfo.chVfoInfo[0].chVfoMode == VFO_MODE &&
        g_ChannelVfoInfo.chVfoInfo[1].chVfoMode == VFO_MODE)
    {
        DisplayDualWatchChannel(0, DW_VFO_A_Y, tx);
        DisplayDualWatchChannel(1, DW_VFO_B_Y, tx);
    }
    else
    {
        DisplayDualWatchChannel(0, DW_MEM_A_Y, tx);
        DisplayDualWatchName(0, DW_MEM_A_NAME_Y);
        DisplayDualWatchChannel(1, DW_MEM_B_Y, tx);
        DisplayDualWatchName(1, DW_MEM_B_NAME_Y);
    }
}

static void DisplayMonitorEntry(U8 monitorIndex, U8 row, U8 tx)
{
    String line[22] = {0};
    String name[13] = {0};
    U16 channelNum;
    U32 frequency;
    STR_CH_VFO_INFO *channel;
    U8 nameLen;
    U8 nameLimit;
    Boolean receiving;

    LCD_ClearArea(row, 0, 128, 8);
    if (monitorIndex == DisplayMonitorPriorityIndex())
    {
        LCD_DisplayPicture(row, 0, ICON_TX_ARROW_SIZEX, ICON_TX_ARROW_SIZEY,
                           iconTxArrow, LCD_DIS_NORMAL);
    }
    receiving = DisplayMonitorIsReceiving(monitorIndex);

    channel = Radio_GetMonitorChannel(monitorIndex);
    if (channel == NULL)
    {
        if (monitorIndex >= 2 &&
            g_monitorConfig.sourceMode[monitorIndex - 2U] == CHAN_MODE)
        {
            channelNum = g_monitorConfig.channelNum[monitorIndex - 2U];
            snprintf(line, sizeof(line), "CH%03u unavailable",
                     (unsigned int)(channelNum + 1U));
        }
        else
        {
            snprintf(line, sizeof(line), "VFO %c unavailable",
                     (monitorIndex == 2) ? 'C' : 'D');
        }
        LCD_DisplayNumber(row, 10, (U8 *)line, LCD_DIS_NORMAL);
        return;
    }

    if (channel->chVfoMode == CHAN_MODE)
    {
        if (monitorIndex < 2)
        {
            channelNum = g_ChannelVfoInfo.channelNum[monitorIndex];
        }
        else
        {
            channelNum = g_monitorConfig.channelNum[monitorIndex - 2U];
        }
        snprintf(line, sizeof(line), "CH%03u ",
                 (unsigned int)(channelNum + 1U));
        if (FillChannelName2Buf(channel->channelName, name))
        {
            nameLen = 0;
            nameLimit = receiving ? 10U : 12U;
            while (name[nameLen] != '\0' && nameLen < nameLimit)
            {
                line[6U + nameLen] = name[nameLen];
                nameLen++;
            }
            line[6U + nameLen] = '\0';
        }
        else
        {
            memcpy(line + 6, "No Name", 8);
        }
    }
    else
    {
        frequency = (tx && monitorIndex == DisplayMonitorPriorityIndex()) ?
                        channel->tx->frequency :
                        channel->rx->frequency;
        if (monitorIndex < 2)
        {
            snprintf(line, sizeof(line), "VFO %c %03lu.%05lu",
                     (monitorIndex == 0) ? 'A' : 'B',
                     (unsigned long)(frequency / 100000U),
                     (unsigned long)(frequency % 100000U));
        }
        else
        {
            snprintf(line, sizeof(line), "VFO %c %03lu.%05lu",
                     (monitorIndex == 2) ? 'C' : 'D',
                     (unsigned long)(frequency / 100000U),
                     (unsigned long)(frequency % 100000U));
        }
    }
    LCD_DisplayNumber(row, 10, (U8 *)line, LCD_DIS_NORMAL);
    if (receiving)
    {
        LCD_DisplayNumber(row, DW_RX_LABEL_X, (U8 *)"RX", LCD_DIS_NORMAL);
    }
}

static void DisplayMonitorHome(U8 tx)
{
    U8 channelCount;
    U8 i;

    SC5260_ClearArea(9, 0, 128, 55, 0);
    DisplayDualWatchStatus();
    DisplaySingleWatchMeter(0, tx, 0);
    channelCount = g_radioInform.dualRxFlag == MONITOR_MODE_TRI ? 3 : 4;
    for (i = 0; i < channelCount; i++)
    {
        DisplayMonitorEntry(i, (U8)(20U + i * 10U), tx);
    }
}

extern void DisplayMonitorPriorityIndicator(void)
{
    U8 channelCount;
    U8 i;

    if (g_radioInform.dualRxFlag < MONITOR_MODE_TRI ||
        g_sysRunPara.sysRunMode != MODE_MAIN)
    {
        return;
    }

    channelCount = g_radioInform.dualRxFlag == MONITOR_MODE_TRI ? 3 : 4;
    for (i = 0; i < channelCount; i++)
    {
        U8 row = (U8)(20U + i * 10U);

        LCD_ClearArea(row, 0, 8, 8);
        if (i == DisplayMonitorPriorityIndex())
        {
            LCD_DisplayPicture(row, 0, ICON_TX_ARROW_SIZEX,
                               ICON_TX_ARROW_SIZEY, iconTxArrow,
                               LCD_DIS_NORMAL);
        }
    }
    LCD_UpdateWorkAre();
}

extern void DisplayMonitorRxIndicator(void)
{
    U8 channelCount;
    U8 monitorIndex;
    U8 row;

    if (g_radioInform.dualRxFlag < MONITOR_MODE_TRI ||
        g_sysRunPara.sysRunMode != MODE_MAIN)
    {
        return;
    }

    channelCount = g_radioInform.dualRxFlag == MONITOR_MODE_TRI ? 3U : 4U;
    monitorIndex = dualStandby.monitorIndex;
    if (monitorIndex < channelCount &&
        DisplayMonitorIsReceiving(monitorIndex))
    {
        row = (U8)(20U + monitorIndex * 10U);
        DisplayMonitorEntry(monitorIndex, row, 0);
        LCD_UpdateWorkAre();
    }
}

extern void DisplayDualWatchRxIndicator(void)
{
    U8 activeChannel;
    U8 rowA;
    U8 rowB;

    if (g_radioInform.dualRxFlag != MONITOR_MODE_DUAL ||
        g_sysRunPara.sysRunMode != MODE_MAIN)
    {
        return;
    }

    rowA = DW_VFO_A_Y;
    rowB = DW_VFO_B_Y;
    if (g_ChannelVfoInfo.chVfoInfo[0].chVfoMode != VFO_MODE ||
        g_ChannelVfoInfo.chVfoInfo[1].chVfoMode != VFO_MODE)
    {
        rowA = DW_MEM_A_Y;
        rowB = DW_MEM_B_Y;
    }

    LCD_ClearArea(rowA, DW_RX_LABEL_X, 16, 7);
    LCD_ClearArea(rowB, DW_RX_LABEL_X, 16, 7);

    if (g_rfState == RF_TX ||
        g_sysRunPara.rfRxFlag.rxReceived != ON)
    {
        return;
    }

    activeChannel = g_ChannelVfoInfo.dualAB;
    LCD_DisplayNumber(activeChannel ? rowB : rowA, DW_RX_LABEL_X,
                      (U8 *)"RX", LCD_DIS_NORMAL);
}

static void DisplaySingleWatchHome(U8 tx, U8 signalLevel)
{
    String line[20] = {0};
    String nameBuf[16] = {0};
    String freqBuf[11] = {0};
    U8 textWidth;
    U8 x;
    U8 monitorIndex = g_ChannelVfoInfo.switchAB;
    STR_CH_VFO_INFO *displayVfo = &g_ChannelVfoInfo.chVfoInfo[monitorIndex];
    U16 channelNum = g_ChannelVfoInfo.channelNum[monitorIndex];
    U32 frequency;

    if (g_sysRunPara.sysRunMode == MODE_SCAN &&
        g_radioInform.dualRxFlag >= MONITOR_MODE_TRI)
    {
        monitorIndex = Radio_GetOperationMonitorIndex();
        displayVfo = Radio_GetMonitorChannel(monitorIndex);
        if (displayVfo != NULL)
        {
            channelNum = monitorIndex < 2U ?
                             g_ChannelVfoInfo.channelNum[monitorIndex] :
                             g_monitorConfig.channelNum[monitorIndex - 2U];
        }
    }

    SC5260_ClearArea(9, 0, 128, 55, 0);
    LCD_DisplayNumber(10, 2, (U8 *)"SW", LCD_DIS_NORMAL);

    line[0] = Radio_TxPowerChar(g_CurrentVfo->txPower);
    line[1] = '\0';
    LCD_DisplayNumber(10, 116, (U8 *)line, LCD_DIS_NORMAL);

    if (displayVfo != NULL && displayVfo->chVfoMode == VFO_MODE)
    {
        snprintf(nameBuf, sizeof(nameBuf), "VFO %c", 'A' + monitorIndex);
    }
    else
    {
        textWidth = 0;
        if (displayVfo != NULL)
        {
            textWidth = CopySingleWatchName(displayVfo->channelName, nameBuf);
        }
        if (textWidth == 0)
        {
            snprintf(nameBuf, sizeof(nameBuf), "No Name");
        }
    }
    textWidth = 0;
    for (U8 i = 0; nameBuf[i] != '\0'; i++)
    {
        if ((U8)nameBuf[i] >= 0xA1)
        {
            textWidth += 12;
            i++;
        }
        else
        {
            textWidth += 6;
        }
    }
    x = (128 - textWidth) / 2;
    LCD_DisplayText(18, x, (U8 *)nameBuf, FONTSIZE_12x12, LCD_DIS_NORMAL);

    frequency = tx ? g_CurrentVfo->tx->frequency : g_CurrentVfo->rx->frequency;
    snprintf(freqBuf, sizeof(freqBuf), "%03lu.%03lu",
             (unsigned long)(frequency / 100000U),
             (unsigned long)((frequency % 100000U) / 100U));
    textWidth = strlen(freqBuf) * 7;
    x = (128 - textWidth) / 2;
    LCD_DisplayBoldNum6X7(32, x, (U8 *)freqBuf);

    if (displayVfo != NULL && displayVfo->chVfoMode == VFO_MODE)
    {
        snprintf(line, sizeof(line), "VFO %c", 'A' + monitorIndex);
    }
    else
    {
        snprintf(line, sizeof(line), "CH %03u", channelNum + 1);
    }
    textWidth = strlen(line) * 6;
    x = (128 - textWidth) / 2;
    LCD_DisplayNumber(56, x, (U8 *)line, LCD_DIS_NORMAL);
    if (g_sysRunPara.sysRunMode == MODE_SCAN &&
        g_radioInform.dualRxFlag >= MONITOR_MODE_TRI)
    {
        LCD_DisplayPicture(56, 0, ICON_TX_ARROW_SIZEX, ICON_TX_ARROW_SIZEY,
                           iconTxArrow, LCD_DIS_NORMAL);
    }

    DisplaySingleWatchConfig();
    DisplaySingleWatchMeter(signalLevel, tx, 0);
}

extern void DisplayRadioHome(void)
{
    if(g_radioInform.dualRxFlag == MONITOR_MODE_SINGLE ||
       (g_radioInform.dualRxFlag >= MONITOR_MODE_TRI &&
        g_sysRunPara.sysRunMode != MODE_MAIN))
    {
        DisplaySingleWatchHome(0, 0);
        LCD_UpdateWorkAre();
        return;
    }

    if (g_radioInform.dualRxFlag == MONITOR_MODE_DUAL)
    {
        DisplayDualWatchHome(0);
    }
    else
    {
        DisplayMonitorHome(0);
    }

    LCD_UpdateWorkAre();
}

extern void DisplayHomePage(void)
{
    LCD_ClearFullBuf();

    //ʾ״̬
    DisplayStateBar();

    //ʾ
    DisplayRadioHome();
}

extern void DisplayInputChNum(void)
{
    U8 buf[4],i,posY;
    U8 monitorIndex;
    U8 dualBuf[6];
    String monitorLine[16] = {0};

    if(g_radioInform.dualRxFlag == MONITOR_MODE_SINGLE)
    {
        buf[0] = ' ';
        buf[1] = ' ';
        buf[2] = ' ';
        buf[3] = 0;
        for(i = 0; i < g_inputbuf.len && i < 3; i++)
        {
            buf[i] = g_inputbuf.buf[i];
        }
        LCD_ClearArea(56, 67, 18, 8);
        LCD_DisplayNumber(56, 67, buf, LCD_DIS_NORMAL);
        LCD_UpdateWorkAre();
        return;
    }
    if (g_radioInform.dualRxFlag >= MONITOR_MODE_TRI)
    {
        monitorIndex = DisplayMonitorPriorityIndex();
        posY = (U8)(20U + monitorIndex * 10U);
        snprintf(monitorLine, sizeof(monitorLine), "%c CH ",
                 (char)('A' + monitorIndex));
        for (i = 0; i < g_inputbuf.len && i < 3; i++)
        {
            monitorLine[5U + i] = g_inputbuf.buf[i];
        }
        monitorLine[5U + i] = '\0';
        LCD_ClearArea(posY, 0, 128, 8);
        if (DisplayMonitorPriorityIndex() == monitorIndex)
        {
            LCD_DisplayPicture(posY, 0, ICON_TX_ARROW_SIZEX,
                               ICON_TX_ARROW_SIZEY, iconTxArrow,
                               LCD_DIS_NORMAL);
        }
        LCD_DisplayNumber(posY, 10, (U8 *)monitorLine, LCD_DIS_NORMAL);
        LCD_UpdateWorkAre();
        return;
    }

    posY = DisplayDualWatchInputRow();
    dualBuf[0] = 'C';
    dualBuf[1] = 'H';
    dualBuf[2] = ' ';
    dualBuf[3] = ' ';
    dualBuf[4] = ' ';
    dualBuf[5] = '\0';
    for(i = 0; i < g_inputbuf.len && i < 3; i++)
    {
        dualBuf[2 + i] = g_inputbuf.buf[i];
    }
    LCD_ClearArea(posY, DisplayDualWatchInputChannelX(), 30, 8);
    LCD_DisplayNumber(posY, DisplayDualWatchInputChannelX(),
                      dualBuf, LCD_DIS_NORMAL);
    LCD_UpdateWorkAre();
}

extern void DisplayInputVfoFreq(void)
{
    U8 i,j,posY;
    U8 monitorIndex;
    U8 buf[8];
    String monitorLine[16] = {0};

    memset(&buf[0],'-',7);
    buf[3] = '.';
    j = 0;

    for(i=0;i<g_inputbuf.len && j < 7;i++)
    {
        if(i == 3)
        {
            j++;
        }
        if(j < 7)
        {
            buf[j++] = g_inputbuf.buf[i];
        }
    }

    buf[7] = 0;

    if(g_radioInform.dualRxFlag)
    {
        if (g_radioInform.dualRxFlag >= MONITOR_MODE_TRI)
        {
            monitorIndex = DisplayMonitorPriorityIndex();
            posY = (U8)(20U + monitorIndex * 10U);
            snprintf(monitorLine, sizeof(monitorLine), "%c %s",
                     (char)('A' + monitorIndex), buf);
            LCD_ClearArea(posY, 0, 128, 8);
            if (DisplayMonitorPriorityIndex() == monitorIndex)
            {
                LCD_DisplayPicture(posY, 0, ICON_TX_ARROW_SIZEX,
                                   ICON_TX_ARROW_SIZEY, iconTxArrow,
                                   LCD_DIS_NORMAL);
            }
            LCD_DisplayNumber(posY, 10, (U8 *)monitorLine, LCD_DIS_NORMAL);
            LCD_UpdateWorkAre();
            return;
        }
        posY = DisplayDualWatchInputRow();
        LCD_ClearArea(posY, DisplayDualWatchInputFrequencyX(), 63, 7);
        LCD_DisplayBoldNum6X7(posY,
                              DisplayDualWatchInputFrequencyX(),
                              buf);
        LCD_UpdateWorkAre();
        return;
    }

    LCD_ClearArea(32, 38, 63, 7);
    LCD_DisplayBoldNum6X7(32, 38, buf);

    LCD_UpdateWorkAre();
}

extern void DisplayTxSingalFlag(U8 level)
{
    U8 iconY,flagY;
    if(level == 0xff)
    {
        return;
    }
    if (g_radioInform.dualRxFlag >= MONITOR_MODE_TRI)
    {
        return;
    }
    if(g_radioInform.dualRxFlag == MONITOR_MODE_SINGLE)
    {//ģʽ
        iconY = 55;
        flagY = 39;
    }
    else
    {
        if(g_ChannelVfoInfo.switchAB)
        {
    		iconY = 57;
            flagY = 41;
        }
        else
        {
            iconY = 29;
            flagY = 13;
        }
    }
    LCD_DisplayPicture(iconY,1,ICON_SINGAL_SIZEX,ICON_SINGAL_SIZEY,SignalLevelStr[level],LCD_DIS_NORMAL);
    LCD_DisplayPicture(flagY,13,ICON_SINGALTX_SIZEX,ICON_SINGALTX_SIZEY,iconSingalTx,LCD_DIS_NORMAL);
}

extern void DisplayRxMode(void)
{
    DisplayStateBar();
    DisplayRadioHome();
}

extern void DisplayTxMode(void)
{
    if (g_radioInform.dualRxFlag == MONITOR_MODE_SINGLE)
    {
        DisplaySingleWatchHome(1, 9);
        LCD_UpdateWorkAre();
        return;
    }

    DisplayStateBar();
    if (g_radioInform.dualRxFlag == MONITOR_MODE_DUAL)
    {
        DisplayDualWatchHome(1);
    }
    else
    {
        DisplayMonitorHome(1);
    }

    LCD_UpdateWorkAre();
}

U8 GetRxArea(void)
{
    U8 swab;

    if(dualStandby.dualRxFlag == ON)
    {
        if(g_ChannelVfoInfo.switchAB)
        {
            swab =  0;
        }
        else
        {
            swab =  1;
        }
    }
    else
    {
        swab = g_ChannelVfoInfo.switchAB;
    }

    return swab;
}

extern void DisplaySingalFlag(U8 level,U8 UpdateF)
{
    U8 iconY,flagY;
    if(g_sysRunPara.sysRunMode != MODE_MAIN && g_sysRunPara.sysRunMode != MODE_MONI)
    {
        return;
    }
    if (g_radioInform.dualRxFlag >= MONITOR_MODE_TRI)
    {
        return;
    }

    if(g_radioInform.dualRxFlag == MONITOR_MODE_SINGLE)
    {//ģʽ
        iconY = 55;
        flagY = 39;
    }
    else
    {
        if(GetRxArea())
        {
    		iconY = 57;
            flagY = 41;
        }
        else
        {
            iconY = 29;
            flagY = 13;
        }
    }
    if(level == 0xff)
    {
        if(g_radioInform.dualRxFlag == MONITOR_MODE_SINGLE)
        {//ģʽ
            LCD_ClearArea(iconY,1,ICON_SINGAL_SIZEX,ICON_SINGAL_SIZEY);
            LCD_ClearArea(flagY,13,ICON_SINGALTX_SIZEX,ICON_SINGALTX_SIZEY);
        }
        else
        {
            if(dtmfInfo.flagDtmfMatch)
            {   
                if(dtmfInfo.flagDtmfMatch == 1)
                {
                    LCD_ClearArea(29,1,ICON_SINGAL_SIZEX,ICON_SINGAL_SIZEY);
                    LCD_ClearArea(13,13,ICON_SINGALTX_SIZEX,ICON_SINGALTX_SIZEY);
                }
                else
                {
                    LCD_ClearArea(57,1,ICON_SINGAL_SIZEX,ICON_SINGAL_SIZEY);
                    LCD_ClearArea(41,13,ICON_SINGALTX_SIZEX,ICON_SINGALTX_SIZEY);
                }
                return;
            }
            else
            {
                LCD_ClearArea(29,1,ICON_SINGAL_SIZEX,ICON_SINGAL_SIZEY);
                LCD_ClearArea(13,13,ICON_SINGALTX_SIZEX,ICON_SINGALTX_SIZEY);
                LCD_ClearArea(57,1,ICON_SINGAL_SIZEX,ICON_SINGAL_SIZEY);
                LCD_ClearArea(41,13,ICON_SINGALTX_SIZEX,ICON_SINGALTX_SIZEY);
            }
        }
    }
    else
    {
        LCD_DisplayPicture(iconY,1,ICON_SINGAL_SIZEX,ICON_SINGAL_SIZEY,SignalLevelStr[level],LCD_DIS_NORMAL);
        LCD_DisplayPicture(flagY,13,ICON_SINGALTX_SIZEX,ICON_SINGALTX_SIZEY,iconSingalRx,LCD_DIS_NORMAL);
    }

    if(UpdateF)
    {
        LCD_UpdateWorkAre();
    }
}

// з
U8 FillAniName(String *pDisName, String *pId)
{
    U8 i,j;
    U8 count = 0;

    for(i = 0; i < 20; i++)
    {
        if(memcmp(dtmfInfo.contact[i].id, pId, 3) == 0)
        {
            for(j = 0; j < 10; j++)
            {
                if(dtmfInfo.contact[i].name[j] != 0xFF)
                {
                    count++;
                }
            }
            dtmfInfo.contact[i].name[count++] = '\0';
            memcpy(pDisName, dtmfInfo.contact[i].name, count);
            return 1;
        }
    }

    return 0;
}
extern void DisplayAniMsg(U8 *pCallerId, U8 *pCalledId)
{
    String dtmfSymbol[] = {'0','1','2','3','4','5','6','7','8','9','A','B','C','D','*','#'};
    U8 xpos,ypox;
    U8 i;
    U8 swAB;
    String nameBuf[16];

    if(g_sysRunPara.sysRunMode != MODE_MAIN)
    {
        return;
    }
    if (g_radioInform.dualRxFlag >= MONITOR_MODE_TRI)
    {
        return;
    }

    if(g_radioInform.dualRxFlag == MONITOR_MODE_SINGLE)
    {
        LCD_ClearArea(11, 0, 128,28);

        xpos = 9;
        ypox = 10;
    }
    else
    {
        swAB = GetRxArea();

        if(swAB == 1)
        {
            LCD_ClearArea(11, 0, 128,32);

            xpos = 9;
            ypox = 10;
        }
        else
        {
            LCD_ClearArea(39, 0, 128,32);

            xpos = 9;
            ypox = 38;
        }
    }

    nameBuf[0] = 'C';
    nameBuf[1] = 'A';
    nameBuf[2] = 'L';
    nameBuf[3] = 'L';
    nameBuf[4] = ':';
    if( FillAniName(nameBuf + 5, (String *)pCallerId) == 0)
    {
        for(i = 0; i < 3; i++)
        {
            nameBuf[5 + i] = dtmfSymbol[pCallerId[i]];
        }
        nameBuf[8] = '\0';
    }

    LCD_DisplayText(ypox,xpos,(U8 *)nameBuf,FONTSIZE_16x16,LCD_DIS_NORMAL);

    nameBuf[0] = '>';
    nameBuf[1] = '>';
    nameBuf[2] = '>';
    for(i = 0; i < 3; i++)
    {
        nameBuf[3 + i] = dtmfSymbol[pCalledId[i]];
    }
    nameBuf[6] = '\0';
    LCD_DisplayText(ypox+13,xpos,(U8 *)nameBuf,FONTSIZE_16x16,LCD_DIS_NORMAL);

    LCD_UpdateWorkAre();
}

/*********************************************************************
*   : ClearAniDisplay
* : ʾϢ
* ȫֱ: 
* 
* :
* :
* ˵    
***********************************************************************/
extern void ClearAniDisplay(void)
{
    if( dtmfInfo.flagDtmfMatch )
    {
        if (g_radioInform.dualRxFlag >= MONITOR_MODE_TRI)
        {
            dtmfInfo.flagDtmfMatch = 0;
            return;
        }
        if(dtmfInfo.flagDtmfMatch == 2 ||
           (g_radioInform.dualRxFlag == MONITOR_MODE_SINGLE))
        {
            //Aʾ
            LCD_ClearArea(11, 0, 128,32);
        }
        else
        {
            //Bʾ
            LCD_ClearArea(39, 0, 128,32);
        }
        dtmfInfo.flagDtmfMatch = 0;
    }
}

extern void DisplayResetRxFlag(void)
{

}

const U8 *modelTypeStr[] = 
{
    (const U8 *)"BF",
    (const U8 *)"FCC",
    (const U8 *)"IC",
    (const U8 *)"CE",
    (const U8 *)"IND",
    (const U8 *)"CN"
};

extern void DisplaySoftVersion(void)
{
    U8 disbuf[24];
    U8 len;

    LCD_ClearFullBuf();    
    len = sprintf((String *)&disbuf,"%sNRF",strModelType);  
    LCD_DisplayText(4,60-(len<<2),disbuf,FONTSIZE_16x16,LCD_DIS_NORMAL);  

    //display version
    snprintf((String *)&disbuf, sizeof(disbuf), "VER:%s", BUILD_NUMBER);
    len = strlen((String *)&disbuf);
    if (len > 16)
    {
        len = 16;
    }
    LCD_DisplayText(24,64-(len<<2),disbuf,FONTSIZE_16x16,LCD_DIS_NORMAL);

    //display hash
    snprintf((String *)&disbuf, sizeof(disbuf), "%s", GIT_HASH);
    len = strlen((String *)&disbuf);
    if (len > 21)
    {
        len = 21;
    }
    LCD_DisplayText(35,64-(len*3),disbuf,FONTSIZE_12x12,LCD_DIS_NORMAL);

    //display model
    sprintf((String *)&disbuf,"%s",modelTypeStr[g_sysRunPara.moduleType]);
    LCD_DisplayText(44,51,disbuf,FONTSIZE_16x16,LCD_DIS_NORMAL);  

    LCD_UpdateFullScreen();
    LcdBackLightSwitch(LED_ON);

    //ʱ2Sʾ
    DelaySysMs(2000);
}
