/* Per-board OpenBLT XCP CAN ids for moteus-controller.
 *
 * blt_conf.h redefines BOOT_COM_CAN_RX_MSG_ID / BOOT_COM_CAN_TX_MSG_ID to call the
 * functions below. OpenBLT's can.c reads those macros into locals at runtime (inside
 * CanInit / CanTransmitPacket / CanReceivePacket), so resolving them to function calls
 * needs no change to upstream can.c.
 *
 * The id is derived from the STM32 UID with the exact formula the moteus application
 * uses, so after discovering a board's application id the host can address that specific
 * board's bootloader. Single source of truth: ../firmware/include/moteus_can_id.h
 * (added to the include path by src/build.py).
 */
#include "moteus_can_id.h"

#include "stm32g4xx_hal.h"

unsigned long BootCanRxMsgId(void) { /* host -> bootloader */
  return moteus_xcp_rx_id(moteus_board_id(HAL_GetUIDw0(), HAL_GetUIDw1(), HAL_GetUIDw2()));
}

unsigned long BootCanTxMsgId(void) { /* bootloader -> host */
  return moteus_xcp_tx_id(moteus_board_id(HAL_GetUIDw0(), HAL_GetUIDw1(), HAL_GetUIDw2()));
}
