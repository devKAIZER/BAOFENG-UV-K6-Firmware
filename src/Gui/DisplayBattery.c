#include "includes.h"

void DisplayBatteryVol(U8 reFlash)
{
    U8 adc;
    U32 mv;
    U8 buf[20];

    (void)reFlash;

    adc = UserADC_GetValOfBatt();

    /* 8-bit ADC count -> battery mV. 3300 mV is the assumed VDDA and
       374/100 is the assumed divider ratio (existing constants, kept;
       verify against a multimeter before trusting absolute accuracy).
       Add half the divisor so the result rounds instead of truncating. */
    mv = (((U32)adc * 3300U * 374U) + 12750U) / (255U * 100U);

    sprintf(
        (char *)buf,
        "%lu.%02lu V",
        mv / 1000,
        (mv % 1000) / 10
    );

    LCD_DisplayText(
        24,
        32,
        buf,
        FONTSIZE_16x16,
        LCD_DIS_NORMAL
    );
}