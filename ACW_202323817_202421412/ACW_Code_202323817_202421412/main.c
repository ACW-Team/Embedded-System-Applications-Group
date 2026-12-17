#include <xc.h>
#include "lcd.h"
#include "seven_segment.h"
#include "lm35-temperature.h"
#include "rtc.h"
#include "buzzer.h"
#include "eeprom.h"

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

#define MENU_COUNT 23

void main(void)
{
    unsigned int value = 1234;
    unsigned char scans = 0;
    unsigned int celsius10 = 0;
    unsigned int target_temp = 240;
    unsigned char old4 = 1, old5 = 1, now4, now5;
    unsigned char old0 = 1, old1 = 1, now0, now1;
    unsigned char menu = 0;
    unsigned char redraw = 1;

    unsigned char hour = 0, min = 0, sec = 0, day = 1, month = 1, year = 26;
    unsigned char last_sec = 99;
    unsigned int now;

    unsigned char day_target = 24, night_target = 18;
    unsigned char day_h = 7, day_m = 0, night_h = 22, night_m = 0;
    unsigned char heat_on_h = 6, heat_on_m = 30, heat_off_h = 8, heat_off_m = 0;
    unsigned char heating = 1;
    unsigned char day_mode = 0;
    unsigned char alarm_h = 7, alarm_m = 0;
    unsigned char alarm_tone = 0, alarm_on = 0, alarm_done = 0;
    unsigned char save = 0;

    sevenseg_init();
    TRISA |= 0x30;
    OSCCONbits.SCS = 0;
    lm35_init();
    TRISE |= 0x03;

    rtc_init();

    if (ee_read(0) == 0x5A) {
        day_target   = ee_read(3);
        night_target = ee_read(4);
        day_h        = ee_read(5);
        day_m        = ee_read(6);
        night_h      = ee_read(7);
        night_m      = ee_read(8);
        heat_on_h    = ee_read(9);
        heat_on_m    = ee_read(10);
        heat_off_h   = ee_read(11);
        heat_off_m   = ee_read(12);
        heating      = ee_read(13);
        alarm_h      = ee_read(19);
        alarm_m      = ee_read(20);
        alarm_tone   = ee_read(21);
        alarm_on     = ee_read(22);
    } else {
        ee_write(3, day_target);
        ee_write(4, night_target);
        ee_write(5, day_h);
        ee_write(6, day_m);
        ee_write(7, night_h);
        ee_write(8, night_m);
        ee_write(9, heat_on_h);
        ee_write(10, heat_on_m);
        ee_write(11, heat_off_h);
        ee_write(12, heat_off_m);
        ee_write(13, heating);
        ee_write(19, alarm_h);
        ee_write(20, alarm_m);
        ee_write(21, alarm_tone);
        ee_write(22, alarm_on);
        ee_write(0, 0x5A);
    }

    TRISCbits.TRISC0 = 0;
    LATCbits.LATC0 = 0;
    buzzer_init();

    lcd_init();

    while (1) {
        seven_segment_show(value);
        buzzer_update();
        scans++;
        if (scans >= 62) {
            scans = 0;
            celsius10 = lm35_read();
            rtc_read(&hour, &min, &sec, &day, &month, &year);

            
            if (alarm_on == 1 && hour == alarm_h && min == alarm_m) {
                if (!alarm_done) {
                    alarm_done = 1;
                    buzzer_start(alarm_tone);
                }
            } else {
                alarm_done = 0;
            }

            
            now = hour * 60 + min;
            day_mode = rtc_peak_hours(now, day_h * 60 + day_m, night_h * 60 + night_m);
            if (day_mode) target_temp = day_target * 10;
            else target_temp = night_target * 10;

            if (heating == 1
                && rtc_peak_hours(now, heat_on_h * 60 + heat_on_m, heat_off_h * 60 + heat_off_m)
                && celsius10 < target_temp) {
                LATCbits.LATC0 = 1;
            } else {
                LATCbits.LATC0 = 0;
            }

            if (sec != last_sec || celsius10 != value) redraw = 1;
            last_sec = sec;
            value = celsius10;
        }

        now4 = PORTAbits.RA4;
        now5 = PORTAbits.RA5;
        now0 = PORTCbits.RC6;
        now1 = PORTCbits.RC7;
        if (buzzer_playing() && ((old4 && !now4) || (old5 && !now5) || (old0 && !now0) || (old1 && !now1))) {
            buzzer_stop();
            old4 = now4;
            old5 = now5;
            old0 = now0;
            old1 = now1;
        }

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
        
        
        
        if (old0 && !now0) {
            if (menu == 3 && day_target < 35) day_target++;
            if (menu == 4 && night_target < 35) night_target++;
            if (menu == 5) { day_h++; if (day_h > 23) day_h = 0; }
            if (menu == 6) { day_m++; if (day_m > 59) day_m = 0; }
            if (menu == 7) { night_h++; if (night_h > 23) night_h = 0; }
            if (menu == 8) { night_m++; if (night_m > 59) night_m = 0; }
            if (menu == 9) { heat_on_h++; if (heat_on_h > 23) heat_on_h = 0; }
            if (menu == 10) { heat_on_m++; if (heat_on_m > 59) heat_on_m = 0; }
            if (menu == 11) { heat_off_h++; if (heat_off_h > 23) heat_off_h = 0; }
            if (menu == 12) { heat_off_m++; if (heat_off_m > 59) heat_off_m = 0; }
            if (menu == 13) heating = 1;
            if (menu == 14) { hour++; if (hour > 23) hour = 0; }
            if (menu == 15) { min++; if (min > 59) min = 0; }
            if (menu == 16) { day++; if (day > 31) day = 1; }
            if (menu == 17) { month++; if (month > 12) month = 1; }
            if (menu == 18) { year++; if (year > 99) year = 0; }
            if (menu >= 14 && menu <= 18) rtc_set(hour, min, day, month, year);
            if (menu == 19) { alarm_h++; if (alarm_h > 23) alarm_h = 0; }
            if (menu == 20) { alarm_m++; if (alarm_m > 59) alarm_m = 0; }
            if (menu == 21) { alarm_tone = 1; buzzer_start(alarm_tone); }
            if (menu == 22) alarm_on = 1;
            redraw = 1;
            save = 1;
        }
        if (old1 && !now1) {
            if (menu == 3 && day_target > 5) day_target--;
            if (menu == 4 && night_target > 5) night_target--;
            if (menu == 5) { if (day_h == 0) day_h = 23; else day_h--; }
            if (menu == 6) { if (day_m == 0) day_m = 59; else day_m--; }
            if (menu == 7) { if (night_h == 0) night_h = 23; else night_h--; }
            if (menu == 8) { if (night_m == 0) night_m = 59; else night_m--; }
            if (menu == 9) { if (heat_on_h == 0) heat_on_h = 23; else heat_on_h--; }
            if (menu == 10) { if (heat_on_m == 0) heat_on_m = 59; else heat_on_m--; }
            if (menu == 11) { if (heat_off_h == 0) heat_off_h = 23; else heat_off_h--; }
            if (menu == 12) { if (heat_off_m == 0) heat_off_m = 59; else heat_off_m--; }
            if (menu == 13) heating = 0;
            if (menu == 14) { if (hour == 0) hour = 23; else hour--; }
            if (menu == 15) { if (min == 0) min = 59; else min--; }
            if (menu == 16) { if (day <= 1) day = 31; else day--; }
            if (menu == 17) { if (month <= 1) month = 12; else month--; }
            if (menu == 18) { if (year == 0) year = 99; else year--; }
            if (menu >= 14 && menu <= 18) rtc_set(hour, min, day, month, year);
            if (menu == 19) { if (alarm_h == 0) alarm_h = 23; else alarm_h--; }
            if (menu == 20) { if (alarm_m == 0) alarm_m = 59; else alarm_m--; }
            if (menu == 21) { alarm_tone = 0; buzzer_start(alarm_tone); }
            if (menu == 22) alarm_on = 0;
            redraw = 1;
            save = 1;
        }
        old0 = now0;
        old1 = now1;

        if (save) {
            save = 0;
            if (menu == 3)  ee_write(3, day_target);
            if (menu == 4)  ee_write(4, night_target);
            if (menu == 5)  ee_write(5, day_h);
            if (menu == 6)  ee_write(6, day_m);
            if (menu == 7)  ee_write(7, night_h);
            if (menu == 8)  ee_write(8, night_m);
            if (menu == 9)  ee_write(9, heat_on_h);
            if (menu == 10) ee_write(10, heat_on_m);
            if (menu == 11) ee_write(11, heat_off_h);
            if (menu == 12) ee_write(12, heat_off_m);
            if (menu == 13) ee_write(13, heating);
            if (menu == 19) ee_write(19, alarm_h);
            if (menu == 20) ee_write(20, alarm_m);
            if (menu == 21) ee_write(21, alarm_tone);
            if (menu == 22) ee_write(22, alarm_on);
        }

        if (redraw) {
            redraw = 0;
            lcd_goto(0,0);
            if (menu == 0) {
                lcd_puts("Time ");
                lcd_char('0' + hour / 10); lcd_char('0' + hour % 10); lcd_char(':');
                lcd_char('0' + min / 10); lcd_char('0' + min % 10); lcd_char(':');
                lcd_char('0' + sec / 10); lcd_char('0' + sec % 10);
                lcd_goto(1,0);
                lcd_puts("Date ");
                lcd_char('0' + day / 10); lcd_char('0' + day % 10); lcd_char('/');
                lcd_char('0' + month / 10); lcd_char('0' + month % 10); lcd_char('/');
                lcd_char('0' + year / 10); lcd_char('0' + year % 10);
            }
            if (menu == 1) {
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
            if (menu == 2) {
                lcd_puts("Mode = ");
                if (day_mode) lcd_puts("Day  "); else lcd_puts("Night");
                lcd_goto(1,0);
                lcd_puts("Heater = ");
                if (LATCbits.LATC0) lcd_puts("ON "); else lcd_puts("OFF");
            }
            if (menu == 3) {
                lcd_puts("Day target");
                lcd_goto(1,0);
                lcd_uint(day_target, 2);
                lcd_char(0xDF);
                lcd_char('C');
            }
            if (menu == 4) {
                lcd_puts("Night target");
                lcd_goto(1,0);
                lcd_uint(night_target, 2);
                lcd_char(0xDF);
                lcd_char('C');
            }
            if (menu == 5 || menu == 6) {
                if (menu == 5) lcd_puts("Day from: hour"); else lcd_puts("Day from: min");
                lcd_goto(1,0);
                lcd_char('0' + day_h / 10); lcd_char('0' + day_h % 10); lcd_char(':');
                lcd_char('0' + day_m / 10); lcd_char('0' + day_m % 10);
            }
            if (menu == 7 || menu == 8) {
                if (menu == 7) lcd_puts("Night from: hour"); else lcd_puts("Night from: min");
                lcd_goto(1,0);
                lcd_char('0' + night_h / 10); lcd_char('0' + night_h % 10); lcd_char(':');
                lcd_char('0' + night_m / 10); lcd_char('0' + night_m % 10);
            }
            if (menu == 9 || menu == 10) {
                if (menu == 9) lcd_puts("Heat start: hour"); else lcd_puts("Heat start: min");
                lcd_goto(1,0);
                lcd_char('0' + heat_on_h / 10); lcd_char('0' + heat_on_h % 10); lcd_char(':');
                lcd_char('0' + heat_on_m / 10); lcd_char('0' + heat_on_m % 10);
            }
            if (menu == 11 || menu == 12) {
                if (menu == 11) lcd_puts("Heat end: hour"); else lcd_puts("Heat end: min");
                lcd_goto(1,0);
                lcd_char('0' + heat_off_h / 10); lcd_char('0' + heat_off_h % 10); lcd_char(':');
                lcd_char('0' + heat_off_m / 10); lcd_char('0' + heat_off_m % 10);
            }
            if (menu == 13) {
                lcd_puts("Heating");
                lcd_goto(1,0);
                if (heating) lcd_puts("ON "); else lcd_puts("OFF");
            }
            if (menu == 14 || menu == 15) {
                if (menu == 14) lcd_puts("Set clock: hour"); else lcd_puts("Set clock: min");
                lcd_goto(1,0);
                lcd_char('0' + hour / 10); lcd_char('0' + hour % 10); lcd_char(':');
                lcd_char('0' + min / 10); lcd_char('0' + min % 10);
            }
            if (menu >= 16 && menu <= 18) {
                if (menu == 16) lcd_puts("Set date: day");
                if (menu == 17) lcd_puts("Set date: month");
                if (menu == 18) lcd_puts("Set date: year");
                lcd_goto(1,0);
                lcd_char('0' + day / 10); lcd_char('0' + day % 10); lcd_char('/');
                lcd_char('0' + month / 10); lcd_char('0' + month % 10); lcd_char('/');
                lcd_char('0' + year / 10); lcd_char('0' + year % 10);
            }
            if (menu == 19 || menu == 20) {
                if (menu == 19) lcd_puts("Alarm: hour"); else lcd_puts("Alarm: min");
                lcd_goto(1,0);
                lcd_char('0' + alarm_h / 10); lcd_char('0' + alarm_h % 10); lcd_char(':');
                lcd_char('0' + alarm_m / 10); lcd_char('0' + alarm_m % 10);
            }
            if (menu == 21) {
                lcd_puts("Alarm tone");
                lcd_goto(1,0);
                lcd_puts("Tone ");
                lcd_char('1' + alarm_tone);
            }
            if (menu == 22) {
                lcd_puts("Alarm");
                lcd_goto(1,0);
                if (alarm_on) lcd_puts("ON "); else lcd_puts("OFF");
            }
        }
    }
}
