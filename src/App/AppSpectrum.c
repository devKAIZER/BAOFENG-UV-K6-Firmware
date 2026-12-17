#include "includes.h"

#define SPECTRUM_MAX_SPAN       1000000U
#define SPECTRUM_POINTS         124U
#define SPECTRUM_GRAPH_X        2U
#define SPECTRUM_GRAPH_WIDTH    124U
#define SPECTRUM_GRAPH_TOP      28U
#define SPECTRUM_GRAPH_BOTTOM   62U
#define SPECTRUM_RSSI_SAMPLES   2U

static U32 spectrumStart;
static U32 spectrumEnd;
static U32 spectrumFrequency;
static U32 spectrumSavedFrequency;
static U8 spectrumSavedRxState;
static U8 spectrumRunning;
static U8 spectrumSettling;
static U16 spectrumPoint;
static U8 spectrumValues[SPECTRUM_POINTS];
static U8 spectrumValid[SPECTRUM_POINTS];
static U8 spectrumPeakValues[SPECTRUM_POINTS];
static U8 spectrumPeakValid[SPECTRUM_POINTS];
static U8 spectrumTick;
static U32 spectrumSweepPeakFrequency;
static U16 spectrumSweepPeakRssi;
static U8 spectrumSweepPeakValid;
static U32 spectrumHeldPeakFrequency;
static U16 spectrumHeldPeakRssi;
static U8 spectrumHeldPeakValid;
static U8 spectrumEditing;
static U32 spectrumInputFrequency;

static void Spectrum_Start(void);
static void Spectrum_DrawSetup(void);
static void Spectrum_RestoreRadio(void);

static U32 Spectrum_Step(void)
{
    U8 step = g_CurrentVfo->freqStep;

    if (step >= 9)
    {
        step = 0;
    }
    return stepList[step];
}

static void Spectrum_FormatFrequency(U32 frequency, String *buffer)
{
    sprintf(buffer, "%lu.%04lu", (unsigned long)(frequency / 100000U),
            (unsigned long)((frequency % 100000U) / 10U));
}

static void Spectrum_SetPixel(U8 x, U8 y)
{
    if (x < 128 && y < 64)
    {
        gLcdBuffer[y >> 3][x] |= (U8)(1U << (y & 7));
    }
}

static void Spectrum_Line(U8 x0, U8 y0, U8 x1, U8 y1)
{
    S16 dx = x1 > x0 ? x1 - x0 : x0 - x1;
    S16 sx = x0 < x1 ? 1 : -1;
    S16 dy = y1 > y0 ? y0 - y1 : y1 - y0;
    S16 sy = y0 < y1 ? 1 : -1;
    S16 error = dx + dy;

    while (1)
    {
        Spectrum_SetPixel(x0, y0);
        if (x0 == x1 && y0 == y1)
        {
            break;
        }
        if ((error << 1) >= dy)
        {
            error += dy;
            x0 += sx;
        }
        if ((error << 1) <= dx)
        {
            error += dx;
            y0 += sy;
        }
    }
}

static void Spectrum_Draw(void)
{
    String text[20];
    U8 i;
    U8 previousX = 0;
    U8 previousY = 0;
    U8 hasPrevious = 0;
    U8 graphLeft = SPECTRUM_GRAPH_X;
    U8 graphRight = SPECTRUM_GRAPH_X + SPECTRUM_GRAPH_WIDTH - 1U;
    U8 graphHeight = SPECTRUM_GRAPH_BOTTOM - SPECTRUM_GRAPH_TOP;

    LCD_ClearFullBuf();
    LCD_DisplayText(0, 0, (U8 *)"S:", FONTSIZE_12x12, LCD_DIS_NORMAL);
    Spectrum_FormatFrequency(spectrumStart, text);
    LCD_DisplayBoldNum6X7(0, 10, (U8 *)text);
    LCD_DisplayText(0, 68, (U8 *)"E:", FONTSIZE_12x12, LCD_DIS_NORMAL);
    Spectrum_FormatFrequency(spectrumEnd, text);
    LCD_DisplayBoldNum6X7(0, 78, (U8 *)text);
    LCD_DisplayText(14, 0, (U8 *)"C:", FONTSIZE_12x12, LCD_DIS_NORMAL);
    Spectrum_FormatFrequency(spectrumFrequency, text);
    LCD_DisplayBoldNum6X7(14, 10, (U8 *)text);
    LCD_DisplayText(14, 68, (U8 *)"P:", FONTSIZE_12x12, LCD_DIS_NORMAL);
    if (spectrumHeldPeakValid)
    {
        Spectrum_FormatFrequency(spectrumHeldPeakFrequency, text);
    }
    else
    {
        sprintf(text, "---");
    }
    LCD_DisplayBoldNum6X7(14, 78, (U8 *)text);

    /* Graph frame and light grid. */
    Spectrum_Line(graphLeft, SPECTRUM_GRAPH_TOP, graphRight,
                  SPECTRUM_GRAPH_TOP);
    Spectrum_Line(graphLeft, SPECTRUM_GRAPH_BOTTOM, graphRight,
                  SPECTRUM_GRAPH_BOTTOM);
    Spectrum_Line(graphLeft, SPECTRUM_GRAPH_TOP, graphLeft,
                  SPECTRUM_GRAPH_BOTTOM);
    Spectrum_Line(graphRight, SPECTRUM_GRAPH_TOP, graphRight,
                  SPECTRUM_GRAPH_BOTTOM);
    for (i = 1; i < 4; i++)
    {
        U8 y = (U8)(SPECTRUM_GRAPH_TOP +
                    (U8)((U16)graphHeight * i / 4U));
        U8 x;

        for (x = graphLeft + 2; x < graphRight; x += 4)
        {
            Spectrum_SetPixel(x, y);
        }
    }

    for (i = 0; i < SPECTRUM_POINTS; i++)
    {
        U8 x;
        U8 y;

        if (!spectrumValid[i])
        {
            hasPrevious = 0;
            continue;
        }
        x = SPECTRUM_GRAPH_X + i;
        y = (U8)(SPECTRUM_GRAPH_BOTTOM -
            (U8)(((U16)spectrumValues[i] * graphHeight) / 255U));
        Spectrum_Line(x, SPECTRUM_GRAPH_BOTTOM, x, y);
        if (hasPrevious)
        {
            Spectrum_Line(previousX, previousY, x, y);
        }
        previousX = x;
        previousY = y;
        hasPrevious = 1;
    }

    /* Peak-hold markers. */
    for (i = 0; i < SPECTRUM_POINTS; i++)
    {
        U8 x;
        U8 y;

        if (!spectrumPeakValid[i])
        {
            continue;
        }
        x = SPECTRUM_GRAPH_X + i;
        y = (U8)(SPECTRUM_GRAPH_BOTTOM -
            (U8)(((U16)spectrumPeakValues[i] * graphHeight) / 255U));
        Spectrum_SetPixel(x, y);
        if (x > graphLeft)
        {
            Spectrum_SetPixel((U8)(x - 1), y);
        }
        if (x < graphRight)
        {
            Spectrum_SetPixel((U8)(x + 1), y);
        }
    }

    if (spectrumHeldPeakValid)
    {
        U8 peakX = SPECTRUM_GRAPH_X +
                   (U8)(((U64)(spectrumHeldPeakFrequency - spectrumStart) *
                         (SPECTRUM_GRAPH_WIDTH - 1U)) /
                        (spectrumEnd - spectrumStart));
        Spectrum_Line(peakX, SPECTRUM_GRAPH_TOP, peakX,
                      SPECTRUM_GRAPH_BOTTOM);
        if (peakX > graphLeft)
        {
                    Spectrum_Line((U8)(peakX - 1), SPECTRUM_GRAPH_TOP,
                      (U8)(peakX - 1), SPECTRUM_GRAPH_BOTTOM);
        }
    }

    /* Frequency tick marks along the bottom of the graph. */
    {
        U8 ticks[5] = {0, 31, 62, 93, 123};
        U8 t;

        for (t = 0; t < 5; t++)
        {
            U8 x = (U8)(graphLeft + ticks[t]);

            if (x <= graphRight && SPECTRUM_GRAPH_BOTTOM + 1 < 64)
            {
                Spectrum_SetPixel(x, (U8)(SPECTRUM_GRAPH_BOTTOM + 1));
                Spectrum_SetPixel(x, (U8)(SPECTRUM_GRAPH_BOTTOM + 2));
            }
        }
    }
    LCD_UpdateFullScreen();
}


static Boolean Spectrum_ValidRange(U32 start, U32 end)
{
    return start < end && end - start <= SPECTRUM_MAX_SPAN &&
           CheckFreqInRange(start) == TRUE && CheckFreqInRange(end) == TRUE;
}

static void Spectrum_FrequencyInput(U8 input)
{
    U8 digit;
    U32 frequency = 0;
    U8 i;

    if (g_inputbuf.len == 0 && input == '0')
    {
        BeepOut(BEEP_NULL);
        return;
    }
    if (g_inputbuf.len >= 6)
    {
        ResetInputBuf();
    }
    g_inputbuf.buf[g_inputbuf.len++] = input;
    g_inputbuf.time = INPUT_TIME_OUT;
    digit = input - '0';
    BeepOut(BEEP_NULL);
    if (g_inputbuf.len != 6)
    {
        return;
    }
    for (i = 0; i < 6; i++)
    {
        frequency = frequency * 10 + g_inputbuf.buf[i] - '0';
    }
    spectrumInputFrequency = frequency * 100;
    if (digit == 9)
    {
        spectrumInputFrequency -= MOD_LIST[digit];
    }
    else
    {
        spectrumInputFrequency += MOD_LIST[digit];
    }
}

static void Spectrum_DrawInputFrequency(String *text)
{
    U8 i;
    U8 j = 0;

    for (i = 0; i < 7; i++)
    {
        text[i] = i == 3 ? '.' : '-';
    }
    for (i = 0; i < g_inputbuf.len && j < 7; i++)
    {
        if (i == 3)
        {
            j++;
        }
        if (j < 7)
        {
            text[j++] = g_inputbuf.buf[i];
        }
    }
    text[7] = 0;
}

static void Spectrum_DrawSetup(void)
{
    String text[20];
    U32 displayEnd = spectrumEnd;

    LCD_ClearFullBuf();
    DisplayStateBar();
    LCD_DisplayText(10, 22, (U8 *)"BAND SWEEP RANGE", FONTSIZE_12x12,
                    LCD_DIS_NORMAL);
    LCD_DisplayText(24, 0, (U8 *)"S:", FONTSIZE_12x12, LCD_DIS_NORMAL);
    if (spectrumEditing)
    {
        if (g_inputbuf.len == 6)
        {
            Spectrum_FormatFrequency(spectrumInputFrequency, text);
        }
        else
        {
            Spectrum_DrawInputFrequency(text);
        }
    }
    else
    {
        Spectrum_FormatFrequency(spectrumStart, text);
    }
    if (spectrumEditing && g_inputbuf.len == 6 &&
        Spectrum_ValidRange(spectrumInputFrequency,
                            spectrumInputFrequency + SPECTRUM_MAX_SPAN))
    {
        displayEnd = spectrumInputFrequency + SPECTRUM_MAX_SPAN;
    }
    LCD_DisplayText(24, 14, (U8 *)text, FONTSIZE_12x12, LCD_DIS_NORMAL);
    LCD_DisplayText(38, 0, (U8 *)"E:", FONTSIZE_12x12, LCD_DIS_NORMAL);
    Spectrum_FormatFrequency(displayEnd, text);
    LCD_DisplayText(38, 14, (U8 *)text, FONTSIZE_12x12, LCD_DIS_NORMAL);
    LCD_DisplayText(52, 42, (U8 *)"[ START ]", FONTSIZE_12x12,
                    LCD_DIS_NORMAL);
    LCD_UpdateFullScreen();
}

static void Spectrum_RestoreRadio(void)
{
    g_CurrentVfo->rx->frequency = spectrumSavedFrequency;
    Rfic_ConfigRxMode();
    g_rfRxState = spectrumSavedRxState;
}

void Spectrum_Enter(void)
{
    spectrumSavedFrequency = g_CurrentVfo->rx->frequency;
    spectrumSavedRxState = g_rfRxState;
    spectrumStart = 46000000U;
    spectrumEnd = spectrumStart + SPECTRUM_MAX_SPAN;
    spectrumPoint = 0;
    spectrumTick = 0;
    spectrumSweepPeakValid = 0;
    spectrumHeldPeakValid = 0;
    memset(spectrumValid, 0, sizeof(spectrumValid));
    memset(spectrumPeakValid, 0, sizeof(spectrumPeakValid));
    spectrumRunning = 0;
    spectrumEditing = 0;
    spectrumInputFrequency = spectrumStart;
    g_sysRunPara.sysRunMode = MODE_SPECTRUM_SETUP;
    Spectrum_DrawSetup();
}

static void Spectrum_Start(void)
{
    if (!Spectrum_ValidRange(spectrumStart, spectrumEnd))
    {
        BeepOut(BEEP_NULL);
        return;
    }
    spectrumFrequency = spectrumStart;
    spectrumPoint = 0;
    spectrumSettling = 0;
    spectrumTick = 0;
    spectrumRunning = 1;
    spectrumSweepPeakValid = 0;
    spectrumHeldPeakValid = 0;
    memset(spectrumValid, 0, sizeof(spectrumValid));
    memset(spectrumPeakValid, 0, sizeof(spectrumPeakValid));
    g_CurrentVfo->rx->frequency = spectrumFrequency;
    Rfic_ConfigRxMode();
    Spectrum_Draw();
}

static void Spectrum_AdjustStart(S8 direction)
{
    U32 step = Spectrum_Step();
    U32 start;

    if (direction > 0)
    {
        if (spectrumStart > 0xFFFFFFFFU - step)
            return;
        start = spectrumStart + step;
    }
    else
    {
        if (spectrumStart < step)
            return;
        start = spectrumStart - step;
    }
    if (!Spectrum_ValidRange(start, start + SPECTRUM_MAX_SPAN))
        return;
    spectrumStart = start;
    spectrumEnd = start + SPECTRUM_MAX_SPAN;
    spectrumHeldPeakValid = 0;
    spectrumSweepPeakValid = 0;
    memset(spectrumPeakValid, 0, sizeof(spectrumPeakValid));
    if (g_sysRunPara.sysRunMode == MODE_SPECTRUM_SETUP)
    {
        Spectrum_DrawSetup();
    }
}

static Boolean Spectrum_IsDigit(U8 keyEvent)
{
    return keyEvent >= KEYID_0 && keyEvent <= KEYID_9;
}

void Spectrum_KeyProcess(U8 keyEvent)
{
    if (g_sysRunPara.sysRunMode == MODE_SPECTRUM_SETUP)
    {
        if (Spectrum_IsDigit(keyEvent))
        {
            if (!spectrumEditing)
            {
                ResetInputBuf();
                spectrumEditing = 1;
            }
            Spectrum_FrequencyInput(keyEvent - KEYID_0 + '0');
            Spectrum_DrawSetup();
            return;
        }
        if (keyEvent == KEYID_EXIT)
        {
            if (spectrumEditing)
            {
                if (g_inputbuf.len != 0)
                {
                    g_inputbuf.len--;
                    g_inputbuf.buf[g_inputbuf.len] = '-';
                    g_inputbuf.time = INPUT_TIME_OUT;
                }
                else
                {
                    spectrumEditing = 0;
                }
                BeepOut(BEEP_NULL);
                Spectrum_DrawSetup();
                return;
            }
            Spectrum_RestoreRadio();
            g_sysRunPara.sysRunMode = MODE_MENU;
            Menu_ExitMode();
            return;
        }
        if (keyEvent == KEYID_UP || keyEvent == KEYID_UP_CONTINUE)
        {
            ResetInputBuf();
            spectrumEditing = 0;
            Spectrum_AdjustStart(1);
            return;
        }
        if (keyEvent == KEYID_DOWN || keyEvent == KEYID_DOWN_CONTINUE)
        {
            ResetInputBuf();
            spectrumEditing = 0;
            Spectrum_AdjustStart(-1);
            return;
        }
        if (keyEvent == KEYID_MENU)
        {
            if (spectrumEditing)
            {
                if (g_inputbuf.len != 6 ||
                    !Spectrum_ValidRange(spectrumInputFrequency,
                                         spectrumInputFrequency +
                                         SPECTRUM_MAX_SPAN))
                {
                    BeepOut(BEEP_NULL);
                    return;
                }
                spectrumStart = spectrumInputFrequency;
                spectrumEnd = spectrumStart + SPECTRUM_MAX_SPAN;
                ResetInputBuf();
                spectrumEditing = 0;
            }
            if (Spectrum_ValidRange(spectrumStart, spectrumEnd))
            {
                g_sysRunPara.sysRunMode = MODE_SPECTRUM;
                Spectrum_Start();
            }
            return;
        }
        return;
    }
    if (keyEvent == KEYID_EXIT)
    {
        spectrumRunning = 0;
        Spectrum_RestoreRadio();
        g_sysRunPara.sysRunMode = MODE_SPECTRUM_SETUP;
        Spectrum_DrawSetup();
        return;
    }
    if (keyEvent == KEYID_MENU)
    {
        U32 frequency;

        if (spectrumHeldPeakValid)
        {
            frequency = spectrumHeldPeakFrequency;
        }
        else if (spectrumSweepPeakValid)
        {
            frequency = spectrumSweepPeakFrequency;
        }
        else
        {
            return;
        }
        spectrumRunning = 0;
        g_CurrentVfo->rx->frequency = frequency;
        Rfic_ConfigRxMode();
        g_rfRxState = RX_READY;
        g_sysRunPara.sysRunMode = MODE_MENU;
        Menu_ExitMode();
        return;
    }
}

void Spectrum_Task(void)
{
    U16 rssi;
    U8 x;

    if (g_sysRunPara.sysRunMode != MODE_SPECTRUM || !spectrumRunning)
    {
        return;
    }
    if (g_rfState == RF_TX)
    {
        spectrumRunning = 0;
        g_CurrentVfo->rx->frequency = spectrumSavedFrequency;
        Rfic_ConfigRxMode();
        g_rfRxState = spectrumSavedRxState;
        g_sysRunPara.sysRunMode = MODE_MENU;
        Menu_ExitMode();
        return;
    }
    if (++spectrumTick < 1)
    {
        return;
    }
    spectrumTick = 0;
    if (spectrumSettling)
    {
        /* Let the receiver settle and keep the RSSI filter primed. */
        Rfic_GetSqlRssiVal();
        spectrumSettling--;
        return;
    }
    {
        U8 sample;
        U16 rssiSum = 0;

        /* Prime the RSSI filter so the samples below are filtered. */
        Rfic_GetSqlRssiVal();
        Rfic_GetSqlRssiVal();
        for (sample = 0; sample < SPECTRUM_RSSI_SAMPLES; sample++)
        {
            rssiSum += Rfic_GetSqlRssiVal();
            if (sample + 1U < SPECTRUM_RSSI_SAMPLES)
            {
                DelayMs(1);
            }
        }
        rssi = (U16)(rssiSum / SPECTRUM_RSSI_SAMPLES);
    }
    if (rssi != 0)
    {
        if (!spectrumSweepPeakValid || rssi > spectrumSweepPeakRssi)
        {
            spectrumSweepPeakRssi = rssi;
            spectrumSweepPeakFrequency = spectrumFrequency;
            spectrumSweepPeakValid = 1;
        }
        if (!spectrumHeldPeakValid || rssi > spectrumHeldPeakRssi)
        {
            spectrumHeldPeakRssi = rssi;
            spectrumHeldPeakFrequency = spectrumFrequency;
            spectrumHeldPeakValid = 1;
        }
        x = (U8)(((U64)(spectrumFrequency - spectrumStart) *
                  (SPECTRUM_GRAPH_WIDTH - 1U)) /
                 (spectrumEnd - spectrumStart));
        if (!spectrumValid[x] || rssi > spectrumValues[x])
        {
            spectrumValues[x] = (U8)rssi;
        }
        spectrumValid[x] = 1;
        if (!spectrumPeakValid[x] || rssi > spectrumPeakValues[x])
        {
            spectrumPeakValues[x] = (U8)rssi;
            spectrumPeakValid[x] = 1;
        }
    }
    else
    {
        if (spectrumFrequency == spectrumStart)
        {
            spectrumValid[0] = 0;
        }
    }
    spectrumPoint++;
    if (spectrumFrequency >= spectrumEnd)
    {
        Spectrum_Draw();
        spectrumPoint = 0;
        spectrumFrequency = spectrumStart;
        spectrumSweepPeakValid = 0;
        memset(spectrumValid, 0, sizeof(spectrumValid));
    }
    else
    {
        spectrumFrequency += Spectrum_Step();
        if (spectrumFrequency > spectrumEnd)
        {
            spectrumFrequency = spectrumEnd;
        }
    }
    g_CurrentVfo->rx->frequency = spectrumFrequency;
    Rfic_ConfigRxMode();
    spectrumSettling = 1;
    Spectrum_Draw();
}
