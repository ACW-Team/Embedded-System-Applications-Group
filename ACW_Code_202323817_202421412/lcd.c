/*
 * File:   lcd.c
 * Author: 912805
 *
 * Created on 13 November 2026, 12:10
 */

#include <xc.h> 
#define _XTAL_FREQ 8000000UL 
#include "lcd.h" 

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