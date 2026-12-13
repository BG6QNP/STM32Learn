/*
 * 板级初始化
 *
 * 负责：HAL、72 MHz 时钟、PC13 LED、I2C1/I2C2、OLED。
 * 不包含 MPU6050 和显示逻辑。
 */

#include "board.h"
#include "ssd1306.h"

#define LED_PIN_NUM 13U

/* SSD1306 驱动的 OLED I2C 地址（8 位格式） */
uint16_t ssd1306_i2c_addr = (0x3C << 1);

I2C_HandleTypeDef hi2c1;
I2C_HandleTypeDef hi2c2;

static void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_I2C1_Init(void);
static void MX_I2C2_Init(void);
static uint8_t OLED_FindAddress(void);
static void Board_ErrorBlink(void) __attribute__((noreturn));

void Board_Init(void)
{
    HAL_Init();

    /* 72 MHz（HSE 8 MHz），失败时退回内部 8 MHz */
    SystemClock_Config();

    MX_GPIO_Init();
    MX_I2C1_Init();
    MX_I2C2_Init();

    /* 探测 OLED 地址，只支持常见的 0x3C / 0x3D */
    if (OLED_FindAddress() == 0U)
    {
        Board_ErrorBlink();
    }

    ssd1306_Init();
}

void Board_LedToggle(void)
{
    GPIOC->ODR ^= (1UL << LED_PIN_NUM);
}

/* PC13 板载 LED：推挽输出，低电平点亮 */
static void MX_GPIO_Init(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_IOPCEN;

    /* 先输出高电平，避免上电瞬间闪一下 */
    GPIOC->BSRR = GPIO_BSRR_BS13;
    GPIOC->CRH = (GPIOC->CRH & ~(0xFU << 20)) | (0x2U << 20);
}

/* I2C1: PB6=SCL, PB7=SDA, 400 kHz */
static void MX_I2C1_Init(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_IOPBEN;
    GPIOB->CRL = (GPIOB->CRL & ~(0xFFU << 24)) | (0xFFU << 24);
    RCC->APB1ENR |= RCC_APB1ENR_I2C1EN;

    hi2c1.Instance              = I2C1;
    hi2c1.Init.ClockSpeed       = 400000U;
    hi2c1.Init.DutyCycle        = I2C_DUTYCYCLE_2;
    hi2c1.Init.OwnAddress1      = 0U;
    hi2c1.Init.AddressingMode   = I2C_ADDRESSINGMODE_7BIT;
    hi2c1.Init.DualAddressMode  = I2C_DUALADDRESS_DISABLE;
    hi2c1.Init.OwnAddress2      = 0U;
    hi2c1.Init.GeneralCallMode  = I2C_GENERALCALL_DISABLE;
    hi2c1.Init.NoStretchMode    = I2C_NOSTRETCH_DISABLE;

    if (HAL_I2C_Init(&hi2c1) != HAL_OK)
    {
        Board_ErrorBlink();
    }
}

/* I2C2: PB10=SCL, PB11=SDA, 400 kHz */
static void MX_I2C2_Init(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_IOPBEN;
    GPIOB->CRH = (GPIOB->CRH & ~(0xFFU << 8)) | (0xFFU << 8);
    RCC->APB1ENR |= RCC_APB1ENR_I2C2EN;

    hi2c2.Instance              = I2C2;
    hi2c2.Init.ClockSpeed       = 400000U;
    hi2c2.Init.DutyCycle        = I2C_DUTYCYCLE_2;
    hi2c2.Init.OwnAddress1      = 0U;
    hi2c2.Init.AddressingMode   = I2C_ADDRESSINGMODE_7BIT;
    hi2c2.Init.DualAddressMode  = I2C_DUALADDRESS_DISABLE;
    hi2c2.Init.OwnAddress2      = 0U;
    hi2c2.Init.GeneralCallMode  = I2C_GENERALCALL_DISABLE;
    hi2c2.Init.NoStretchMode    = I2C_NOSTRETCH_DISABLE;

    if (HAL_I2C_Init(&hi2c2) != HAL_OK)
    {
        Board_ErrorBlink();
    }
}

static uint8_t OLED_FindAddress(void)
{
    static const uint8_t candidates[] = {0x3C, 0x3D};

    for (uint32_t i = 0U; i < sizeof(candidates) / sizeof(candidates[0]); i++)
    {
        if (HAL_I2C_IsDeviceReady(&hi2c2, (uint16_t)(candidates[i] << 1),
                                  3U, 100U) == HAL_OK)
        {
            ssd1306_i2c_addr = (uint16_t)(candidates[i] << 1);
            return candidates[i];
        }
    }
    return 0U;
}

static void Board_ErrorBlink(void)
{
    while (1)
    {
        Board_LedToggle();
        HAL_Delay(100);
    }
}

/* 优先 HSE 8 MHz -> PLL x9 -> 72 MHz；失败回退 HSI 8 MHz */
static void SystemClock_Config(void)
{
    uint32_t timeout;
    uint8_t hse_ready = 0U;

    RCC->CR |= RCC_CR_HSEON;
    for (timeout = 0U; timeout < 0x50000U; timeout++)
    {
        if ((RCC->CR & RCC_CR_HSERDY) != 0U)
        {
            hse_ready = 1U;
            break;
        }
    }

    if (hse_ready != 0U)
    {
        FLASH->ACR = FLASH_ACR_PRFTBE | FLASH_ACR_LATENCY_2;

        RCC->CFGR = (RCC->CFGR & ~(RCC_CFGR_SW | RCC_CFGR_HPRE | RCC_CFGR_PPRE1 |
                                   RCC_CFGR_PPRE2 | RCC_CFGR_PLLSRC |
                                   RCC_CFGR_PLLXTPRE | RCC_CFGR_PLLMULL)) |
                    RCC_CFGR_PLLSRC | RCC_CFGR_PLLMULL9 |
                    RCC_CFGR_HPRE_DIV1 | RCC_CFGR_PPRE1_DIV2 | RCC_CFGR_PPRE2_DIV1;

        RCC->CR |= RCC_CR_PLLON;
        for (timeout = 0U; timeout < 0x50000U; timeout++)
        {
            if ((RCC->CR & RCC_CR_PLLRDY) != 0U)
            {
                break;
            }
        }

        if ((RCC->CR & RCC_CR_PLLRDY) != 0U)
        {
            RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_SW) | RCC_CFGR_SW_PLL;
            for (timeout = 0U; timeout < 0x50000U; timeout++)
            {
                if ((RCC->CFGR & RCC_CFGR_SWS) == RCC_CFGR_SWS_PLL)
                {
                    SystemCoreClock = 72000000U;
                    HAL_InitTick(TICK_INT_PRIORITY);
                    return;
                }
            }
        }
    }

    RCC->CR |= RCC_CR_HSION;
    while ((RCC->CR & RCC_CR_HSIRDY) == 0U)
    {
    }

    RCC->CFGR = (RCC->CFGR & ~(RCC_CFGR_SW | RCC_CFGR_HPRE | RCC_CFGR_PPRE1 |
                               RCC_CFGR_PPRE2 | RCC_CFGR_PLLSRC |
                               RCC_CFGR_PLLXTPRE | RCC_CFGR_PLLMULL)) |
                RCC_CFGR_HPRE_DIV1 | RCC_CFGR_PPRE1_DIV1 | RCC_CFGR_PPRE2_DIV1;

    while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_HSI)
    {
    }

    RCC->CR &= ~(RCC_CR_PLLON | RCC_CR_HSEON);
    FLASH->ACR = FLASH_ACR_PRFTBE | FLASH_ACR_LATENCY_0;
    SystemCoreClock = 8000000U;
    HAL_InitTick(TICK_INT_PRIORITY);
}
