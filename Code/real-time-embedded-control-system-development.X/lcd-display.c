#include <xc.h> 
#define _XTAL_FREQ 8000000UL 
#include "lcd-display.h" 

#define LCD_DATA 0x0F  // RB0-RB3 carry D4-D7 
#define LCD_RS   0x10  // RB4 (0x10) 
#define LCD_E    0x20  // RB5 (0x20) 

#define DELAY_US(n) __delay_us(n) 
#define DELAY_MS(n) __delay_ms(n) 

void lcd_strobe(void) 
{ 
    LATB |= LCD_E; 
    DELAY_US(2);       // E high, comfortably long enough (> 450 ns) 
    LATB &= ~LCD_E;    // Falling edge latches the nibble 
    DELAY_US(2);       // Settle before next operation 
} 
 
void lcd_nibble(unsigned char n) 
{ 
    // Clear data bits 0-3, preserve RS (bit 4) and E (bit 5), insert nibble 
    LATB = (LATB & ~LCD_DATA) | (n & LCD_DATA); 
    lcd_strobe(); 
} 
 
void lcd_send(unsigned char value, unsigned char rs)
{
    if (rs) LATB |= LCD_RS; else LATB &= ~LCD_RS; 
    lcd_nibble(value >> 4);   // High nibble first, always 
    lcd_nibble(value);        // Low nibble second 
    DELAY_US(50);             // Standard instructions require ~37 us 
} 
 
#define lcd_cmd(c)  lcd_send((c), 0) 
#define lcd_char(c) lcd_send((c), 1) 
 
void lcd_init(void) 
{ 
    ANSELB = 0x00;            // PORTB digital. Do this first, always! 
    TRISB  = 0x00;            // RB0-RB5 outputs 
    LATB   = 0x00; 
 
    DELAY_MS(50);             // Controller's own power-up reset (> 15 ms) 
 
    // Three 8-bit function-set writes force known state from any mode 
    lcd_nibble(0x03); DELAY_MS(5);     // 0x30 in 8-bit mode (wait > 4.1 ms) 
    lcd_nibble(0x03); DELAY_US(150);   // wait > 100 us 
    lcd_nibble(0x03); DELAY_US(150); 
    lcd_nibble(0x02); DELAY_US(150);   // Hand over to 4-bit mode! 
 
    // Standard 4-bit configuration 
    lcd_cmd(0x28);            // 4-bit interface, two lines, 5x8 font 
    lcd_cmd(0x0C);            // Display on, cursor off, no blink 
    lcd_cmd(0x06);            // Entry mode: advance right 
    lcd_cmd(0x01);            // Clear display 
    DELAY_MS(2);              // Clear is slow: wait > 1.5 ms required! 
} 

void lcd_puts(const char *s) 
{ 
    while (*s) 
    { 
        //lcd_char(*s);         // Send current character 
        lcd_send((*s), 1);
        s++;                  // Step to next character 
    } 
} 

void lcd_uint(unsigned int v, unsigned char width) 
{ 
    char buf[6]; 
    signed char i = 0; 
 
    do { 
        buf[i] = (char)('0' + (v % 10u));  // Least significant digit first 
        i++; 
        v /= 10u; 
    } while (v != 0u);                      // do-while ensures 0 prints '0' 
 
    while (i < (signed char)width) {        // Pad with leading spaces to fixed field 
        buf[i] = ' '; 
        i++; 
    } 
 
    while (i > 0) {                         // Send buffer in reverse reading order 
        i--; 
        lcd_char(buf[i]); 
    } 
}

void lcd_goto(unsigned char row, unsigned char col) 
{
    unsigned char entry = (row == 0) ? 0x00 : 0x40; 
    lcd_cmd(0x80 | (entry + col)); 
}

void lcd_tenths(unsigned int t) 
{
    lcd_uint(t / 10u, 2);               
    // Whole part (e.g. 234 / 10 = 23) 
    lcd_char('.');                    
      // Decimal point 
    lcd_char((char)('0' + (t % 10u)));  // Fractional tenths digit (234 % 10 = 4) 
}

// RH: Live temperature, RTC and schedule display.
static char display_row[] =
    " --.- C --:--:--"
    "Date: --/--/----";

static char displayed_row[32];
static unsigned char next_column;

void lcd_set_temperature(unsigned int tenths)
{

    display_row[0] = tenths >= 1000u ? '0' + tenths / 1000u : ' ';
    display_row[1] = tenths >= 100u ? '0' + (tenths / 100u) % 10u : ' ';
    display_row[2] = '0' + (tenths / 10u) % 10u;
    display_row[3] = '.';
    display_row[4] = '0' + tenths % 10u;
}

void lcd_set_time(const char clock_text[8])
{
    for (unsigned char digit = 0; digit < 8u; digit++) {
        display_row[8u + digit] = clock_text[digit];
    }
}

void lcd_set_date(unsigned char day, unsigned char month, unsigned char year)
{
    static const unsigned char month_days[] = {
        31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31
    };

    unsigned char max_day = 0;
    char *date = &display_row[22];

    if (month >= 1u && month <= 12u && year <= 99u) {
        max_day = month_days[month - 1u];

        if (month == 2u && year % 4u == 0u) {
            max_day = 29u;
        }
    }

    if (day == 0u || day > max_day) {
        const char *blank = "--/--/----";

        for (unsigned char i = 0; i < 10u; i++) {
            date[i] = blank[i];
        }

        return;
    }

    date[0] = '0' + day / 10u;
    date[1] = '0' + day % 10u;
    date[2] = '/';
    date[3] = '0' + month / 10u;
    date[4] = '0' + month % 10u;
    date[5] = '/';
    date[6] = '2';
    date[7] = '0';
    date[8] = '0' + year / 10u;
    date[9] = '0' + year % 10u;
}

void lcd_set_schedule(unsigned char day_mode,
                      unsigned char heating_allowed,
                      unsigned char clock_valid)
{
    const char *mode;

    if (!clock_valid) {
        mode = "RTC";
    } else if (day_mode) {
        mode = "DAY";
    } else {
        mode = "NGT";
    }

    display_row[16] = mode[0];
    display_row[17] = mode[1];
    display_row[18] = mode[2];
    display_row[19] = ' ';
    display_row[20] = clock_valid ? (heating_allowed ? '+' : '-') : '?';
    display_row[21] = ' ';
}

// Each row fits the 16-character LCD. The home buffer stays live underneath.
void lcd_startup_result(const char *clock_status, unsigned char adc_seen,
                        unsigned char ssd_init)
{
    lcd_goto(0, 0);
    lcd_puts("RTC:");
    // The normal date formatter leaves a dash when the calendar is invalid.
    if (clock_status[0] == 'O' && display_row[22] == '-') {
        lcd_puts("SET");
    } else {
        lcd_puts(clock_status);
    }
    lcd_puts(" LM35:");
    lcd_puts(adc_seen ? "ADC" : "N/A");

    lcd_goto(1, 0);
    lcd_puts(ssd_init ? "SSD:INIT" : "SSD:N/A ");
}

// The menu has overwritten the physical LCD. Restore both live rows.
void lcd_redraw_home(void)
{
    for (unsigned char i = 0; i < 32u; i++) {
        displayed_row[i] = '\0';
    }
    next_column = 0;
}

// Each row fits the 16-character LCD. The home buffer stays live underneath.
void lcd_refresh(void)
{
    if (display_row[next_column] != displayed_row[next_column]) {
        lcd_goto(next_column / 16u, next_column % 16u);
        lcd_send(display_row[next_column], 1);
        displayed_row[next_column] = display_row[next_column];
    }
    next_column = (next_column + 1u) % 32u;
}
