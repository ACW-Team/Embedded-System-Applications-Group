#define _XTAL_FREQ 8000000UL

#include <xc.h>
#include "rtc-clock.h"

#define SET_CLOCK_ONCE 0

// Give each I2C step a limit so a failed read can return to main.c.
#define WAIT_WHILE(condition) do {                      \
    unsigned int spins = 0;                             \
    while (condition) {                                 \
        if (PIR2bits.BCL1IF || ++spins >= 255u) {       \
            goto bus_error;                             \
        }                                               \
    }                                                   \
} while (0)

static void rtc_bus_init(void)
{
    // Week 9 lab setup. RC3 is the clock and RC4 is the data line.
    ANSELCbits.ANSC3 = 0;
    ANSELCbits.ANSC4 = 0;
    TRISCbits.TRISC3 = 1;
    TRISCbits.TRISC4 = 1;

    PIR2bits.BCL1IF = 0;
    SSP1CON1 = 0x00;
    SSP1STAT = 0x80;
    SSP1ADD = 19;           // 100 kHz I2C with the 8 MHz crystal.
    SSP1CON2 = 0x00;
    SSP1CON1 = 0x28;        // Enable MSSP1 in I2C master mode.
}

#if SET_CLOCK_ONCE
static rtc_results set_lab_time(void)
{
    // Select register F and set the clock to 24-hour mode.
    SSP1CON2bits.SEN = 1;
    WAIT_WHILE(SSP1CON2bits.SEN);

    PIR1bits.SSP1IF = 0;
    SSP1BUF = 0x64;
    WAIT_WHILE(!PIR1bits.SSP1IF);
    if (SSP1CON2bits.ACKSTAT) goto no_ack;

    PIR1bits.SSP1IF = 0;
    SSP1BUF = 0xF0;
    WAIT_WHILE(!PIR1bits.SSP1IF);
    if (SSP1CON2bits.ACKSTAT) goto no_ack;

    PIR1bits.SSP1IF = 0;
    SSP1BUF = 0x20;
    WAIT_WHILE(!PIR1bits.SSP1IF);
    if (SSP1CON2bits.ACKSTAT) goto no_ack;

    SSP1CON2bits.PEN = 1;
    WAIT_WHILE(SSP1CON2bits.PEN);
    __delay_us(100);

    // Start at register 0 and write seconds, minutes and hours in BCD.
    SSP1CON2bits.SEN = 1;
    WAIT_WHILE(SSP1CON2bits.SEN);

    PIR1bits.SSP1IF = 0;
    SSP1BUF = 0x64;
    WAIT_WHILE(!PIR1bits.SSP1IF);
    if (SSP1CON2bits.ACKSTAT) goto no_ack;

    PIR1bits.SSP1IF = 0;
    SSP1BUF = 0x00;        // Start at the seconds register.
    WAIT_WHILE(!PIR1bits.SSP1IF);
    if (SSP1CON2bits.ACKSTAT) goto no_ack;

    PIR1bits.SSP1IF = 0;
    SSP1BUF = 0x00;        // 00 seconds.
    WAIT_WHILE(!PIR1bits.SSP1IF);
    if (SSP1CON2bits.ACKSTAT) goto no_ack;

    PIR1bits.SSP1IF = 0;
    SSP1BUF = 0x34;        // 34 minutes.
    WAIT_WHILE(!PIR1bits.SSP1IF);
    if (SSP1CON2bits.ACKSTAT) goto no_ack;

    PIR1bits.SSP1IF = 0;
    SSP1BUF = 0x12;        // 12 hours.
    WAIT_WHILE(!PIR1bits.SSP1IF);
    if (SSP1CON2bits.ACKSTAT) goto no_ack;

    SSP1CON2bits.PEN = 1;
    WAIT_WHILE(SSP1CON2bits.PEN);
    __delay_us(100);

    return rtc_ready;

no_ack:
    SSP1CON2bits.PEN = 1;
    WAIT_WHILE(SSP1CON2bits.PEN);

bus_error:
    rtc_bus_init();
    return rtc_error;
}
#endif

void rtc_clock_init(void)
{
    rtc_bus_init();

#if SET_CLOCK_ONCE
    (void)set_lab_time();
#endif
}

static unsigned char bcd_to_decimal(unsigned char bcd)
{
    unsigned char units = bcd & 0x0Fu;

    if (units > 9u) {
        return 255u;
    }

    return (bcd >> 4) * 10u + units;
}

static rtc_results read_control(unsigned char *control)
{
    // Register F holds the oscillator-stop flag and the hour mode.
    SSP1CON2bits.SEN = 1;
    WAIT_WHILE(SSP1CON2bits.SEN);

    PIR1bits.SSP1IF = 0;
    SSP1BUF = 0x64;
    WAIT_WHILE(!PIR1bits.SSP1IF);
    if (SSP1CON2bits.ACKSTAT) goto no_ack;

    PIR1bits.SSP1IF = 0;
    SSP1BUF = 0xF0;
    WAIT_WHILE(!PIR1bits.SSP1IF);
    if (SSP1CON2bits.ACKSTAT) goto no_ack;

    SSP1CON2bits.RSEN = 1;
    WAIT_WHILE(SSP1CON2bits.RSEN);

    PIR1bits.SSP1IF = 0;
    SSP1BUF = 0x65;
    WAIT_WHILE(!PIR1bits.SSP1IF);
    if (SSP1CON2bits.ACKSTAT) goto no_ack;

    SSP1CON2bits.RCEN = 1;
    WAIT_WHILE(!SSP1STATbits.BF);
    *control = SSP1BUF;

    SSP1CON2bits.ACKDT = 1;    // Final byte, so send a NACK.
    SSP1CON2bits.ACKEN = 1;
    WAIT_WHILE(SSP1CON2bits.ACKEN);

    SSP1CON2bits.PEN = 1;
    WAIT_WHILE(SSP1CON2bits.PEN);

    return (*control & 0x10u) ? rtc_unset : rtc_ready;

no_ack:
    SSP1CON2bits.PEN = 1;
    WAIT_WHILE(SSP1CON2bits.PEN);

bus_error:
    rtc_bus_init();
    return rtc_error;
}

static rtc_results read_time(rtc_time *time, unsigned char control)
{
    unsigned char calendar[7];
    unsigned char sec;
    unsigned char min;
    unsigned char hour;

    // Week 9 read sequence. Select register 0, then issue a repeated START.
    SSP1CON2bits.SEN = 1;
    WAIT_WHILE(SSP1CON2bits.SEN);

    PIR1bits.SSP1IF = 0;
    SSP1BUF = 0x64;
    WAIT_WHILE(!PIR1bits.SSP1IF);
    if (SSP1CON2bits.ACKSTAT) goto no_ack;

    PIR1bits.SSP1IF = 0;
    SSP1BUF = 0x00;
    WAIT_WHILE(!PIR1bits.SSP1IF);
    if (SSP1CON2bits.ACKSTAT) goto no_ack;

    SSP1CON2bits.RSEN = 1;
    WAIT_WHILE(SSP1CON2bits.RSEN);

    PIR1bits.SSP1IF = 0;
    SSP1BUF = 0x65;
    WAIT_WHILE(!PIR1bits.SSP1IF);
    if (SSP1CON2bits.ACKSTAT) goto no_ack;

    // Read seconds, minutes, hours, weekday, day, month and year.
    for (unsigned char i = 0; i < 7u; i++) {
        SSP1CON2bits.RCEN = 1;
        WAIT_WHILE(!SSP1STATbits.BF);

        calendar[i] = SSP1BUF;

        // ACK the first six bytes. NACK the year, which is the final byte.
        SSP1CON2bits.ACKDT = (i == 6u);
        SSP1CON2bits.ACKEN = 1;
        WAIT_WHILE(SSP1CON2bits.ACKEN);
    }

    SSP1CON2bits.PEN = 1;
    WAIT_WHILE(SSP1CON2bits.PEN);
    __delay_us(100);

    sec  = calendar[0];
    min  = calendar[1];
    hour = calendar[2];

    time->seconds = bcd_to_decimal(sec);
    time->minutes = bcd_to_decimal(min);

    if (control & 0x20u) {
        time->hours = bcd_to_decimal(hour);
    } else {
        // Convert a 12-hour reading to the 24-hour format used on the LCD.
        time->hours = bcd_to_decimal(hour & 0x1Fu);

        if (time->hours < 1u || time->hours > 12u) {
            return rtc_error;
        }

        time->hours = time->hours % 12u + ((hour & 0x20u) ? 12u : 0u);
    }

    if (time->hours > 23u || time->minutes > 59u || time->seconds > 59u) {
        return rtc_error;
    }

    // Register 3 contains the weekday. The calendar date starts at register 4.
    time->day   = bcd_to_decimal(calendar[4]);
    time->month = bcd_to_decimal(calendar[5]);
    time->year  = bcd_to_decimal(calendar[6]);

    return rtc_ready;

no_ack:
    SSP1CON2bits.PEN = 1;
    WAIT_WHILE(SSP1CON2bits.PEN);

bus_error:
    rtc_bus_init();
    return rtc_error;
}

rtc_results rtc_clock_tick(rtc_time *time)
{
    static unsigned int ticks_left;
    static unsigned char clock_control;
    static unsigned char time_due;
    rtc_results result;

    if (ticks_left) {
        --ticks_left;
    }

    // The previous tick read the control register. This tick reads the time.
    if (time_due) {
        time_due = 0;
        return read_time(time, clock_control);
    }

    if (ticks_left) {
        return rtc_pending;
    }

    ticks_left = 1000u;

    // Both I2C lines should be high before starting a transfer.
    if (!PORTCbits.RC3 || !PORTCbits.RC4) {
        return rtc_error;
    }

    result = read_control(&clock_control);
    if (result != rtc_ready) {
        return result;
    }

    time_due = 1;
    return rtc_pending; 
}
    /*rtc Period, with three conditions, "Now" "Start" "End"
     * intended use case to start from 00:00
    */
    unsigned char rtc_peak_hours(unsigned int now, unsigned int start, unsigned int end)
    {
        // Overnight period 22:00 - 06:00
        if (start > end){
            return now >= start || now < end;
        }
    }

  
