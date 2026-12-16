#ifndef F_CPU
#define F_CPU 16000000UL
#endif

#include <avr/io.h>
#include <util/delay.h>
#include <stdint.h>
#include "lcd.h"
#include "i2c.h"

// LCD backpack (PCF8574) wired pins
// P0 = RS, P1 = RW, P2 = EN, P3 = Backlight, P4 to P7 = D4 to D7
// change the address to 0x3F if your backpack uses it
#define LCD_I2C_ADDRESS 0x27

#define LCD_RS 0x01
#define LCD_EN 0x04
#define LCD_BACKLIGHT 0x08

// send one byte to the backpack (the backlight is always ON)
void lcd_expander_write(uint8_t value)
{
    i2c_write_byte(LCD_I2C_ADDRESS, value | LCD_BACKLIGHT);
}

void lcd_enable_pulse(uint8_t value)
{
    lcd_expander_write(value | LCD_EN);
    _delay_us(1);

    lcd_expander_write(value & ~LCD_EN);
    _delay_us(50);
}

// send the upper 4 bits of value, control holds RS
void lcd_write_nibble(uint8_t value, uint8_t control)
{
    uint8_t data = (value & 0xF0) | control;

    lcd_expander_write(data);
    lcd_enable_pulse(data);
}

void lcd_send(uint8_t value, uint8_t is_data)
{
    uint8_t control = 0;

    if (is_data)
        control = LCD_RS;

    lcd_write_nibble(value & 0xF0, control);

    lcd_write_nibble((value << 4) & 0xF0, control);
}

void lcd_command(uint8_t command)
{
    lcd_send(command, 0);

    if (command == 0x01 || command == 0x02)
        _delay_ms(2);
}

void lcd_data(uint8_t data)
{
    lcd_send(data, 1);
}

void lcd_clear(void)
{
    lcd_command(0x01);
}

void lcd_gotoxy(uint8_t column, uint8_t row)
{
    uint8_t address;

    if (row == 0)
        address = 0x00;
    else
        address = 0x40;

    lcd_command(0x80 | (address + column));
}

void lcd_puts(const char *text)
{
    while (*text)
    {
        lcd_data((uint8_t)*text);
        text++;
    }
}

void lcd_init(void)
{
    // start the I2C before using the LCD
    i2c_init();

    _delay_ms(50);

    // Initialize LCD in 4-bit mode
    lcd_write_nibble(0x30, 0);
    _delay_ms(5);

    lcd_write_nibble(0x30, 0);
    _delay_us(150);

    lcd_write_nibble(0x30, 0);
    lcd_write_nibble(0x20, 0);

    // LCD configuration
    lcd_command(0x28); // 4-bit, 2 lines, 5x8 font
    lcd_command(0x0C); // display on, cursor off
    lcd_command(0x06); // move the cursor to the right

    lcd_clear();
}
