#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "app_config.h"
#include "s800_hw.h"

#include "debug.h"
#include "gpio.h"
#include "hw_i2c.h"
#include "hw_memmap.h"
#include "hw_types.h"
#include "i2c.h"
#include "interrupt.h"
#include "pin_map.h"
#include "systick.h"
#include "sysctl.h"
#include "uart.h"

typedef struct
{
    uint8_t hour;
    uint8_t minute;
    uint8_t second;
} clock_time_t;

typedef enum
{
    BOOT_STAGE_ALL_FLASH = 0,
    BOOT_STAGE_STUDENT,
    BOOT_STAGE_NAME,
    BOOT_STAGE_VERSION,
    BOOT_STAGE_DONE
} boot_stage_t;

static uint32_t g_sys_clock_hz;

static volatile uint32_t g_tick_ms;
static volatile uint8_t g_flag_1ms;
static volatile uint8_t g_flag_1s;

static uint8_t g_display_segments[S800_DISPLAY_DIGITS];
static uint8_t g_led_mask;
static uint8_t g_scan_index;

static boot_stage_t g_boot_stage;
static uint32_t g_boot_stage_start_ms;
static bool g_boot_finished;

static clock_time_t g_clock_time = {0U, 0U, 0U};

static void UARTStringPut(const char *message);
static void S800_GPIO_Init(void);
static void S800_UART_Init(void);
static void S800_I2C0_Init(void);
static uint8_t I2C0_WriteByte(uint8_t dev_addr, uint8_t reg_addr, uint8_t write_data);
static void Display_AllOff(void);
static void Display_AllOn(void);
static void Display_SetText(const char *text);
static void Display_SetRaw(const uint8_t *segments);
static void Display_Refresh(void);
static void LED_SetMask(uint8_t on_mask);
static void Clock_Tick(void);
static void Clock_ApplyToDisplay(void);
static void Boot_Start(void);
static void Boot_Update(void);
static void Boot_ApplyFrame(const char *text, bool visible, bool leds_on);
static uint8_t Encode7SegChar(char ch);
static char ToUpperAscii(char ch);

int main(void)
{
    g_sys_clock_hz = SysCtlClockFreqSet(
        (SYSCTL_XTAL_16MHZ | SYSCTL_OSC_INT | SYSCTL_USE_PLL | SYSCTL_CFG_VCO_480),
        20000000U
    );

    S800_GPIO_Init();
    S800_I2C0_Init();
    S800_UART_Init();

    SysTickPeriodSet(g_sys_clock_hz / S800_SYSTICK_HZ);
    SysTickEnable();
    SysTickIntEnable();
    IntMasterEnable();

    UARTStringPut("\r\nS800 boot stage 3.1 ready.\r\n");
    Boot_Start();

    while (1)
    {
        if (g_flag_1ms != 0U)
        {
            g_flag_1ms = 0U;
            Display_Refresh();

            if (!g_boot_finished)
            {
                Boot_Update();
            }
        }

        if (g_flag_1s != 0U)
        {
            g_flag_1s = 0U;

            if (g_boot_finished)
            {
                Clock_Tick();
                Clock_ApplyToDisplay();
            }
        }
    }
}

static void UARTStringPut(const char *message)
{
    while (*message != '\0')
    {
        UARTCharPut(UART0_BASE, *message);
        ++message;
    }
}

static void S800_GPIO_Init(void)
{
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOF);
    while (!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOF))
    {
    }

    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPION);
    while (!SysCtlPeripheralReady(SYSCTL_PERIPH_GPION))
    {
    }

    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOJ);
    while (!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOJ))
    {
    }

    GPIOPinTypeGPIOOutput(GPIO_PORTF_BASE, GPIO_PIN_0);
    GPIOPinTypeGPIOOutput(GPIO_PORTN_BASE, GPIO_PIN_0);

    GPIOPinTypeGPIOInput(GPIO_PORTJ_BASE, GPIO_PIN_0 | GPIO_PIN_1);
    GPIOPadConfigSet(
        GPIO_PORTJ_BASE,
        GPIO_PIN_0 | GPIO_PIN_1,
        GPIO_STRENGTH_2MA,
        GPIO_PIN_TYPE_STD_WPU
    );

    GPIOPinWrite(GPIO_PORTF_BASE, GPIO_PIN_0, 0U);
    GPIOPinWrite(GPIO_PORTN_BASE, GPIO_PIN_0, 0U);
}

static void S800_UART_Init(void)
{
    SysCtlPeripheralEnable(SYSCTL_PERIPH_UART0);
    while (!SysCtlPeripheralReady(SYSCTL_PERIPH_UART0))
    {
    }

    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOA);
    while (!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOA))
    {
    }

    GPIOPinConfigure(GPIO_PA0_U0RX);
    GPIOPinConfigure(GPIO_PA1_U0TX);
    GPIOPinTypeUART(GPIO_PORTA_BASE, GPIO_PIN_0 | GPIO_PIN_1);

    UARTConfigSetExpClk(
        UART0_BASE,
        g_sys_clock_hz,
        S800_UART_BAUD,
        UART_CONFIG_WLEN_8 | UART_CONFIG_STOP_ONE | UART_CONFIG_PAR_NONE
    );
}

static void S800_I2C0_Init(void)
{
    SysCtlPeripheralEnable(SYSCTL_PERIPH_I2C0);
    while (!SysCtlPeripheralReady(SYSCTL_PERIPH_I2C0))
    {
    }

    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOB);
    while (!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOB))
    {
    }

    GPIOPinConfigure(GPIO_PB2_I2C0SCL);
    GPIOPinConfigure(GPIO_PB3_I2C0SDA);
    GPIOPinTypeI2CSCL(GPIO_PORTB_BASE, GPIO_PIN_2);
    GPIOPinTypeI2C(GPIO_PORTB_BASE, GPIO_PIN_3);

    I2CMasterInitExpClk(I2C0_BASE, g_sys_clock_hz, true);
    I2CMasterEnable(I2C0_BASE);

    (void)I2C0_WriteByte(TCA6424_I2CADDR, TCA6424_CONFIG_PORT0, 0xFFU);
    (void)I2C0_WriteByte(TCA6424_I2CADDR, TCA6424_CONFIG_PORT1, 0x00U);
    (void)I2C0_WriteByte(TCA6424_I2CADDR, TCA6424_CONFIG_PORT2, 0x00U);

    (void)I2C0_WriteByte(PCA9557_I2CADDR, PCA9557_CONFIG, 0x00U);

    Display_AllOff();
    LED_SetMask(0x00U);
}

static uint8_t I2C0_WriteByte(uint8_t dev_addr, uint8_t reg_addr, uint8_t write_data)
{
    uint8_t result;

    while (I2CMasterBusy(I2C0_BASE))
    {
    }

    I2CMasterSlaveAddrSet(I2C0_BASE, dev_addr, false);
    I2CMasterDataPut(I2C0_BASE, reg_addr);
    I2CMasterControl(I2C0_BASE, I2C_MASTER_CMD_BURST_SEND_START);

    while (I2CMasterBusy(I2C0_BASE))
    {
    }

    result = (uint8_t)I2CMasterErr(I2C0_BASE);

    I2CMasterDataPut(I2C0_BASE, write_data);
    I2CMasterControl(I2C0_BASE, I2C_MASTER_CMD_BURST_SEND_FINISH);

    while (I2CMasterBusy(I2C0_BASE))
    {
    }

    result = (uint8_t)I2CMasterErr(I2C0_BASE);
    return result;
}

static void Display_AllOff(void)
{
    uint8_t index;

    for (index = 0U; index < S800_DISPLAY_DIGITS; ++index)
    {
        g_display_segments[index] = 0x00U;
    }
}

static void Display_AllOn(void)
{
    uint8_t index;

    for (index = 0U; index < S800_DISPLAY_DIGITS; ++index)
    {
        g_display_segments[index] = 0xFFU;
    }
}

static void Display_SetRaw(const uint8_t *segments)
{
    uint8_t index;

    for (index = 0U; index < S800_DISPLAY_DIGITS; ++index)
    {
        g_display_segments[index] = segments[index];
    }
}

static void Display_SetText(const char *text)
{
    uint8_t parsed[S800_DISPLAY_DIGITS];
    uint8_t index = 0U;
    size_t text_index = 0U;

    memset(parsed, 0, sizeof(parsed));

    while ((text[text_index] != '\0') && (index < S800_DISPLAY_DIGITS))
    {
        if (text[text_index] == '.')
        {
            if (index > 0U)
            {
                parsed[index - 1U] |= SEGMENT_DP;
            }

            ++text_index;
            continue;
        }

        parsed[index] = Encode7SegChar(text[text_index]);
        ++index;
        ++text_index;
    }

    Display_SetRaw(parsed);
}

static void Display_Refresh(void)
{
    uint8_t digit_mask;

    (void)I2C0_WriteByte(TCA6424_I2CADDR, TCA6424_OUTPUT_PORT2, 0x00U);
    (void)I2C0_WriteByte(TCA6424_I2CADDR, TCA6424_OUTPUT_PORT1, g_display_segments[g_scan_index]);

    digit_mask = (uint8_t)(1U << g_scan_index);
    (void)I2C0_WriteByte(TCA6424_I2CADDR, TCA6424_OUTPUT_PORT2, digit_mask);

    g_scan_index = (uint8_t)((g_scan_index + 1U) % S800_DISPLAY_DIGITS);
}

static void LED_SetMask(uint8_t on_mask)
{
    g_led_mask = on_mask;
    (void)I2C0_WriteByte(PCA9557_I2CADDR, PCA9557_OUTPUT, (uint8_t)(~on_mask));
}

static void Clock_Tick(void)
{
    ++g_clock_time.second;

    if (g_clock_time.second >= 60U)
    {
        g_clock_time.second = 0U;
        ++g_clock_time.minute;
    }

    if (g_clock_time.minute >= 60U)
    {
        g_clock_time.minute = 0U;
        ++g_clock_time.hour;
    }

    if (g_clock_time.hour >= 24U)
    {
        g_clock_time.hour = 0U;
    }
}

static void Clock_ApplyToDisplay(void)
{
    char clock_text[9];

    clock_text[0] = (char)('0' + (g_clock_time.hour / 10U));
    clock_text[1] = (char)('0' + (g_clock_time.hour % 10U));
    clock_text[2] = '.';
    clock_text[3] = (char)('0' + (g_clock_time.minute / 10U));
    clock_text[4] = (char)('0' + (g_clock_time.minute % 10U));
    clock_text[5] = '.';
    clock_text[6] = (char)('0' + (g_clock_time.second / 10U));
    clock_text[7] = (char)('0' + (g_clock_time.second % 10U));
    clock_text[8] = '\0';

    Display_SetText(clock_text);
    LED_SetMask(0x00U);
}

static void Boot_Start(void)
{
    g_boot_stage = BOOT_STAGE_ALL_FLASH;
    g_boot_stage_start_ms = g_tick_ms;
    g_boot_finished = false;
    Boot_Update();
}

static void Boot_Update(void)
{
    uint32_t elapsed_ms = g_tick_ms - g_boot_stage_start_ms;
    bool visible = (elapsed_ms < S800_BOOT_BLINK_ON_MS);

    switch (g_boot_stage)
    {
        case BOOT_STAGE_ALL_FLASH:
            if (visible)
            {
                Display_AllOn();
                LED_SetMask(0xFFU);
            }
            else
            {
                Display_AllOff();
                LED_SetMask(0x00U);
            }

            if (elapsed_ms >= S800_BOOT_STAGE_MS)
            {
                g_boot_stage = BOOT_STAGE_STUDENT;
                g_boot_stage_start_ms = g_tick_ms;
            }
            break;

        case BOOT_STAGE_STUDENT:
            Boot_ApplyFrame(APP_STUDENT_ID_SUFFIX, visible, visible);

            if (elapsed_ms >= S800_BOOT_STAGE_MS)
            {
                g_boot_stage = BOOT_STAGE_NAME;
                g_boot_stage_start_ms = g_tick_ms;
            }
            break;

        case BOOT_STAGE_NAME:
            Boot_ApplyFrame(APP_NAME_PINYIN, visible, visible);

            if (elapsed_ms >= S800_BOOT_STAGE_MS)
            {
                g_boot_stage = BOOT_STAGE_VERSION;
                g_boot_stage_start_ms = g_tick_ms;
            }
            break;

        case BOOT_STAGE_VERSION:
            Display_SetText(APP_VERSION_TEXT);
            LED_SetMask(0x00U);

            if (elapsed_ms >= S800_BOOT_STAGE_MS)
            {
                g_boot_stage = BOOT_STAGE_DONE;
                g_boot_finished = true;
                Clock_ApplyToDisplay();
            }
            break;

        case BOOT_STAGE_DONE:
        default:
            break;
    }
}

static void Boot_ApplyFrame(const char *text, bool visible, bool leds_on)
{
    if (visible)
    {
        Display_SetText(text);
        LED_SetMask(leds_on ? 0xFFU : 0x00U);
    }
    else
    {
        Display_AllOff();
        LED_SetMask(0x00U);
    }
}

static uint8_t Encode7SegChar(char ch)
{
    switch (ToUpperAscii(ch))
    {
        case '0': return 0x3FU;
        case '1': return 0x06U;
        case '2': return 0x5BU;
        case '3': return 0x4FU;
        case '4': return 0x66U;
        case '5': return 0x6DU;
        case '6': return 0x7DU;
        case '7': return 0x07U;
        case '8': return 0x7FU;
        case '9': return 0x6FU;
        case 'A': return 0x77U;
        case 'B': return 0x7CU;
        case 'C': return 0x39U;
        case 'D': return 0x5EU;
        case 'E': return 0x79U;
        case 'F': return 0x71U;
        case 'G': return 0x3DU;
        case 'H': return 0x76U;
        case 'I': return 0x06U;
        case 'J': return 0x1EU;
        case 'K': return 0x75U;
        case 'L': return 0x38U;
        case 'M': return 0x37U;
        case 'N': return 0x54U;
        case 'O': return 0x3FU;
        case 'P': return 0x73U;
        case 'Q': return 0x67U;
        case 'R': return 0x50U;
        case 'S': return 0x6DU;
        case 'T': return 0x78U;
        case 'U': return 0x3EU;
        case 'V': return 0x1CU;
        case 'W': return 0x2AU;
        case 'X': return 0x76U;
        case 'Y': return 0x6EU;
        case 'Z': return 0x5BU;
        case '-': return 0x40U;
        case '_': return 0x08U;
        case ' ': return 0x00U;
        default:  return 0x00U;
    }
}

static char ToUpperAscii(char ch)
{
    if ((ch >= 'a') && (ch <= 'z'))
    {
        return (char)(ch - ('a' - 'A'));
    }

    return ch;
}

void SysTick_Handler(void)
{
    ++g_tick_ms;
    g_flag_1ms = 1U;

    if ((g_tick_ms % 1000U) == 0U)
    {
        g_flag_1s = 1U;
    }
}
