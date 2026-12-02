#include <xc.h>
#include "lcd.h"
#define _XTAL_FREQ 8000000UL

#pragma config FOSC = HSMP
#pragma config PLLCFG = OFF
#pragma config PRICLKEN = ON
#pragma config FCMEN = OFF
#pragma config IESO = OFF
#pragma config PWRTEN = OFF
#pragma config BOREN = OFF
#pragma config WDTEN = OFF
#pragma config PBADEN = OFF
#pragma config MCLRE = INTMCLR
#pragma config LVP = OFF

#define lcd_cmd(c)  lcd_send((c), 0)
#define lcd_char(c) lcd_send((c), 1)

#define MENU_COUNT 8

const unsigned char seg_code[10] = {
    0x3F, 0x06, 0x5B, 0x4F, 0x66,
    0x6D, 0x7D, 0x07, 0x7F, 0x6F
};
const unsigned char digit_select[4] = {8, 4, 2, 1};

void main(void)
{
    unsigned int raw = 0;
    unsigned int value = 1234;
    unsigned char digits[4];
    unsigned char position;
    unsigned char scans = 0;
    unsigned int celsius10 = 0;
    unsigned int target_temp = 240;
    unsigned char old4 = 1, old5 = 1, now4, now5;
    unsigned char menu = 0;
    unsigned char redraw = 1;

    ANSELA = 0x00;
    ANSELD = 0x00;
    TRISA &= 0xF0;
    TRISA |= 0x30;
    TRISD = 0x00;
    LATA &= 0xF0;
    LATD = 0x00;
    OSCCONbits.SCS = 0;
    ANSELE = 0x04;
    TRISEbits.TRISE2 = 1;
    ADCON1 = 0x00;
    ADCON2 = 0xAD;
    ADCON0 = 0x1D;

    lcd_init();

    while (1) {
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
            __delay_ms(2);
        }
        LATA &= 0xF0;
        scans++;
        if (scans >= 25) {
            scans = 0;
            ADCON0bits.GO = 1;
            while (ADCON0bits.GO == 1) { }
            raw = (unsigned int)ADRESH * 256u + ADRESL;
            celsius10 = (unsigned int)
                (((unsigned long)raw * 3300UL + 512UL) / 1024UL);
            value = celsius10;
            if (menu == 0) redraw = 1;
        }

        now4 = PORTAbits.RA4;
        now5 = PORTAbits.RA5;
        if (old4 && !now4) {
            menu++;
            if (menu >= MENU_COUNT) menu = 0;
            lcd_cmd(0x01);
            __delay_ms(2);
            redraw = 1;
        }
        if (old5 && !now5) {
            if (menu == 0) menu = MENU_COUNT - 1;
            else menu--;
            lcd_cmd(0x01);
            __delay_ms(2);
            redraw = 1;
        }
        old4 = now4;
        old5 = now5;

        if (redraw) {
            redraw = 0;
            lcd_goto(0,0);
            if (menu == 0) {
                lcd_puts("Temp = ");
                lcd_tenths(celsius10);
                lcd_char(0xDF);
                lcd_char('C');
                lcd_goto(1,0);
                lcd_puts("Target = ");
                lcd_tenths(target_temp);
                lcd_char(0xDF);
                lcd_char('C');
            }
            if (menu == 1) {
                lcd_puts("Day target");
                lcd_goto(1,0);
                lcd_puts("24");
                lcd_char(0xDF);
                lcd_char('C');
            }
            if (menu == 2) {
                lcd_puts("Night target");
                lcd_goto(1,0);
                lcd_puts("18");
                lcd_char(0xDF);
                lcd_char('C');
            }
            if (menu == 3) {
                lcd_puts("Time and date");
                lcd_goto(1,0);
                lcd_puts("12:00 01/12/26");
            }
            if (menu == 4) {
                lcd_puts("Day / Night from");
                lcd_goto(1,0);
                lcd_puts("07:00 / 22:00");
            }
            if (menu == 5) {
                lcd_puts("Heating window");
                lcd_goto(1,0);
                lcd_puts("06:30 - 08:00");
            }
            if (menu == 6) {
                lcd_puts("Heating");
                lcd_goto(1,0);
                lcd_puts("ON");
            }
            if (menu == 7) {
                lcd_puts("Alarm 07:00");
                lcd_goto(1,0);
                lcd_puts("Tone 1  OFF");
            }
        }
    }
}