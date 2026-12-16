# Detailed Design Document — Automotive Air Conditioning Control Panel

| **Author** | Ali Mosallam - Mohamed Ayman - Yehia Rady |
|:--|:--|
| **Status** | Final Submission |
| **Version** | 1.0 |
| **Date** | 15/12/26 |

## 1. Introduction

A control unit for automotive air-con has been created. An LM35 temperature sensor is employed to measure temperatures and these can then be used along with a key pad to enter a desired temperature value which is stored within the micro-controllers non-volatile memory (EEPROM). Both measured and desired temperatures together with time details (from an RTC), are shown on a 16×2 I²C based LCD display. An L298N is used to control a brush type DC motor – demonstrating how the fan responds to various control options.

The prototype control unit is based around an Arduino UNO (which incorporates an ATmega328P micro-controller) and is programmed using the associated Arduino IDE.

### 1.1 Purpose

A target temperature can be defined by an operator and stored within the ATmega328P microcontroller’s built-in EEPROM memory. Both the required and measured temperatures together with clock information provided by an I²C Real Time Clock (RTC) can then be displayed by the operator. If the measured temperature goes above (or below) the target temperature, the fan will automatically turn on.

### 1.2 Scope

The design covers:

- LM35 Temperature sensor.
- Enter and save target temperature value(s) – using both a membrane keyboard and the internal (on board) EEPROM facility within the ATmega328P.
- Access real-time clock (RTC) via external RTC device – using the common I²C interface.
- Display temperature, target temperature, time and motor state information on a 16×2 I²C LCD screen.
- Control (both forward and reverse) and switch-off a brushed DC motor – using an L298N H bridge.
- Break program into functions.

Currently, radio links are not incorporated into this prototype. Instead of adding an extra external I²C based EEPROM device, the existing 1Kb internal (non-volatile) EEPROM on the ATmega328P (on-board on the Arduino UNO) has been utilised. Likewise, only a 4×3 membrane keyboard is used – rather than using all four columns of keys on the membrane keyboard.

## 2. Architectural Overview

The application coordinates the sensor, keypad, display, and motor driver. It reads the LM35, accepts a setpoint from the keypad, compares the measured temperature with the setpoint, and updates the LCD and motor outputs.

```plantuml
@startuml
rectangle "Automotive AC Control Panel" {
  rectangle "Main Application\n(Arduino sketch)" as APP
  rectangle "Arduino UNO\n(ATmega328P)" {
    rectangle "ADC Input" as ADC
    rectangle "Keypad Input" as KEY
    rectangle "I2C Interface (LCD & RTC)" as I2C
    rectangle "Built-in EEPROM\n(1 KB On-Chip)" as EEPROM
    rectangle "Motor Direction Outputs" as MOTOR
  }
  rectangle "Hardware" {
    rectangle "LM35 Temperature Sensor" as SENSOR
    rectangle "4x3 Keypad" as KEYPAD
    rectangle "16x2 I2C LCD" as LCD
    rectangle "I2C RTC Module" as RTC
    rectangle "L298N Driver" as DRIVER
    rectangle "Brushed DC Fan Motor" as FAN
  }
  APP --> ADC
  APP --> KEY
  APP --> EEPROM
  APP --> I2C
  APP --> MOTOR
  SENSOR --> ADC
  KEYPAD --> KEY
  I2C --> LCD
  I2C <--> RTC
  MOTOR --> DRIVER
  DRIVER --> FAN
}
@enduml
```

### 2.1 Hardware connections

| Component | Signal / pin | Arduino / connection |
|---|---|---|
| LM35 | VCC | +5 V |
| LM35 | OUT | A0 |
| LM35 | GND | GND |
| Keypad row 1 (line 1) | R1 | D7 |
| Keypad row 2 (line 2) | R2 | A1 |
| Keypad row 3 (line 3) | R3 | A2 |
| Keypad row 4 (line 4) | R4 | A3 |
| Keypad column 1 (line 5) | C1 | D4 |
| Keypad column 2 (line 6) | C2 | D5 |
| Keypad column 3 (line 7) | C3 | D6 |
| Keypad column 4 (line 8) | C4 | Disconnected |
| LCD I²C | SDA | A4 | (shared I²C bus) |
| LCD I²C | SCL | A5 | (shared I²C bus) |
| LCD I²C | VCC / GND | +5 V / GND |
| RTC Module (DS1307/DS3231) | SDA | A4 (shared I²C bus) |
| RTC Module (DS1307/DS3231) | SCL | A5 (shared I²C bus) |
| RTC Module (DS1307/DS3231) | VCC / GND | +5 V / GND |
| Built-in EEPROM | Internal ATmega328P memory | On-chip (no external wiring required) |
| L298N | IN1 | D10 |
| L298N | IN2 | D11 |
| L298N | ENA | Enable jumper installed |
| L298N | OUT1 / OUT2 | Brushed DC motor terminals |
| L298N | Motor supply input | External motor supply positive |
| L298N | GND | Common ground |

Arduino, L298N and external power supply negative terminals should be joined. Motors are supplied from an external power source (not from the Arudino 5V). The ENA link remains fitted – allowing motors to operate at the enabled output of the motor driver. PWM is not used for controlling motor speeds within the current prototype. Both the I²C LCD and RTC utilise the A4 (SDA) and A5 (SCL) lines to communicate via I²C but with different I²C slave addresses.

### 2.2 Assumptions and constraints

- Controller
Arduino UNO (based on ATmega328P running at 16MHz).

- LM35
Analog input A0.
10mV/°C.

- ADC
AVCC reference is used (default for Arduino). Code defines a user configurable ‘nominal’ reference voltage of 5.00V.

- LCD
16 character by 2 line display. An I²C interface module (backpack) is used. Code specifies I²C address of 0x27. Some modules have address 0x3F.

- RTC
Shares I²C lines (A4/A5) and uses default address of 0x68. It keeps track of time using an internal (coin cell) back-up battery.

- Set-point
Rather than using an additional I²C backed EEPROM module – the existing 1KB non-volatile ATmega328P on-chip EEPROM is used to store set-points. This minimises both the number of components and connections required.

- Keypad
A 4x4 membrane type keypad. However, physical operation is via a 4x3 matrix (line 8 is not connected). Note that the order of keypad rows and columns needs to correspond to that shown in the actual wiring diagram above.

- Motor
Low voltage DC motor. Unlike a brushless DC fan (which incorporates internal motor drive circuitry), the polarity of the L298N inputs cannot be reversed to reverse the motor rotation.
The motor power source should be compatible with the motors rated voltage. It should also be able to supply both the initial and locked rotor motor currents.
As noted above, the L298N also has electrical current and temperature limitations. Motor current should not exceed these limits.
Prior to reversing, the motor is temporarily halted.
Only motor direction control is implemented in the current prototype – fan speed control is not available.
This prototype (for use with the Arduino IDE) utilises Arduino supplied software libraries. Note that if required for your course work a separate ‘pure’ C implementation (working at register level) will be provided – this is not the case for the prototype described here.

## 3. Functional Description

### 3.1 Startup

On powering up, the Arduino configures the LCD, RTC, on-board EEPROM, keypad, temperature and motor control. It then retrieves a stored set-point value (or uses a default value if the stored value has not been initialised – or is outside the valid range) from within the ATmega328P micro-controller’s EEPROM. A brief start-up message (for example ‘System Ready’) is shown on the LCD. Motor controls are then stopped ready for the system to commence regulating temperature.

### 3.2 Temperature acquisition

The Arduino samples voltage from the LM35 using ADC channel A0. The code then ignores the first sample and takes an average of 50 samples – to help minimise the effects of random variations in the measured values.

For a 10-bit ADC,

`ADC voltage = ADC_average × Vref / 1023`

As the LM35 outputs around 10mV for each degree centigrade, we have:

`Temperature (°C) = ADC voltage × 100`

Therefore,

`Temperature (°C) = ADC_average × (Vref / 1023) × 100`

Whilst the code uses a set value of 5.00V for the reference voltage for the ADC, accuracy can be further improved by measuring (and then setting) the true value of the 5V supply. As mentioned above, whilst averaging helps to minimise random variation in measurements, it does not eliminate variation between sensors (tolerance) nor fully suppress other electrical ‘noise’.

### 3.3 Setpoint entry and EEPROM persistenc

The operator enters the desired temperature using the keypad:

- Number keys enter the setpoint digits.
- `*` clears the current entry.
- `#` confirms the entered value.
- The accepted setpoint range is 1°C to 60°C.
- The program uses a maximum of two digits for the setpoint.

Once a suitable set point has been stored, it is stored within the on-board EEPROM of the ATmega328P micro-controller. This ensures that following re-boot of the system, the most recently defined temperature setting is automatically reloaded and then instantly applied to control the motors automatically (per the auto motor control functionality).

### 3.4 Motor control behaviour

The measured temperature is compared with the selected setpoint using a 0.5°C deadband:

- If `temperature > setpoint + 0.5°C`, the motor runs in the forward direction.
- If `temperature < setpoint - 0.5°C`, the motor runs in the reverse direction.
- If the temperature is within ±0.5°C of the setpoint, the motor stops.

For example, with a setpoint of 25°C:

| Measured temperature | Motor action |
|---:|---|
| 28°C | Forward |
| 20°C | Reverse |
| 25°C | Stop |

Before changing from one direction to the other, the program stops the motor for approximately 300 ms. This avoids commanding an immediate direction reversal.

### 3.5 Display and RTC timekeeping

An LCD (16×2) is used to give information back to a user. This includes temperature readings, chosen target temperature, time (from an I²C real time clock) and information regarding whether the motor is driving forwards, backwards or has stopped. The display can be personalised to accommodate the 16 character width of each line.

## 4. Implementation of the Module

Software has been simplified and grouped together within a single sketch (program) for ease of opening, compiling and programming.

- Main program – initialises equipment, retrieves previously stored set point value from the microcontroller's (ATmega328P) internal EEPROM. It then continually samples temperature and time (from an RTC), receives key presses and compares temperature measurements. Based on this comparison, the motor is controlled. The LCD screen is also updated.
- Read temperature – samples temperature using the LM35 device and analogue to digital converter. Converts this measurement to provide a temperature in degrees Celsius.
- Read keypad – scans keypad (4×3 keys). Enters numbers and deletes characters. Confirms new, valid set point temperature.
- Store set point – reads and writes to the microcontroller's (ATmega328P) internal EEPROM the confirmed new valid set point temperature.
- Access RTC – obtains real-time information from an external RTC device via the I²C communications port.
- Drive LCD – initialises an I²C connected LCD display. Updates this with temperature, set point temperature, time and motor operation information.
- Drive motor – controls the L298N motor driver board IN1 and IN2 connections to drive a brushed DC motor forwards, backwards and/or halt.

Arduino IDE provides functions to allow interaction with devices. The Keypad library is used to support scanning of the keypad. An appropriate LiquidCrystal_I²C library is used to control the LCD. Communications with the RTC device occur via the Wire/RTC library using I²C. Internal (non-volatile) memory on the microcontroller (ATmega328P) is accessed using Arduino's built-in EEPROM functionality. The LM35 temperature sensor is accessed using the Arduino analogue facilities. Digital outputs are used to control the L298N motor driver board input pins to control motor direction.
## 5. Integration and Configuration

### 5.1 Include structure

The schematic comprises both the Arduino and peripheral device libraries. Functions are provided within the main code for collecting temperature data, handling the keypad interface, updating the real time clock (RTC), storing information on board using the micro-controllers EEPROM and controlling motors – along with refreshing of the LCD display.

```plantuml
@startuml
[main.c] --> [Arduino Core]
[kepad.h] --> [Keypad Library]
[main.c] --> [RTC / Wire I2C Library]
[main.c] --> [Built-in EEPROM Library]
[adc.h] --> [LM35 via Analog Input]
[main.] --> [L298N via Digital Outputs]
@enduml
```

### 5.2 Configuration

| Name | Current value | Description |
|---|---:|---|
| Board | Arduino UNO | Main controller board |
| MCU clock | 16 MHz | ATmega328P clock |
| LM35 input | A0 | Analogue temperature input |
| ADC reference | 5.00 V nominal | Configurable reference used in conversion |
| Temperature samples | 50 | Number of readings averaged |
| Keypad rows | D7, A1, A2, A3 | Four row connections |
| Keypad columns | D4, D5, D6 | Three active column connections |
| Keypad layout | 4×3 | Fourth keypad column disconnected |
| I²C bus pins | A4 (SDA), A5 (SCL) | Shared by I²C LCD and RTC module |
| LCD address | 0x27 | Change to 0x3F if required by the module |
| RTC I²C address | 0x68 | Standard DS1307/DS3231 I²C slave address |
| Non-volatile memory | Internal EEPROM (1 KB) | Built into ATmega328P; stores target setpoint |
| Motor IN1 | D10 | L298N direction input 1 |
| Motor IN2 | D11 | L298N direction input 2 |
| Motor enable | ENA jumper | Always enabled; no PWM speed control |
| Setpoint range | 1–60°C | Valid keypad setpoint |
| Control deadband | ±0.5°C | Range in which the motor is stopped |
| Direction-change delay | 300 ms | Stop interval before reversing |

## 6. Verification and Test Strategy

The prototype should be checked using the following manual tests:

| Test | Procedure | Expected result |
|---|---|---|
| Startup & EEPROM restore | Set a valid temperature, power-cycle the Arduino, and observe startup | LCD initializes, displays the startup message, and restores the saved setpoint from built-in EEPROM; motor remains stopped |
| RTC time display | Power on the system and observe the time readout on the LCD | RTC time advances accurately over I²C and persists across power cycles via its backup battery |
| Temperature reading | Warm or cool the LM35 carefully and observe the LCD | Displayed temperature changes in the correct direction |
| Setpoint entry | Enter a valid two-digit value and press `#` | The new setpoint is accepted, saved to built-in EEPROM, and displayed |
| Clear entry | Enter digits and press `*` | The current entry is cleared |
| Invalid setpoint | Enter a value outside 1–60°C and confirm | The invalid value is rejected without overwriting the EEPROM setpoint |
| Forward operation | Set a target below the measured temperature by more than 0.5°C | Motor runs forward |
| Reverse operation | Set a target above the measured temperature by more than 0.5°C | Motor runs in reverse |
| Deadband operation | Bring the measured temperature within ±0.5°C of the setpoint | Motor stops |
| Direction reversal | Change conditions so the motor must reverse | Motor stops briefly before running in the opposite direction |

These tests are intended for the physical prototype. The motor direction and temperature response should be observed during the demonstration. The tests do not by themselves prove the absolute accuracy of the LM35 measurement.


## 7. Limitations and Future Improvements

- Set the ADC reference voltage using a known 5V source.
- Add a temperature sensor calibration process (if required for increased accuracy).
- Update LCD display functionality to remove old characters when shorter text replaces longer text.
- Include key debouncing (and/or further checks) where necessary to ensure keypad data can be read reliably.
- Provide key controls (or enter menu driven mode) to permit modification of the RTC clock details from the control interface.
- Include EEPROM management (and/or add a check-sum byte) where regular updating of system set-points is anticipated (over extended periods of time).
- Provide motor specific current and temperature protection.
- Consider using an alternative (more effective) motor driver where substantial voltage loss and/or motor heating occurs with the L298N type.
- Create a stand-alone C language implementation (where requested by the course work requirements).

Whilst the prototype does provide simple temperature controlled fan control – it is not a full car air conditioning system. Also, it does not control either a car air-con compressor or cooling agent.
