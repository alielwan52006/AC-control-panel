#include <avr/io.h>
#include <stdint.h>
#include "i2c.h"

void i2c_init(void) // initializes the I2C (TWI) as master
{
    // Prescaler = 1
    TWSR = 0x00;

    // SCL frequency = 16 MHz / (16 + 2 * TWBR * 1)
    // TWBR = 72 gives 100 kHz
    TWBR = 72;

    // Enable the TWI
    TWCR = (1 << TWEN);
}

// send the START condition
void i2c_start(void)
{
    TWCR = (1 << TWINT) | (1 << TWSTA) | (1 << TWEN);

    // Wait till the START is sent
    // TWINT becomes 1 when the job is done
    while (!(TWCR & (1 << TWINT)))
    {
    }
}

// send the STOP condition
void i2c_stop(void)
{
    TWCR = (1 << TWINT) | (1 << TWSTO) | (1 << TWEN);
}

// send one byte on the bus
void i2c_write(uint8_t data)
{
    TWDR = data;
    TWCR = (1 << TWINT) | (1 << TWEN);

    // Wait till the byte is sent
    while (!(TWCR & (1 << TWINT)))
    {
    }
}

// send one byte to a device with a 7 bit address
void i2c_write_byte(uint8_t address, uint8_t data)
{
    i2c_start();

    // 7 bit address shifted left, bit 0 = 0 means write
    i2c_write(address << 1);

    i2c_write(data);
    i2c_stop();
}
