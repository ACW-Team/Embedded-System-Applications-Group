#ifndef RTC_CLOCK_H
#define RTC_CLOCK_H

typedef enum {rtc_pending, rtc_ready, rtc_error, rtc_unset} rtc_results;

unsigned char rtc_peak_hours(unsigned int now, unsigned int start, unsigned int end);


typedef struct {
    unsigned char hours;
    unsigned char minutes;
    unsigned char seconds;
    unsigned char day;
    unsigned char month;
    unsigned char year;
} rtc_time;

void rtc_clock_init(void);
rtc_results rtc_clock_tick(rtc_time *time);

#endif