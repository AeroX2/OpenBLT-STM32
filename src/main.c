/************************************************************************************//**
* \file         main.c
* \brief        OpenBLT bootloader entry point for moteus-controller (STM32G431VB).
* \details      Adapted from openblt/Target/Demo/ARMCM4_STM32G4_Nucleo_G431RB_GCC/Boot/main.c.
*               Hardware deltas from the Nucleo demo:
*                 - SystemClock_Config drives PLL from HSI (no HSE crystal on this board) at
*                   170 MHz, matching BOOT_CPU_SYSTEM_SPEED_KHZ in blt_conf.h and the moteus
*                   firmware's runtime clock.
*                 - FDCAN1 RX/TX are on PA11/PA12 AF9 (Nucleo demo uses PB8/PB9). Update the
*                   pin block in HAL_MspInit if your board routes FDCAN1 elsewhere.
*                 - LED GPIO config is omitted here; see led.c for any board heartbeat.
*****************************************************************************************/

#include "boot.h"
#include "boot_session.h"
#include "stm32g4xx.h"
#include "stm32g4xx_ll_pwr.h"
#include "stm32g4xx_ll_rcc.h"
#include "stm32g4xx_ll_bus.h"
#include "stm32g4xx_ll_system.h"
#include "stm32g4xx_ll_utils.h"
#include "stm32g4xx_ll_gpio.h"


/****************************************************************************************
* Function prototypes
****************************************************************************************/
static void Init(void);
static void SystemClock_Config(void);


/************************************************************************************//**
** \brief     Entry point. Initializes the MCU, then enters the bootloader's task loop.
** \return    Program return code.
****************************************************************************************/
int main(void)
{
  Init();
  BootInit();

  while (1)
  {
    BootTask();
    BootSessionTask();
  }

  return 0;
} /*** end of main ***/


/************************************************************************************//**
** \brief     Brings the HAL up and applies the project's system clock configuration.
****************************************************************************************/
static void Init(void)
{
  HAL_Init();
  SystemClock_Config();
} /*** end of Init ***/


/************************************************************************************//**
** \brief     Drives the PLL from HSI to 170 MHz (Range 1 Boost, 4 wait states).
**            HSI=16 MHz -> /M=4 -> *N=85 -> /R=2 -> SYSCLK=170 MHz. PCLK1=PCLK2=170 MHz.
**            FDCAN kernel clock = PCLK1 so OpenBLT's CAN bit timing math (which assumes
**            BOOT_CPU_SYSTEM_SPEED_KHZ from blt_conf.h) lines up with the actual peripheral
**            clock.
****************************************************************************************/
static void SystemClock_Config(void)
{
  /* Flash latency for 170 MHz @ Range 1 Boost: 4 WS. */
  LL_FLASH_SetLatency(LL_FLASH_LATENCY_4);
  while (LL_FLASH_GetLatency() != LL_FLASH_LATENCY_4)
  {
    ;
  }

  /* Range 1 Boost mode for 170 MHz operation. */
  LL_PWR_EnableRange1BoostMode();

  /* Enable HSI as the PLL source (no HSE crystal on this board). */
  LL_RCC_HSI_Enable();
  while (LL_RCC_HSI_IsReady() != 1)
  {
    ;
  }

  /* Configure and enable the main PLL: HSI / 4 * 85 / 2 = 170 MHz on PLL_R. */
  LL_RCC_PLL_ConfigDomain_SYS(LL_RCC_PLLSOURCE_HSI, LL_RCC_PLLM_DIV_4, 85, LL_RCC_PLLR_DIV_2);
  LL_RCC_PLL_EnableDomain_SYS();
  LL_RCC_PLL_Enable();
  while (LL_RCC_PLL_IsReady() != 1)
  {
    ;
  }

  /* Switch SYSCLK to PLL. Step the AHB prescaler through /2 for the 1us intermediate-speed
   * transition required by the reference manual when going from <80 MHz to >=80 MHz.
   */
  LL_RCC_SetAHBPrescaler(LL_RCC_SYSCLK_DIV_2);
  LL_RCC_SetSysClkSource(LL_RCC_SYS_CLKSOURCE_PLL);
  while (LL_RCC_GetSysClkSource() != LL_RCC_SYS_CLKSOURCE_STATUS_PLL)
  {
    ;
  }

  /* >=1us delay at intermediate speed before raising AHB to the final divider. */
  for (__IO uint32_t i = (170U >> 1); i != 0U; i--)
  {
    ;
  }

  LL_RCC_SetAHBPrescaler(LL_RCC_SYSCLK_DIV_1);
  LL_RCC_SetAPB1Prescaler(LL_RCC_APB1_DIV_1);
  LL_RCC_SetAPB2Prescaler(LL_RCC_APB2_DIV_1);

  LL_SetSystemCoreClock(BOOT_CPU_SYSTEM_SPEED_KHZ * 1000U);
  if (HAL_InitTick(TICK_INT_PRIORITY) != HAL_OK)
  {
    ASSERT_RT(BLT_FALSE);
  }

  /* FDCAN kernel clock sourced from PCLK1 (170 MHz). */
  LL_RCC_SetFDCANClockSource(LL_RCC_FDCAN_CLKSOURCE_PCLK1);
} /*** end of SystemClock_Config ***/


/************************************************************************************//**
** \brief     System-level MSP init (called from HAL_Init): enable peripheral clocks and
**            configure pin muxing for the bootloader's communication interfaces.
****************************************************************************************/
void HAL_MspInit(void)
{
  LL_GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* SYSCFG and PWR clocks. */
  LL_APB2_GRP1_EnableClock(LL_APB2_GRP1_PERIPH_SYSCFG);
  LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_PWR);
  /* Release UCPD dead-battery pull-ups so PB4/PB6 are usable as plain GPIO. */
  LL_PWR_DisableUCPDDeadBattery();

  /* GPIO port clocks. */
  LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOA);
  LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOB);
  LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOC);

#if (BOOT_COM_CAN_ENABLE > 0)
  /* FDCAN1 peripheral clock. */
  LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_FDCAN);
  /* FDCAN1 RX = PA11, TX = PA12, AF9. (Nucleo demo routes FDCAN1 to PB8/PB9; the
   * moteus-controller uses the alternate PA pair.) */
  GPIO_InitStruct.Pin = LL_GPIO_PIN_11 | LL_GPIO_PIN_12;
  GPIO_InitStruct.Mode = LL_GPIO_MODE_ALTERNATE;
  GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_VERY_HIGH;
  GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
  GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
  GPIO_InitStruct.Alternate = LL_GPIO_AF_9;
  LL_GPIO_Init(GPIOA, &GPIO_InitStruct);
#endif
} /*** end of HAL_MspInit ***/


/************************************************************************************//**
** \brief     System-level MSP de-init (called from HAL_DeInit before handing control to the
**            user application): reset RCC + GPIO + peripheral clocks to a near-reset state.
****************************************************************************************/
void HAL_MspDeInit(void)
{
  /* Reset RCC to HSI default. */
  LL_RCC_DeInit();

  /* Reset GPIO banks the bootloader touched. */
  LL_GPIO_DeInit(GPIOA);
  LL_GPIO_DeInit(GPIOB);
  LL_GPIO_DeInit(GPIOC);

#if (BOOT_COM_CAN_ENABLE > 0)
  LL_APB1_GRP1_DisableClock(LL_APB1_GRP1_PERIPH_FDCAN);
#endif
  LL_AHB2_GRP1_DisableClock(LL_AHB2_GRP1_PERIPH_GPIOA);
  LL_AHB2_GRP1_DisableClock(LL_AHB2_GRP1_PERIPH_GPIOB);
  LL_AHB2_GRP1_DisableClock(LL_AHB2_GRP1_PERIPH_GPIOC);

  /* Re-enable UCPD dead-battery pull-ups (reset state). */
  LL_PWR_EnableUCPDDeadBattery();
  LL_APB1_GRP1_DisableClock(LL_APB1_GRP1_PERIPH_PWR);
  LL_APB2_GRP1_DisableClock(LL_APB2_GRP1_PERIPH_SYSCFG);
} /*** end of HAL_MspDeInit ***/


/************************************************************************************//**
** \brief     SysTick handler. HAL_Init enables SysTick before TimerInit() reconfigures it;
**            without this stub, a stray pre-TimerInit SysTick would land in the default
**            (infinite-loop) handler from the startup file.
****************************************************************************************/
void SysTick_Handler(void)
{
  /* nothing to do */
} /*** end of SysTick_Handler ***/


/*********************************** end of main.c *************************************/
