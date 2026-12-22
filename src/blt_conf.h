/************************************************************************************//**
* \file         blt_conf.h
* \brief        OpenBLT configuration for moteus-controller (STM32G431VB).
* \details      Mirrors openblt/Target/Demo/ARMCM4_STM32G4_Nucleo_G431RB_GCC/Boot/blt_conf.h.
*               Hardware-specific deltas from that demo:
*                 - BOOT_CPU_XTAL_SPEED_KHZ reflects the HSI (16 MHz); this board has no HSE.
*                 - BOOT_CPU_SYSTEM_SPEED_KHZ = 170 000; SystemClock_Config in main.c sets
*                   the actual PLL to match.
*                 - CAN-FD is enabled with 1 Mbit/s without BRS (matches the
*                   moteus application's fdcanusb pipe and openblt_host_upload.py).
*                 - RS232 disabled (no UART pin pair is routed for bootloader use on this board).
*                 - Custom flash layout (src/flash_layout.c) reserves 20 KB for the bootloader
*                   and keeps the final 4 KB flash page for application data.
*                 - PC13 push-button hook from hooks.c is gated off because the moteus board
*                   does not have a Nucleo-style user button.
****************************************************************************************/
#ifndef BLT_CONF_H
#define BLT_CONF_H

/****************************************************************************************
*   C P U   D R I V E R   C O N F I G U R A T I O N
****************************************************************************************/
/** \brief Frequency of the internal HSI oscillator in kHz (no HSE crystal on this board). */
#define BOOT_CPU_XTAL_SPEED_KHZ          (16000)
/** \brief Sysclk in kHz. Must match SystemClock_Config() in main.c so CAN bit timing is sane. */
#define BOOT_CPU_SYSTEM_SPEED_KHZ        (170000)
/** \brief Little-endian. */
#define BOOT_CPU_BYTE_ORDER_MOTOROLA     (0)
/** \brief No Nucleo pushbutton on this board; never gate the user-program start. */
#define BOOT_CPU_USER_PROGRAM_START_HOOK (0)

/****************************************************************************************
*   C O M M U N I C A T I O N   I N T E R F A C E
****************************************************************************************/
#define BOOT_COM_CAN_ENABLE              (1)
#define BOOT_COM_CAN_BAUDRATE            (1000000)
/* Per-board XCP ids, resolved at runtime from the STM32 UID so multiple boards can share
 * one CAN bus without their bootloaders colliding. can.c reads these macros into locals
 * inside CanInit / CanTransmitPacket / CanReceivePacket at runtime, so resolving them to
 * function calls is safe (no upstream can.c change). Implemented in src/board_can_id.c;
 * formula shared with the moteus app via ../firmware/include/moteus_can_id.h.
 * Legacy fixed ids were TX=0x7E1, RX=0x667 (i.e. slots 0xE1 / 0x67 under this scheme). */
extern unsigned long BootCanTxMsgId(void);  /* bootloader -> host (0x7xx) */
extern unsigned long BootCanRxMsgId(void);  /* host -> bootloader (0x6xx) */
#define BOOT_COM_CAN_TX_MSG_ID           (BootCanTxMsgId())
#define BOOT_COM_CAN_RX_MSG_ID           (BootCanRxMsgId())
#define BOOT_COM_CAN_TX_MAX_DATA         (64)
#define BOOT_COM_CAN_RX_MAX_DATA         (64)
#define BOOT_COM_CAN_FD_ENABLE           (1)
/* OpenBLT uses zero to keep CAN FD at the MAX3051 nominal rate. */
#define BOOT_COM_CAN_FD_BRS_BAUDRATE     (0)
#define BOOT_COM_CAN_CHANNEL_INDEX       (0)

#define BOOT_COM_RS232_ENABLE            (0)

/****************************************************************************************
*   B A C K D O O R   E N T R Y
****************************************************************************************/
#define BOOT_BACKDOOR_HOOKS_ENABLE       (0)
/** \brief ms after reset that the bootloader stays active before jumping to the user
 *         program (OpenBLT default is 500). Long enough that the host has time to send
 *         the first XCP connect frame over fdcanusb.
 */
#define BOOT_BACKDOOR_ENTRY_TIMEOUT_MS   (3000)

/****************************************************************************************
*   N V M
****************************************************************************************/
#define BOOT_NVM_HOOKS_ENABLE            (0)
#define BOOT_NVM_SIZE_KB                 (128)
#define BOOT_NVM_CHECKSUM_HOOKS_ENABLE   (0)
/** \brief Project provides flashLayout[] in src/flash_layout.c (20 KB reserved, last
 *         4 KB page excluded).
 */
#define BOOT_FLASH_CUSTOM_LAYOUT_ENABLE  (1)

/****************************************************************************************
*   W A T C H D O G
****************************************************************************************/
#define BOOT_COP_HOOKS_ENABLE            (1)

/****************************************************************************************
*   E V E N T S   /   X C P
****************************************************************************************/
#define BOOT_EVENTS_ENABLE               (0)
#define BOOT_XCP_SEED_KEY_ENABLE         (0)
#define BOOT_XCP_PACKET_RECEIVED_HOOK    (1)

#endif /* BLT_CONF_H */
