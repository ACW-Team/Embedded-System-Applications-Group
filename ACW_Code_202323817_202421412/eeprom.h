#ifndef EEPROM_H
#define EEPROM_H

void ee_write(unsigned char addr, unsigned char data);
unsigned char ee_read(unsigned char addr);

#endif
