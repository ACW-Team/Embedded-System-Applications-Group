/*
 * File:   seven_segment.c
 * Author: 912805
 *
 * Created on 03 December 2026, 14:12
 */


#include <xc.h>
#define _XTAL_FREQ 8000000UL
#include "seven_segment.h"

const unsigned char seg_code[10] = {
    0x3F, 0x06, 0x5B, 0x4F, 0x66,
    0x6D, 0x7D, 0x07, 0x7F, 0x6F
};
const unsigned char digit_select[4] = {8, 4, 2, 1};

void sevenseg_init(void)
{
    ANSELA = 0x00;
    ANSELD = 0x00;
    TRISA &= 0xF0;
    TRISD = 0x00;
    LATA &= 0xF0;
    LATD = 0x00;
}

void seven_segment_show(unsigned int value)
{
    unsigned char digits[4];
    unsigned char position;

    digits[0] = (value / 1000) % 10;
    digits[1] = (value / 100) % 10;
    digits[2] = (value / 10) % 10;
    digits[3] = value % 10;

    for (position = 0; position < 4; position++) {
        LATA &= 0xF0;
        LATD = seg_code[digits[position]];
        if (position == 2) { LATD |= 0x80; }
        if (position == 0 && digits[0] == 0) {
            LATD = 0;
        }
        LATA |= digit_select[position];
        __delay_us(800);
    }
    LATA &= 0xF0;
}