#ifndef BUZZER_H
#define BUZZER_H

void buzzer_init(void);
void buzzer_start(unsigned char tune);
void buzzer_stop(void);
void buzzer_update(void);
unsigned char buzzer_playing(void);

#endif
