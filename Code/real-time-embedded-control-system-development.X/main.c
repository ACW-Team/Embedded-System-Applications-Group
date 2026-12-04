#define _XTAL_FREQ 8000000UL
#include <xc.h>
#include "lm35-temperature.h"
#include "seven-segment-display.h"
#include "lcd-display.h"
#include "rtc-clock.h"

// EasyPIC setup from the Week 5 lab. The board uses an 8 MHz crystal.

#define lcd_cmd(c)  lcd_send((c), 0)
#define lcd_char(c) lcd_send((c), 1)

#define MENU_COUNT 8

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

static void timer2_init(void)
{

    T2CON = 0;
    T2CONbits.T2CKPS = 2;
    TMR2 = 0;
    PR2 = 124;
    PIR1bits.TMR2IF = 0;
    T2CONbits.TMR2ON = 1;
}

static unsigned int heating_start = 6u * 60u + 30u;
static unsigned int heating_end = 8u * 60u;
static unsigned int day_start = 7u * 60u;
static unsigned int night_start = 22u * 60u;

static unsigned char heating_allowed;
static unsigned char day_mode;

void main(void)
{
    rtc_time current_time;
    rtc_results status;
    unsigned int raw;
    unsigned int celsius10;
    unsigned char sample_pending = 1;
    unsigned char elapsed_ms = 0;
    unsigned int startup_ms = 0;
    unsigned char adc_seen = 0;
    rtc_results startup_rtc = rtc_pending;

    unsigned char old4 = 1, old5 = 1, now4, now5;
    unsigned char menu = 0;
    unsigned char redraw = 1;

    OSCCONbits.SCS = 0;

    lm35_init();
    sevenseg_init();
    // WB: active-low menu buttons on RA4 and RA5.
    ANSELA &= 0xCFu;
    TRISA |= 0x30u;
    lcd_init();
    timer2_init();
    rtc_clock_init();

    lcd_goto(0, 0);
    lcd_puts("Checking...");
    lm35_start_sample();

    while (1) {
        if (PIR1bits.TMR2IF) {
            PIR1bits.TMR2IF = 0;

            sevenseg_refresh();
            if (startup_ms == 2500u && menu == 0u) {
                lcd_refresh();
            }

            status = rtc_clock_tick(&current_time);

            if (status == rtc_ready) {
                char clock_text[] = "00:00:00";

                unsigned int now = (unsigned int)current_time.hours * 60u
                 + current_time.minutes;

                heating_allowed = rtc_peak_hours(now, heating_start, heating_end);
                day_mode = rtc_peak_hours(now, day_start, night_start);

                clock_text[0] += current_time.hours / 10u;
                clock_text[1] += current_time.hours % 10u;
                clock_text[3] += current_time.minutes / 10u;
                clock_text[4] += current_time.minutes % 10u;
                clock_text[6] += current_time.seconds / 10u;
                clock_text[7] += current_time.seconds % 10u;

                lcd_set_time(clock_text);
                lcd_set_date(current_time.day, current_time.month,
                             current_time.year);
                lcd_set_schedule(day_mode, heating_allowed, 1u);
            }

            if (status == rtc_error) {
                lcd_set_time("--:--:--");
                lcd_set_date(0, 0, 0);

                heating_allowed = 0;
                day_mode = 0;
                lcd_set_schedule(day_mode, heating_allowed, 0u);
            }

            if (status == rtc_unset) {
                lcd_set_time("Set Time");
                lcd_set_date(0, 0, 0);

                heating_allowed = 0;
                day_mode = 0;
                lcd_set_schedule(day_mode, heating_allowed, 0u);
            }

            // Take a snapshot after 500 ticks, then show it for two seconds.
            if (startup_ms < 2500u) {
                startup_ms++;
                if (status != rtc_pending) {
                    startup_rtc = status;
                }
                if (startup_ms == 500u) {
                    unsigned char ssd_init = (TRISA & 0x0Fu) == 0u && TRISD == 0u;
                    const char *clock_status = "N/A";
                    if (startup_rtc == rtc_ready) {
                        clock_status = "OK ";
                    } else if (startup_rtc == rtc_unset) {
                        clock_status = "SET";
                    }
                    lcd_startup_result(clock_status, adc_seen, ssd_init);
                }
            }

            elapsed_ms++;

            if (elapsed_ms >= 200u) {
                elapsed_ms = 0;

                if (!sample_pending) {
                    lm35_start_sample();
                    sample_pending = 1;
                }
            }
        }

        if (sample_pending && ADCON0bits.GO == 0) {
            raw = ((unsigned int)ADRESH << 8) | ADRESL;

            celsius10 = (unsigned int)
                (((unsigned long)raw * 3300UL + 512UL) / 1024UL);

            sevenseg_set_temperature(celsius10);
            lcd_set_temperature(celsius10);

            adc_seen = 1;
            sample_pending = 0;
        }

        if (startup_ms < 2500u) {
            // Ignore presses held during startup until the button is released.
            old4 = PORTAbits.RA4;
            old5 = PORTAbits.RA5;
            continue;
        }

        // WB: RA4 / RA5 navigation and settings pages from acw_main.c.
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
            if (menu == 0) {
                lcd_redraw_home();
            } else {
                lcd_goto(0,0);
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
