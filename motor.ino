#ifndef F_CPU
#define F_CPU 16000000UL
#endif

#include <avr/io.h>
#include <util/delay.h>
#include <stdint.h>
#include "motor.h"

// define the pins of the L298N (keep the ENA jumper installed)
#define MOTOR_IN1 PB2
#define MOTOR_IN2 PB3

// remember the direction the motor is running now
uint8_t current_direction = MOTOR_STOPPED;

void motor_init(void)
{
    // set pb2 and pb3 as outputs
    DDRB |= (1 << MOTOR_IN1) | (1 << MOTOR_IN2);

    // making the motor start stopped
    motor_stop();
}

void motor_stop(void)
{
    // both inputs LOW = motor stopped
    PORTB &= ~((1 << MOTOR_IN1) | (1 << MOTOR_IN2));
    current_direction = MOTOR_STOPPED;
}

void motor_forward(void)
{
    if (current_direction != MOTOR_FORWARD)
    {
        // stop for 300 ms before changing the direction
        motor_stop();
        _delay_ms(300);

        // IN1 HIGH and IN2 LOW = forward
        PORTB |= (1 << MOTOR_IN1);
        PORTB &= ~(1 << MOTOR_IN2);
        current_direction = MOTOR_FORWARD;
    }
}

void motor_reverse(void)
{
    if (current_direction != MOTOR_REVERSE)
    {
        // stop for 300 ms before changing the direction
        motor_stop();
        _delay_ms(300);

        // IN1 LOW and IN2 HIGH = reverse
        PORTB &= ~(1 << MOTOR_IN1);
        PORTB |= (1 << MOTOR_IN2);
        current_direction = MOTOR_REVERSE;
    }
}

uint8_t motor_get_direction(void)
{
    return current_direction;
}
