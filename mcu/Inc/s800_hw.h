#ifndef S800_HW_H
#define S800_HW_H

#include <stdint.h>

#define S800_SYSTICK_HZ            1000U
#define S800_UART_BAUD             115200U
#define S800_DISPLAY_DIGITS        8U
#define S800_BOOT_STAGE_MS         1000U
#define S800_BOOT_BLINK_ON_MS      500U

#define TCA6424_I2CADDR            0x22U
#define PCA9557_I2CADDR            0x18U

#define PCA9557_INPUT              0x00U
#define PCA9557_OUTPUT             0x01U
#define PCA9557_POLINVERT          0x02U
#define PCA9557_CONFIG             0x03U

#define TCA6424_INPUT_PORT0        0x00U
#define TCA6424_INPUT_PORT1        0x01U
#define TCA6424_INPUT_PORT2        0x02U
#define TCA6424_OUTPUT_PORT0       0x04U
#define TCA6424_OUTPUT_PORT1       0x05U
#define TCA6424_OUTPUT_PORT2       0x06U
#define TCA6424_CONFIG_PORT0       0x0CU
#define TCA6424_CONFIG_PORT1       0x0DU
#define TCA6424_CONFIG_PORT2       0x0EU

#define SEGMENT_DP                 0x80U

#endif
