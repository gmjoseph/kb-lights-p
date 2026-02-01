#include <stdlib.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "hardware_interface.h"

// 1 second in microseconds.
#define INTERVAL 1000000 * 1
const char *HW = "Hello world";

int main(int argc, const char **argv)
{
    const char *text = HW;
    if (argc != 2)
    {
        printf("Args are a string\n");
        printf("e.g. ./out \"%s\"\n", HW);
        printf("\n");
        printf("Defaulting to \"%s\"\n", HW);
    }
    else
    {
        text = argv[1];
    }

    hi_init();

    for (int i = 0; i < strlen(text); i++)
    {
        uint8_t character = text[i];
        printf("ascii '%c', hex: 0x%x, oct: 0%o\n", character, character, character);
        for (int j = 0; j < 3; j++)
        {
            // make into 3 chunks of 3 bits each, high to low (i.e.
            // big endian) for a total of 9 bits.
            // because we only have 3 leds to work with and we're
            // working with 8 bits, we need to just pad the last value
            // with 0.
            // e.g. if 'H' is 0100 1000 then we chunk:
            // 010 010 00
            // and then we pad
            // 010 010 000
            // so we show:
            // 010 (off, on, off)
            // 010 (off, on, off)
            // 000 (off, off, off)

            uint8_t chunk;

            if (j < 2)
            {
                chunk = (character >> (5 - j * 3)) & 0x7;
            }
            else
            {
                // last 2 bits, padded
                chunk = (character & 0x3);
            }

            uint8_t led_0 = chunk & 0x1;
            uint8_t led_1 = (chunk >> 1) & 0x1;
            uint8_t led_2 = (chunk >> 2) & 0x1;
            hi_set_led(0, led_0);
            hi_set_led(1, led_1);
            hi_set_led(2, led_2);

            printf("\tbit chunk %d: %d%d%d\n", j, led_0, led_1, led_2);
            usleep(INTERVAL);
        }
        printf("\n");
    }

    hi_destroy();
}
