#include  "includes.h"

#define   IIC      0X00   //SPI

#define  Rfic_delay(x)  DelayUs(x)

#define CTC_ERR   0    //0=0.1Hz error mode;1=0.1% error mode
#define CTC_IN    10   //~=1   Hz for ctcss in  threshold
#define CTC_OUT   15   //~=1.5 Hz for ctcss out threshold

#define DAC_GAIN  15   //0~15

#define VOL_GAIN  59   //0~63, 0=mute, LSB->0.5dB

#define FSK_BAUD  0X3065  // 1200
#define FSK2400   0

#define REG_32    0X8244                // Freq Scan BIT0: 1:Enable 0:Disable    BIT15:14: Scan Time[00-0.2sec 01-0.4sec 10-0.8sec 11-1.6sec]
#define REG_37    0x1D00
#define REG_52    CTC_ERR<<12 | CTC_IN<<6 | CTC_OUT
#define REG_59    0x0028

#define REG_40    0x04E0

#define FSK_LEN        8       // 8Word = 16Byte

#define RFIC_SCN_H     GPIOB->BSRR = GPIO_Pin_3
#define RFIC_SCN_L     GPIOB->BRR  = GPIO_Pin_3

#define RFIC_SCK_H     GPIOB->BSRR = GPIO_Pin_5
#define RFIC_SCK_L     GPIOB->BRR  = GPIO_Pin_5

#define RFIC_SDA_IN    GpioModeSwitch( GPIOB,GPIO_Pin_6,0)
#define RFIC_SDA_OUT   GpioModeSwitch( GPIOB,GPIO_Pin_6,1)
#define RFIC_SDA_H     GPIOB->BSRR = GPIO_Pin_6
#define RFIC_SDA_L     GPIOB->BRR  = GPIO_Pin_6
#define RFIC_SDA_VAL   (GPIOB->IDR & GPIO_Pin_6)

/*                                                              */

/* Samples ignored after every ResetSqlFilter(): the receiver may not have
   settled yet and the first reading must not seed the EMA low. */
#define SQL_FILTER_SETTLE_SAMPLES 2

static  U16  UINT_BUFF;
static  S32  sqlRssiEma16;             /* smoothed RSSI, Q4 (value * 16) */
static  U8   sqlRssiValid;
static  U8   sqlRssiSettle;
static  U8   sqlOpenThreshold;
static  U8   sqlCloseThreshold;
static  U8   sqlOpen;

static void ResetSqlFilter(void)
{
    sqlRssiEma16 = 0;
    sqlRssiValid = 0;
    sqlRssiSettle = SQL_FILTER_SETTLE_SAMPLES;
    sqlOpen = 0;
}

/* Q4 -> integer, rounded, so a constant input converges to itself. */
static U16 SqlRssiEmaRead(void)
{
    return (U16)((sqlRssiEma16 + 8) >> 4);
}

static  U16  PREDCS_CODE;            // DCS [000-777]
static  U32  DCS_DATA;               //  
static  U8   ctsDcsCodeType;

static U8  RF_Baseband_Mode = ModeFM;        // Rfic

void CTCSSCaleSkipFreq(U16 hopping_code, U16 pre_code, U16 ctc)
{
    U32 DCS_TEMP;
    U8  i;
    U16 m,n;
    U16 DCS_BIT,DCS_KMDATA,DCS_RESULT,DCS_SOURCE ;

    pre_code = (hopping_code & 0x0F) + pre_code;

    pre_code = (pre_code&0x07)|((pre_code>>1)&0x38)|((pre_code>>2)&0x01c0);    /* b11~b9=100 */
    pre_code |= 0x0800;

    DCS_DATA = 0;
    DCS_SOURCE = pre_code;
    DCS_DATA |= DCS_SOURCE;
    DCS_BIT = 1;
    DCS_RESULT = 0;
/* : DCS                                    */
    for(i = 1; i < 13;i++)
    {
        m = DCS_RESULT & 0x0002;
        n = DCS_SOURCE & DCS_BIT;
        if(((m != 0)&&(n != 0))||((m == 0)&&(n == 0)))
        {
            DCS_KMDATA = 0x0000;
        }
        else
        {   
            DCS_KMDATA = hopping_code + (ctc - 580);;
        }
        DCS_BIT <<= 1;
        DCS_RESULT >>= 1;
        DCS_RESULT ^= DCS_KMDATA;
    }
    DCS_RESULT <<= 4;
    DCS_TEMP = (U32)DCS_RESULT;
    DCS_DATA = (DCS_DATA << 1) | (DCS_TEMP << 8);
    DCS_DATA >>= 1;
}

void DCSCale(U8  type, U16 hopping_code, U16 pre_code)
{
    U32 DCS_TEMP;
    U8  i;
    U16 m,n;
    U16 DCS_BIT,DCS_KMDATA,DCS_RESULT,DCS_SOURCE ;

    DCS_DATA = 0;
    DCS_SOURCE = PREDCS_CODE | 0x800;
    DCS_DATA |= DCS_SOURCE;
    DCS_BIT = 1;
    DCS_RESULT = 0;
/* : DCS                                    */
    for(i = 1; i < 13;i++)
    {
        m = DCS_RESULT & 0x0002;
        n = DCS_SOURCE & DCS_BIT;
        if(((m != 0)&&(n != 0))||((m == 0)&&(n == 0)))
        {
            DCS_KMDATA = 0x0000;
        }
        else
        {   
            if(type == 0)
            {
                DCS_KMDATA = 0x0C75;
            }
            else
            {
                DCS_KMDATA = hopping_code;
            }

        }
        DCS_BIT <<= 1;
        DCS_RESULT >>= 1;
        DCS_RESULT ^= DCS_KMDATA;
    }
    DCS_RESULT <<= 4;
    DCS_TEMP = (U32)DCS_RESULT;
    DCS_DATA = (DCS_DATA << 1) | (DCS_TEMP << 8);
    DCS_DATA >>= 1;
}

/// 
U32 FhssKdhMode_Convert(U32 dat)
{
    U8  i,j;
	U8  x,y,z;

	for(i = 0; i < 3; i++)
	{
        if(dat & 0x00400000)
        {
            j = 1;
		}
		else
		{
            j = 0;
		}
		dat <<= 1;
		dat |= j;
		dat &= 0x007FFFFF;
	}

	dat = ~(dat);

	x = (dat >> 16) & 0xFF;
	y = (dat >> 8) & 0xFF;
	z = dat & 0xFF;
	dat = z;
	dat <<= 8;
	dat |= y;
	dat <<= 8;
	dat |= x;

	return dat;
}

/* : DCS                              */
/* :                                                            */
/*   :                                                          */
/* :                                                            */

U32  GOLAY_ENCODE(U16 dcsCode)
{
    U32 DCS_TEMP;
    U8  i;
    U16 m,n;
    U16 DCS_BIT,DCS_KMDATA,DCS_RESULT,DCS_SOURCE ;

    DCS_DATA = 0;
    DCS_SOURCE = dcsCode | 0x800;
    DCS_DATA |= DCS_SOURCE;
    DCS_BIT = 1;
    DCS_RESULT = 0;
/* : DCS                                    */
    for(i = 1; i < 13;i++)
    {
        m = DCS_RESULT & 0x0002;
        n = DCS_SOURCE & DCS_BIT;
        if(((m != 0)&&(n != 0))||((m == 0)&&(n == 0)))
        {
            DCS_KMDATA = 0x0000;
        }
        else
        {   
            DCS_KMDATA = 0x0C75;
        }
        DCS_BIT <<= 1;
        DCS_RESULT >>= 1;
        DCS_RESULT ^= DCS_KMDATA;
    }
    DCS_RESULT <<= 4;
    DCS_TEMP = (U32)DCS_RESULT;
    DCS_DATA = (DCS_DATA << 1) | (DCS_TEMP << 8);
    DCS_DATA >>= 1;
    return DCS_DATA;
}

/// 8816
U16 SwitchDCS2Hex(U16 dat)
{
    U16 m,n;

    m = (dat & 0x01c0) << 2;
    n = (dat & 0x0038) << 1;
    dat &= 0x0007;
    dat = dat | m | n;
    return dat;
}

void  CTCSS_WithRfic(U32 CTS_Data, U8  sw_fhss)
{
    U32 CTS_BUFF;
    U8  temp;
    U16  mask=0x8080;

    if( sw_fhss )
    {
        CTCSSCaleSkipFreq(hoping_freq, 0x0023, CTS_Data*10);
        DCS_DATA = (~DCS_DATA) & 0x007FFFFF;

        temp = DEPTH_DCS_MODULATION;
        if(g_CurrentVfo->scarmble > 0)
        {
            temp += 20;
        }
        Rfic_WriteWord(0x51, mask|(temp&0x7f)); //0x80c0 [15]ctcss/dcs en,[13]pos/neg dcs,[12]ctcss/dcs mode,[11]24/23bit,
                            //[6:5]ctcss/dcs coarse tuning gain,[4:0]ctcss/dcs fine tuning gain
                            //Gain = ((32+subau_gain[4:0])<<subau_gain[6:5])/512
        Rfic_WriteWord(0x07,0x0ad7); //134.4Hz, CDCSS                         

        Rfic_WriteWord(0x08,DCS_DATA&0x000fff); //set low 12 bit
        Rfic_WriteWord(0x08,((DCS_DATA&0xfff000) >> 12) | 0x8000); //set high 12 bit
    }
    else
    {
        temp = DEPTH_CTS_MODULATION;
        if(g_CurrentVfo->scarmble > 0)
        {
            temp += 15;
        }

        Rfic_WriteWord(0x51,0x9000 | (temp&0x7f));    
        CTS_BUFF = CTS_Data * 206489L/100000;
        Rfic_WriteWord(0x07,CTS_BUFF);

        Rfic_WriteWord(0x07,0X01CD| (0x1<<13));//55.1Hz 
        Rfic_WriteWord(0x52,0x0292); //   CTS_TH_IN[11:6]  CTS_TH_OUT[5:0]  
    }
}

/* Stored DCS numbers are list positions, not codes: 1..105 = N codes
   in list order, 106..210 = the same codes inverted. The Golay encoder
   needs the real octal code from DCS_TAB (e.g. D205N is position 34 but
   code 0205). Feeding the position to the encoder sends and checks a
   wrong pattern, so no other radio can hear DCS and we hear none.
   The position range also carries the polarity, unlike the TX type,
   which broke RX decoding when RX and TX polarity differed. */
static U16 DcsStoredIndexToCode(U32 storedNum)
{
    if (storedNum >= 1U && storedNum <= 105U)
    {
        return DCS_TAB[storedNum - 1U];
    }
    if (storedNum >= 106U && storedNum <= 210U)
    {
        return DCS_TAB[storedNum - 106U];
    }
    return (U16)storedNum;
}

void  DTCSS_WithRfic(U32 DCS_Code, U8 flagLearning)
{
    U16  mask=0x8000;
    U8  temp;

    if(flagLearning == 0)
    {
        PREDCS_CODE = DcsStoredIndexToCode(DCS_Code & (~BIT15));
        GOLAY_ENCODE(PREDCS_CODE); 
        PREDCS_CODE = DcsStoredIndexToCode(DCS_Code & (~BIT15));
        DCSCale(g_CurrentVfo->fhssFlag, hoping_freq, PREDCS_CODE);    
        if(DCS_Code >= 106U && DCS_Code <= 210U)
        {
            mask = 0xA000;
        }
    }
    else
    {
        DCS_DATA = DCS_Code;
        //g_CurrentVfo->tx->dcsCtsType = SUBAUDIO_DCS_N;
    }

    temp = DEPTH_DCS_MODULATION;
    if(g_CurrentVfo->scarmble > 0)
    {
        temp += 20;
    }
    Rfic_WriteWord(0x51, mask|(temp&0x7f)); //0x80c0 [15]ctcss/dcs en,[13]pos/neg dcs,[12]ctcss/dcs mode,[11]24/23bit,
                            //[6:5]ctcss/dcs coarse tuning gain,[4:0]ctcss/dcs fine tuning gain
                            //Gain = ((32+subau_gain[4:0])<<subau_gain[6:5])/512
    Rfic_WriteWord(0x07,0x0ad7); //134.4Hz, CDCSS                         

    Rfic_WriteWord(0x08,DCS_DATA&0x000fff); //set low 12 bit
    Rfic_WriteWord(0x08,((DCS_DATA&0xfff000) >> 12) | 0x8000); //set high 12 bit
}

void RF_SendTail( U8  OnOrOff )
{
    U16 temp;

    temp = Rfic_ReadWord(0x52) & 0X1FFF;
    if( OnOrOff )
    {
        if(g_CurrentVfo->tx->dcsCtsType > SUBAUDIO_CTS || g_CurrentVfo->fhssFlag)
        {
            temp |= 0X8000;
        }
        else
        {
            Rfic_WriteWord(0x51,0x9000 | (DEPTH_CTS_MODULATION&0x7f));    
            Rfic_WriteWord(0x07, 0x0471);  // 55.1
        }
    }
    else
    {
        Rfic_WriteWord(0x51,0x0000);    
    }
    Rfic_WriteWord(0X52, temp);
}

U16 Rfic_GetTail(void)
{
    U16 temp = 0;

    temp = Rfic_ReadWord(0x0C);

    if(g_CurrentVfo->rx->dcsCtsType > SUBAUDIO_CTS || g_CurrentVfo->fhssFlag)
    {
        temp &= BIT10;
    }
    else
    {
        temp &= BIT11;
    }

    return temp;
}

U16 Rfic_SubaudioDetect( void )
{ 
    U16 temp = 0;

    temp = Rfic_ReadWord(0x0C);
    if(g_CurrentVfo->rx->dcsCtsType > SUBAUDIO_CTS || g_CurrentVfo->fhssFlag)
    {
        if(g_CurrentVfo->rx->dcsCtsType == SUBAUDIO_DCS_I )
        {
            temp &= BIT15;
        }
        else
        {
            temp &= BIT14;
        }
    }
    else
    {
        temp &= BIT10;
    }

    return temp;
}

void  CTS_DCS_RECE_Initial(void)
{   
    if(g_CurrentVfo->rx->dcsCtsType > SUBAUDIO_CTS)
    {
        if((g_CurrentVfo->rx->dcsCtsNum & 0xA0000000) == 0XA0000000)
        {//
            DCS_DATA = g_CurrentVfo->rx->dcsCtsNum & 0x007FFFFF;
            DTCSS_WithRfic(g_CurrentVfo->rx->dcsCtsNum, 1);
        }
        else
        {
            DTCSS_WithRfic(g_CurrentVfo->rx->dcsCtsNum, 0);
        }      
    }
    else if(g_CurrentVfo->rx->dcsCtsType == SUBAUDIO_CTS)
    {
        CTCSS_WithRfic(g_CurrentVfo->rx->dcsCtsNum, g_CurrentVfo->fhssFlag);
    }
    else
    {
        if(g_CurrentVfo->fhssFlag)
        {
            CTCSS_WithRfic(500, 1);
        }
        else
        {
            CTCSS_WithRfic(551, 0);
        }
    }
}

void  CTS_DCS_SEND_Initial(void)
{
    RF_SendTail(OFF);
    if(g_CurrentVfo->tx->dcsCtsType != SUBAUDIO_NONE)
    {      
        if(g_CurrentVfo->tx->dcsCtsType > SUBAUDIO_CTS)
        {
            if((g_CurrentVfo->tx->dcsCtsNum & 0xA0000000) == 0XA0000000)
            {//
                DCS_DATA = g_CurrentVfo->tx->dcsCtsNum & 0x007FFFFF;
                DTCSS_WithRfic(g_CurrentVfo->tx->dcsCtsNum, 1);
            }
            else
            {
                DTCSS_WithRfic(g_CurrentVfo->tx->dcsCtsNum, 0);
            }
        }
        else
        {
            CTCSS_WithRfic(g_CurrentVfo->tx->dcsCtsNum, g_CurrentVfo->fhssFlag);
        }
    }
    else
    {
        if(g_CurrentVfo->fhssFlag)
        {
            CTCSS_WithRfic(500, 1);
        }
        else
        {
            Rfic_WriteWord(0x51,0x0000); 
        }
    }
}

/* : Rfic_GpioSetBit                                         */
/* : gpiox:   0 - 7                                             */
/*           val  :   0,1                                               */
/*   : none                                                       */
/* : GPIO                                           */

void Rfic_GpioSetBit( U16 gpiox, U8  val )
{
    UINT_BUFF = Rfic_ReadWord(0x33); 
    //bit[15:8]=Gpio_out_en_b;bit[7:0]=Gpio_out_val 

    UINT_BUFF &= (~(gpiox << 8));
    if(val == GPIOx_RFIC_H)    
    {        
        UINT_BUFF |= gpiox;        
    }
    else
    {
        UINT_BUFF &= (~gpiox); 
    }

    Rfic_WriteWord(0x33,UINT_BUFF);   
}

void Rfic_GpioFlash( U8  gpiox )
{

}

U8  Rfic_GetTxPAPara(void)
{
    U8 index = 0;
    U8 *bufAPC = NULL;
    U32 calcFreq;
    U8 txPower;

    txPower = Radio_TxPowerSanitize(g_CurrentVfo->txPower);

    calcFreq = g_CurrentVfo->tx->frequency / 100000;
    if(g_CurrentVfo->tx->frequency >= 40000000)
    {
        index = (calcFreq - 400) / 10;
        bufAPC = TXPWR_U_400[txPower];
    }
    else if(g_CurrentVfo->tx->frequency >= 30000000)
    {
        index = (calcFreq - 350) / 5;
        bufAPC = TXPWR_U_350[txPower];
    }
    else if(g_CurrentVfo->tx->frequency >= 20000000)
    {
        index = (calcFreq - 200) / 5;
        bufAPC = TXPWR_V_200[txPower];
    }
    else if(g_CurrentVfo->tx->frequency >= 13000000)
    {
        index = (calcFreq - 130) / 3;
        if(index >= 15)
        {
            index = 15;
        }
        bufAPC = TXPWR_V_136[txPower];
    }
    if (bufAPC == NULL)
    {
        return 0;
    }
    if(index >= 16)
    {
        index = 15;
    }
    return bufAPC[index];
}

void Rfic_SetPA(U16 dat)
{
    U16 temp1;
    U16 tblPAGain[] = {0xFF, 0XD7, 0XFF};

    if(dat == 0)
    { 
        Rfic_WriteWord( 0x36, 0X007F );// REG_36[7]: 1:Enable PACTL output  0:Disable
    }
    else
    {
        temp1 = dat << 8;
        Rfic_WriteWord( 0x36, temp1 | tblPAGain[Radio_TxPowerSanitize(g_CurrentVfo->txPower) % 3] );// REG_36[7]: 1:Enable PACTL output  0:Disable
    }
}

void Rfic_MicIn_Disable(void)
{
    U16 temp;

    temp = Rfic_ReadWord(0x30) & 0xFFFB;
    Rfic_WriteWord(0x30, temp);
}

void Rfic_MicIn_Enable(void)
{
    U16 temp;

    temp = Rfic_ReadWord(0x30) | 0x0004;
    Rfic_WriteWord(0x30, temp);
}

const U16 tblScramble[] = {0X8517, 0X770E, 0X7A90, 0X810E}; 
void Rfic_SetScramble(U8 group,U32 freq)
{
    U16 temp;

    temp = Rfic_ReadWord(0x31);

    if(freq >= 10800000 && freq < 13600000)
    {
        Rfic_WriteWord(0X31, temp & (~BIT1));

        temp = Rfic_ReadWord(0x40) & 0xF000;
        Rfic_WriteWord(0x40, temp | 0X04E0);
        return;
    }

    if( group > 0 )
    {
        if(group > 3)
        {
            group = 3;
        } 

        Rfic_WriteWord(0X31, temp | BIT1);
        Rfic_WriteWord(0X71, tblScramble[group - 1]);

        temp = Rfic_ReadWord(0x40) & 0xF000;
        Rfic_WriteWord(0x40, temp | 0X0450);
    }
    else
    {
        Rfic_WriteWord(0X31, temp & (~BIT1));

        temp = Rfic_ReadWord(0x40) & 0xF000;
        Rfic_WriteWord(0x40, temp | REG_40);
    }
}

#define ADD1  1
#define ADD2  2
#define ADD3  3
#define ADD4  4
#define SUB1  5
#define SUB2  6
#define SUB3  7
void RF_SetAfResponse(U8 tx, U8 f3k, U8 db) //or3kor 300hz-1~+4dB
{ //v3

    U16 d1 = 0;
	U16 d2 = 0;

	switch(f3k) //3khz or 300hz
	{
		case 1: //for 3khz
			d1 = 0xf50b; //default

			switch(db&0xf)
			{
				case ADD1: //+1dB
					d1 = 0xe61c;
					break;

				case ADD2: //+2dB
					d1 = 0xdf22;
					break;

				case ADD3: //+3dB
					d1 = 0xd42d;
					break;

				case ADD4: //+4dB
					d1 = 0xcc35;
					break;

				case SUB1: //-1dB
					d1 = 0xfa02;
					break;
				case SUB2: //-2dB
					d1 = 0xfcfa;
					break;
				case SUB3: //-3dB
					d1 = 0xfef0;
					break;

			}		
			break;

		case 0: //for 300hz
			d1 = 0x9009; //default
			d2 = 0x31a9; 

			switch(db&0xf)
			{
				case ADD1: //+1dB
					d1 = 0x8f90;
					d2 = 0x31f3;
					break;

				case ADD2: //+2dB
					d1 = 0x8f46;
					d2 = 0x31e7;
					break;

				case ADD3: //+3dB
					d1 = 0x8ed8;
					d2 = 0x3232;
					break;

				case ADD4: //+4dB
					d1 = 0x8d8f;
					d2 = 0x3359;
					break;

				case SUB1: //-1dB
					d1 = 0x91c1;
					d2 = 0x3040;
					break;

				case SUB2: //-2dB
					d1 = 0x920b;
					d2 = 0x3010;
					break;

				case SUB3: //-3dB
					d1 = 0x935a;
					d2 = 0x2eff;
					break;
			}
			break;

	}

	switch(tx) //Tx or Rx
	{
	    case 1: //for Tx
	        switch(f3k) 
	        {
		        case 1: //for 3khz
		            Rfic_WriteWord(0x74,d1);
		            break;

				case 0: //for 300hz
				    Rfic_WriteWord(0x44,d1);
				    Rfic_WriteWord(0x45,d2);
				    break;
	        }

	        break;

		case 0: //for Rx
	        switch(f3k) 
	        {
		        case 1: //for 3khz
		            Rfic_WriteWord(0x75,d1);
		            break;

				case 0: //for 300hz
				    Rfic_WriteWord(0x54,d1);
				    Rfic_WriteWord(0x55,d2);
				    break;
	        }

		    break;
	}

}

void Rfic_Sleep(void) 
{
    ResetSqlFilter();
    Rfic_WriteWord(0x30,0x0000);
    Rfic_WriteWord(0x37,REG_37); //current~=200uA
}

void Rfic_WakeUp(void) 
{
    Rfic_WriteWord(0x37,REG_37 | 0xF); //[1]xtal;[0]bg
}

void  Rfic_Init(void)
{     
    U16 temp;
#if 0
        U16 chipID;

        chipID = Rfic_ReadWord(0);
        uartSendChar(0xAA);
        uartSendChar(chipID >> 8);
        uartSendChar(chipID);
#endif  
    //Soft Reset RF
    Rfic_WriteWord(0x00,0x8000);
    Rfic_WriteWord(0x00,0x0000);

    //Power Up RF
    Rfic_WriteWord(0x37,REG_37 | 0x0F); 

    //RXAGC
    Rfic_WriteWord(0x13,0x03BE);
    Rfic_WriteWord(0x12,0x037B);
    Rfic_WriteWord(0x11,0x027B);
    Rfic_WriteWord(0x10,0x007A);
    Rfic_WriteWord(0x14,0x0019);
    Rfic_WriteWord(0x49,0x2A38);
    Rfic_WriteWord(0x7B,0x8420);

    Rfic_WriteWord(0x19,0x1041); //MIC AGC

    /* TX voice gain, digital gain 1: REG_97[13:8] mic_sens_gain,
       0 = mute, 63 = max, 0.5 dB/step (FD6818 programming guide).
       Reset value is 42 (REG_97 = 0x0AA8); use 48 for +3 dB.
       +3 dB (was +6 dB = 54) leaves more headroom before clipping,
       so loud speech distorts less. This gain is after the ADC: the
       analog mic PGA (REG_18) and the VOX threshold stay unchanged.
       All other REG_97 bits preserved. */
    temp = Rfic_ReadWord(0x97) & 0xC0FF;
    temp |= (U16)(48U << 8);
    Rfic_WriteWord(0x97, temp);

    Rfic_WriteWord(0x2A,0x4F18);// 

    //AGC
    //Rfic_WriteWord(0x53,0xE678);
    //Rfic_WriteWord(0x2C,0x5705);
    //Rfic_WriteWord(0x4B,0x7102);

    //DTMF
    Rfic_WriteWord(0x09,0x6F | 0x0<<12); 
    Rfic_WriteWord(0x09,0x6B | 0x1<<12);
    Rfic_WriteWord(0x09,0x67 | 0x2<<12);
    Rfic_WriteWord(0x09,0x62 | 0x3<<12);
    Rfic_WriteWord(0x09,0x50 | 0x4<<12);
    Rfic_WriteWord(0x09,0x47 | 0x5<<12);
    Rfic_WriteWord(0x09,0x3A | 0x6<<12);
    Rfic_WriteWord(0x09,0x2C | 0x7<<12);
    Rfic_WriteWord(0x09,0x41 | 0x8<<12);
    Rfic_WriteWord(0x09,0x37 | 0x9<<12);
    Rfic_WriteWord(0x09,0x25 | 0xA<<12);
    Rfic_WriteWord(0x09,0x17 | 0xB<<12);
    Rfic_WriteWord(0x09,0xE4 | 0xC<<12);
    Rfic_WriteWord(0x09,0xCB | 0xD<<12);
    Rfic_WriteWord(0x09,0xB5 | 0xE<<12);
    Rfic_WriteWord(0x09,0x9F | 0xF<<12);

    Rfic_WriteWord(0x21,0x06D8);// 

    //FSK
#if FSK2400
    Rfic_WriteWord(0x72,FSK_BAUD<<1); //2400bps
#else
    Rfic_WriteWord(0x72,FSK_BAUD); //1200bps
#endif //FSK2400

    Rfic_WriteWord(0x5C,0x5665); 
    Rfic_WriteWord(0x5D,(FSK_LEN*2-1)<<8); //[15:8]fsk tx length(byte) 

    //-
    temp = Rfic_ReadWord(0x40) & 0xF000;
    Rfic_WriteWord(0x40, temp | REG_40);
    //Rfic_WriteWord(0x40, temp | 0X04D2);

    // : ,
    // 
    RF_SetAfResponse(0,0,AF_RX_300HZ&0x07);
    RF_SetAfResponse(0,1,AF_RX_3KHZ&0x07);
    RF_SetAfResponse(1,0,AF_TX_300HZ&0x07);
    RF_SetAfResponse(1,1,AF_TX_3KHZ&0x07);

    // 
    //Rfic_WriteWord(0x75,0xfa02);
    //Rfic_WriteWord(0x54,0x8BD7);
    //Rfic_WriteWord(0x55,0X3507);

    //Set MIC Sensitivity
    //Rfic_WriteWord(0x7D,  0xE940 | 16);//bit[4:0]=MicSens
    Rfic_WriteWord(0x7D,  0xE952);//bit[4:0]=MicSens

    //Set Volume 
    // bit[9:4]=    bit[3:0]=
    Rfic_WriteWord(0x48,0xB000 | VOL_GAIN<<4 | DAC_GAIN);

    //26M 

    //Others Setting
    Rfic_WriteWord(0x1F,0x5454);  //set rfpll_regvco_vbit=0001 to save
    Rfic_WriteWord(0x3E,0xA037);  //

    Rfic_WriteWord(0x77,0x88ef);  //

    Rfic_WriteWord(0x4F, 0X3732); // 

    Rfic_WriteWord(0x26,0x13A0);  //

    //
    //temp = Rfic_ReadWord(0x28) & 0x3FFF;
    //Rfic_WriteWord(0x28, temp);
    //temp = Rfic_ReadWord(0x29) & 0x3FFF;
    //Rfic_WriteWord(0x29, temp);
}

/* : RDA1846S_BandInitiall                                      */
/* : INI_Band  0:   1:                                  */
/*   :                                                          */
/* : RDA1846S                                       */

const U8 xtal26MAdjust[] = {40, 35, 30, 25, 20, 15, 10, 5, 0, 5, 10, 15, 20, 25, 30, 35, 40 };
void  Rfic_BandInitial(U32 freq)
{
    U16 adjustDat;
    U32 calcFreq;

    calcFreq = freq;
    if(XTAL_ADJUST > 16)
    {
        XTAL_ADJUST = 8; // 
    }
    adjustDat = calcFreq * xtal26MAdjust[XTAL_ADJUST] / 10000000L;
    if(XTAL_ADJUST > 8)// 80
    {
        calcFreq += adjustDat;
    }
    else
    {
        calcFreq -= adjustDat;
    }

    Rfic_WriteWord(0x38,(U16)calcFreq);
    Rfic_WriteWord(0x39,(U16)(calcFreq >> 16));

    if(g_CurrentVfo->wideNarrow == BAND_WIDE)
    {
        Rfic_WriteWord(0x43,0x3028);
    }
    else
    {
        Rfic_WriteWord(0x43,0x4048);
    }
}

/*********************************************************************
*   : RfRxTxOnOffSetup
* : Rfic/ 
* : 
* ON_FLAG:0:  1:RX on  2:  3:TX on  4:
* :
* :
*     2019.03.10 hht  v1.0
***********************************************************************/
void Rfic_RxTxOnOffSetup(U8  ON_FLAG)
{
    if ((ON_FLAG == RFIC_TXON || ON_FLAG == RFIC_TXTONE) &&
        (Radio_IsTxAuthorized(g_CurrentVfo->tx->frequency) != TRUE))
    {
        Rfic_WriteWord(0x30, 0x0000);
        return;
    }

    if(ON_FLAG == RFIC_IDLE || ON_FLAG == RFIC_RXON || ON_FLAG == RFIC_TXON)
    {
        ResetSqlFilter();
    }

    if(g_CurrentVfo->wideNarrow == BAND_WIDE && (ON_FLAG == RFIC_RXON || ON_FLAG == RFIC_TXON))
    {
        Rfic_WriteWord(0x30, 0x0200);
    }
    else
    {
        Rfic_WriteWord(0x30, 0x0000);
    }

    switch(ON_FLAG)
    {
        case RFIC_RXON:
            Rfic_WriteWord(0x30, 0xBFF1);
            break;

        case RFIC_TXON:
            Rfic_WriteWord(0x30, 0xC1FE);
            break;

        case RFIC_TONE: // 
            Rfic_WriteWord(0x30, 0X0302);
            break;

        case RFIC_TXTONE:// 
            Rfic_WriteWord(0X30, 0XC3FA);
            break;
        default:
        case RFIC_IDLE:
            /* 0x30 = 0x0000 is already written by the wide/narrow block
               above for RFIC_IDLE (upstream does the same); keep this case
               empty so IDLE does not write the register twice. */
            break;
    }   
}

U8  Rfic_GetRxTxState(void)
{
    U16 temp;

    temp = Rfic_ReadWord(0x30);
    if(temp & 0X0002)
    {// 
        return 1;
    }
    else
    {// 
        return 0;
    }
}

U16 Rfic_GetRssiVal(void)
{
    U16 temp;

    temp = Rfic_ReadWord(0x67) & 0x01FF;
    temp >>= 1;

    return temp;
}

U16 Rfic_GetSqlRssiVal(void)
{
    if(g_radioInform.sqlLevel == 0 || sqlRssiValid == 0)
    {
        return Rfic_GetRssiVal();
    }

    return SqlRssiEmaRead();
}

U8  Rfic_GetNoiseVal(void)
{
    U16 temp;

    temp = Rfic_ReadWord(0x65) & 0X7F;

    return temp;
}

/***********************************************************************
*     Rfic_SQLSetup
*       
* : REG_78H
*             rssi_sq_th_in[7:0]   REG_78H[15:8]
*             rssi_sq_th_out[7:0]  REG_78H[7:0]
***********************************************************************/
void Rfic_SQLSetup()
{
    U8 index;
    U8 i = TH_SQL_TAB_MUTE[g_radioInform.sqlLevel];
    U16 FREQ_TEMP;

    UINT_BUFF = TH_SQL_TAB[g_radioInform.sqlLevel];
    FREQ_TEMP = g_CurrentVfo->rx->frequency / 100000;
    if(g_CurrentVfo->rx->frequency >= 40000000)
    {
        index = (FREQ_TEMP - 400) / 10;
        if( TH_SQL_TAB[g_radioInform.sqlLevel] > OFFSET_SQL_U_400[index] )
        {
            UINT_BUFF = UINT_BUFF - OFFSET_SQL_U_400[index];
            i = TH_SQL_TAB_MUTE[g_radioInform.sqlLevel] - OFFSET_SQL_U_400[index];
        }
    }
    else if(g_CurrentVfo->rx->frequency >= 30000000)
    {
        index = (FREQ_TEMP - 350) / 5;
        if( TH_SQL_TAB[g_radioInform.sqlLevel] > OFFSET_SQL_U_350[index] )
        {
            UINT_BUFF = UINT_BUFF - OFFSET_SQL_U_350[index];
            i = TH_SQL_TAB_MUTE[g_radioInform.sqlLevel] - OFFSET_SQL_U_350[index];
        }
    }
    else if(g_CurrentVfo->rx->frequency >= 13000000 && g_CurrentVfo->rx->frequency < 18000000)
    {
        index = (FREQ_TEMP - 130) / 5;
        if(index > 9)
        {
            index = 9;
        }

        if( TH_SQL_TAB[g_radioInform.sqlLevel] > OFFSET_SQL_V_136[index] )
        {
            UINT_BUFF = UINT_BUFF - OFFSET_SQL_V_136[index];
            i = TH_SQL_TAB_MUTE[g_radioInform.sqlLevel] - OFFSET_SQL_V_136[index];
        }
    }
    else
    {
        if(g_CurrentVfo->rx->frequency >= 20000000)
        {
            index = (FREQ_TEMP - 200) / 5;
            if( TH_SQL_TAB[g_radioInform.sqlLevel] > OFFSET_SQL_V_200[index] )
            {
                UINT_BUFF = UINT_BUFF - OFFSET_SQL_V_200[index];
                i = TH_SQL_TAB_MUTE[g_radioInform.sqlLevel] - OFFSET_SQL_V_200[index];
            }
        }
        else
        {//AMV 130M
            UINT_BUFF = TH_SQL_TAB[9] - OFFSET_SQL_V_136[0];
            i = UINT_BUFF - 3;
        }
    }
    sqlOpenThreshold = UINT_BUFF;
    sqlCloseThreshold = i;
    if(sqlCloseThreshold >= sqlOpenThreshold)
    {
        sqlCloseThreshold = sqlOpenThreshold == 0 ? 0 : sqlOpenThreshold - 1;
    }
    i = sqlCloseThreshold;
    ResetSqlFilter();
    UINT_BUFF = (UINT_BUFF << 8) | i;
    Rfic_WriteWord(0X78, UINT_BUFF);
}

#if SQL_DEBUG_OVERLAY
/* closeFlag 0 = sqlOpenThreshold, 1 = sqlCloseThreshold (REG_78H counts). */
U8 Rfic_GetSqlThreshold(U8 closeFlag)
{
    return closeFlag ? sqlCloseThreshold : sqlOpenThreshold;
}
#endif

/*********************************************************************
*   : RfSetAfout
* : Rfic
* : 
* : 0:MUTE 1 RX AFOUT   2:BEEP/ TX Side Ton  3:RX ALARM TONE 
* :
* :
*     2019.03.10 hht  v1.0
***********************************************************************/
const U16 afState[] =
{
    0x0000, // MUTE 
    0x0100, // RX AFOUT 
    0x0200, // RX ALARM TON
    0x0300, // BEEP
    0x0600, // CTC/DCS Rx out for Testing
    0x0800, // FSK Rx out for Testing 
};

void Rfic_SetAfout(U8  state)
{
    U16 reg47h,volData = 25;

    reg47h = 0x6040;
    reg47h |= afState[state&0x0F];

    if(RF_Baseband_Mode == ModeAM && state == 1)   
    {
        reg47h |= 0x0600;
    }
    Rfic_WriteWord(0x47,reg47h );

    if(state == 3 || state == 0xF1)
    {//Beep 
        Rfic_WriteWord(0x48,0xB800 | 10<<4 | 2); 
    }
    else
    {
        if(g_CurrentVfo->wideNarrow == BAND_WIDE )
        {
            volData = VOLUMN_WIDEBAND & 0X3F;
        }
        else
        {
            volData = VOLUMN_NARROWBAND & 0X3F;
        }
        if(RF_Baseband_Mode == ModeAM)
        {
            Rfic_WriteWord(0x48,0xB3AA); 
        }
        else
        {
            Rfic_WriteWord(0x48,0x8000 | volData<<4 | DAC_GAIN); 
        }
    }
}

void Rfic_ConfigRxMode(void)
{
    GetHardWorkBand(g_CurrentVfo->rx->frequency/10000);
    if(g_CurrentVfo->rx->frequency >= 10800000 && g_CurrentVfo->rx->frequency < 13600000 )
    {
        Rfic_SwitchFM_AM(ON);
    }
    else
    {
        Rfic_SwitchFM_AM(OFF);
    }
    RF_PowerSet(g_ChannelVfoInfo.BandFlag,PWR_OFF);
    Rfic_WriteWord(0x37, REG_37 | 0x0F | BIT9);
    Rfic_RxTxOnOffSetup(RFIC_IDLE);
    Rfic_BandInitial(g_CurrentVfo->rx->frequency);
    Rfic_SQLSetup();
    CTS_DCS_RECE_Initial();
    Rfic_SetScramble(g_CurrentVfo->scarmble,g_CurrentVfo->rx->frequency);
    Rfic_RxTxOnOffSetup(RFIC_RXON);
    RF_PowerSet(g_ChannelVfoInfo.BandFlag,PWR_RXON);
}

void Rfic_ConfigTxMode(void)
{
    U16 temp,gain;

    if (Radio_IsTxAuthorized(g_CurrentVfo->tx->frequency) != TRUE)
    {
        return;
    }

    ResetSqlFilter();
    RF_PowerSet(g_ChannelVfoInfo.BandFlag,PWR_OFF);
    Rfic_SwitchFM_AM(ModeFM);
    Rfic_WriteWord(0x37, REG_37 | 0x0F);
    Rfic_RxTxOnOffSetup(RFIC_IDLE);
    Rfic_BandInitial(g_CurrentVfo->tx->frequency);
    CTS_DCS_SEND_Initial();
    gain = DEPTH_MIC_MODULATION % 32;
    temp = Rfic_ReadWord(0x7D) & 0XFFE0;
    temp |= gain;
    Rfic_WriteWord(0x7d, temp);
    Rfic_SetScramble(g_CurrentVfo->scarmble,g_CurrentVfo->tx->frequency);
    Rfic_RxTxOnOffSetup(RFIC_TXON);
    Rfic_MicIn_Enable();
    Rfic_SetPA(Rfic_GetTxPAPara());
    RF_PowerSet(g_ChannelVfoInfo.BandFlag,PWR_TXON);
    LedTxSwitch(LED_ON);
}

#define DTMF_TH   20                  // 0 ~ 63
void Rfic_EnterDTMFMode(U8  flagTx)
{
    Rfic_WriteWord(0x24,0x807F | DTMF_TH << 7); //[12:7]threshold

    if(flagTx == 1)
    {
        Rfic_WriteWord(0x70, 0xE0E0);               // BIT8 - 14: Tone1 Gain/ BIT0 - 6  Tone2/FSK Gain  
    }

    Rfic_WriteWord(0x3F, 0X0800);
}

void Rfic_ExitDTMFMode(void)
{
    U16 temp;

    temp = Rfic_ReadWord(0x24) & 0xffdf;
    Rfic_WriteWord(0x24, temp);
    Rfic_WriteWord(0x70, 0X0000);
    Rfic_SetScramble(g_CurrentVfo->scarmble,g_CurrentVfo->rx->frequency);
}

void Rfic_SetDtmfFreq( U16 tone1Freq, U16 tone2Freq)
{
    Rfic_WriteWord(0x71, tone1Freq);
    Rfic_WriteWord(0x72, tone2Freq);
} 

extern U8  Rfic_GetDTMF_Link(void)
{
    U16 temp;

    temp = Rfic_ReadWord(0x3F);
    if((temp & 0x0800) == 0)
    {
        return 0;
    }

    temp = Rfic_ReadWord(0X0C);
    if(temp & 0x0001)
    {
        Rfic_WriteWord(0x02, 0x0000); // Clear Int
        return 1;
    }

    return 0;
}

extern U8  Rfic_ReadDTMF(void)
{
    U16 temp;

    temp = (Rfic_ReadWord(0x0B) >> 8) & 0X0F;
    return temp;
}

void Rfic_EnterFSKMode(U8  flagTx)
{
    /*if(flagTx == 1)
 {
        Rfic_WriteWord(0X70, 0X00E0);  // Gain
 }*/

#if FSK2400
    Rfic_WriteWord(0x58,0x00C9);
#else
    Rfic_WriteWord(0x58,0x00C1);
#endif //FSK2400
    //Rfic_WriteWord(0X70, 0X00AC);  // Gain
    Rfic_WriteWord(0X70, 0X00E0);  // Gain

#if FSK2400
    Rfic_WriteWord(0x72,FSK_BAUD<<1); //2400bps
#else
    Rfic_WriteWord(0x72,FSK_BAUD); //1200bps
#endif //FSK2400

    Rfic_WriteWord(0x5C,0x5665); 
    Rfic_WriteWord(0x5D,(FSK_LEN*2-1)<<8); //[15:8]fsk tx length(byte) 

    Rfic_WriteWord(0x59, REG_59 | 0X4000); //Clear FiFO
    Rfic_WriteWord(0X59, REG_59 | 0X1000); // ENABLE FSK RX
    Rfic_WriteWord(0x3F, 0X2000);
}

void Rfic_ExitFSKMode(void)
{
    Rfic_WriteWord(0x70, 0X0000);
    Rfic_WriteWord(0X58, 0X0000);
}

U8  Rfic_FskTransmit(U16 *pData)
{
    U8  i;

    if (Radio_IsTxAuthorized(g_CurrentVfo->tx->frequency) != TRUE)
    {
        return 0;
    }

    Rfic_WriteWord(0x3F, 0X8000);
    Rfic_WriteWord(0x59, REG_59 | 0x8000);
    Rfic_WriteWord(0x59, REG_59);

    for(i = 0; i < FSK_LEN; i++)
    {
        Rfic_WriteWord(0X5f, pData[i]);
    }
    Rfic_WriteWord(0x59, REG_59 | 0x0800);
    DelayMs(150);
    Rfic_WriteWord(0x59, REG_59);
    return 1;
}

U8  Rfic_GetFskRxFlag(void)
{
    U16 temp;

    temp = Rfic_ReadWord(0x3f);
    if((temp & 0x2000) == 0)
    {
        return 0;
    }

    temp = Rfic_ReadWord(0X0C);
    if(temp & 0x01)
    {
        return 1;
    }

    return 0;
}

U8  Rfic_ReadFskData(U16 *pData)
{
    U8  i;
    U16 temp;

    //uartSendChar(0xcc);
    for(i = 0; i < FSK_LEN; i++)
    {
        pData[i] = Rfic_ReadWord(0x5F);
        //uartSendChar(pData[i]>>8);
        //uartSendChar(pData[i]);
    }

    Rfic_WriteWord(0x02, 0x0000);
    temp = Rfic_ReadWord(0x0B);
    if(temp & 0x10)
    {
        return 1;
    }
    else
    {
        return 0;
    }
}

#define MDC_LEN               14  // 0 - 127
void Rfic_EnterMDC1200Mode(void)
{
    //U16 reg5E;

    Rfic_WriteWord(0x58, 0X37C3);
    Rfic_WriteWord(0X72, 0x3065);

    Rfic_WriteWord(0X70, 0X00B4);  // Gain

    Rfic_WriteWord(0x5D,((MDC_LEN*2-1)<<8)); //[15:8]ffsk tx length(byte)

    Rfic_WriteWord(0x59,REG_59 | 0x4000); //[14]fifo clear
    Rfic_WriteWord(0x59,REG_59 | 0x1000); //[12]fsk_rx_en;[13]scrb=0

    //reg5E = Rfic_ReadWord(0x5E) & 0XFFF8;
    //Rfic_WriteWord(0X5E, reg5E | 0x0001);

    Rfic_WriteWord(0x3F,0x3000); //rx sucs/fifo_af irq mask=1
}

void Rfic_ExitMDC1200Mode(void)
{
    Rfic_WriteWord(0x70, 0X0000);
    Rfic_WriteWord(0X58, 0X0000);
}

//U8  Rfic_MDC1200Transmit(U16 *pData)
extern void Rfic_MDC1200ToneTx(void)
{
    const U8  MDC_SYNC[5] = {0xFB,0x72,0x40,0x99,0xA7};
    const U16 MDC_TXDATA[14] = {0XB604, 0X37D9, 0X8388, 0XE28E, 0X66EC, 0XAEE4, 0XC3DB,  0X158F, 0X19A7, 0X499F, 0X82D4, 0XFAE5, 0X1A96, 0XC9C0,};
    U16 rdata = 0;
    U8  i,cnt = 200;

    if (Radio_IsTxAuthorized(g_CurrentVfo->tx->frequency) != TRUE)
    {
        return;
    }

    Rfic_WriteWord(0x3F,0x8000); //tx sucs irq mask=1

    Rfic_WriteWord(0x59,REG_59 | 0x8000); //[15]fifo clear; [7:4]prmb_size
	Rfic_WriteWord(0x59,REG_59);

	rdata = MDC_SYNC[0]; rdata <<= 8; rdata |= MDC_SYNC[1];
	Rfic_WriteWord(0x5A,rdata);

	rdata = MDC_SYNC[2]; rdata <<= 8; rdata |= MDC_SYNC[3];
	Rfic_WriteWord(0x5B,rdata);

	rdata = MDC_SYNC[4]; rdata <<= 8; rdata |= 0x30       ;  
	Rfic_WriteWord(0x5C,rdata);

	for(i=0;i<MDC_LEN;i++)
	{
        Rfic_WriteWord(0x5F,MDC_TXDATA[i]); //push data to fifo
	}

    DelayMs(20);

    Rfic_WriteWord(0x59,REG_59 | 0x0800); //[11]fsk_tx_en;[13]scrb=0

    while(cnt && !(rdata&0x1)) //polling int
    {
        DelayMs(5);
        rdata = Rfic_ReadWord(0x0C);
		cnt--;
    }

    Rfic_WriteWord(0x02,0x0000); //clear int

    Rfic_WriteWord(0x3F,0x0000); //tx sucs irq mask=0
    Rfic_WriteWord(0x59,REG_59); //fsk_tx_en=0, fsk_rx_en=0

    //return 0;
}

U8  Rfic_GetMDC1200RxFlag(void)
{
    U16 temp;

    temp = Rfic_ReadWord(0X0C);
    if(temp & 0x01)
    {
        Rfic_WriteWord(0x02, 0x0000); // Clear Int
        return 1;
    }

    return 0;
}

U8  Rfic_ReadMDC1200Data(U16 *pData)
{
/*    U8  i;
 U16 temp;

 while(1)
 {
 pData[i] = Rfic_ReadWord(0x5F);

 temp = Rfic_ReadWord(0x02);
 if((temp & BIT12))
 {
 return 1;
 }
 }

 temp = Rfic_ReadWord(0x0B);
 if(temp & 0x10)
 {
 return 1;
 }
 else
 {
 return 0;
 }
 */
		return 0;
}

/**************************************************************
*    : Rfic_SetTone1Freq
*      : , dat = freq(kHz) * 10.32444
*      :  Tone1 
**************************************************************/
void Rfic_SetToneFreq( U16 dat )
{
    // REG_71H: Tone1 Freq   REG_72H: Tone2_Freq
    U32 tone1Freq;

    //tone1Freq = (U32) dat * 1032444 / 100000;
    tone1Freq = (U32) dat * 1032444L / 10000;
    Rfic_WriteWord( 0X71, tone1Freq );
}

static void Rfic_TxSingleTone_OnWithGain(U8 txOn, U8 gain)
{      
    U16 temp;

    if ((txOn != 0) &&
        (Radio_IsTxAuthorized(g_CurrentVfo->tx->frequency) != TRUE))
    {
        Rfic_RxTxOnOffSetup(RFIC_IDLE);
        Rfic_SetAfout(0);
        return;
    }

    temp = Rfic_ReadWord(0X70) & 0X70FF;
    temp = temp | 0x8000 | ((gain % 128) << 8);
    Rfic_WriteWord(0x70, temp);

    if(txOn)
    {
        Rfic_RxTxOnOffSetup(RFIC_TXTONE);
    }
    else
    {
        Rfic_RxTxOnOffSetup(RFIC_TONE);
    }

    Rfic_SetAfout(3); 
}

void  Rfic_TxSingleTone_On(U8  txOn)
{
    Rfic_TxSingleTone_OnWithGain(txOn, 60);
}

static void Rfic_SetRogerAfout(void)
{
    Rfic_WriteWord(0x48, 0xB800 | 2 << 4 | 2);
}

void Rfic_TxRogerTone_On(U8 txOn)
{
    Rfic_TxSingleTone_OnWithGain(txOn, 15);
    Rfic_SetRogerAfout();
}

void Rfic_TxRogerPattern_On(U8 txOn)
{
    Rfic_TxSingleTone_OnWithGain(txOn, 12);
    Rfic_SetRogerAfout();
}

void Rfic_TxSingleTone_Off(void)
{
    U32 freq;
    Rfic_SetToneFreq(0);
    Rfic_WriteWord(0x70, 0X0000);

    if(Rfic_GetRxTxState() == 1)
    {// ToneTone
        Rfic_RxTxOnOffSetup(RFIC_TXON);
        freq = g_CurrentVfo->tx->frequency;
    }
    else
    {
        Rfic_RxTxOnOffSetup(RFIC_RXON);//
        freq = g_CurrentVfo->rx->frequency;
    }

    Rfic_SetAfout(0);
    Rfic_SetScramble(g_CurrentVfo->scarmble,freq);
}

static void Rfic_UpdateSignalFilter(void)
{
    U16 rssi;

    rssi = Rfic_GetRssiVal();

    /* 0 is not a measurement: it must neither seed nor update the filter. */
    if(rssi == 0)
    {
        sqlRssiValid = 0;
        sqlOpen = 0;
        return;
    }

    /* Just out of a reset (RX on, idle, TX, SQL setup, sleep): let the
       receiver settle first. Rfic_GetSqlRssiVal() still returns the raw
       value here, so the meter keeps showing something. */
    if(sqlRssiSettle > 0)
    {
        sqlRssiSettle--;
        return;
    }

    if(sqlRssiValid == 0)
    {
        sqlRssiEma16 = (S32)rssi << 4;
        sqlRssiValid = 1;
    }
    else
    {
        sqlRssiEma16 += (((S32)rssi << 4) - sqlRssiEma16) / 4;
    }
}

extern Boolean Rfic_GetSQLinkState(void)
{
    /* The filter is updated on every call, whatever the squelch level and
       whatever SQL_USE_SOFTWARE says, otherwise the S Meter / dBm Meter fed
       by Rfic_GetSqlRssiVal() stops tracking. */
    Rfic_UpdateSignalFilter();

    //0
    if(g_radioInform.sqlLevel == 0)
    {
        return TRUE;
    }

#if SQL_USE_SOFTWARE
    if(sqlRssiValid == 0)
    {
        return FALSE;
    }

    if(sqlOpen == 0)
    {
        if(SqlRssiEmaRead() >= sqlOpenThreshold)
        {
            sqlOpen = 1;
        }
    }
    else if(SqlRssiEmaRead() < sqlCloseThreshold)
    {
        sqlOpen = 0;
    }

    return sqlOpen;
#else
    if(RFFLAG_SQ)
    {
        return TRUE;
    }

    return FALSE;
#endif
}

void Rfic_FreqScan_Enable(void)
{
    Rfic_WriteWord(0x32, REG_32 | 0X0001);
}

void Rfic_FreqScan_Disable(void)
{
    Rfic_WriteWord(0x32, REG_32);
}

U32 Rfic_CheckFreqScan(void)
{
    U16 temp;
    U32 freqTemp;

    temp = Rfic_ReadWord(0x0D);
    if(temp & 0x8000)
    {
        return 0;
    }

    freqTemp = temp & 0x7FF;
    freqTemp <<= 16;

    freqTemp = freqTemp + Rfic_ReadWord(0x0E);

    return freqTemp;
}

void Rfic_CtcDcsScan_Setup(U32 freq)
{
    Rfic_WriteWord(0x37, REG_37 | 0x0F | BIT9);
    Rfic_RxTxOnOffSetup(RFIC_IDLE);
    Rfic_BandInitial(freq);
    Rfic_WriteWord(0x51, 0x0300); // Set Subaudio Filter BW Mode
    Rfic_RxTxOnOffSetup(RFIC_RXON);
}

U8  Rfic_GetSCtsDcsType(void)
{
    return ctsDcsCodeType;
}

void Rfic_ScanQT_Enable(U8 dcsInverted)
{
    Rfic_SwitchFM_AM(ModeFM);
    RF_PowerSet(g_ChannelVfoInfo.BandFlag, PWR_OFF);
    Rfic_RxTxOnOffSetup(RFIC_IDLE);
    Rfic_WriteWord(0x37, REG_37 | 0x0F | BIT9);
    Rfic_BandInitial(g_CurrentVfo->rx->frequency);
    Rfic_SQLSetup();
    Rfic_WriteWord(0x51, 0x0300 | (dcsInverted ? BIT13 : 0));
    Rfic_RxTxOnOffSetup(RFIC_RXON);
    RF_PowerSet(g_ChannelVfoInfo.BandFlag, PWR_RXON);
}

void Rfic_ScanQT_Disable(void)
{
    Rfic_RxTxOnOffSetup(RFIC_IDLE);
    Rfic_WriteWord(0x37, REG_37 | 0x0F | BIT9);
    Rfic_WriteWord(0x51, 0x0000); 
    /* Put the channel's own CTCSS/DCS decoding back: Rfic_ConfigRxMode() is not
       re-run while the receiver stays open, so the radio would otherwise keep
       receiving without its programmed tone until the next retune. */
    CTS_DCS_RECE_Initial();
    Rfic_RxTxOnOffSetup(RFIC_RXON);
}

extern void Rfic_SwitchFM_AM(U8 mode)
{
    if(mode == RF_Baseband_Mode)
    {
        return;
    }

    if( mode == ModeAM )
    {
        RF_Baseband_Mode = ModeAM;
    }
    else
    {
        RF_Baseband_Mode = ModeFM;
    }
}

U32 Rfic_GetCtsDcsData(void)
{
    U32 subaudio;
    U16 temp;

    temp = Rfic_ReadWord(0x69);
    if(!(temp & 0x8000))// DCS Found
    {
        subaudio = temp & 0x0FFF;
        subaudio <<= 12;
        subaudio = subaudio | (Rfic_ReadWord(0x6A) & 0X0FFF);
        subaudio &= 0x007FFFFF;
        ctsDcsCodeType = SUBAUDIO_DCS_N;

        if(subaudio == 0x002AAAAA || subaudio == 0x00555555 ||
           subaudio == 0x007FFFFF)
        {
            ctsDcsCodeType = SUBAUDIO_NONE;
            subaudio = 0;
        }

        return subaudio;
    }

    temp = Rfic_ReadWord(0x68);
    if(!(temp & 0x8000))
    {
        subaudio = temp & 0x1FFF;
        ctsDcsCodeType = SUBAUDIO_CTS;
        return subaudio;
    }

    ctsDcsCodeType = SUBAUDIO_NONE;
    return 0;
}

void Rfic_ByteWrite(U8  ByteData)
{
    U8  MaskData = 0x80;            // MSB first 

    while(MaskData)                           // 16times as loop 
    {
        RFIC_SCK_L;
        if(MaskData & ByteData)
        {
            RFIC_SDA_H;
        }
        else
        {
            RFIC_SDA_L; 
        }
        Rfic_delay(5);
        RFIC_SCK_H;
        Rfic_delay(5);
        MaskData >>= 1;
    }
}

void Rfic_WriteWord(U8  devAddr,U16 devData)
{
    RFIC_SCN_L;
    Rfic_delay(5);
    Rfic_ByteWrite(devAddr);
    Rfic_ByteWrite(devData >> 8);
    Rfic_ByteWrite(devData);
    RFIC_SCN_H;
    Rfic_delay(5);
    RFIC_SCK_L;
}

U16 Rfic_ReadWord(U8  devAddr)
{
    U16 MaskData = 0x8000;           // MSB first 
    U16 devData = 0;            // 

    devAddr |= BIT7;
    RFIC_SCN_L;
    Rfic_delay(5);
    Rfic_ByteWrite(devAddr);
    RFIC_SCK_L;
    Rfic_delay(5);    
    RFIC_SDA_IN;                       // set as input
    RFIC_SDA_H;
    Rfic_delay(5);
    while(MaskData)
    {
        devData <<= 1;
        RFIC_SCK_H;
        if(RFIC_SDA_VAL)
        {       
            devData |= 0x0001;
        }
        Rfic_delay(5);
        RFIC_SCK_L;
        Rfic_delay(5);
        MaskData >>= 1;
    }
    RFIC_SDA_OUT;                       // set as output
    RFIC_SCN_H;
    Rfic_delay(5);
    RFIC_SDA_L;
    RFIC_SCK_L;

    return(devData);
}
