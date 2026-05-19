/************************************************************************************//**
* \file         led.c
* \brief        LED driver source file (moteus-controller bootloader).
* \details      Mirrors openblt/Target/Demo/ARMCM4_STM32G4_Nucleo_G431RB_GCC/Boot/led.c.
*               Heartbeat pin retargeted from the Nucleo LD2 (PA5) to PC2 — the
*               general-purpose digital output the moteus firmware uses for status
*               (see firmware/src/main.cpp pinMode(PC2, OUTPUT)).
****************************************************************************************/

#include "boot.h"
#include "led.h"
#include "stm32g4xx.h"
#include "stm32g4xx_ll_bus.h"
#include "stm32g4xx_ll_gpio.h"


/****************************************************************************************
* Macro definitions
****************************************************************************************/
#define LED_GPIO_PORT      GPIOC
#define LED_GPIO_PIN       LL_GPIO_PIN_2


/****************************************************************************************
* Local data declarations
****************************************************************************************/
/** \brief Desired LED toggle interval in milliseconds. */
static blt_int16u ledBlinkIntervalMs;


/************************************************************************************//**
** \brief     Initializes the LED blink driver.
** \param     interval_ms Desired LED blink interval time in milliseconds.
****************************************************************************************/
void LedBlinkInit(blt_int16u interval_ms)
{
  LL_GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* HAL_MspInit already enables GPIOC's clock and configures PC13 as input for the
   * (currently disabled) backdoor-entry button hook. We add PC2 as a digital output here.
   */
  GPIO_InitStruct.Pin = LED_GPIO_PIN;
  GPIO_InitStruct.Mode = LL_GPIO_MODE_OUTPUT;
  GPIO_InitStruct.Speed = LL_GPIO_SPEED_FREQ_LOW;
  GPIO_InitStruct.OutputType = LL_GPIO_OUTPUT_PUSHPULL;
  GPIO_InitStruct.Pull = LL_GPIO_PULL_NO;
  LL_GPIO_Init(LED_GPIO_PORT, &GPIO_InitStruct);
  LL_GPIO_ResetOutputPin(LED_GPIO_PORT, LED_GPIO_PIN);

  ledBlinkIntervalMs = interval_ms;
} /*** end of LedBlinkInit ***/


/************************************************************************************//**
** \brief     Task function for blinking the LED at a fixed timer interval.
****************************************************************************************/
void LedBlinkTask(void)
{
  static blt_bool   ledOn = BLT_FALSE;
  static blt_int32u nextBlinkEvent = 0;

  if (TimerGet() >= nextBlinkEvent)
  {
    if (ledOn == BLT_FALSE)
    {
      ledOn = BLT_TRUE;
      LL_GPIO_SetOutputPin(LED_GPIO_PORT, LED_GPIO_PIN);
    }
    else
    {
      ledOn = BLT_FALSE;
      LL_GPIO_ResetOutputPin(LED_GPIO_PORT, LED_GPIO_PIN);
    }
    nextBlinkEvent = TimerGet() + ledBlinkIntervalMs;
  }
} /*** end of LedBlinkTask ***/


/************************************************************************************//**
** \brief     Cleans up the LED blink driver (turns the LED off). Called before handing
**            control to the user program.
****************************************************************************************/
void LedBlinkExit(void)
{
  LL_GPIO_ResetOutputPin(LED_GPIO_PORT, LED_GPIO_PIN);
} /*** end of LedBlinkExit ***/


/*********************************** end of led.c **************************************/
