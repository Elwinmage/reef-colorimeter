// Camera wiring and default GPIOs of the supported boards.
// The other GPIOs (LED driver, button, battery, display) are settings, these
// are only their defaults.
#pragma once

#if defined(CAM_BOARD_FREENOVE_S3)
// Freenove ESP32-S3-WROOM CAM, same wiring as the Espressif ESP32-S3-EYE
#define CAM_PIN_PWDN -1
#define CAM_PIN_RESET -1
#define CAM_PIN_XCLK 15
#define CAM_PIN_SIOD 4
#define CAM_PIN_SIOC 5
#define CAM_PIN_D7 16
#define CAM_PIN_D6 17
#define CAM_PIN_D5 18
#define CAM_PIN_D4 12
#define CAM_PIN_D3 10
#define CAM_PIN_D2 8
#define CAM_PIN_D1 9
#define CAM_PIN_D0 11
#define CAM_PIN_VSYNC 6
#define CAM_PIN_HREF 7
#define CAM_PIN_PCLK 13
#define DEFAULT_LED_GPIO 14
#define DEFAULT_BUTTON_GPIO 0  // BOOT button, usable once started
#define DEFAULT_BATTERY_GPIO -1
#define DEFAULT_I2C_SDA 21
#define DEFAULT_I2C_SCL 47

#elif defined(CAM_BOARD_XIAO_S3_SENSE)
// Seeed Studio XIAO ESP32S3 Sense
#define CAM_PIN_PWDN -1
#define CAM_PIN_RESET -1
#define CAM_PIN_XCLK 10
#define CAM_PIN_SIOD 40
#define CAM_PIN_SIOC 39
#define CAM_PIN_D7 48
#define CAM_PIN_D6 11
#define CAM_PIN_D5 12
#define CAM_PIN_D4 14
#define CAM_PIN_D3 16
#define CAM_PIN_D2 18
#define CAM_PIN_D1 17
#define CAM_PIN_D0 15
#define CAM_PIN_VSYNC 38
#define CAM_PIN_HREF 47
#define CAM_PIN_PCLK 13
#define DEFAULT_LED_GPIO 1      // D0
#define DEFAULT_BUTTON_GPIO 2   // D1, to GND
#define DEFAULT_BATTERY_GPIO -1
#define DEFAULT_I2C_SDA 5       // D4
#define DEFAULT_I2C_SCL 6       // D5

#else
#error "Select a camera board: -DCAM_BOARD_FREENOVE_S3 or -DCAM_BOARD_XIAO_S3_SENSE"
#endif

#ifndef BOARD_ID
#define BOARD_ID "unknown"
#endif
#ifndef FW_VERSION
#define FW_VERSION "0.0.0-dev"
#endif
