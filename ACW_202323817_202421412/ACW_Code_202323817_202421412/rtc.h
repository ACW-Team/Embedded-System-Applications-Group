#ifndef RTC_H
#define RTC_H

void rtc_init(void);
void rtc_read(unsigned char *hour, unsigned char *min, unsigned char *sec,
              unsigned char *day, unsigned char *month, unsigned char *year);
void rtc_set(unsigned char hour, unsigned char min,
             unsigned char day, unsigned char month, unsigned char year);
unsigned char rtc_peak_hours(unsigned int now, unsigned int start, unsigned int end);

#endif
