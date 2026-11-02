#pragma once

#define DEVICE_NAME "es-template-module"
#define FIRMWARE_VERSION "2.0.0"

#define DEVICE_PROJECT "231-firmware-template"
#define DEVICE_REPO "https://github.com/ajdaramerov/es-student"

#ifndef DEVICE_BOARD
#define DEVICE_BOARD "unknown"
#endif

#include <stdint.h>

void device_info(void);



