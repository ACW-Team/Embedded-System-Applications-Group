#ifndef LCD_DISPLAY_H
#define LCD_DISPLAY_H

void lcd_init(void);
void lcd_set_temperature(unsigned int tenths);
void lcd_set_time(const char clock_text[8]);
void lcd_set_date(unsigned char day, unsigned char month, unsigned char year);
void lcd_refresh(void);

void lcd_set_schedule(unsigned char day_mode, unsigned char heating_allowed, unsigned char clock_valid);
#endif