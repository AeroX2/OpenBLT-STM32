/************************************************************************************//**
* \file         flash_layout.c
* \brief        Custom flashLayout[] for the moteus-controller (BOOT_FLASH_CUSTOM_LAYOUT_ENABLE=1).
* \details      Bootloader is linked at 0x08000000 with a 20 KB reserved region
*               (see STM32G431VBTX_BL.ld). User firmware starts at 0x08005000; the final
*               4 KB page (0x0801F000) is reserved for application-managed storage and
*               must not be touched by OpenBLT erase/program operations.
*               This file is #included by openblt/Target/Source/ARMCM4_STM32G4/flash.c
*               via the C preprocessor — it is NOT compiled as its own translation unit
*               (excluded in platformio.ini build_src_filter).
*               Upstream reference (different boot size): ../openblt/Target/Demo/ARMCM4_STM32G4_Nucleo_G431RB_GCC/Boot/flash_layout.c
* \internal
****************************************************************************************/

static const tFlashSector flashLayout[] =
{
  { 0x08005000, 0x01000 },
  { 0x08006000, 0x01000 },
  { 0x08007000, 0x01000 },
  { 0x08008000, 0x04000 },
  { 0x0800C000, 0x04000 },
  { 0x08010000, 0x04000 },
  { 0x08014000, 0x04000 },
  { 0x08018000, 0x04000 },
  /* Last programmable block stops before 0x0801F000 (final 4 KB page reserved). */
  { 0x0801C000, 0x03000 },
};
