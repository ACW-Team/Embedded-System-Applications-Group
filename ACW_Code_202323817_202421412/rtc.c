#include <xc.h>
#define _XTAL_FREQ 8000000UL
#include "rtc.h"

void rtc_init(void)
{
    ANSELC = 0x00;
    TRISCbits.TRISC3 = 1;
    TRISCbits.TRISC4 = 1;
    SSP1CON1 = 0x00;
    SSP1STAT = 0x80;
    SSP1ADD = 19;
    SSP1CON2 = 0x00;
    SSP1CON1 = 0x28;
}

void rtc_set(unsigned char hour, unsigned char min,
             unsigned char day, unsigned char month, unsigned char year)
{
    SSP1CON2bits.SEN = 1;
    while (SSP1CON2bits.SEN);
    PIR1bits.SSP1IF = 0;
    SSP1BUF = 0x64;
    while (!PIR1bits.SSP1IF);
    PIR1bits.SSP1IF = 0;
    SSP1BUF = 0xF0;
    while (!PIR1bits.SSP1IF);
    PIR1bits.SSP1IF = 0;
    SSP1BUF = 0x20;
    while (!PIR1bits.SSP1IF);
    SSP1CON2bits.PEN = 1;
    while (SSP1CON2bits.PEN);
    __delay_us(100);

    SSP1CON2bits.SEN = 1;
    while (SSP1CON2bits.SEN);
    PIR1bits.SSP1IF = 0;
    SSP1BUF = 0x64;
    while (!PIR1bits.SSP1IF);
    PIR1bits.SSP1IF = 0;
    SSP1BUF = 0x00;
    while (!PIR1bits.SSP1IF);
    PIR1bits.SSP1IF = 0;
    SSP1BUF = 0x00;
    while (!PIR1bits.SSP1IF);
    PIR1bits.SSP1IF = 0;
    SSP1BUF = ((min / 10) << 4) | (min % 10);
    while (!PIR1bits.SSP1IF);
    PIR1bits.SSP1IF = 0;
    SSP1BUF = ((hour / 10) << 4) | (hour % 10);
    while (!PIR1bits.SSP1IF);
    SSP1CON2bits.PEN = 1;
    while (SSP1CON2bits.PEN);
    __delay_us(100);

    SSP1CON2bits.SEN = 1;
    while (SSP1CON2bits.SEN);
    PIR1bits.SSP1IF = 0;
    SSP1BUF = 0x64;
    while (!PIR1bits.SSP1IF);
    PIR1bits.SSP1IF = 0;
    SSP1BUF = 0x40;
    while (!PIR1bits.SSP1IF);
    PIR1bits.SSP1IF = 0;
    SSP1BUF = ((day / 10) << 4) | (day % 10);
    while (!PIR1bits.SSP1IF);
    PIR1bits.SSP1IF = 0;
    SSP1BUF = ((month / 10) << 4) | (month % 10);
    while (!PIR1bits.SSP1IF);
    PIR1bits.SSP1IF = 0;
    SSP1BUF = ((year / 10) << 4) | (year % 10);
    while (!PIR1bits.SSP1IF);
    SSP1CON2bits.PEN = 1;
    while (SSP1CON2bits.PEN);
    __delay_us(100);
}

void rtc_read(unsigned char *hour, unsigned char *min, unsigned char *sec,
              unsigned char *day, unsigned char *month, unsigned char *year)
{
    unsigned char s, m, h, d, mo, y;

    SSP1CON2bits.SEN = 1;
    while (SSP1CON2bits.SEN);
    PIR1bits.SSP1IF = 0;
    SSP1BUF = 0x64;
    while (!PIR1bits.SSP1IF);
    PIR1bits.SSP1IF = 0;
    SSP1BUF = 0x00;
    while (!PIR1bits.SSP1IF);
    SSP1CON2bits.RSEN = 1;
    while (SSP1CON2bits.RSEN);
    PIR1bits.SSP1IF = 0;
    SSP1BUF = 0x65;
    while (!PIR1bits.SSP1IF);
    SSP1CON2bits.RCEN = 1;
    while (!SSP1STATbits.BF);
    s = SSP1BUF;
    SSP1CON2bits.ACKDT = 0;
    SSP1CON2bits.ACKEN = 1;
    while (SSP1CON2bits.ACKEN);
    SSP1CON2bits.RCEN = 1;
    while (!SSP1STATbits.BF);
    m = SSP1BUF;
    SSP1CON2bits.ACKDT = 0;
    SSP1CON2bits.ACKEN = 1;
    while (SSP1CON2bits.ACKEN);
    SSP1CON2bits.RCEN = 1;
    while (!SSP1STATbits.BF);
    h = SSP1BUF;
    SSP1CON2bits.ACKDT = 0;
    SSP1CON2bits.ACKEN = 1;
    while (SSP1CON2bits.ACKEN);
    SSP1CON2bits.RCEN = 1;
    while (!SSP1STATbits.BF);
    d = SSP1BUF;
    SSP1CON2bits.ACKDT = 0;
    SSP1CON2bits.ACKEN = 1;
    while (SSP1CON2bits.ACKEN);
    SSP1CON2bits.RCEN = 1;
    while (!SSP1STATbits.BF);
    d = SSP1BUF;
    SSP1CON2bits.ACKDT = 0;
    SSP1CON2bits.ACKEN = 1;
    while (SSP1CON2bits.ACKEN);
    SSP1CON2bits.RCEN = 1;
    while (!SSP1STATbits.BF);
    mo = SSP1BUF;
    SSP1CON2bits.ACKDT = 0;
    SSP1CON2bits.ACKEN = 1;
    while (SSP1CON2bits.ACKEN);
    SSP1CON2bits.RCEN = 1;
    while (!SSP1STATbits.BF);
    y = SSP1BUF;
    SSP1CON2bits.ACKDT = 1;
    SSP1CON2bits.ACKEN = 1;
    while (SSP1CON2bits.ACKEN);
    SSP1CON2bits.PEN = 1;
    while (SSP1CON2bits.PEN);
    __delay_us(100);

    *sec   = ((s >> 4) & 0x07) * 10 + (s & 0x0F);
    *min   = ((m >> 4) & 0x07) * 10 + (m & 0x0F);
    *hour  = ((h >> 4) & 0x03) * 10 + (h & 0x0F);
    *day   = ((d >> 4) & 0x03) * 10 + (d & 0x0F);
    *month = ((mo >> 4) & 0x01) * 10 + (mo & 0x0F);
    *year  = ((y >> 4) & 0x0F) * 10 + (y & 0x0F);
}

unsigned char rtc_peak_hours(unsigned int now, unsigned int start, unsigned int end)
{
    if (start > end) {
        return now >= start || now < end;
    }
    return now >= start && now < end;
}
