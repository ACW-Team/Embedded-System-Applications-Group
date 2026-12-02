#define _XTAL_FREQ 8000000UL

#include <xc.h>
#include "lcd-display.h"

#define LCD_RS 0x10u    // RB4 selects a command or character.
#define LCD_E  0x20u    // RB5 enables the LCD write.

// The first eight positions hold the temperature and the last eight hold the time.
static char display_row[] = " --.- C --:--:--";
static char displayed_row[16];
static unsigned char next_column;

static void lcd_nibble(unsigned char value)
{
    // Put four data bits on RB0-RB3 and keep the other PORTB outputs.
    LATB = (LATB & 0xF0u) | (value & 0x0Fu);
    __delay_us(1);

    LATB |= LCD_E;
    __delay_us(2);
    LATB &= ~LCD_E;
    __delay_us(2);
}

static void lcd_write(unsigned char value, unsigned char is_data)
{
    if (is_data) {
        LATB |= LCD_RS;
    } else {
        LATB &= ~LCD_RS;
    }

    // The Week 7 LCD takes the upper four bits first.
    lcd_nibble(value >> 4);
    lcd_nibble(value);
    __delay_us(50);
}

void lcd_init(void)
{
    // Adapted from Wiktor's Week 7 lab for the parallel LCD on PORTB.
    ANSELB &= 0xC0u;
    LATB &= 0xC0u;
    TRISB &= 0xC0u;

    __delay_ms(50);

    lcd_nibble(0x03);
    __delay_ms(5);
    lcd_nibble(0x03);
    __delay_us(150);
    lcd_nibble(0x03);
    __delay_us(150);
    lcd_nibble(0x02);
    __delay_us(150);

    lcd_write(0x28, 0);    // Use four data lines and two display rows.
    lcd_write(0x0C, 0);    // Turn the display on and hide the cursor.
    lcd_write(0x06, 0);    // Move right after writing a character.
    lcd_write(0x01, 0);    // Clear the display once at startup.
    __delay_ms(2);
}

void lcd_set_temperature(unsigned int tenths)
{
    // Based on Week 7 integer formatting. A reading of 249 displays as " 24.9".
    // Leading spaces clear old digits when the reading gets shorter.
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

void lcd_refresh(void)
{
    // Check one position per tick. The other characters stay visible.
    if (display_row[next_column] != displayed_row[next_column]) {
        lcd_write(0x80u + next_column, 0);
        lcd_write(display_row[next_column], 1);
        displayed_row[next_column] = display_row[next_column];
    }

    next_column = (next_column + 1u) % 16u;
}