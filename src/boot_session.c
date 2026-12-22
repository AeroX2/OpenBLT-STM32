#include "boot.h"
#include "boot_session.h"

static blt_int32u lastActivity;
static blt_bool flashTouched;

/* Let OpenBLT handle CONNECT unchanged. Report the board release via standard
 * XCP GET_ID type 0, mode 1 (ASCII identifier inline in the CAN-FD reply). */
blt_bool XcpPacketReceivedHook(blt_int8u *data, blt_int8u len)
{
  if (len == 0u)
  {
    return BLT_TRUE;
  }
  if (XcpIsConnected() == BLT_FALSE)
  {
    if (data[0] == XCP_CMD_CONNECT)
    {
      lastActivity = TimerGet();
    }
    return BLT_FALSE;
  }

  /* Repeated blind CONNECT probes must not keep a lost handshake alive. */
  if (data[0] != XCP_CMD_CONNECT)
  {
    lastActivity = TimerGet();
  }
  switch (data[0])
  {
    case XCP_CMD_GET_ID:
      if ((len >= 2u) && (data[1] == 0u))
      {
        static const char id[] = "moteus-controller BL " BOARD_BOOT_VERSION;
        static blt_int8u reply[BOOT_COM_CAN_TX_MAX_DATA];
        _Static_assert(sizeof(id) - 1u + 8u <= sizeof(reply), "GET_ID exceeds CAN FD frame");
        reply[0] = XCP_PID_RES;
        reply[1] = 1u;
        XcpSetOrderedLong(sizeof(id) - 1u, &reply[4]);
        for (unsigned i = 0; i < sizeof(id) - 1u; ++i)
        {
          reply[8u + i] = (blt_int8u)id[i];
        }
        ComTransmitPacket(reply, 8u + sizeof(id) - 1u);
        return BLT_TRUE;
      }
      break;
    case XCP_CMD_PROGRAM_CLEAR:
    case XCP_CMD_PROGRAM:
    case XCP_CMD_PROGRAM_MAX:
    case XCP_CMD_DOWNLOAD:
    case XCP_CMD_DOWLOAD_MAX:
      /* Never time out into a potentially partial image, even after reconnect. */
      flashTouched = BLT_TRUE;
      break;
  }
  return BLT_FALSE;
}

/* Called only between BootTask iterations, never inside a flash operation. */
void BootSessionTask(void)
{
  if (!flashTouched && XcpIsConnected() &&
      ((blt_int32u)(TimerGet() - lastActivity) >= BOOT_SESSION_IDLE_MS))
  {
    XcpInit();
    /* Use OpenBLT's normal application validity checks and handover. */
    BackDoorCheck();
  }
}
