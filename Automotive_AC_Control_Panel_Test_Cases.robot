*** Settings ***
Documentation     Operator-assisted verification of the Automotive AC Control Panel (ATmega328P, LM35, 4x3 keypad, 16x2 I2C LCD, L298N motor driver).
...               The operator observes the physical LCD and motor, then clicks PASS or FAIL in the dialog.
...               Firmware facts used by these tests (from main.c, adc.c, keypad.c, motor.c):
...               - Startup: LCD shows "AC Control Panel" / "System Ready" for about 1.5 s, then clears.
...               - LCD row 1 format is "Temp:<value> C" (one decimal). Loop period is about 200 ms.
...               - Temperature = ADC average * 5000 / 1023 / 10 (LM35 on ADC0, 5 V reference, 16 samples).
...               - Setpoint is entered with the keypad (max 2 digits), valid range 1 to 60, confirmed with #. * clears the entry.
...               - Before a valid setpoint: row 2 shows "Set temp: --" and the motor is stopped.
...               - Row 2 shows "Enter: <digits> C" while typing, then "Set:<value> Fan:<FWD/REV/OFF>".
...               - Temperature > setpoint + 0.5 C: motor forward (IN1 = PB2 HIGH, IN2 = PB3 LOW).
...               - Temperature < setpoint - 0.5 C: motor reverse (IN1 LOW, IN2 HIGH).
...               - Within +/- 0.5 C: motor stopped. A direction change stops the motor for 300 ms first.
Library           Dialogs
Suite Setup       Log    Check that the Arduino, LCD, LM35, keypad and L298N motor driver are connected and powered.
Suite Teardown    Log    Test session completed.

*** Test Cases ***
TC01 - Startup Message Is Displayed
    [Documentation]    After power-up, the LCD shows "AC Control Panel" on row 1 and "System Ready" on row 2, then clears after about 1.5 s.
    [Tags]    display    startup
    Execute Manual Step    Reset the board and watch the LCD.\nDoes row 1 show "AC Control Panel" and row 2 show "System Ready", then clear after about 1.5 seconds?

TC02 - Temperature Reading Is Displayed
    [Documentation]    Verify that row 1 shows the temperature as "Temp:" followed by a number with one decimal and the Celsius unit.
    [Tags]    display    temperature
    Execute Manual Step    Look at row 1 of the LCD after the startup screen.\nDoes it show "Temp:" followed by a number like 25.3 and "C"?

TC03 - Temperature Follows The LM35
    [Documentation]    Warm the LM35 gently and verify the displayed temperature rises and then falls again.
    [Tags]    display    temperature    sensor
    Execute Manual Step    Note the temperature, then warm the LM35 with your fingers for about 10 seconds and release it.\nDid the temperature rise while warming and fall again afterwards?

TC04 - No Setpoint Keeps Motor Stopped
    [Documentation]    Before a valid setpoint is entered, row 2 shows "Set temp: --" and the motor is stopped.
    [Tags]    setpoint    motor
    Execute Manual Step    Reset the board and press no key.\nDoes row 2 show "Set temp: --" and is the motor stopped (IN1 and IN2 both LOW)?

TC05 - Typed Digits Are Displayed
    [Documentation]    Digits typed on the keypad appear on row 2 as "Enter: NN C" before confirmation.
    [Tags]    keypad    display
    Execute Manual Step    Press 2 and then 5. Do not press #.\nDoes row 2 show "Enter: 25 C" and has the setpoint not been applied yet?

TC06 - Entry Is Limited To Two Digits
    [Documentation]    A third digit is ignored because entry_length must be less than 2.
    [Tags]    keypad    boundary
    Execute Manual Step    Press * to clear, then press 1, 2 and 3. Do not press #.\nDoes row 2 show "Enter: 12 C" (the third digit was ignored)?

TC07 - Star Key Clears The Entry
    [Documentation]    Pressing * clears the digits typed before confirmation.
    [Tags]    keypad
    Execute Manual Step    Press 4 and 5, then press *.\nDid the pending entry disappear from row 2?

TC08 - Valid Setpoint Is Accepted
    [Documentation]    Entering 25 and pressing # sets the setpoint and row 2 shows "Set:25 Fan:".
    [Tags]    setpoint    keypad
    Execute Manual Step    Press 2, 5, then #.\nDoes row 2 show "Set:25 Fan:" followed by FWD, REV or OFF?

TC09 - Setpoint Limits 1 And 60 Are Accepted
    [Documentation]    The limits MIN_SETPOINT_C = 1 and MAX_SETPOINT_C = 60 are inclusive.
    [Tags]    setpoint    boundary
    Execute Manual Step    Enter 0 1 then #, and read row 2. Then enter 6 0 then #, and read row 2.\nDid row 2 show "Set:1" and then "Set:60"?

TC10 - Setpoint Zero Is Rejected
    [Documentation]    A value of 0 is below the minimum, so the previous setpoint is kept.
    [Tags]    setpoint    boundary    negative
    Execute Manual Step    Set 25 (press 2, 5, #). Then press 0 and #.\nWas 0 rejected, with row 2 still showing "Set:25"?

TC11 - Setpoint Above 60 Is Rejected
    [Documentation]    A value of 61 is above the maximum, so the previous setpoint is kept.
    [Tags]    setpoint    boundary    negative
    Execute Manual Step    With "Set:25" active, press 6, 1, then #.\nWas 61 rejected, with row 2 still showing "Set:25"?

TC12 - Motor Runs Forward Above Setpoint
    [Documentation]    Temperature > setpoint + 0.5 C: motor_forward() (IN1 HIGH, IN2 LOW), row 2 shows "Fan:FWD".
    [Tags]    motor    control
    Execute Manual Step    Enter a setpoint at least 1 C below the displayed temperature (for example 26 C shown, setpoint 20) and press #.\nDoes the motor run forward (IN1 HIGH, IN2 LOW) and does row 2 show "Fan:FWD"?

TC13 - Motor Runs Reverse Below Setpoint
    [Documentation]    Temperature < setpoint - 0.5 C: motor_reverse() (IN1 LOW, IN2 HIGH), row 2 shows "Fan:REV".
    [Tags]    motor    control
    Execute Manual Step    Enter a setpoint at least 1 C above the displayed temperature (for example 26 C shown, setpoint 40) and press #.\nDoes the motor run in reverse (IN1 LOW, IN2 HIGH) and does row 2 show "Fan:REV"?

TC14 - Motor Stops Inside The Deadband
    [Documentation]    Within +/- 0.5 C of the setpoint the motor is stopped and row 2 shows "Fan:OFF".
    [Tags]    motor    deadband
    Execute Manual Step    Enter the displayed temperature rounded to a whole number (for example 26.2 C shown, enter 26) and press #.\nIs the motor stopped (IN1 and IN2 both LOW) and does row 2 show "Fan:OFF"?

TC15 - Motor Pauses When Direction Changes
    [Documentation]    motor_forward() and motor_reverse() stop the motor and wait 300 ms before changing direction.
    [Tags]    motor    safety
    Execute Manual Step    With the motor running in one direction, enter a setpoint that forces the opposite direction and press #.\nDid the motor stop briefly (about 0.3 s) before turning the opposite way, instead of switching instantly?
