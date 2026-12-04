#include <xc.h>
#include "lm35-temperature.h"
#include "seven-segment-display.h"
#include "lcd-display.h"
#include "rtc-clock.h"

// EasyPIC setup from the Week 5 lab. The board uses an 8 MHz crystal.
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
    // Adapted from Wiktor's Week 8 timer example.
    // At 8 MHz, a 1:16 prescaler gives 8 us per count.
    // Counting from 0 to 124 gives a 1 ms tick.
    T2CON = 0;
    T2CONbits.T2CKPS = 2;
    TMR2 = 0;
    PR2 = 124;
    PIR1bits.TMR2IF = 0;
    T2CONbits.TMR2ON = 1;
}

// Initial schedule settings, stored as minutes since midnight.
// The menu can change these values and EEPROM can load them at startup.
static unsigned int heating_start = 6u * 60u + 30u;
static unsigned int heating_end   = 8u * 60u;
static unsigned int day_start     = 7u * 60u;
static unsigned int night_start   = 22u * 60u;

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

    OSCCONbits.SCS = 0;    // Use the primary oscillator.

    lm35_init();
    sevenseg_init();
    lcd_init();
    timer2_init();
    rtc_clock_init();

    lm35_start_sample();   // Take the first temperature reading at startup.

    while (1) {
        if (PIR1bits.TMR2IF) {
            PIR1bits.TMR2IF = 0;

            sevenseg_refresh();
            lcd_refresh();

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
            }

            if (status == rtc_error) {
                lcd_set_time("--:--:--");
                lcd_set_date(0, 0, 0);
                lcd_set_schedule(day_mode, heating_allowed, 1u);
                
                heating_allowed = 0;
                day_mode = 0;
                lcd_set_schedule(day_mode, heating_allowed, 0u);
            }

            if (status == rtc_unset) {
                lcd_set_time("Set Time");
                lcd_set_date(0, 0, 0);
                lcd_set_schedule(day_mode, heating_allowed, 1u);
                
                heating_allowed = 0;
                day_mode = 0;
                lcd_set_schedule(day_mode, heating_allowed, 0u);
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

        // GO clears once the ADC has finished taking the sample.
        if (sample_pending && ADCON0bits.GO == 0) {
            raw = ((unsigned int)ADRESH << 8) | ADRESL;

            // With a 3.3 V reference, convert the ADC count to millivolts.
            // The LM35 gives 10 mV per degree, so 249 mV means 24.9 C.
            celsius10 = (unsigned int)
                (((unsigned long)raw * 3300UL + 512UL) / 1024UL);

            sevenseg_set_temperature(celsius10);
            lcd_set_temperature(celsius10);

            sample_pending = 0;
        }
    }
}