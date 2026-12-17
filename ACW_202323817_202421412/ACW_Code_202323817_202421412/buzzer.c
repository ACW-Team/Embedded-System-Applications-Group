#include <xc.h>
#include "buzzer.h"

const unsigned int note_hz[25] = {
    1568,1568,1760,1568,2093,1976,
    1568,1568,1760,1568,2349,2093,
    1568,1568,3136,2637,2093,1976,1760,
    2794,2794,2637,2093,2349,2093
};
const unsigned int note_ms[25] = {
    250,250,500,500,500,1000,
    250,250,500,500,500,1000,
    250,250,500,500,500,500,1000,
    250,250,500,500,500,1200
};
const unsigned int note_hz2[14] = {
    1047,1047,1568,1568,
    1760,1760,1568,
    1397,1397,1319,1319,
    1175,1175,1047
};
const unsigned int note_ms2[14] = {
    400,400,400,400,
    400,400,800,
    400,400,400,400,
    400,400,800
};

unsigned char playing = 0;
unsigned char tune = 0;
unsigned char n = 0;
unsigned char gap = 0;
unsigned int start = 0;
unsigned int length = 0;

unsigned int timer0(void)
{
    unsigned int t;

    t = TMR0L;
    t |= (unsigned int)TMR0H << 8;
    return t;
}

void buzzer_init(void)
{
    ANSELC = 0;
    TRISCbits.TRISC2 = 0;
    LATCbits.LATC2 = 0;
    CCPTMRS0 &= 0xFCu;
    T2CON = 0;
    TMR2 = 0;
    PR2 = 166;
    PIR1bits.TMR2IF = 0;
    PIE1bits.TMR2IE = 0;
    T0CON = 0x87;
}

void buzzer_note(void)
{
    unsigned int hz, duty10;
    unsigned long count;

    if (tune == 0) { hz = note_hz[n]; length = note_ms[n]; }
    else { hz = note_hz2[n]; length = note_ms2[n]; }

    CCP1CON = 0; T2CON = 0; LATCbits.LATC2 = 0;
    count = (125000UL + hz/2u) / hz;
    PR2 = (unsigned char)(count - 1UL);
    TMR2 = 0;
    duty10 = (unsigned int)(2u * (PR2 + 1u));
    CCPR1L = (unsigned char)(duty10 >> 2);
    CCP1CON = (unsigned char)(0x0Cu |
              ((duty10 & 3u) << 4));
    T2CON = 0x06;

    length = (unsigned int)((unsigned long)length * 125UL / 16UL);
    start = timer0();
}

void buzzer_start(unsigned char t)
{
    tune = t;
    n = 0;
    gap = 0;
    playing = 1;
    buzzer_note();
}

void buzzer_stop(void)
{
    CCP1CON = 0; LATCbits.LATC2 = 0;
    playing = 0;
}

unsigned char buzzer_playing(void)
{
    return playing;
}

void buzzer_update(void)
{
    if (!playing) return;
    if ((unsigned int)(timer0() - start) < length) return;

    if (!gap) {
        CCP1CON = 0; LATCbits.LATC2 = 0;
        gap = 1;
        length = 195;
        start = timer0();
        return;
    }

    gap = 0;
    n++;
    if ((tune == 0 && n >= 25) || (tune == 1 && n >= 14)) {
        playing = 0;
        return;
    }
    buzzer_note();
}
