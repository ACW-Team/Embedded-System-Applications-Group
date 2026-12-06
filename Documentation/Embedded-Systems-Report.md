---
marp: true
theme: report-a4
paginate: true
style: |
  section {
    padding: 36px 44px 46px;
    display: block;
    background: white;
    color: #20232a;
    font: 21px/1.44 "Liberation Sans", Arial, sans-serif;
  }
  section h1 { font-size: 33px; margin: 0 0 20px; color: #192c45; }
  section h2 { font-size: 24px; line-height: 1.3; margin: 0 0 20px; color: #26394f; }
  section h3 { font-size: 21px; margin: 0 0 9px; font-weight: 500; }
  section p { margin: 0 0 15px; }
  section p:has(> img) { text-align: center; margin: 8px 0; line-height: 1; }
  section img { max-width: 100%; height: auto; }
  section p:has(> em:only-child) { text-align: center; font-size: 16px; }
  section::after { font-size: 15px; }
---
```
Module Number: 662085_A26_T1　  　 Student Numbers: 202323817 202421412　  　 Word Count: 666 
```

RH- Reece Herbert

WB- Wiktor Biesiadecki

# Measure the Temperature (LM35 Sensor, RH)

![w:505 Figure 1](figures/figure-1.png)

*Figure 1: Combined image of LM35 flowchart (located in Diagrams.md) for report use*

---

## Use the LM35 sensor connected to AN6/RE1 for analogue temperature measurement.

Figure 1 shows the timeline of task 1, Using week 5’s lab example to measure the LM35 output using the EasyPIC18F45K22’s 10-bit analogue-to- digital converter (ADC). As used in lab RE2/AN7 the assignment requires RE1/AN6. Using jumpers on board J25 routes the sensor output to RE1. Within the program “lm35-temperature.c” RE1 is configured as an input by using TRISEbits.TRSE1, with this enabled as am analogue function through ANSELbits.ANSE1, ADC channel 6 is selected using ADCON0bits.CHS.

The external oscillator runs at 8 MHz, the ADC clock of FOSC/16, giving an ADC clock period of 2µs. And Acquisition interval as 12 ADC clock periods, or µs, allowing the internal sampling capacitor to charge to the sensor voltage before conversion begins.

Within the program itself once startup tests and the “clean and build” has been successful, with each call to “lm35_init()”, the function “lm35_start_sample()” starts the ADC GO settings. Returning control data to the main loop. The hardware clears the GO setting when each conversion is complete, the program reads the result. This allows display refresh to continue while a measurement is in progress. The project’s GitHub repository records the implementation in the C source, the driver interface in Documentation/code-notes.md, and the measurement sequence in Documentation/Diagrams.md.

---

## Convert the ADC voltage to temperature in °C using correct calibration and scaling.

Once configured the ADC is used to supply voltage (VDD) and ground (VSS) as upper and lower references. After a conversion is complete the program combines ADRESH and ADRESL to obtain the right-aligned 10-bit result. With a nominal 5.0 V reference, the ADC has 1,024 quantization levels and each count represents approximately 4.88 mV. A nominal sensitivity of 10 mV/°C, so a sensor output of 1mV corresponds to 0.1 °C. Figure 2 shows the program store the temperature as an integer in tenths of a degree.

![w:630 Figure 2](figures/figure-2.png)

*Figure 2: Code extract from main.c*

Unsigned casts ensure that multiplication can represent the full range of ADC readings without overflow or unreadable data. Adding 512, half the divisor, rounds the result to the nearest millivolt during integer division. For example, an ADC count of 51 corresponds to approximately 249 mV. The program therefore stores 249 and displays 24.9 °C.

The reference voltage of the ADC count corresponds to approximately 0.49 °C. The decimal place makes the result easy to interpret, but the measurement resolution remains approximately half a degree per count. Calculation is on the assumption that VDD is ~5.0V, while a reference thermometer is still required to assess the accuracy of the assembled system.

---

## Continuously update the measured value on both the 4-digit seven-segment display and the LCD, without flicker or delay.

After each completed conversion, I pass the same celsius10 value to sevenseg_set_temperature() and lcd_set_temperature(). This ensures that both displays present the same sample and use the same rounding. The seven-segment driver separates the value into digits, places the decimal point after the unit’s digit, and stores the segment patterns for the next scan. During each refresh, it disables all four digit-select lines, writes the next pattern to LATD, and enables the corresponding digit through RA3–RA0. This sequence prevents an old segment pattern from briefly appearing on the next digit, an effect known as ghosting.

Each completed conversion I the same celsius10 value of sevenseg_set_temperature() and lcd_set_temperature(). Which ensures that both displays represent the data correctly, and display the same sample, with rounding.

The LCD (Liquid Crystal Display) was adapted directly from Week 7 with four-bit parallel interface, as demonstrated in Wiktors lcd. The driver writes the heading LM35 temperature once at startup. As measurements, update only a five-character field on the second row. So, when reading fall from 100.0 to 99.9, the leading section overwrites the obsolete digit in the 100ᵗʰ column. Updating a fixed-width field avoids clearing and redrawing the whole screen for every sample.

---

## Display refresh should be smooth and concurrent with other system functions.

During the setup and configuration of the Timer2 using week 8’s lab to schedule a refresh of the display, more importantly independent of temperature sampling. Making use of the 8MHz oscillator, Time2 receives a 2MHz instruction packet. The clock with using a 1:16 prescaler give a 8 µs timer count, and PR2 = 124 produces a flag after 125 counts. The resulting nominal tick interval is 1 ms.

Within the main loop, polls the Timer2 flag advances the seven-segment one digit per tick resulting in a complete scan taking 4ms, but giving a nominal refresh rate of 250Hz per digit. With LCS driver performing a maximum of one write per tick, with live updates from the temperature taking six, one to position the cursor and five to write the characters. The seven-segment scan continues throughout this update.

When the program requests a new ADC sample every 200 ticks of giving a nominal sample rate of 5Hz. To avoid the count from blocking, a 200ms delay is implemented, and leaves the main loop available for other system functions between measurements. Task 1 firmware builds the unused modules excluded, remaining bench tests compare the room temperature reading with the a reference thermometer. Which gradually warms the LM35 verifies both displays as well as tracking the rise and subsequent fall without visible flicker.

---

# Real-Time Clock (RTC, RH)

![w:1034 Figure 3](figures/figure-3.png)

*Figure 3: Combined image of RTC flowchart (located in Diagrams.md) for report use*

---

## Use an external RTC module such as the Click16 board to maintain accurate time.

In order to achieve acurate time keeping, the RTC module BU9873 RTC 16 click module as the main time source for the heating controller. With joint adaptaion for I²C communication sequence from the Week 9 lab in rtc-clock.c. PIC18F45K22 communicates using RC3 for clock signals and RC4 for data. the board’s 8 MHz crystal, rtc_bus_init() sets SSP1ADD to 19 to give a nominal I²C clock frequency of 100 kHz.

Before accepting a reading, read_control() checks the RTC’s oscillator-stop flag and hour format. If the clock reports that its oscillator has stopped, the driver returns rtc_unset so the home screen can prompt the user to set the time. In the uploaded version, SET_CLOCK_ONCE is set to 1, so each PIC startup attempts to write the lab time of 12:34:00. This was useful for checking communication. For the clock-retention test, this setting needs to be 0 so restarting the PIC preserves the time already held by the RTC.




## Implement a heating window (for example 06:30–08:00) during which heating can operate. The selected Day or Night target applies only while heating is allowed.



## Show the current time and date on the LCD. They must be updated from the RTC while the system runs.

## Show the set alarm time in the menu. Allow the user to set the RTC time and date and the Day/Night changeover times using the buttons.

## The RTC should keep time independently, without interrupting other tasks.

---

# EEPROM (Save Settings, RH)

![w:1034 Figure 4](figures/figure-4.png)

*Figure 4: Combined image of EEPROM flowchart (located in Diagrams.md) for report use*

---

## All user settings must be stored in EEPROM and reloaded on startup.

## Demonstrate that data persists after a full power cycle.

## Explain which EEPROM addresses hold each saved setting, such as Day/Night target temperatures, changeover times, heating window and alarm settings. The current time and date are kept by the RTC.

## EEPROM operations should occur without freezing other parts of the system (for example, using non-blocking read/write).

---

# Integration (RH, WB)

![w:405 Figure 5](figures/figure-5.png)

*Figure 5: Combined image of Intergration flowchart (located in Diagrams.md) for report use*

---

# Control the Heating (LED Indicator,WB)

## Use an LED to show when the heating output is ON or OFF. The LED is only an indicator; it does not heat the room.

## Use two adjustable target temperatures: Day (for example 24 °C) and Night (for example 18 °C). Use the RTC to select the active mode. Turn the LED ON below the active target and OFF at or above it, but only when heating is enabled and within the heating window.

## Both target temperatures and the times when Day and Night modes start must be adjustable in the menu. Show the active mode on the LCD or in the status menu.

## Heating logic must continue to operate while other functions (menu, alarm, display updates) are running.

---

# Menu and Buttons (User Interface,WB)

### The system must not rely on hard-coded values.

### Use the menu to change:

### Day target temperature and Night target temperature

### Current RTC time and date

### Day and Night changeover times

### Heating window start and end times

### Alarm time and tone

### Heating and alarm ON/OFF settings

### The menu must be accessible at any time without stopping other running processes.

### Buttons must be debounced in software, and logic should allow smooth navigation between menu items.

### Use timers or flags instead of blocking delays so the system remains responsive.

---

# Alarm and Buzzer (WB)

## The system must play a tone or melody at the programmed alarm time while maintaining other functions (temperature display, RTC update, LED control).

## Alarm must last at least 1–2 seconds using timer-based or interrupt-driven logic, not delay loops.

## Provide at least two selectable tones or melodies.

## Users must be able to enable, disable, or silence the alarm through the menu.

# Integration (RH, WB)

# Review (RH, WB)
