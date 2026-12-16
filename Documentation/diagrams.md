# Reece 
## 1. Tempreature Measurement (LM35 Sensor)
### Requirments:
1. Read LM35 Temperature sensor to AN6/RE1
2. Convert ADC reading int Degrees Celsius
3. Privide Temperature to LCD
4. Continuously monitor temperature without blocking other system functions.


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


```
As the EasyPic PIC18F45K22 usese internal ADC analouge values produced, 
approximately 10 mV per degree.
If ADC conversion is not complete the program will check during iteration.
```

## 3. Real Time Clock (LED Indicator)
### Requirments:
1. Communicate with an external RTC module, such as the Click16 board.
2. Read the current time and date.
3. Allow the user to adjust the RTC time and date.
4. Support adjustable Day/Night changeover times.
5. Support adjustable heating-window start and end times.
6. Supply accurate time information to the heating-control and alarm systems.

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

```
As the RTC module act indepenantly from the PIC18F45K22 maintains the current time and date.
As the microcontroller communicates with it using I²C as seen by the table:
```
| Setting | Example Value |
|---|---|
| Day Mode Start | 07:00 |
| Night Mode Start | 21:00 |
| Heating Window Start | 06:30 |
| Heating Window End | 08:00 |

```
At 07:30, Day mode would be active, and the system would be inside the heating window.

At 22:00, Night mode would be active, but the heating window would be inactive.

RTC communication and menu adjustments must not prevent temperature readings,
LED updates or alarm operation. The final implementation should use short,
scheduled operations or a non-blocking communication state machine where necessary.
```

## 5 EEPROM (Save Settings)

### Requirments:
1. Store user-configurable settings in EEPROM.
2. Restore the saved settings when the system starts.
3. Preserve settings after a power cycle.
4. Define which EEPROM addresses store individual settings.
5. Avoid unnecessary writes and blocking operations.
6. Keep the current time and date in the external RTC rather than duplicating them in EEPROM.

```mermaid
flowchart TD
    A([System Startup]) --> B[Initialise EEPROM Configuration]

    B --> C[Read Configuration from EEPROM]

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

    O --> P{EEPROM Write Ready?}

    P -- No --> K

    P -- Yes --> Q[Write Next Configuration Byte]

    Q --> R{Write Operation Complete?}

    R -- No --> K

    R -- Yes --> S{More Configuration Bytes Pending?}

    S -- Yes --> T[Advance EEPROM Write Position]
    T --> K

    S -- No --> U[Mark Configuration Save Complete]

    U --> V[Clear Configuration Changed Flag]

    V --> K
```

``` 
EEPROM stores the settings and users configurations through the menu,
unlike RAM EEPROM retains the contents and data after the microcontrikker loses power.

Upon startup the loaded program reads the stored configuration and checks against valid records.

If it is invalid or has not been saved/set the program loads default values. 

When the user updates the congiguration becomes valid, with the updated values
saved to EEPROM.

EEPROM writes should be performed only when necessary and should not introduce long blocking delays. The firmware can track pending writes and check their completion during successive main-loop iterations.
```

## Intergration
```mermaid
flowchart TD
    A([System Startup]) --> B[Initialise Hardware and Libraries]

    B --> C[Load Configuration from EEPROM]

    C --> D[Start Main Program Loop]

    D --> E[Update LM35 Temperature Reading]

    E --> F[Update RTC Time and Date]

    F --> G[Evaluate Heating Control]

    G --> H[Process Menu and Button Inputs]

    H --> I[Update LCD and Seven-Segment Data]

    I --> J[Process Alarm and Buzzer]

    J --> K[Process Pending EEPROM Writes]

    K --> D
```
# Wiktor
## 2. Heating Control (LED Indicator)
### Requirements:
1. Use the latest measured temperature and RTC time.
2. Convert the current RTC time into minutes since midnight.
3. Enable heating only when heating is enabled and the current time is inside the heating window.
4. Use the day target during Day mode and the night target during Night mode.
5. Turn the heating LED on only when the temperature is below the active target.
6. Update the heating status and mode information for the display.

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

The heating controller is evaluated repeatedly by the main program loop. It compares the latest temperature against the active day or night target and only operates inside the configured heating window. The LED therefore provides a real-time indication of whether heating is on or off.

## 4. Menu and Buttons (User Interface)
### Requirements:
1. Initialise the menu at the Home page and poll all menu buttons.
2. Detect button press edges so that each press produces one action.
3. Use RA4 and RA5 to move forward or backward through the 23 menu pages.
4. Use RC6 and RC7 to increase or decrease the selected setting.
5. Apply RTC, alarm-tone and EEPROM-related actions for the appropriate menu page.
6. Redraw the LCD or save settings after the selected action is completed.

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
    N -- No --> Q{Setting stored in EEPROM?}
    P --> Q
    Q -- Yes --> R[Save adjusted setting to EEPROM]
    Q -- No --> O
    R --> O
    I --> O
    O --> C
```

The menu interface provides navigation and adjustment controls through four active-low buttons. It detects press edges, applies the requested change to the selected setting, and sends the new value to the RTC or EEPROM when required. The LCD is redrawn after navigation or adjustment so that the displayed information remains current.

## 6. Alarm and Buzzer
### Requirements:
1. Initialise the buzzer and alarm settings without blocking the main program.
2. Use a timer or scheduled update to service tones and gaps.
3. Read the current RTC hour and minute at the alarm update interval.
4. Start the selected alarm tone only when the alarm is enabled and the time matches.
5. Prevent the alarm from firing repeatedly at the same alarm time.
6. Allow a button press to silence the buzzer immediately.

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

The buzzer operates through short, timed updates rather than long blocking delays. The alarm is checked against the RTC and, when due, starts the selected tone sequence unless it has already fired for that time. Pressing a menu button silences the active buzzer and returns control to the main loop.

## Integration
### Requirements:
1. Initialise all hardware modules and load valid settings from EEPROM during startup.
2. Use default values and save initial settings when no valid configuration exists.
3. Refresh temperature, RTC, heating, alarm and display data from the main loop.
4. Poll menu buttons and apply setting changes using the RTC or EEPROM.
5. Service the buzzer and update the seven-segment display periodically.
6. Ensure each subsystem is serviced independently without a blocking operation.

```mermaid
flowchart TD
    A([System Startup]) --> B[Initialise temperature, display, RTC, buttons and buzzer]
    B --> C{Valid EEPROM settings saved?}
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
    O -- Yes --> P[Write changed setting to EEPROM or RTC]
    O -- No --> Q[Update LCD when required]
    P --> Q
    Q --> G
```

The integration design combines each subsystem into one cooperative main loop. Configuration is restored or initialised at startup, periodic updates refresh the system state, and button actions update settings and the relevant display. The repeated loop allows temperature, RTC, heating, menu and buzzer operations to work together without preventing each other from running.
