/*
 * MotasimOS - Network Core
 * ---------------------------------------------------------------------
 * Global packet buffers and network state. All protocol layers share
 * gNetTxBuf and gNetRxBuf since only one packet is in flight at a
 * time in our polling model.
 */

#include "net.h"

uint8_t gNetTxBuf[MOS_NET_BUF_SIZE];
uint8_t gNetRxBuf[MOS_NET_BUF_SIZE];
uint8_t gNetMyIp[4] = { 10, 0, 2, 15 }; /* v86's default guest IP */
