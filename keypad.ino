#ifndef F_CPU
#define F_CPU 16000000UL
#endif

#include <avr/io.h>
#include <util/delay.h>
#include <stdint.h>
#include "keypad.h"

// define the pins
// Rows: Row 1 = PC1, Row 2 = PC2, Row 3 = PC3, Row 4 = PD7
#define ROW1 PC1
#define ROW2 PC2
#define ROW3 PC3
#define ROW4 PD7

// Columns: Column 1 = PD4, Column 2 = PD5, Column 3 = PD6
#define COL1 PD4
#define COL2 PD5
#define COL3 PD6

// the key that is found at each row and column
const char keymap[4][3] = {
    {'1', '2', '3'},
    {'4', '5', '6'},
    {'7', '8', '9'},
    {'*', '0', '#'}};

void keypad_init(void)
{
    // make the rows as outputs
    DDRC |= (1 << ROW1) | (1 << ROW2) | (1 << ROW3);
    DDRD |= (1 << ROW4);

    // Set all rows HIGH when idle
    PORTC |= (1 << ROW1) | (1 << ROW2) | (1 << ROW3);
    PORTD |= (1 << ROW4);

    // make the columns as inputs
    DDRD &= ~((1 << COL1) | (1 << COL2) | (1 << COL3));

    // Enable internal pull-up resistors
    PORTD |= (1 << COL1) | (1 << COL2) | (1 << COL3);
}

// drive one row LOW and keep the other rows HIGH
void keypad_select_row(uint8_t row)
{
    PORTC |= (1 << ROW1) | (1 << ROW2) | (1 << ROW3);
    PORTD |= (1 << ROW4);

    if (row == 0)
        PORTC &= ~(1 << ROW1);
    else if (row == 1)
        PORTC &= ~(1 << ROW2);
    else if (row == 2)
        PORTC &= ~(1 << ROW3);
    else if (row == 3)
        PORTD &= ~(1 << ROW4);
}

// check all the keys once, returns 0 if no key is pressed
char keypad_scan(void)
{
    uint8_t row;

    for (row = 0; row < 4; row++)
    {
        keypad_select_row(row);
        _delay_us(5);

        // a pressed key connects the LOW row to its column
        if (!(PIND & (1 << COL1)))
            return keymap[row][0];

        if (!(PIND & (1 << COL2)))
            return keymap[row][1];

        if (!(PIND & (1 << COL3)))
            return keymap[row][2];
    }

    return 0;
}

// check if a key is being pressed (with debounce), returns 0 if no key
char keypad_get_key(void)
{
    char key = keypad_scan();

    if (key != 0)
    {
        _delay_ms(20);

        // check again after the debounce time
        if (keypad_scan() == key)
        {
            // Wait for key release
            while (keypad_scan() == key)
            {
            }

            _delay_ms(20);

            return key;
        }
    }

    return 0;
}
