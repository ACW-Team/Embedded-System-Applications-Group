# EasyPIC18F45K22 Heating System

This project is a temperature-controlled heating prototype for the ``````PIC18F45K22``````. It reads an ```LM35 Sensor```, uses an RTC to apply day and night targets, shows information on an LCD and four-digit display, and uses a buzzer and LED for feedback. The four menu buttons change schedules, temperature targets, the RTC and alarm settings, while ```EEPROM``` keeps the configuration after power is removed.

The final programme is in [`main_Wiktor/`](main_Wiktor/), with [`main.c`](main_Wiktor/main_test.c) as the entry point. The files in [`Code/`](Code/) are from an earlier MPLAB project and are retained as reference material.

## 1. Hardware setup

The work is built around the EasyPIC for ```PIC18F45K22```, an ```8MHz``` crystal and the onboard CODEGRIP programmer. Before fitting modules or changing jumpers, disconnect the board from power.

| Hardware | Connection |
| --- | --- |
| ```LM35``` | The supplied main source reads from ```RE2/AN7```. The assignment specifies RE1/AN6. Check jumper J25 before powering the board. |
| RTC-16 Click (BU9873) and I²C ```EEPROM``` | Connect through ```RC3/SCL``` and ```RC4/SDA```. Enable the board I²C connections and make sure both devices are fitted. |
| Four-digit seven-segment display | Enable ```DIS0-DIS3```. ```RA0-RA3``` select each digit and PORTD drives the segments. |
| 16x2 parallel LCD | Use ```RB0-RB3``` for ```D4-D7```, ```RB4``` for register select and RB5 for enable. Adjust the contrast as needed. |
| Four buttons | Pressed level is GND. The buttons use ```RA4, RA5, RC6 and RC7``` with pull-ups. Disconnect UART routing from RC6 and RC7``` if it interferes with input. |
| Heating LED and buzzer | Enable the PORTC LEDs for ```RC0```. Route the piezo buzzer to ```RC2```. |

## 2. Building the final programme

I developed this version with MPLAB X IDE 6.35 and XC8 4.00. The final source files are in `main_Wiktor/`; MPLAB X can add them to a new standalone project.

1. Create a standalone project for the ```PIC18F45K22```.
2. Select the XC8 compiler.
3. Create the project outside the existing `Code/` directory.
4. Add all seven C files listed below from `main_Wiktor/` under Source Files.
5. Keep each header with its matching source file.
6. Set the new project as the main project and confirm that `main_test.c` is the only source that defines `main()`.
7. Run Clean and Build Main Project.
8. Find the generated HEX file in `dist/default/production/` inside the new project.

| Function | Source | Header |
| --- | --- | --- |
| Main loop, buttons, menu and heating | [`main_test.c`](main_Wiktor/main_test.c) | - |
| Temperature | [`LM35-temperature.c`](main_Wiktor/```LM35```-temperature.c) | [`LM35-temperature.h`](main_Wiktor/```LM35```-temperature.h) |
| Seven-segment display | [`seven_segment.c`](main_Wiktor/seven_segment.c) | [`seven_segment.h`](main_Wiktor/seven_segment.h) |
| LCD | [`lcd.c`](main_Wiktor/lcd.c) | [`lcd.h`](main_Wiktor/lcd.h) |
| Clock and schedules | [`rtc.c`](main_Wiktor/rtc.c) | [`rtc.h`](main_Wiktor/rtc.h) |
| Saved settings | [`EEPROM.c`](main_Wiktor/EEPROM.c) | [`EEPROM.h`](main_Wiktor/```EEPROM```.h) |
| Alarm | [`buzzer.c`](main_Wiktor/buzzer.c) | [`buzzer.h`](main_Wiktor/buzzer.h) |

## 3. Programming and testing

1. Connect the board through the CODEGRIP USB-C port.
2. Open CODEGRIP Suite and confirm that the target is a ```PIC18F45K22```.
3. Load the production HEX file, programme the target and verify the upload.
4. Release the device from reset.
5. Check that the LCD shows the time and date.
6. The four-digit display should settle on the temperature after the first sensor reading.

Press ```RA4``` once to compare the LCD temperature with the seven-segment reading. Press it again to see the active mode and heating LED state.

On first use, set the clock and calendar using menu pages 14-18. Changes are written as soon as they are entered. If the programme stalls during startup, check the RTC and ``````EEPROM`````` connections first. The current drivers wait for I²C flags but do not use timeouts.

| Button | Action |
| --- | --- |
| RA4 | Next page |
| RA5 | Previous page |
| RC6 | Increase, enable or select Tone 2 |
| RC7 | Decrease, disable or select Tone 1 |

Menu navigation wraps between pages 0 and 22. While the alarm is playing, the first button press silences the buzzer. Release the button, then press it again to navigate or edit.

| Pages | Setting |
| --- | --- |
| 0-2 | Time, date, temperature, target, mode and LED status |
| 3-4 | Day and night targets, adjustable between 5 and 35 °C |
| 5-8 | Day and night start times |
| 9-12 | Heating window start and end times |
| 13 | Heating enabled or disabled |
| 14-18 | RTC hour, minute, day, month and year |
| 19-22 | Alarm hour, minute, tone and enable switch |

