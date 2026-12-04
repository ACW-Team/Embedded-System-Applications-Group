#ifndef LCD_DISPLAY_H
#define LCD_DISPLAY_H

// WB
void lcd_strobe(void); 
void lcd_nibble(unsigned char n); 
void lcd_send(unsigned char value, unsigned char rs);
void lcd_init(void);
void lcd_puts(const char *s);
void lcd_uint(unsigned int v, unsigned char width);
void lcd_goto(unsigned char row, unsigned char col);
void lcd_tenths(unsigned int t);

// RH
void lcd_redraw_home(void);
void lcd_set_temperature(unsigned int tenths);
void lcd_set_time(const char clock_text[8]);
void lcd_set_date(unsigned char day, unsigned char month, unsigned char year);
void lcd_set_schedule(unsigned char day_mode, unsigned char heating_allowed, unsigned char clock_valid);
void lcd_refresh(void);
void lcd_startup_result(const char *clock_status, unsigned char adc_seen, unsigned char ssd_init);

#endif
