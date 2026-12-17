#include "includes.h"

STR_MENUINFO g_menuInfo;

extern void ResetMenuExitTime(void)
{
    g_menuInfo.menuExitTime = 50 * (g_radioInform.menuExitTime + 1);

    if (g_radioInform.menuExitTime == 10)
    {
        g_menuInfo.menuExitTime += 50;
    }
}

extern U32 loadCtcssVal(U16 ctcss)
{
    U8 i = 0;

    /* A DCS value must read as OFF above. Never let one reach
       g_menuInfo.inputVal here (the Hz display uses it directly). */
    if (GetCTSDCSType(ctcss) != SUBAUDIO_CTS)
    {
        g_menuInfo.inputVal = 0;
        return 0;
    }

    if (ctcss < CTCS_TAB[0] || ctcss > 26000)
    {
        g_menuInfo.inputVal = ctcss;
    }
    else
    {
        for (i = 0; i < 51; i++)
        {
            if (ctcss == CTCS_TAB[i])
            {
                break;
            }
            if (ctcss < CTCS_TAB[i])
            {
                i -= 1;
                break;
            }
        }
        g_menuInfo.inputVal = ctcss;
    }
    return i;
}

/* The TX power submenu lists LOW, MID, HIGH as positions 0..2, while the
   stored encoding is 0 = High, 1 = Low, 2 = Mid. These two convert in both
   directions so the display order never has to match the stored order. */
static U8 TxPowerToMenuItem(U8 storedValue)
{
    /* 0 -> 2, 1 -> 0, 2 -> 1 */
    return (U8)((Radio_TxPowerSanitize(storedValue) + 2) % 3);
}

static U8 TxPowerFromMenuItem(U8 menuItem)
{
    /* 0 -> 1, 1 -> 2, 2 -> 0 */
    return (U8)((menuItem + 1) % 3);
}

/* Channel Name only applies to memory channels. When the selected
   A/B/C/D entry is a VFO, the item must not be selectable. */
static Boolean Menu_ChNameDisabled(void)
{
    STR_CH_VFO_INFO *context = Radio_MenuContextGet();

    return (context != NULL && context->chVfoMode == VFO_MODE);
}

/* MDF-A / MDF-B are only meaningful in Single/Dual monitor modes.
   In Tri/Quad monitor mode they must be hidden from the menu. */
static Boolean Menu_MdfDisabled(void)
{
    return (g_radioInform.dualRxFlag >= MONITOR_MODE_TRI);
}

static Boolean Menu_ItemDisabled(U8 index)
{
    if (index == S_CHNAME && Menu_ChNameDisabled())
    {
        return TRUE;
    }
    if ((index == S_MDF1 || index == S_MDF2) && Menu_MdfDisabled())
    {
        return TRUE;
    }
    return FALSE;
}

extern void Menu_GetSubItemPara(U8 menuIndex)
{
    STR_CH_VFO_INFO *context = Radio_MenuContextGet();

    g_menuInfo.inputMode = MENU_ONE_SELECT;
    switch (menuIndex)
    {
    case S_CHNAME:
        g_menuInfo.inputMode = MENU_ONE_CHAR;
        g_inputbuf.maxLen = 12;
        g_inputbuf.isFirstInput = 0xaa;

        if (context->chVfoMode == VFO_MODE)
        { // ƵģʽҪŵ
            g_menuInfo.selectedItem = 0xFFFF;
            break;
        }

        if (!(context->channelName[0] == 0xFF || context->channelName[0] == 0x00))
        {
            context->channelName[12] = 0;
            g_inputbuf.len = sprintf(g_inputbuf.buf, "%s", context->channelName);
        }
        g_menuInfo.selectedItem = 0;
        break;
    case S_RXFREQ:
        g_menuInfo.inputMode = MENU_CH_FREQ;
        g_menuInfo.selectedItem = context->freqRx.frequency;
        break;
    case S_TXFREQ:
        g_menuInfo.inputMode = MENU_CH_FREQ;
        g_menuInfo.selectedItem = context->freqTx.frequency;
        break;
    case S_RXCTS:
        g_menuInfo.inputMode = MENU_ONE_CTCSS;
        g_menuInfo.subMaxItem = 51;
        /* One stored number holds CTCSS, DCS or none (type from its
           range). A DCS value must read as OFF here, not as Hz:
           loadCtcssVal(17) showed D114N channels as "1.7Hz". */
        if (context->freqRx.dcsCtsType == SUBAUDIO_CTS)
        {
            g_menuInfo.selectedItem = loadCtcssVal(context->freqRx.dcsCtsNum);
        }
        else
        {
            g_menuInfo.selectedItem = 0;
            g_menuInfo.inputVal = 0;
        }
        break;
    case S_RXDCS:
        g_menuInfo.inputMode = MENU_ONE_DECODE;
        g_menuInfo.subMaxItem = 212;

        if ((context->rx->dcsCtsNum & 0xA0000000) == 0XA0000000)
        { // ̶Ϊ211
            g_menuInfo.selectedItem = 211;
            g_sysRunPara.decoderCode = context->rx->dcsCtsNum;
        }
        else if (context->rx->dcsCtsType == SUBAUDIO_CTS ||
                 context->rx->dcsCtsNum > 210)
        {
            g_menuInfo.selectedItem = 0;
            g_sysRunPara.decoderCode = 0;
        }
        else
        {
            g_menuInfo.selectedItem = context->rx->dcsCtsNum;
        }
        break;
    case S_TXCTS:
        g_menuInfo.inputMode = MENU_ONE_CTCSS;
        g_menuInfo.subMaxItem = 51;
        if (context->freqTx.dcsCtsType == SUBAUDIO_CTS)
        {
            g_menuInfo.selectedItem = loadCtcssVal(context->freqTx.dcsCtsNum);
        }
        else
        {
            g_menuInfo.selectedItem = 0;
            g_menuInfo.inputVal = 0;
        }
        break;
    case S_TXDCS:
        g_menuInfo.inputMode = MENU_ONE_DECODE;
        g_menuInfo.subMaxItem = 212;
        if ((context->tx->dcsCtsNum & 0xA0000000) == 0XA0000000)
        { // ̶Ϊ211
            g_menuInfo.selectedItem = 211;
            g_sysRunPara.decoderCode = context->tx->dcsCtsNum;
        }
        else if (context->tx->dcsCtsType == SUBAUDIO_CTS ||
                 context->tx->dcsCtsNum > 210)
        {
            g_menuInfo.selectedItem = 0;
            g_sysRunPara.decoderCode = 0;
        }
        else
        {
            g_menuInfo.selectedItem = context->tx->dcsCtsNum;
        }
        break;
    case S_WN:
        g_menuInfo.subMaxItem = 2;
        g_menuInfo.selectedItem = context->wideNarrow;
        break;
    case S_TXPR:
        g_menuInfo.subMaxItem = 3;
        g_menuInfo.selectedItem = TxPowerToMenuItem(context->txPower);
        break;
    case S_SPMUTE:
        g_menuInfo.subMaxItem = 2;
        g_menuInfo.selectedItem = context->spMute;
        break;
    case S_TXFORBID:
        g_menuInfo.subMaxItem = 2;
        g_menuInfo.selectedItem = g_radioInform.txForbid;
        break;
    case S_SFTD:
        g_menuInfo.subMaxItem = 3;
        g_menuInfo.selectedItem = context->freqDir;
        break;
    case S_OFFSE:
        g_menuInfo.inputMode = MENU_ONE_FREQ;
        g_menuInfo.selectedItem = context->freqOffset;
        g_menuInfo.inputVal = g_menuInfo.selectedItem;
        break;
    case S_MEMCH:
    case S_DELCH:
        g_menuInfo.subMaxItem = 999;
        g_menuInfo.inputMode = MENU_ONE_CODE;
        g_menuInfo.selectedItem = Radio_MenuContextChannelNumber();
        break;
    case S_VFOSCAN:
        g_menuInfo.subMaxItem = VFO_BAND_COUNT;
        g_menuInfo.selectedItem = g_radioInform.vfoScanBand;
        break;
    case S_TXBAND200:
        g_menuInfo.subMaxItem = 2;
        g_menuInfo.selectedItem = g_radioInform.txBand200Enable;
        break;
    case S_TXBAND350:
        g_menuInfo.subMaxItem = 2;
        g_menuInfo.selectedItem = g_radioInform.txBand350Enable;
        break;
    case S_TXBANDUHF:
        g_menuInfo.subMaxItem = 2;
        g_menuInfo.selectedItem = g_radioInform.txBandUhfEnable;
        break;
    case S_TXBANDVHF:
        g_menuInfo.subMaxItem = 2;
        g_menuInfo.selectedItem = g_radioInform.txBandVhfEnable;
        break;
    case S_SCREV:
        g_menuInfo.subMaxItem = 3;
        g_menuInfo.selectedItem = g_radioInform.scanMode;
        break;
    case S_DTST:
        g_menuInfo.subMaxItem = 4;
        g_menuInfo.selectedItem = g_radioInform.dtmfTone;
        break;
    case S_PTTID:
        g_menuInfo.subMaxItem = 4;
        g_menuInfo.selectedItem = context->pttIdMode;
        break;
    case S_PTTLT:
        g_menuInfo.subMaxItem = 6;
        g_menuInfo.selectedItem = g_radioInform.pttIdTime;
        break;
    case S_SQL:
        g_menuInfo.subMaxItem = 10;
        g_menuInfo.selectedItem = g_radioInform.sqlLevel;
        break;
    case S_SAVE:
        g_menuInfo.subMaxItem = 6;
        g_menuInfo.selectedItem = g_radioInform.saveLevel;
        break;
    case S_VOX:
        g_menuInfo.subMaxItem = 2;
        g_menuInfo.selectedItem = g_radioInform.voxSwitch;
        break;
    case S_VOXLV:
        g_menuInfo.inputMode = MENU_ONE_CODE;
        g_menuInfo.subMaxItem = 2;
        g_menuInfo.selectedItem = g_radioInform.voxLevel;
        break;
    case S_VOXDLY:
        g_menuInfo.subMaxItem = 16;
        g_menuInfo.selectedItem = g_radioInform.voxDelay;
        break;
    case S_TOT:
        g_menuInfo.subMaxItem = 13;
        g_menuInfo.selectedItem = g_radioInform.totLevel;
        break;
    case S_MENUEXIT:
        g_menuInfo.subMaxItem = 11;
        g_menuInfo.selectedItem = g_radioInform.menuExitTime;
        break;
    case S_BEEP:
        g_menuInfo.subMaxItem = 2;
        g_menuInfo.selectedItem = g_radioInform.beepsSwitch;
        break;
    case S_ROGE:
        g_menuInfo.subMaxItem = 20;
        g_menuInfo.selectedItem = g_radioInform.txOffTone;
        break;
    case S_BUSYLOCK:
        g_menuInfo.subMaxItem = 2;
        g_menuInfo.selectedItem = context->busyLock;
        break;
    case S_PONTYPE:
        g_menuInfo.subMaxItem = 5;
        g_menuInfo.selectedItem = g_radioInform.OpFlag1.Bit.b3;
        break;
    case S_PONTONE:
        g_menuInfo.subMaxItem = 2;
        g_menuInfo.selectedItem = g_radioInform.OpFlag1.Bit.b2;
        break;
    case S_PONMSG:
        g_menuInfo.inputMode = MENU_ONE_CHAR;
        g_inputbuf.maxLen = 16;
        g_inputbuf.isFirstInput = 0xaa;

        // δ
        if (!(powerOnMsg[0] == 0xFF || powerOnMsg[0] == 0x00))
        {
            g_inputbuf.len = sprintf(g_inputbuf.buf, "%s", powerOnMsg);
        }
        g_menuInfo.selectedItem = 0;
        break;
    case S_PWR:
        g_menuInfo.subMaxItem = 2;
        g_menuInfo.selectedItem = g_radioInform.pwrPwdFlag;
        break;
    case S_TDR:
        g_menuInfo.subMaxItem = MONITOR_MODE_COUNT;
        g_menuInfo.selectedItem = g_radioInform.dualRxFlag < MONITOR_MODE_COUNT ?
                                      g_radioInform.dualRxFlag : 0;
        break;
    case S_MDF1:
        g_menuInfo.subMaxItem = 4;
        g_menuInfo.selectedItem = g_radioInform.channleDisA;
        break;
    case S_MDF2:
        g_menuInfo.subMaxItem = 4;
        g_menuInfo.selectedItem = g_radioInform.channleDisB;
        break;
    case S_RPSTE:
        g_menuInfo.subMaxItem = 11;
        g_menuInfo.selectedItem = g_radioInform.rpste;
        break;
    case S_RPTRL:
        g_menuInfo.subMaxItem = 11;
        g_menuInfo.selectedItem = g_radioInform.rptrl;
        break;
    case S_RTONE:
        g_menuInfo.subMaxItem = 4;
        g_menuInfo.selectedItem = g_radioInform.rtone;
        break;
    case S_STEP:
        g_menuInfo.subMaxItem = 8;
        g_menuInfo.selectedItem = context->freqStep;
        break;
    case S_TAIL:
        g_menuInfo.subMaxItem = 2;
        g_menuInfo.selectedItem = g_radioInform.tailSwitch;
        break;
    case S_ALMOD:
        g_menuInfo.subMaxItem = ALARM_MODE_COUNT;
        g_menuInfo.selectedItem = g_radioInform.alarmMode < ALARM_MODE_COUNT ?
                                      g_radioInform.alarmMode : 0;
        break;
    case S_ALARMPATTERN:
        g_menuInfo.subMaxItem = ALARM_PATTERN_COUNT;
        g_menuInfo.selectedItem = g_radioInform.alarmPattern < ALARM_PATTERN_COUNT ?
                                      g_radioInform.alarmPattern : 0;
        break;
    case S_SK1:
        g_menuInfo.subMaxItem = 6;
        g_menuInfo.selectedItem = g_radioInform.userSideKey[0] > 5 ? 0 : g_radioInform.userSideKey[0];
        break;
    case S_SKL1:
        g_menuInfo.subMaxItem = 6;
        g_menuInfo.selectedItem = g_radioInform.userSideKey[1] > 5 ? 0 : g_radioInform.userSideKey[1];
        break;
    case S_SK2:
        g_menuInfo.subMaxItem = 6;
        g_menuInfo.selectedItem = g_radioInform.userSideKey[2] > 5 ? 0 : g_radioInform.userSideKey[2];
        break;
    case S_ABR:
        g_menuInfo.subMaxItem = 5;
        g_menuInfo.selectedItem = g_radioInform.autoBack;
        break;
    case S_AUTOLK:
        g_menuInfo.subMaxItem = 4;
        g_menuInfo.selectedItem = g_radioInform.keyAutoLock;
        break;
    case S_RESET:
        g_menuInfo.subMaxItem = 2;
        g_menuInfo.selectedItem = 0;
        break;
    case S_WATCH:
        g_menuInfo.subMaxItem = 1;
        g_menuInfo.selectedItem = 0;
        break;
    case S_INFO:
    case S_SPECTRUM:
    default:
        g_menuInfo.inputMode = MENU_ONE_NULL;
        g_menuInfo.subMaxItem = 2;
        g_menuInfo.selectedItem = 0;
        break;
    }
}

extern void Menu_EnterMode(void)
{
    ResetInputBuf();

    LCD_ClearWorkArea();
    // قǰѡмĿΪĿ꣬ٽ˫ع
    Radio_MenuContextEnter();
    DualStandbyWorkOFF();
    g_menuInfo.menuMaxItem = MENU_MAX_CNT;
    while (Menu_ItemDisabled(g_menuInfo.menuIndex))
    {
        if (g_menuInfo.menuIndex < g_menuInfo.menuMaxItem - 1)
        {
            g_menuInfo.menuIndex++;
        }
        else
        {
            g_menuInfo.menuIndex = 0;
        }
    }
    g_menuInfo.isSubMenu = 0;
    g_menuInfo.fastSelect = 0;
    g_menuInfo.fastInTime = 0;
    g_menuInfo.inputLen = 0;
    ResetMenuExitTime();
    g_sysRunPara.sysRunMode = MODE_MENU;
    Menu_GetSubItemPara(g_menuInfo.menuIndex);

    Menu_Display();
    BeepOut(BEEP_FASTSW);
}

extern void Menu_ExitMode(void)
{
    if (g_sysRunPara.sysRunMode != MODE_MENU)
    {
        return;
    }

    // õѡмĿ
    Radio_MenuContextSave();
    Flash_SaveRadioImfosData();
    Radio_MonitorConfigRefresh();
    g_menuInfo.preIndex = g_menuInfo.menuIndex;

    g_sysRunPara.sysRunMode = MODE_MAIN;
    g_rfRxState = RX_READY;
    g_menuInfo.menuExitTime = 0;

    ResetInputBuf();
    // лΪʾ
    DisplayHomePage();
}

extern void Menu_Up(void)
{
    ResetMenuExitTime();
    ResetInputBuf();
    if (g_menuInfo.isSubMenu)
    {
        if (g_menuInfo.selectedItem < g_menuInfo.subMaxItem - 1)
        {
            g_menuInfo.selectedItem++;
        }
        else
        {
            g_menuInfo.selectedItem = 0;
        }
        g_menuInfo.inputVal = 0;
    }
    else
    {
        if (g_menuInfo.menuIndex < g_menuInfo.menuMaxItem - 1)
        {
            g_menuInfo.menuIndex++;
        }
        else
        {
            g_menuInfo.menuIndex = 0;
        }
        while (Menu_ItemDisabled(g_menuInfo.menuIndex))
        {
            if (g_menuInfo.menuIndex < g_menuInfo.menuMaxItem - 1)
            {
                g_menuInfo.menuIndex++;
            }
            else
            {
                g_menuInfo.menuIndex = 0;
            }
        }
        Menu_GetSubItemPara(g_menuInfo.menuIndex);
    }
    Menu_Display();
}

extern void Menu_Down(void)
{
    ResetMenuExitTime();
    ResetInputBuf();
    if (g_menuInfo.isSubMenu)
    {
        if (g_menuInfo.selectedItem)
        {
            g_menuInfo.selectedItem--;
        }
        else
        {
            g_menuInfo.selectedItem = g_menuInfo.subMaxItem - 1;
        }
        g_menuInfo.inputVal = 0;
    }
    else
    {
        if (g_menuInfo.menuIndex)
        {
            g_menuInfo.menuIndex--;
        }
        else
        {
            g_menuInfo.menuIndex = g_menuInfo.menuMaxItem - 1;
        }
        while (Menu_ItemDisabled(g_menuInfo.menuIndex))
        {
            if (g_menuInfo.menuIndex)
            {
                g_menuInfo.menuIndex--;
            }
            else
            {
                g_menuInfo.menuIndex = g_menuInfo.menuMaxItem - 1;
            }
        }
        Menu_GetSubItemPara(g_menuInfo.menuIndex);
    }
    Menu_Display();
}

const U16 CtcssCalcTbl[10] = {0, 1000, 2000, 300, 400, 500, 600, 700, 800, 900};
const U16 CtcssCalcMul[3] = {100, 10, 1};
void CtcssTypeIn(U8 num)
{
    U8 input;
    U8 i;

    input = num - '0';
    if (g_menuInfo.inputLen == 0 || g_menuInfo.inputLen == 4)
    {
        if (input)
        {
            if (input < 3 || input > 5)
            {
                g_menuInfo.inputVal = CtcssCalcTbl[input];
                if (input < 3)
                {
                    g_menuInfo.inputLen = 1;
                }
                else
                {
                    g_menuInfo.inputLen = 2;
                }
            }
            else
            {
                return;
            }
        }
        else
        {
            g_menuInfo.selectedItem = 0;
            g_menuInfo.inputVal = 0;
        }
    }
    else
    {
        g_menuInfo.inputVal += CtcssCalcMul[g_menuInfo.inputLen - 1] * input;
        g_menuInfo.inputLen++;

        if (g_menuInfo.inputVal <= CTCS_TAB[0])
        {
            g_menuInfo.selectedItem = 0;
        }
        else
        {
            for (i = 0; i < 51; i++)
            {
                if (g_menuInfo.inputVal == CTCS_TAB[i])
                {
                    break;
                }
                if (g_menuInfo.inputVal < CTCS_TAB[i])
                {
                    i -= 1;
                    break;
                }
            }
            g_menuInfo.selectedItem = i;
        }
    }
    BeepOut(BEEP_FASTSW);
}

void FreqTypeIn(U8 input)
{
    U8 temp;
    U32 tempFreq;

    g_inputbuf.buf[g_inputbuf.len++] = input;

    if (g_inputbuf.len == 1 || g_inputbuf.len >= 7)
    {
        g_inputbuf.len = 1;
        g_inputbuf.buf[0] = input;
        g_menuInfo.inputVal = 0;
    }

    // 
    temp = g_inputbuf.buf[g_inputbuf.len - 1] - '0';
    BeepOut(BEEP_NULL);

    if (g_inputbuf.len == 6)
    {
        g_inputbuf.buf[g_inputbuf.len] = 0;
        tempFreq = atol(g_inputbuf.buf);

        if (temp == 9)
        {
            g_menuInfo.inputVal = tempFreq * 10 - MOD_LIST[temp];
        }
        else
        {
            g_menuInfo.inputVal = tempFreq * 10 + MOD_LIST[temp];
        }
    }
}

void ChanlFreqTypeIn(U8 input)
{
    U8 temp;
    U32 tempFreq;

    g_inputbuf.buf[g_inputbuf.len++] = input;

    if (g_inputbuf.len == 1 || g_inputbuf.len >= 7)
    {
        g_inputbuf.len = 1;
        g_inputbuf.buf[0] = input;
        g_menuInfo.inputVal = 0;
    }

    // 
    temp = g_inputbuf.buf[g_inputbuf.len - 1] - '0';
    BeepOut(BEEP_NULL);

    if (g_inputbuf.len == 6)
    {
        g_inputbuf.buf[g_inputbuf.len] = 0;
        tempFreq = atol(g_inputbuf.buf);

        if (temp == 9)
        {
            g_menuInfo.inputVal = tempFreq * 100 - MOD_LIST[temp];
        }
        else
        {
            g_menuInfo.inputVal = tempFreq * 100 + MOD_LIST[temp];
        }
    }
}

void LongIntoI2C(U8 *Ibuf, U32 f_Data)
{
    U8 i, decData;

    for (i = 0; i < 4; i++)
    {
        decData = f_Data % 100;
        f_Data = f_Data / 100;
        Ibuf[i] = changeIntToHex(decData);
    }
}

extern void SaveRadioFreq(U8 tx)
{
    U32 freq;
    STR_CH_VFO_INFO *context;

    if (g_inputbuf.len != 0)
    {
        freq = g_menuInfo.inputVal;

        if (CheckFreqInRange(freq) == TRUE)
        { // жƵǷڷΧ
            context = Radio_MenuContextGet();
            if (tx)
            {
                context->freqTx.frequency = freq;
            }
            else
            {
                context->freqRx.frequency = freq;
            }
            Radio_MenuContextUpdateFrequencyPair();
        }
        else
        {
            Menu_DisplayFreqError();
        }
    }
}

extern void SaveRadioCtcss(U8 tx)
{
    U16 ctcss;
    U32 *num;
    U8 *type;
    STR_CH_VFO_INFO *context = Radio_MenuContextGet();

    if (tx)
    {
        num = &context->freqTx.dcsCtsNum;
        type = &context->freqTx.dcsCtsType;
    }
    else
    {
        num = &context->freqRx.dcsCtsNum;
        type = &context->freqRx.dcsCtsType;
    }

    if (g_menuInfo.inputVal)
    {
        if (g_menuInfo.inputVal > 26000U)
        {
            return;
        }
        ctcss = (U16)g_menuInfo.inputVal;
        /* A leftover number from the other tone menu must not be saved
           as a CTCSS value. */
        if (GetCTSDCSType(ctcss) != SUBAUDIO_CTS)
        {
            return;
        }
    }
    else if (g_menuInfo.selectedItem)
    {
        ctcss = CTCS_TAB[g_menuInfo.selectedItem];
    }
    else
    {
        ctcss = 0;
    }

    /* OFF on a DCS channel means the menu was only opened and confirmed:
       keep the DCS code instead of clearing it. */
    if (ctcss == 0 && *type != SUBAUDIO_NONE && *type != SUBAUDIO_CTS)
    {
        return;
    }

    /* A non-zero selection replaces any DCS value: one stored number
       holds either CTCSS, DCS, or none, never both. */
    *num = ctcss;
    *type = GetCTSDCSType(ctcss);
    // A standard tone replaces any stored DCS-learn flag.
    context->fhssFlag = 0;
}

extern void SaveRadioDcs(U8 tx)
{
    U16 dcs;
    U32 *num;
    U8 *type;
    STR_CH_VFO_INFO *context = Radio_MenuContextGet();

    if (tx)
    {
        num = &context->freqTx.dcsCtsNum;
        type = &context->freqTx.dcsCtsType;
    }
    else
    {
        num = &context->freqRx.dcsCtsNum;
        type = &context->freqRx.dcsCtsType;
    }

    if (g_menuInfo.selectedItem < 211)
    {
        dcs = (U16)g_menuInfo.selectedItem;
    }
    else
    {
        dcs = 0;
    }

    /* OFF on a CTCSS channel means the menu was only opened and
       confirmed: keep the CTCSS tone instead of clearing it. */
    if (dcs == 0 && *type != SUBAUDIO_NONE &&
        *type != SUBAUDIO_DCS_N && *type != SUBAUDIO_DCS_I)
    {
        return;
    }

    /* A non-zero selection replaces any CTCSS value: one stored number
       holds either CTCSS, DCS, or none, never both. */
    if (dcs != 0)
    {
        *num = dcs;
        *type = GetCTSDCSType(dcs);
    }
    else
    {
        *num = 0;
        *type = SUBAUDIO_NONE;
    }
    // A standard code replaces any stored DCS-learn flag.
    context->fhssFlag = 0;
}

extern void SaveChMemory(void)
{
    U32 addr;
    U8 i;
    U16 chNum;
    U8 chname[NAME_SIZE];
    STR_CHANNEL tempCh;
    U8 monitorIndex = Radio_MenuContextIndex();
    STR_CH_VFO_INFO *context = Radio_MenuContextGet();

    chNum = g_menuInfo.selectedItem;

    if (searchSaveFlag)
    {
        memset(&tempCh, 0x00, sizeof(STR_CHANNEL));
        tempCh.txDCSCTSNum = 0;
        tempCh.rxDCSCTSNum = 0;
        tempCh.chFlag3.Byte = 0x06;
        if (searchFreqImofs.dcsCtsType == SUBAUDIO_CTS)
        {
            tempCh.txDCSCTSNum = searchFreqImofs.CtsResult;
            tempCh.rxDCSCTSNum = searchFreqImofs.CtsResult;
            tempCh.chFlag3.Byte &= 0xFE;
        }
        else if (searchFreqImofs.dcsCtsType == SUBAUDIO_DCS_N)
        {
            if (searchFreqImofs.dcsIsStandard == 1)
            {
                /* CtsResult now holds the code value (e.g. 0346 octal);
                   the channel record holds the DCS_TAB index instead. */
                tempCh.txDCSCTSNum = 0;
                tempCh.rxDCSCTSNum = 0;
                for (i = 0; i < 105; i++)
                {
                    if (DCS_TAB[i] == (U16)searchFreqImofs.CtsResult)
                    {
                        tempCh.txDCSCTSNum = (U16)(i + 1);
                        tempCh.rxDCSCTSNum = (U16)(i + 1);
                        break;
                    }
                }
                tempCh.chFlag3.Byte &= 0xFE;
            }
            else
            {
                tempCh.decoderCode = searchFreqImofs.CtsResult;
                tempCh.decoderCode &= 0X007FFFFF;
                tempCh.decoderCode |= 0xA0000000; // ʾѧϰƵ
                tempCh.chFlag3.Byte |= 0X01;      // ־
            }
        }
        tempCh.dtmfgroup = 0;
        tempCh.pttID = 0;
        tempCh.txPower = 0;

        LongIntoI2C((U8 *)&tempCh.rxFreq, searchFreqImofs.freq);
        LongIntoI2C((U8 *)&tempCh.txFreq, searchFreqImofs.freq);

        addr = CHAN_ADDR + chNum * CHAN_SIZE;
        SpiFlash_ReadBytes(addr, chname, NAME_SIZE);
        addr += NAME_ADDR_SHIFT;
    }
    else
    {
        if (context->chVfoMode == CHAN_MODE)
        {
            Radio_MenuContextReadChannelRecord(&tempCh, chname);
            memcpy(chname, context->channelName, NAME_SIZE);
        }
        else
        {

            addr = CHAN_ADDR + chNum * CHAN_SIZE + NAME_ADDR_SHIFT;
            SpiFlash_ReadBytes(addr, chname, NAME_SIZE);

            memset(&tempCh, 0x00, sizeof(STR_CHANNEL));

            if (CheckChannelActive(chNum, 0))
            {
                SpiFlash_ReadBytes(chNum * CHAN_SIZE + CHAN_ADDR, (U8 *)&tempCh.rxFreq, sizeof(STR_CHANNEL));

                tempCh.txDCSCTSNum = context->freqTx.dcsCtsNum;
                tempCh.rxDCSCTSNum = context->freqRx.dcsCtsNum;
                LongIntoI2C((U8 *)&tempCh.txFreq, context->freqTx.frequency);
                BeepOut(BEEP_UP);
            }
            else
            {
                tempCh.txDCSCTSNum = context->freqTx.dcsCtsNum;
                tempCh.rxDCSCTSNum = context->freqRx.dcsCtsNum;

                LongIntoI2C((U8 *)&tempCh.rxFreq, context->freqRx.frequency);
                LongIntoI2C((U8 *)&tempCh.txFreq, context->freqTx.frequency);
                BeepOut(BEEP_DOWN);
            }

            tempCh.chFlag3.Bit.b6 = context->wideNarrow; // խ
            tempCh.chFlag3.Bit.b0 = context->fhssFlag;   // ѧϰ־
            tempCh.txPower = context->txPower;          // 
            tempCh.chFlag3.Bit.b3 = g_radioInform.txBusyLock; // æ
            // The offset direction is kept in the VFO record's upper bits.
            tempCh.dtmfgroup = (U8)((context->dtmfgroup & 0x1FU) |
                                    (context->freqDir << 5));
            tempCh.pttID = g_radioInform.pttIdMode; // PTT_ID
            tempCh.chFlag3.Bit.b2 = 1;              // ɨĬON
            tempCh.chFlag3.Byte |= 0x02;
        }
    }
    Flash_ModifyChannelData(chNum, (U8 *)&tempCh.rxFreq, chname);

    if (monitorIndex < 2U)
    {
        if (monitorIndex == g_ChannelVfoInfo.switchAB)
        {
            g_ChannelVfoInfo.currentChannelNum = chNum;
        }
        g_ChannelVfoInfo.channelNum[monitorIndex] = chNum;
    }
    else
    {
        g_monitorConfig.channelNum[monitorIndex - 2U] = chNum;
        Flash_SaveRadioImfosData();
    }
    Flash_SaveSystemRunData();

    // ʹܵǰŵ
    g_ChannelVfoInfo.haveChannel = 1;
    ListFlagSet(g_ChannelVfoInfo.chanActiveList, chNum, 1);

    if (tempCh.chFlag3.Bit.b2)
    {
        g_ChannelVfoInfo.haveScan = 1;
        ListFlagSet(g_ChannelVfoInfo.scanList, chNum, 1);
    }

    if (g_ChannelVfoInfo.chVfoInfo[0].chVfoMode == CHAN_MODE && g_ChannelVfoInfo.channelNum[0] == chNum)
    {
        ChannleVfoDataInit(0, 1);
    }

    if (g_ChannelVfoInfo.chVfoInfo[1].chVfoMode == CHAN_MODE && g_ChannelVfoInfo.channelNum[1] == chNum)
    {
        ChannleVfoDataInit(1, 1);
    }

    if (searchSaveFlag)
    {
        searchSaveFlag = 0;
        Menu_ExitMode();
    }
}

extern void SaveChDelete(void)
{
    U16 chNum;
    U16 deletedChannel;

    chNum = g_menuInfo.selectedItem;
    deletedChannel = chNum;

    if (CheckChannelActive(chNum, 0))
    {
        Flash_DeleteChannelData(chNum);

        // ǰŵ
        ListFlagSet(g_ChannelVfoInfo.chanActiveList, chNum, 0);
        ListFlagSet(g_ChannelVfoInfo.scanList, chNum, 0);

        g_ChannelVfoInfo.haveChannel = 0;

        for (chNum = 0; chNum < 125; chNum++)
        {
            if (g_ChannelVfoInfo.chanActiveList[chNum] != 0)
            {
                g_ChannelVfoInfo.haveChannel = 1;
                break;
            }
        }

        if (g_ChannelVfoInfo.haveChannel == 0)
        {
            // ʾȴ
                snprintf(disBuf, sizeof(disBuf), "%-*.*s\n\r", 16, 16, "Wait...");
            LCD_DisplayText(47, 0, (U8 *)disBuf, FONTSIZE_16x16, LCD_DIS_NORMAL);
            LCD_UpdateWorkAre();

            // ʼΪĬŵϢ
            ResetChannelData();
            NVIC_SystemReset(); // λϵͳ
        }
        else
        {
            // ŵɾҪ¼ЧŵABΪͬŵʱ
            if (CheckChannelActive(g_ChannelVfoInfo.channelNum[0], 0) == CHAN_DISABLE)
            {
                g_ChannelVfoInfo.channelNum[0] = SeekActiveChannel_Up(g_ChannelVfoInfo.channelNum[0], 0);
                ChannleVfoDataInit(0, 1);
            }

            if (CheckChannelActive(g_ChannelVfoInfo.channelNum[1], 0) == CHAN_DISABLE)
            {
                g_ChannelVfoInfo.channelNum[1] = SeekActiveChannel_Up(g_ChannelVfoInfo.channelNum[1], 0);
                ChannleVfoDataInit(1, 1);
            }

            // The extra watch entries own their memory channel numbers here.
            for (chNum = 0; chNum < 2; chNum++)
            {
                if (g_monitorConfig.sourceMode[chNum] == CHAN_MODE &&
                    g_monitorConfig.channelNum[chNum] == deletedChannel)
                {
                    U16 nextChannel = SeekActiveChannel_Up(deletedChannel, 0);

                    if (nextChannel != 0xFFFFU)
                    {
                        g_monitorConfig.channelNum[chNum] = nextChannel;
                    }
                    Flash_SaveRadioImfosData();
                    // Only re-init when an extra watch entry lost its channel,
                    // so untouched entries keep their in-menu edits.
                    Radio_MonitorConfigRefresh();
                }
            }
        }
    }
    BeepOut(BEEP_FASTSW);
}

extern void EnterResetMode(void)
{
    // LCD_ClearWorkArea();
    memset(disBuf, 0x00, 17);
    snprintf(disBuf, sizeof(disBuf), "%-*.*s\n\r", 16, 16, "Sure to Reset?");
    LCD_DisplayText(47, 0, (U8 *)disBuf, FONTSIZE_16x16, LCD_DIS_NORMAL);
    LCD_UpdateWorkAre();

    while (1)
    {
        if (g_10msFlag)
        {
            App_10msTask();
        }

        // 100msһ
        if (g_100msFlag)
        {
            App_100msTask();
        }

        // 500msһ
        if (g_500msFlag)
        {
            App_500msTask();
        }

        if (g_keyScan.keyEvent == KEYID_EXIT)
        {
            Menu_ExitMode();
            BeepOut(BEEP_DOWN);
            return;
        }

        if (g_keyScan.keyEvent == KEYID_MENU)
        {
            BeepOut(BEEP_UP);
            break;
        }

        if (g_sysRunPara.sysRunMode != MODE_MENU)
        { // PTTֱ˳˵
            return;
        }
        Audio_PlayTask();
    }

    // ʾȴ
    snprintf(disBuf, sizeof(disBuf), "%-*.*s\n\r", 16, 16, "Please Wait...");
    LCD_DisplayText(47, 0, (U8 *)disBuf, FONTSIZE_16x16, LCD_DIS_NORMAL);
    LCD_UpdateWorkAre();

    if (g_menuInfo.selectedItem == 1)
    {
        ResetChannelData();
        ResetVfoModeData();
        ResetRadioFunData();
    }
    else
    {
        ResetVfoModeData();
        ResetRadioFunData();
    }

    // ʱ500ms
    DelayMs(500);
    // λϵͳ
    NVIC_SystemReset();
}

extern void Menu_SaveSelectItem(U8 menuIndex)
{
    STR_CH_VFO_INFO *context = Radio_MenuContextGet();

    switch (menuIndex)
    {
    case S_CHNAME:
        if (g_inputbuf.len > 12)
        {
            g_inputbuf.len = 12;
        }
        memset(context->channelName, 0xff, 12);
        memcpy(context->channelName, g_inputbuf.buf, 12);
        LCD_UpdateWorkAre();
        break;
    case S_RXFREQ:
        SaveRadioFreq(0);
        break;
    case S_TXFREQ:
        SaveRadioFreq(1);
        break;
    case S_RXCTS:
        SaveRadioCtcss(0);
        break;
    case S_RXDCS:
        SaveRadioDcs(0);
        break;
    case S_TXCTS:
        SaveRadioCtcss(1);
        break;
    case S_TXDCS:
        SaveRadioDcs(1);
        break;
    case S_WN:
        context->wideNarrow = g_menuInfo.selectedItem;
        break;
    case S_TXPR:
        /* selectedItem is the menu position (0 = LOW, 1 = MID, 2 = HIGH);
           the stored value keeps the 0/1/2 encoding. The high nibble of the
           saved byte is the scramble setting and must survive. */
        context->txPower = TxPowerFromMenuItem(g_menuInfo.selectedItem);
        break;
    case S_SPMUTE:
        context->spMute = g_menuInfo.selectedItem;
        break;
    case S_TXFORBID:
        g_radioInform.txForbid = g_menuInfo.selectedItem;
        break;
    case S_SFTD:
        if (context->chVfoMode == CHAN_MODE)
        {
            BeepOut(BEEP_EXITMENU);
        }
        else
        {
            context->freqDir = (U8)g_menuInfo.selectedItem;
            Radio_MenuContextUpdateTxFrequency();
        }
        break;
    case S_OFFSE:
        if (context->chVfoMode == CHAN_MODE)
        {
            BeepOut(BEEP_EXITMENU);
        }
        else
        {
            if (g_inputbuf.len != 0)
            {
                context->freqOffset = g_menuInfo.inputVal;
            }
            context->freqOffset = (context->freqOffset + 20) / 50 * 50;
            Radio_MenuContextUpdateTxFrequency();
        }
        break;
    case S_MEMCH:
        SaveChMemory();
        break;
    case S_DELCH:
        SaveChDelete();
        break;
    case S_VFOSCAN:
        if (Radio_SetVfoScanBand((U8)g_menuInfo.selectedItem) == FALSE)
        {
            BeepOut(BEEP_ERROR);
        }
        break;
    case S_TXBAND200:
        g_radioInform.txBand200Enable = (U8)g_menuInfo.selectedItem;
        break;
    case S_TXBAND350:
        g_radioInform.txBand350Enable = (U8)g_menuInfo.selectedItem;
        break;
    case S_TXBANDUHF:
        g_radioInform.txBandUhfEnable = (U8)g_menuInfo.selectedItem;
        break;
    case S_TXBANDVHF:
        g_radioInform.txBandVhfEnable = (U8)g_menuInfo.selectedItem;
        break;
    case S_SCREV:
        g_radioInform.scanMode = g_menuInfo.selectedItem;
        break;
    case S_DTST:
        g_radioInform.dtmfTone = g_menuInfo.selectedItem;
        break;
    case S_PTTID:
        if (context->chVfoMode == VFO_MODE)
        {
            g_radioInform.pttIdMode = g_menuInfo.selectedItem;
        }

        context->pttIdMode = g_menuInfo.selectedItem;
        break;
    case S_PTTLT:
        g_radioInform.pttIdTime = g_menuInfo.selectedItem;
        break;
    case S_SQL:
        g_radioInform.sqlLevel = g_menuInfo.selectedItem;
        break;
    case S_SAVE:
        g_radioInform.saveLevel = g_menuInfo.selectedItem;
        break;
    case S_VOX:
        g_radioInform.voxSwitch = g_menuInfo.selectedItem;
        break;
    case S_VOXLV:
        g_radioInform.voxLevel = g_menuInfo.selectedItem;
        break;
    case S_VOXDLY:
        g_radioInform.voxDelay = g_menuInfo.selectedItem;
        break;
    case S_TOT:
        g_radioInform.totLevel = g_menuInfo.selectedItem;
        break;
    case S_MENUEXIT:
        g_radioInform.menuExitTime = g_menuInfo.selectedItem;
        ResetMenuExitTime();
        break;
    case S_BEEP:
        g_radioInform.beepsSwitch = g_menuInfo.selectedItem;
        break;
    case S_ROGE:
        g_radioInform.txOffTone = g_menuInfo.selectedItem;
        break;
    case S_BUSYLOCK:
        if (context->chVfoMode == VFO_MODE)
        {
            g_radioInform.txBusyLock = g_menuInfo.selectedItem;
        }

        context->busyLock = g_menuInfo.selectedItem;
        break;
    case S_PONTYPE:
        g_radioInform.OpFlag1.Bit.b3 = g_menuInfo.selectedItem;
        break;
    case S_PONTONE:
        g_radioInform.OpFlag1.Bit.b2 = g_menuInfo.selectedItem;
        break;
    case S_PONMSG:
        if (g_inputbuf.len > 16)
        {
            g_inputbuf.len = 16;
        }
        memset(powerOnMsg, 0x00, 16);
        memcpy(powerOnMsg, g_inputbuf.buf, g_inputbuf.len);
        LCD_UpdateWorkAre();
        break;
    case S_PWR:
        g_radioInform.pwrPwdFlag = g_menuInfo.selectedItem;
        break;
    case S_TDR:
    {
        U8 previousMode = g_radioInform.dualRxFlag;
        g_radioInform.dualRxFlag = (U8)g_menuInfo.selectedItem;
        DualStandbyMonitorModeChanged(previousMode);
        break;
    }
    case S_MDF1:
        g_radioInform.channleDisA = g_menuInfo.selectedItem;
        break;
    case S_MDF2:
        g_radioInform.channleDisB = g_menuInfo.selectedItem;
        break;
    case S_RPSTE:
        g_radioInform.rpste = g_menuInfo.selectedItem;
        break;
    case S_RPTRL:
        g_radioInform.rptrl = g_menuInfo.selectedItem;
        break;
    case S_RTONE:
        g_radioInform.rtone = g_menuInfo.selectedItem;
        break;
    case S_STEP:
        Radio_SetMonitorFrequencyStep(Radio_MenuContextIndex(),
                                      (U8)g_menuInfo.selectedItem);
        break;
    case S_TAIL:
        g_radioInform.tailSwitch = g_menuInfo.selectedItem;
        break;
    case S_ALMOD:
        g_radioInform.alarmMode = g_menuInfo.selectedItem < ALARM_MODE_COUNT ?
                                      (U8)g_menuInfo.selectedItem : 0;
        break;
    case S_ALARMPATTERN:
        g_radioInform.alarmPattern = g_menuInfo.selectedItem < ALARM_PATTERN_COUNT ?
                                         (U8)g_menuInfo.selectedItem : 0;
        break;
    case S_SK1:
        g_radioInform.userSideKey[0] = g_menuInfo.selectedItem;
        break;
    case S_SKL1:
        g_radioInform.userSideKey[1] = g_menuInfo.selectedItem;
        break;
    case S_SK2:
        g_radioInform.userSideKey[2] = g_menuInfo.selectedItem;
        break;
    case S_ABR:
        g_radioInform.autoBack = g_menuInfo.selectedItem;
        break;
    case S_AUTOLK:
        g_radioInform.keyAutoLock = g_menuInfo.selectedItem;
        break;
    case S_RESET:
        EnterResetMode();
        break;
    case S_WATCH:
        Menu_ExitMode();
        EnterStopWatchMode();
        break;
    case S_INFO:
    default:
        break;
    }
}

extern void Menu_PriorLevel(void)
{
    ResetMenuExitTime();
    ResetInputBuf();
    if (g_menuInfo.isSubMenu)
    {
        g_menuInfo.isSubMenu = 0;
        g_menuInfo.fastSelect = 0;
        Menu_GetSubItemPara(g_menuInfo.menuIndex);
        if (g_menuInfo.inputMode == MENU_ONE_CHAR)
        {
            LCD_ClearWorkArea();
        }
        Menu_Display();
        BeepOut(BEEP_EXITMENU);
    }
    else
    {
        Menu_ExitMode();
        BeepOut(BEEP_EXITMENU);
    }
}

extern void Menu_EnterNextLevel(void)
{
    ResetMenuExitTime();

    if (g_menuInfo.isSubMenu)
    { // ѡ˵ѡģʽ
        if (g_menuInfo.inputMode == MENU_ONE_FREQ && (g_inputbuf.len != 0 && g_inputbuf.len != 6))
        {
            BeepOut(BEEP_NULL);
            return;
        }

        if (g_menuInfo.inputMode == MENU_CH_FREQ && (g_inputbuf.len != 0 && g_inputbuf.len != 6))
        { // Ƶʱ⴦
            BeepOut(BEEP_NULL);
            return;
        }
        BeepOut(BEEP_FASTSW);

        // ִв˵
        Menu_SaveSelectItem(g_menuInfo.menuIndex);

        if (g_sysRunPara.sysRunMode != MODE_MENU)
        { // ִв˵󣬲ڲ˵ģʽֱ˳˵
            return;
        }
        g_rfRxState = RX_READY;
        g_menuInfo.isSubMenu = 0;
        g_menuInfo.fastSelect = 0;

        ResetInputBuf();
        Menu_GetSubItemPara(g_menuInfo.menuIndex);
        Menu_Display();
    }
    else
    { // ѡ˵ģʽ
        ResetInputBuf();
        if (g_menuInfo.menuIndex == S_SPECTRUM)
        {
            Spectrum_Enter();
            return;
        }
        if (g_menuInfo.inputMode == MENU_ONE_NULL)
        { // ǰ˵ֻʾݣʱֱӷ
            BeepOut(BEEP_EXITMENU);
            return;
        }

        if (g_menuInfo.inputMode == MENU_ONE_CHAR)
        {
            if (g_menuInfo.selectedItem == 0xFFFF)
            {
                BeepOut(BEEP_ERROR);
                return;
            }
            // Ļʾ
            LCD_UpdateWorkAre();
        }
        else
        {
        }
        g_menuInfo.isSubMenu = 1;
        g_menuInfo.fastSelect = 0;
        g_menuInfo.inputVal = 0;
        g_menuInfo.inputLen = 0;

        Menu_Display();
        BeepOut(BEEP_FASTSW);
    }
}

extern void CheckExitMenu(void)
{
    if (g_sysRunPara.sysRunMode != MODE_MENU)
    {
        return;
    }

    if (g_menuInfo.menuExitTime == 0)
    {
        Menu_ExitMode();
    }
}

extern void Menu_KeyDigitalInput(U8 input)
{
    U16 select, selectVal;
    U16 maxItem;
    U8 flag = 0;

    ResetMenuExitTime();

    if (g_menuInfo.isSubMenu)
    {
        maxItem = g_menuInfo.subMaxItem;
        selectVal = g_menuInfo.selectedItem;
    }
    else
    {
        maxItem = g_menuInfo.menuMaxItem;
        selectVal = g_menuInfo.menuIndex;
    }

    switch (g_menuInfo.inputMode)
    {
    case MENU_ONE_CHAR: // ĸƴ
        if (g_menuInfo.isSubMenu)
        {
            if (NumToChar(input) != OK)
            {
                BeepOut(BEEP_NULL);
            }
            break;
        }
    case MENU_ONE_CTCSS: // ģƵѡ
        if (g_menuInfo.isSubMenu)
        {
            CtcssTypeIn(input);
            break;
        }
    case MENU_ONE_FREQ: // Ƶ
        if (g_menuInfo.isSubMenu)
        {
            FreqTypeIn(input);
            break;
        }
    case MENU_CH_FREQ:
        if (g_menuInfo.isSubMenu)
        {
            ChanlFreqTypeIn(input);
            break;
        }
    case MENU_ONE_CODE:
        if (g_menuInfo.isSubMenu)
        {
            flag = 1;
            maxItem += 1;
        }
    case MENU_ONE_DECODE:
        if ((g_menuInfo.isSubMenu) && (flag == 0) && (g_sysRunPara.decoderCode == 0))
        { // flagжǷcodeģʽʱûʱҪ1
            maxItem -= 1;
        }
    case MENU_ONE_SELECT:
    default:
        if (g_menuInfo.fastInTime == 0)
        {
            g_menuInfo.fastSelect = 0;
        }
        // ڲ˵ıʱѡ˵
        if (flag)
        {
            if ((selectVal + 1) != g_menuInfo.fastSelect)
            {
                g_menuInfo.fastSelect = 0;
            }
        }
        else
        {
            if (selectVal != g_menuInfo.fastSelect)
            {
                g_menuInfo.fastSelect = 0;
            }
        }

        select = input - 0x30;
        BeepOut(BEEP_NULL);
        g_menuInfo.fastSelect = g_menuInfo.fastSelect * 10 + select;

        if (g_menuInfo.fastSelect >= maxItem)
        {
            if (select < maxItem)
            {
                g_menuInfo.fastSelect = select;
            }
            else
            {
                g_menuInfo.fastSelect = 0;
            }
        }

        if (flag)
        {
            if (g_menuInfo.fastSelect == 0)
            {
                BeepOut(BEEP_NULL);
                return;
            }
            selectVal = g_menuInfo.fastSelect - 1;
        }
        else
        {
            selectVal = g_menuInfo.fastSelect;
        }

        if (g_menuInfo.isSubMenu == 0)
        { // ѡ˵ģʽ
            if (Menu_ItemDisabled((U8)selectVal))
            {
                BeepOut(BEEP_ERROR);
                return;
            }
            g_menuInfo.menuIndex = selectVal;

            Menu_GetSubItemPara(g_menuInfo.menuIndex);
        }
        else
        {
            g_menuInfo.selectedItem = selectVal;
        }
        BeepOut(BEEP_FASTSW);
        break;
    }
    g_menuInfo.fastInTime = 15;
    Menu_Display();
}
extern void DcsSwitchPolarity(void)
{
    ResetMenuExitTime();

    g_menuInfo.fastSelect = 0;

    if (g_menuInfo.selectedItem == 0 || g_menuInfo.selectedItem == 211)
    { // ǹر״̬״̬л
        return;
    }

    if (g_menuInfo.selectedItem <= 105)
    { // лΪ
        g_menuInfo.selectedItem += 105;
        BeepOut(BEEP_DOWN);
    }
    else
    { // лΪ
        g_menuInfo.selectedItem -= 105;
        BeepOut(BEEP_UP);
    }
    Menu_Display();
}

extern void FastEnterChMemMenu(void)
{
    LCD_ClearWorkArea();

    ResetInputBuf();
    Radio_MenuContextEnter();
    DualStandbyWorkOFF();
    g_menuInfo.preIndex = g_menuInfo.menuIndex;
    g_menuInfo.menuIndex = S_MEMCH;
    g_menuInfo.menuMaxItem = MENU_MAX_CNT;
    g_menuInfo.isSubMenu = 0;
    g_menuInfo.fastSelect = 0;
    g_menuInfo.fastInTime = 0;
    g_menuInfo.inputLen = 0;
    g_sysRunPara.sysRunMode = MODE_MENU;
    Menu_GetSubItemPara(g_menuInfo.menuIndex);

    Menu_EnterNextLevel();
}

extern U8 checkInputCharMode(void)
{
    if (g_menuInfo.isSubMenu == 1 && g_menuInfo.inputMode == MENU_ONE_CHAR)
    {
        return 1;
    }
    return 0;
}

extern void KeyProcess_Menu(U8 keyEvent)
{
    U8 numEvent;

    switch (keyEvent)
    {
    case KEYID_0:
    case KEYID_1:
    case KEYID_2:
    case KEYID_3:
    case KEYID_4:
    case KEYID_5:
    case KEYID_6:
    case KEYID_7:
    case KEYID_8:
    case KEYID_9:
        numEvent = keyEvent - KEYID_0 + 0x30;
        Menu_KeyDigitalInput(numEvent);
        break;
    case KEYID_MENU:
        Menu_EnterNextLevel();
        break;
    case KEYID_UP:
        if (checkInputCharMode() == 0)
        {
            Menu_Up();
        }
        BeepOut(BEEP_UP);
        break;
    case KEYID_UP_CONTINUE:
        if (FastChangeVoice == 0)
        {
            FastChangeVoice = 1;
            BeepOut(BEEP_UP);
        }
        if (checkInputCharMode() == 0)
        {
            Menu_Up();
        }
        break;
    case KEYID_DOWN:
        if (checkInputCharMode() == 0)
        {
            Menu_Down();
        }
        BeepOut(BEEP_DOWN);
        break;
    case KEYID_DOWN_CONTINUE:
        if (FastChangeVoice == 0)
        {
            FastChangeVoice = 1;
            BeepOut(BEEP_DOWN);
        }
        if (checkInputCharMode() == 0)
        {
            Menu_Down();
        }
        break;
    case KEYID_EXIT:
        if (g_menuInfo.inputMode == MENU_ONE_CHAR && (BackSpaceChar() == OK))
        {
            MenuShowInputChar();
            BeepOut(BEEP_DOWN);
        }
        else
        {
            Menu_PriorLevel();
        }
        break;
    case KEYID_STAR:
        EnterRemoteScanQTMode();
        break;
    case KEYID_WELL:
        if (g_menuInfo.inputMode == MENU_ONE_DECODE)
        { // ģʽлʹ
            DcsSwitchPolarity();
        }
        else
        {
            if (checkInputCharMode() == 1)
            {
                ChangeInputType();
            }
            BeepOut(BEEP_NULL);
        }
        break;
    case KEYID_LOCK:
        KeyLockFunSwitch();
        break;
    case KEYID_SIDEKEY1:
    case KEYID_SIDEKEY2:
    case KEYID_SIDEKEYL1:
        keyEvent = Sidekey_GetRemapEvent(keyEvent);
        if (keyEvent == KEYID_PWRSW || keyEvent == KEYID_SCAN)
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
