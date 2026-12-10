#include <xc.h>
#include "lm35-temperature.h"

void lm35_init(void)
{
    ANSELE = 0x04;
    TRISEbits.TRISE2 = 1;
    ADCON1 = 0x00;
    ADCON2 = 0xAD;
    ADCON0 = 0x1D;
}

unsigned int lm35_read(void)
{
    unsigned int raw = 0;
    unsigned int celsius10 = 0;

    ADCON0bits.GO = 1;
    while (ADCON0bits.GO == 1) { }
    raw = (unsigned int)ADRESH * 256u + ADRESL;
    celsius10 = (unsigned int)
        (((unsigned long)raw * 3300UL + 512UL) / 1024UL);
    return celsius10;
}