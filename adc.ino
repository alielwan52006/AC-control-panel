#include <avr/io.h>
#include <stdint.h>
#include "adc.h"

// number of readings used to calculate the average
#define ADC_SAMPLES 16

void adc_init(void) // initializes the ADC
{
    ADMUX = (1 << REFS0); // select the 5v (AVCC) as the adc refrence voltage

    // Enable the adc and set its prescaler to 128
    // ADEN enable the adc
    // ADC clock = 16 MHz / 128 = 125 kHz
    ADCSRA = (1 << ADEN) |
             (1 << ADPS2) |
             (1 << ADPS1) |
             (1 << ADPS0);

    // Disable the digital input buffer on ADC0 (the LM35 pin)
    DIDR0 |= (1 << ADC0D);
}

// This function reads an analog value from a selected adc channel
uint16_t adc_read(uint8_t channel)
{
    channel &= 0x07;

    // Select the ADC input channel
    // & 0xF0 reserve the upper 4 bits of ADMUX
    ADMUX = (ADMUX & 0xF0) | channel;

    // Set ADSC to 1 to start the ADC conversion
    ADCSRA |= (1 << ADSC);

    // Wait till conversion is done
    // ADSC becomes 0 automatically when conversion is complete
    while (ADCSRA & (1 << ADSC))
    {
        // Stay here while the ADC is converting
    }

    // Return the digital conversion result (0 to 1023)
    return ADC;
}

// This function reads the channel 16 times and returns the average
uint16_t adc_read_average(uint8_t channel)
{
    uint32_t total = 0;
    uint8_t i;

    // Throw away the first reading, it is not stable after changing channel
    adc_read(channel);

    for (i = 0; i < ADC_SAMPLES; i++)
    {
        total += adc_read(channel);
    }

    return (uint16_t)(total / ADC_SAMPLES);
}
