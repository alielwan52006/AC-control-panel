
#ifndef F_CPU
#define F_CPU 16000000UL
#endif

#include <avr/io.h>
#include <util/delay.h>
#include <stdint.h>
#include <stdio.h>

#include "adc.h"
#include "lcd.h"
#include "keypad.h"
#include "motor.h"

#define MIN_SETPOINT 1
#define MAX_SETPOINT 60
#define DEADBAND_TENTHS 5 // 0.5 degrees C

int main(void)
{
    uint16_t adc_value;
    uint16_t temperature_tenths; // 253 means 25.3 C
    uint16_t target_tenths;
    uint8_t setpoint = 0;
    uint8_t setpoint_valid = 0;
    uint8_t value;
    uint8_t i;
    uint8_t entry_length = 0;
    char entry[3] = "";
    char key;
    char text[17];
    char line[17];

    // Initialize components
    adc_init();
    keypad_init();
    motor_init();
    lcd_init();

    // first message on the lcd
    lcd_clear();
    lcd_gotoxy(0, 0);
    lcd_puts("AC Control Panel");
    lcd_gotoxy(0, 1);
    lcd_puts("System Ready");

    _delay_ms(1500);

    lcd_clear();

    while (1)
    {
        // Reading the temperature
        // LM35 gives 10 mV per degree, so the voltage in mV is the temperature in tenths
        adc_value = adc_read_average(0);
        temperature_tenths = (adc_value * 5000UL) / 1023;

        // Read the keypad
        key = keypad_get_key();

        if (key >= '0' && key <= '9')
        {
            // add the digit (maximum two digits)
            if (entry_length < 2)
            {
                entry[entry_length] = key;
                entry_length++;
                entry[entry_length] = '\0';
            }
        }
        else if (key == '*')
        {
            // clear the number that is being entered
            entry_length = 0;
            entry[0] = '\0';
        }
        else if (key == '#' && entry_length > 0)
        {
            // convert the typed digits into a number
            value = 0;

            for (i = 0; i < entry_length; i++)
                value = value * 10 + (entry[i] - '0');

            // accept the value only if it is in range
            if (value >= MIN_SETPOINT && value <= MAX_SETPOINT)
            {
                setpoint = value;
                setpoint_valid = 1;
            }

            entry_length = 0;
            entry[0] = '\0';
        }

        // Control the motor
        if (!setpoint_valid)
        {
            motor_stop();
        }
        else
        {
            target_tenths = (uint16_t)setpoint * 10;

            // hotter than the setpoint: forward
            if (temperature_tenths > target_tenths + DEADBAND_TENTHS)
                motor_forward();

            // colder than the setpoint: reverse
            else if (temperature_tenths + DEADBAND_TENTHS < target_tenths)
                motor_reverse();

            // inside the deadband: stop
            else
                motor_stop();
        }

        // Display temperature (padded with spaces to clear old characters)
        sprintf(text, "Temp:%u.%u C", temperature_tenths / 10, temperature_tenths % 10);
        sprintf(line, "%-16s", text);
        lcd_gotoxy(0, 0);
        lcd_puts(line);

        // Display the entry, the setpoint and the fan state
        if (entry_length > 0)
        {
            sprintf(text, "Enter: %s C", entry);
        }
        else if (!setpoint_valid)
        {
            sprintf(text, "Set temp: --");
        }
        else
        {
            if (motor_get_direction() == MOTOR_FORWARD)
                sprintf(text, "Set:%u Fan:FWD", setpoint);
            else if (motor_get_direction() == MOTOR_REVERSE)
                sprintf(text, "Set:%u Fan:REV", setpoint);
            else
                sprintf(text, "Set:%u Fan:OFF", setpoint);
        }

        sprintf(line, "%-16s", text);
        lcd_gotoxy(0, 1);
        lcd_puts(line);

        _delay_ms(200);
    }
}
