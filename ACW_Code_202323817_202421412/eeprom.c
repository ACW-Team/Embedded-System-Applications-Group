#include <xc.h>
#define _XTAL_FREQ 8000000UL
#include "eeprom.h"

void ee_write(unsigned char addr, unsigned char data)
{
    SSP1CON2bits.SEN = 1;
    while (SSP1CON2bits.SEN);
    PIR1bits.SSP1IF = 0;
    SSP1BUF = 0xA0;
    while (!PIR1bits.SSP1IF);
    PIR1bits.SSP1IF = 0;
    SSP1BUF = addr;
    while (!PIR1bits.SSP1IF);
    PIR1bits.SSP1IF = 0;
    SSP1BUF = data;
    while (!PIR1bits.SSP1IF);
    SSP1CON2bits.PEN = 1;
    while (SSP1CON2bits.PEN);
    __delay_ms(5);
}

unsigned char ee_read(unsigned char addr)
{
    unsigned char data;

    SSP1CON2bits.SEN = 1;
    while (SSP1CON2bits.SEN);
    PIR1bits.SSP1IF = 0;
    SSP1BUF = 0xA0;
    while (!PIR1bits.SSP1IF);
    PIR1bits.SSP1IF = 0;
    SSP1BUF = addr;
    while (!PIR1bits.SSP1IF);
    SSP1CON2bits.RSEN = 1;
    while (SSP1CON2bits.RSEN);
    PIR1bits.SSP1IF = 0;
    SSP1BUF = 0xA1;
    while (!PIR1bits.SSP1IF);
    SSP1CON2bits.RCEN = 1;
    while (!SSP1STATbits.BF);
    data = SSP1BUF;
    SSP1CON2bits.ACKDT = 1;
    SSP1CON2bits.ACKEN = 1;
    while (SSP1CON2bits.ACKEN);
    SSP1CON2bits.PEN = 1;
    while (SSP1CON2bits.PEN);
    __delay_us(100);
    return data;
}
