#pragma once

#include <stdbool.h>

// True when keys go to the PC. ZMK can't detect the OS, so this goes by Bluetooth slot, and
// assumes that a USB cable is plugged into the PC.
bool target_is_pc(void);
