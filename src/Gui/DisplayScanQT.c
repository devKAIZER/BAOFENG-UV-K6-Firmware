#include "includes.h"

extern void QTScanDisplay(U8 ctsDcsType, U32 dat, U8 isStandard)
{
    String disBuf[15] = {0};
    memset( disBuf, ' ', 14 );
    LCD_DisplayText(49,28,(U8 *)&disBuf,FONTSIZE_12x12,LCD_DIS_NORMAL);
    if( ctsDcsType > SUBAUDIO_CTS )
    {
        if(isStandard == 1)
        {
            sprintf( disBuf, "   D%03lo%c ", (unsigned long)dat,
                ctsDcsType == SUBAUDIO_DCS_I ? 'I' : 'N' );
		    LCD_DisplayText(49,28,(U8 *)&disBuf,FONTSIZE_12x12,LCD_DIS_NORMAL);
        }
        else
        {
            sprintf( disBuf, "   %6lX", (unsigned long)dat );
		    LCD_DisplayText(49,28,(U8 *)&disBuf,FONTSIZE_12x12,LCD_DIS_NORMAL);
        }
	}
    else if(ctsDcsType == SUBAUDIO_CTS)
    {
        sprintf( disBuf, "   %3lu.%1lu", (unsigned long)(dat / 10U),
             (unsigned long)(dat % 10U));
		LCD_DisplayText(49,28,(U8 *)&disBuf,FONTSIZE_12x12,LCD_DIS_NORMAL);
    }
	else
	{
		sprintf( disBuf, "   NONE "  );
		LCD_DisplayText(49,28,(U8 *)&disBuf,FONTSIZE_12x12,LCD_DIS_NORMAL);
	}

	LCD_UpdateWorkAre();
}

extern void QTScanDisplayStatus(U8 status)
{
    String disBuf[13] = {0};
    memset( disBuf, ' ', 13 );
    sprintf( disBuf, " TONE SCAN  "  );
    LCD_DisplayText(17,28,(U8 *)&disBuf,FONTSIZE_12x12,LCD_DIS_NORMAL);

    if(status == 0)
    {
        sprintf( disBuf, "    STOP    "  );
    }
    else
    {
        sprintf( disBuf, "  RUNNING   "  );
    }
    LCD_DisplayText(49,28,(U8 *)&disBuf,FONTSIZE_12x12,LCD_DIS_NORMAL);

    LCD_UpdateWorkAre();
}

extern void QTScanDisplayHome(void)
{
    String disBuf[13] = {0};
    STR_CH_VFO_INFO *source = NULL;
    U32 frequency;

    LCD_ClearWorkArea();

    /* Frequency of the entry selected on SearchQT entry (A/B/C/D), not
       just the A/B work channel. */
    if (g_ScanQTInfo.context != NULL)
    {
        source = Radio_GetMonitorChannel(g_ScanQTInfo.monitorIndex);
        if (source == NULL)
        {
            source = g_ScanQTInfo.context;
        }
    }
    else if (g_sysRunPara.sysRunMode == MODE_MENU)
    {
        source = Radio_MenuContextGet();
    }
    else
    {
        source = Radio_GetMonitorChannel(Radio_GetOperationMonitorIndex());
    }
    if (source == NULL)
    {
        source = &g_ChannelVfoInfo.chVfoInfo[g_ChannelVfoInfo.switchAB];
    }
    frequency = source->freqRx.frequency;

        sprintf(disBuf, "%3lu.%05lu",
            (unsigned long)(frequency / 100000U),
            (unsigned long)(frequency % 100000U));
    LCD_DisplayText(30,28,(U8 *)&disBuf,FONTSIZE_16x16,LCD_DIS_NORMAL);
    
    QTScanDisplayStatus(0);
}
