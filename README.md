# EasyPIC18F45K22 Heating System

This project is a temperature-controlled heating prototype for the ``````PIC18F45K22``````. It reads an ```LM35 Sensor```, uses an RTC to apply day and night targets, shows information on an LCD and four-digit display, and uses a buzzer and LED for feedback. The four menu buttons change schedules, temperature targets, the RTC and alarm settings, while ```EEPROM``` keeps the configuration after power is removed.

The final programme is in [`ACW_Wiktor/`](ACW_Wiktor/), with [`acw_test.c`](ACW_Wiktor/acw_test.c) as the entry point. The files in [`Code/`](Code/) are from an earlier MPLAB project and are retained as reference material.

## 1. Hardware setup

The work is built around the EasyPIC for ```PIC18F45K22```, an ```8MHz``` crystal and the onboard CODEGRIP programmer. Before fitting modules or changing jumpers, disconnect the board from power.

| Hardware | Connection |
| --- | --- |
| ```LM35``` | The supplied ACW source reads from ```RE2/AN7```. The assignment specifies RE1/AN6. Check jumper J25 before powering the board. |
| RTC-16 Click (BU9873) and I²C ```EEPROM``` | Connect through ```RC3/SCL``` and ```RC4/SDA```. Enable the board I²C connections and make sure both devices are fitted. |
| Four-digit seven-segment display | Enable ```DIS0-DIS3```. ```RA0-RA3``` select each digit and PORTD drives the segments. |
| 16x2 parallel LCD | Use ```RB0-RB3``` for ```D4-D7```, ```RB4``` for register select and RB5 for enable. Adjust the contrast as needed. |
| Four buttons | Pressed level is GND. The buttons use ```RA4, RA5, RC6 and RC7``` with pull-ups. Disconnect UART routing from RC6 and RC7``` if it interferes with input. |
| Heating LED and buzzer | Enable the PORTC LEDs for ```RC0```. Route the piezo buzzer to ```RC2```. |

## 2. Building the final programme

I developed this version with MPLAB X IDE 6.35 and XC8 4.00. The final source files are in `ACW_Wiktor/`; MPLAB X can add them to a new standalone project.

1. Create a standalone project for the ```PIC18F45K22```.
2. Select the XC8 compiler.
3. Create the project outside the existing `Code/` directory.
4. Add all seven C files listed below from `ACW_Wiktor/` under **Source Files**.
5. Keep each header with its matching source file.
6. Set the new project as the main project and confirm that `acw_test.c` is the only source that defines `main()`.
7. Run Clean and Build Main Project.
8. Find the generated HEX file in `dist/default/production/` inside the new project.

| Function | Source | Header |
| --- | --- | --- |
| Main loop, buttons, menu and heating | [`acw_test.c`](ACW_Wiktor/acw_test.c) | - |
| Temperature | [````LM35```-temperature.c`](ACW_Wiktor/```LM35```-temperature.c) | [````LM35```-temperature.h`](ACW_Wiktor/```LM35```-temperature.h) |
| Seven-segment display | [`seven_segment.c`](ACW_Wiktor/seven_segment.c) | [`seven_segment.h`](ACW_Wiktor/seven_segment.h) |
| LCD | [`lcd.c`](ACW_Wiktor/lcd.c) | [`lcd.h`](ACW_Wiktor/lcd.h) |
| Clock and schedules | [`rtc.c`](ACW_Wiktor/rtc.c) | [`rtc.h`](ACW_Wiktor/rtc.h) |
| Saved settings | [`EEPROM.c`](ACW_Wiktor/EEPROM.c) | [`EEPROM.h](ACW_Wiktor/```EEPROM```.h) |
| Alarm | [`buzzer.c`](ACW_Wiktor/buzzer.c) | [`buzzer.h`](ACW_Wiktor/buzzer.h) |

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

## Reece: temperature measurement

The ```LM35``` task reads analogue samples from AN6/RE1, converts them to degrees Celsius and makes the result available to the display and heating controller.

### Requirements

1. Read the ``````LM35``` Sensor``` on ```AN6/RE1```.
2. Convert the ADC reading to degrees Celsius.
3. Send the temperature to the LCD.
4. Sample the temperature continuously without blocking the rest of the system.

```mermaid
flowchart TD
    A([Start]) --> B[Initialise ADC Module]
    B --> C[Configure RE1 / AN6 as Analogue Input]
    C --> D[Configure ADC Reference Voltage and Conversion Clock]
    D --> E[Begin Main Program Loop]

    E --> F{Temperature Reading Due?}

    F -- No --> G([Return to Main Loop])

    F -- Yes --> H[Select ADC Channel AN6]

    H --> I[Start ADC Conversion]

    I --> J{ADC Conversion Complete?}

    J -- No --> G

    J -- Yes --> K[Read 10-bit ADC Result]

    K --> L[Convert ADC Result to Voltage]

    L --> M[Convert Voltage to Temperature in Celsius]

    M --> N[Update Shared Temperature Value]

    N --> O[Update LCD Temperature Data]

    O --> P[Update Seven-Segment Display Buffer]

    P --> Q[Provide Temperature to Heating Control]

    Q --> G
```

The EasyPIC's ADC produces a reading proportional to voltage. With the ```LM35```, the conversion uses its approximate output of 10 mV per degree Celsius. I kept the ADC check inside the main-loop process so conversion waits do not stop the RTC, menu or alarm code.

## Reece: real-time clock

The RTC keeps the current time and date independently of the PIC. The firmware communicates with it through I²C, reads scheduled updates and supplies the time to the heating and alarm sections.

### Requirements

1. Communicate with an external RTC module, such as the RTC-16 Click board.
2. Read the current time and date.
3. Let the user adjust the RTC from the menu.
4. Support adjustable day/night changeover times.
5. Support adjustable heating-window start and end times.
6. Use the RTC time for heating control and alarm checks.

```mermaid
flowchart TD
    A([Start]) --> B[Initialise I2C Communication]

    B --> C[Initialise External RTC Module]

    C --> D{RTC Communication Successful?}

    D -- No --> E[Set RTC Error Flag]
    E --> F([Return to Main Loop])

    D -- Yes --> G[Begin RTC Update Loop]

    G --> H{RTC Update Due?}

    H -- No --> F

    H -- Yes --> I[Read RTC Time and Date]

    I --> J{RTC Data Valid?}

    J -- No --> E

    J -- Yes --> K[Update Current Time and Date]

    K --> L{RTC Adjustment Requested?}

    L -- Yes --> M[Receive New Time and Date from Menu]
    M --> N[Validate New Values]

    N --> O{Values Valid?}

    O -- No --> P[Report Invalid Settings]
    P --> Q[Read Day and Night Changeover Settings]

    O -- Yes --> R[Write New Time and Date to RTC]
    R --> Q

    L -- No --> Q

    Q --> S{Current Time Within Day Period?}

    S -- Yes --> T[Set Active Mode to Day]

    S -- No --> U[Set Active Mode to Night]

    T --> V[Read Heating Window Settings]
    U --> V

    V --> W{Current Time Inside Heating Window?}

    W -- Yes --> X[Set Heating Window Active Flag]
    W -- No --> Y[Clear Heating Window Active Flag]

    X --> Z[Update Shared RTC and Mode Data]
    Y --> Z

    Z --> AA[Supply Time to Heating and Alarm Systems]

    AA --> AB[Update LCD Time and Date Data]

    AB --> F
```

| Setting | Example |
| --- | --- |
| Day mode starts | 07:00 |
| Night mode starts | 21:00 |
| Heating window starts | 06:30 |
| Heating window ends | 08:00 |

With these examples, 07:30 is in Day mode and inside the heating window, while 22:00 is in Night mode and outside the heating window. RTC communication and menu adjustments should not prevent temperature updates, LED changes or alarm operation. The drivers can be kept cooperative by using short scheduled operations or a non-blocking I²C state machine.

## Reece: ```EEPROM```

```EEPROM``` is used for the settings that should survive a power cycle. Unlike the PIC's RAM, it retains the configuration while the RTC continues to manage the time and date.

### Requirements

1. Store user-configurable settings in ```EEPROM```.
2. Restore the saved settings at startup.
3. Preserve settings after a power cycle.
4. Assign stable ```EEPROM``` addresses to individual settings.
5. Avoid unnecessary writes and blocking operations.
6. Keep the current time and date in the external RTC.

```mermaid
flowchart TD
    A([System Startup]) --> B[Initialise ```EEPROM``` Configuration]

    B --> C[Read Configuration from ```EEPROM```]

    C --> D{Saved Configuration Valid?}

    D -- No --> E[Load Default Configuration]

    E --> F[Mark Default Configuration for Saving]

    D -- Yes --> G[Restore Saved Configuration]

    F --> H[Apply Configuration to System]
    G --> H

    H --> I[Enter Main Program Loop]

    I --> J{User Settings Modified?}

    J -- No --> K([Return to Main Loop])

    J -- Yes --> L[Validate New Configuration]

    L --> M{Configuration Valid?}

    M -- No --> N[Reject Invalid Settings]
    N --> K

    M -- Yes --> O[Mark Configuration as Changed]

    O --> P{```EEPROM``` Write Ready?}

    P -- No --> K

    P -- Yes --> Q[Write Next Configuration Byte]

    Q --> R{Write Operation Complete?}

    R -- No --> K

    R -- Yes --> S{More Configuration Bytes Pending?}

    S -- Yes --> T[Advance ```EEPROM``` Write Position]
    T --> K

    S -- No --> U[Mark Configuration Save Complete]

    U --> V[Clear Configuration Changed Flag]

    V --> K
```

At startup, the programme reads the saved configuration and checks whether it is valid. If no valid configuration has been saved, it loads defaults and marks them for saving. When a menu change is accepted, that value is sent to ```EEPROM```.

```EEPROM``` writes are only made after a change and can be tracked across main-loop iterations. This avoids a long blocking delay while the ```EEPROM``` completes each write.

```mermaid
flowchart TD
    A([System Startup]) --> B[Initialise Hardware and Libraries]

    B --> C[Load Configuration from ```EEPROM```]

    C --> D[Start Main Program Loop]

    D --> E[Update ```LM35``` Temperature Reading]

    E --> F[Update RTC Time and Date]

    F --> G[Evaluate Heating Control]

    G --> H[Process Menu and Button Inputs]

    H --> I[Update LCD and Seven-Segment Data]

    I --> J[Process Alarm and Buzzer]

    J --> K[Process Pending ```EEPROM``` Writes]

    K --> D
```

## Wiktor: heating control

The heating controller combines the latest temperature reading with the current RTC time. It only turns the heating indicator on when heating is enabled, the time is inside the configured window and the temperature is below the active target.

### Requirements

1. Use the latest measured temperature and RTC time.
2. Convert RTC time to minutes since midnight.
3. Enable heating only when the system is enabled and inside the heating window.
4. Use the day target during Day mode and the night target during Night mode.
5. Turn the heating LED on only below the active target.
6. Update the mode and heating status for the display.

```mermaid
flowchart TD
    A([Start]) --> B[Initialise LED output OFF]
    B --> C[Read latest temperature and RTC time]
    C --> D[Convert RTC time to minutes since midnight]
    D --> E{Heating enabled?}
    E -- No --> K[Turn LED OFF]
    E -- Yes --> F{Inside heating window?}
    F -- No --> K
    F -- Yes --> G{Day mode active?}
    G -- Yes --> H[Select Day target temperature]
    G -- No --> I[Select Night target temperature]
    H --> J{Temperature below active target?}
    I --> J
    J -- Yes --> L[Turn LED ON]
    J -- No --> K
    L --> M[Update mode and heating status display]
    K --> M
    M --> N([Wait for next control update])
    N --> C
```

The main loop repeatedly checks the temperature against the active target. The heating LED is therefore a real-time indication of the controller's output, not the temperature trend by itself.

## Wiktor: menu and buttons

The menu provides four-button control of the system. Edge detection ensures that a single press performs one action, rather than being repeated continuously while the button remains held.

### Requirements

1. Start the menu at the home page and poll all buttons.
2. Detect button press edges.
3. Use RA4 and RA5 to move through the 23 menu pages.
4. Use RC6 and RC7 to increase or decrease values.
5. Send RTC, alarm and ```EEPROM``` changes to the appropriate module.
6. Redraw the LCD or save settings after a change.

```mermaid
flowchart TD
    A([Start]) --> B[Initialise menu at Home and read button states]
    B --> C[Poll active-low buttons and detect a press edge]
    C --> D{Any button pressed?}
    D -- No --> C
    D -- Yes --> E{Buzzer playing?}
    E -- Yes --> F[Stop buzzer]
    E -- No --> G{RA4 or RA5 navigation pressed?}
    F --> G
    G -- Yes --> H[RA4: next page; RA5: previous page]
    H --> I[Wrap selection across the 23 menu pages]
    G -- No --> J{RC6 or RC7 adjustment pressed?}
    J -- No --> O[Redraw current LCD page]
    J -- Yes --> K[Increase or decrease selected setting]
    K --> L{RTC time or date page?}
    L -- Yes --> M[Write adjusted time or date to RTC]
    L -- No --> N{Alarm tone page?}
    M --> O
    N -- Yes --> P[Play selected tone as a preview]
    N -- No --> Q{Setting stored in ```EEPROM```?}
    P --> Q
    Q -- Yes --> R[Save adjusted setting to ```EEPROM```]
    Q -- No --> O
    R --> O
    I --> O
    O --> C
```

After navigation or adjustment, the relevant page is redrawn so the display stays in sync with the current setting.

## Wiktor: alarm and buzzer

The alarm uses scheduled updates rather than blocking `delay()` calls. This leaves enough processing time for temperature readings, menu input and display updates while the tone is playing.

### Requirements

1. Initialise the buzzer and alarm without blocking the main loop.
2. Use a timer or scheduled update to service tones and gaps.
3. Read the RTC hour and minute at the alarm interval.
4. Start the selected tone only when enabled and at the correct time.
5. Prevent repeated alarms at the same alarm time.
6. Let a button press silence the buzzer immediately.

```mermaid
flowchart TD
    A([Start]) --> B[Initialise buzzer and alarm settings]
    B --> C[Main loop: service buzzer_update]
    C --> D{Next tone or gap due?}
    D -- Yes --> E[Advance tone sequence using timer]
    E --> F{Tone sequence complete?}
    F -- Yes --> G[Stop buzzer]
    F -- No --> H[Continue selected tone]
    D -- No --> I{RTC update due?}
    G --> I
    H --> I
    I -- No --> J{Buzzer playing and button pressed?}
    I -- Yes --> K[Read current RTC hour and minute]
    K --> L{Alarm enabled and time matches?}
    L -- No --> M[Clear alarm-fired flag]
    L -- Yes --> N{Already fired at this alarm time?}
    N -- Yes --> J
    N -- No --> O[Set alarm-fired flag]
    O --> P[Start selected tone]
    P --> J
    M --> J
    J -- Yes --> Q[Silence buzzer]
    J -- No --> C
    Q --> C
```

The buzzer is serviced in short timed steps. Once due, the alarm starts the selected tone sequence unless it has already fired for that minute. Pressing a menu button silences the active tone and returns the button event to normal menu handling.

## Integration

The final system is one cooperative main loop. Each task runs independently enough that a slow device or one feature's update should not hold up the rest of the programme.

### Requirements

1. Initialise all hardware modules and load valid ```EEPROM``` settings during startup.
2. Use defaults and save them when no valid configuration exists.
3. Refresh temperature, RTC, heating, alarm and display data from the main loop.
4. Poll menu buttons and apply changes through the RTC or ```EEPROM```.
5. Service the buzzer and update the seven-segment display periodically.
6. Keep each subsystem independent of blocking operations.

```mermaid
flowchart TD
    A([System Startup]) --> B[Initialise temperature, display, RTC, buttons and buzzer]
    B --> C{Valid ```EEPROM``` settings saved?}
    C -- Yes --> D[Load targets, schedules, heating and alarm settings]
    C -- No --> E[Use defaults and save initial settings]
    D --> F[Initialise LCD and LED output]
    E --> F
    F --> G[Enter Main Program Loop]
    G --> H[Refresh seven-segment display and service buzzer timer]
    H --> I{Temperature and RTC update due?}
    I -- Yes --> J[Read temperature and RTC time]
    J --> K[Select mode and target; check heating window]
    K --> L[Update heating LED]
    L --> M[Check alarm time and start tone if enabled]
    I -- No --> N[Poll menu buttons]
    M --> N
    N --> O{Setting changed?}
    O -- Yes --> P[Write to ```EEPROM``` or RTC]
    O -- No --> Q[Update LCD when needed]
    P --> Q
    Q --> G
```
