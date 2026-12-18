/*********************************************************************
 *        _       _         _
 *  _ __ | |_  _ | |  __ _ | |__   ___
 * | '__|| __|(_)| | / _` || '_ \ / __|
 * | |   | |_  _ | || (_| || |_) |\__ \
 * |_|    \__|(_)|_| \__,_||_.__/ |___/
 *
 * www.rt-labs.com
 * Copyright 2026 rt-labs AB, Sweden.
 *
 * This software is dual-licensed under GPLv3 and a commercial
 * license. See the file LICENSE.md distributed with this software for
 * full license information.
 ********************************************************************/

/**
 * @file
 * @brief M-sequence timing calculations
 *
 * Calculates M-sequence, cycle and recovery times, based on IO-Link
 * Interface Spec v1.1.3 (A.3, A.2.6 and B.1.3).
 *
 * Times are either in units of T_BIT, or encoded as a cycle time byte
 * (time base + 6-bit multiplier) per Table B.3.
 */

#ifndef IOLINK_MSEQ_TIME_H
#define IOLINK_MSEQ_TIME_H

#include "iolink_types.h"

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Calculate the time for one message exchange
 *
 * Implements the IO-Link spec eq. A.6, in units of T_BIT:
 *    t_M-sequence = (m+n)*11*T_BIT + t_A + (m-1)*t1 + (n-1)*t2
 * using the maximum bounds from A.3.4 to A.3.6 (t_A=10, t1=1, t2=3 T_BIT):
 *    t_M-sequence = 12*m + 14*n + 6   [T_BIT]
 *
 * @param m           number of octets sent by the Master
 * @param n           number of octets sent by the Device
 * @return            message exchange time, in units of T_BIT
 */
uint16_t iolink_mseq_msg_bittime (uint8_t m, uint8_t n);

/**
 * Calculate the M-sequence time for an M-sequence type
 *
 * Covers the M-sequence timing (B.1.3) for an M-sequence carrying pdin/pdout
 * octets of Process Data and od octets of On-request Data per message. The
 * on-request channel can be read or written each cycle, so both message
 * exchanges (Figures A.5 to A.14) are considered and the slower (larger)
 * one used:
 *    read:  m = 2 + pdout,      n = pdin + od + 1
 *    write: m = 2 + pdout + od, n = pdin + 1
 * where "2" is the fixed Master control octets (MC, CKT).
 *
 * @param pdin        number of octets of Process Data In
 * @param pdout       number of octets of Process Data Out
 * @param od          number of octets of On-request Data per message
 * @return            M-sequence time, in units of T_BIT
 */
uint16_t iolink_mseq_seq_bittime (uint8_t pdin, uint8_t pdout, uint8_t od);

/**
 * Convert a transmission rate mode to its bit rate
 *
 * An unknown transmission rate gives the slowest rate (COM1), so that any
 * time calculated from it errs on the long (safe) side.
 *
 * @param comrate     negotiated transmission rate
 * @return            bit rate, in bit/s
 */
uint32_t iolink_mseq_mhmode_to_rate (iolink_mhmode_t comrate);

/**
 * Encode a time in units of 0.1 ms as a Table B.3 cycle time byte
 *
 * Encodes the given time into the Table B.3 byte format (time base +
 * 6-bit multiplier), rounding up so the encoded value never undershoots
 * the requested time. Times below the smallest permissible value (0.4 ms)
 * are raised to it. Times above the largest representable value
 * (132.8 ms) are clamped to it.
 *
 * @param time_01ms   time to encode, in units of 0.1 ms
 * @return            time encoded per Table B.3
 */
uint8_t iolink_mseq_ms01_to_cycletime (uint32_t time_01ms);

/**
 * Convert a time in units of T_BIT to a Table B.3 cycle time byte
 *
 * @param comrate     negotiated transmission rate
 * @param t_bit       time, in units of T_BIT
 * @return            time encoded per Table B.3, rounded up
 */
uint8_t iolink_mseq_bittime_to_cycletime (iolink_mhmode_t comrate, uint16_t t_bit);

/**
 * Calculate the fastest cycle time an M-sequence type can achieve
 *
 * Determines the minimum cycle time the given M-sequence type can
 * physically achieve, at the given transmission rate (A.3.7, B.1.3). The
 * cycle time can never be shorter (faster) than this, regardless of what
 * is configured or reported by the Device.
 *
 * @param comrate     negotiated transmission rate
 * @param pdin        number of octets of Process Data In
 * @param pdout       number of octets of Process Data Out
 * @param od          number of octets of On-request Data per message
 * @return            fastest cycle time encoded per Table B.3
 */
uint8_t iolink_mseq_mincycle (
   iolink_mhmode_t comrate,
   uint8_t pdin,
   uint8_t pdout,
   uint8_t od);

/**
 * Get the minimum recovery time for a STARTUP/PREOPERATE M-sequence type
 *
 * Returns the minimum recovery time T_initcyc (A.3.9) the Master shall
 * observe, per Table A.7 (STARTUP) and Table A.8 (PREOPERATE):
 *    1 or 2 octets On-request Data (TYPE_0, TYPE_1_2):  100 T_BIT
 *    8 octets On-request Data (TYPE_1_V):               210 T_BIT
 *    32 octets On-request Data (TYPE_1_V):              550 T_BIT
 *
 * @param od          number of octets of On-request Data per message
 * @return            minimum recovery time, in units of T_BIT
 */
uint16_t iolink_mseq_recovery_bittime (uint8_t od);

/**
 * Calculate the recovery time for a STARTUP/PREOPERATE M-sequence type
 *
 * Calculates T_initcyc (A.3.9), the recovery time between acyclic Device
 * accesses. It is the longer of the M-sequence time and the minimum
 * recovery time of Table A.7/A.8.
 *
 * @param comrate     negotiated transmission rate
 * @param od          number of octets of On-request Data per message
 * @return            recovery time encoded per Table B.3
 */
uint8_t iolink_mseq_recoverytime (iolink_mhmode_t comrate, uint8_t od);

#ifdef __cplusplus
}
#endif

#endif /* IOLINK_MSEQ_TIME_H */
