#ifndef HARDWARE_INTERFACE_H
#define HARDWARE_INTERFACE_H

#include <stdint.h>

void hi_init();
void hi_destroy();
void hi_set_led(uint8_t led_index, uint8_t setting);

#endif
