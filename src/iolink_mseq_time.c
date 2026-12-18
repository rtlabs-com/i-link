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

#include "iolink_mseq_time.h"
#include "iolink_options.h"
#include "osal_log.h"

uint16_t iolink_mseq_msg_bittime (uint8_t m, uint8_t n)
{
   return (uint16_t)(12u * m + 14u * n + 6u);
}

uint16_t iolink_mseq_seq_bittime (uint8_t pdin, uint8_t pdout, uint8_t od)
{
   uint16_t t_read =
      iolink_mseq_msg_bittime ((uint8_t)(2u + pdout), (uint8_t)(pdin + od + 1u));
   uint16_t t_write =
      iolink_mseq_msg_bittime ((uint8_t)(2u + pdout + od), (uint8_t)(pdin + 1u));

   return (t_read > t_write) ? t_read : t_write;
}

uint32_t iolink_mseq_mhmode_to_rate (iolink_mhmode_t comrate)
{
   switch (comrate)
   {
   case IOLINK_MHMODE_COM1:
      return 4800;
   case IOLINK_MHMODE_COM2:
      return 38400;
   case IOLINK_MHMODE_COM3:
      return 230400;
   default:
      LOG_WARNING (
         IOLINK_SM_LOG,
         "SM: Unknown transmission rate %d, assuming COM1\n",
         (int)comrate);
      return 4800;
   }
}

uint8_t iolink_mseq_ms01_to_cycletime (uint32_t time_01ms)
{
   if (time_01ms <= 63u)
   {
      /* base 00: 0.1 ms steps, 0.4 ms to 6.3 ms (Table B.3) */
      return (uint8_t)((time_01ms < 4u) ? 4u : time_01ms);
   }

   if (time_01ms <= 316u)
   {
      /* base 01: 6.4 ms + multiplier * 0.4 ms, up to 31.6 ms */
      uint32_t multiplier = (time_01ms - 64u + 3u) / 4u;
      return (uint8_t)(0x40 | multiplier);
   }

   if (time_01ms <= 1328u)
   {
      /* base 10: 32.0 ms + multiplier * 1.6 ms, up to 132.8 ms */
      uint32_t diff       = (time_01ms > 320u) ? (time_01ms - 320u) : 0u;
      uint32_t multiplier = (diff + 15u) / 16u;
      return (uint8_t)(0x80 | multiplier);
   }

   LOG_WARNING (
      IOLINK_SM_LOG,
      "SM: M-sequence cycle time exceeds MasterCycleTime range, "
      "clamping to maximum\n");
   return 0xBF; /* base 10, multiplier 63: 132.8 ms, the maximum */
}

uint8_t iolink_mseq_bittime_to_cycletime (iolink_mhmode_t comrate, uint16_t t_bit)
{
   uint32_t rate_bps = iolink_mseq_mhmode_to_rate (comrate);
   uint32_t t_01ms   = ((uint32_t)t_bit * 10000u + rate_bps - 1u) / rate_bps;
   return iolink_mseq_ms01_to_cycletime (t_01ms);
}

uint8_t iolink_mseq_mincycle (
   iolink_mhmode_t comrate,
   uint8_t pdin,
   uint8_t pdout,
   uint8_t od)
{
   return iolink_mseq_bittime_to_cycletime (
      comrate,
      iolink_mseq_seq_bittime (pdin, pdout, od));
}

uint16_t iolink_mseq_recovery_bittime (uint8_t od)
{
   if (od <= 2u)
   {
      return 100u; /* TYPE_0, TYPE_1_2 */
   }
   if (od <= 8u)
   {
      return 210u; /* TYPE_1_V, 8 octets */
   }
   return 550u; /* TYPE_1_V, 32 octets */
}

uint8_t iolink_mseq_recoverytime (iolink_mhmode_t comrate, uint8_t od)
{
   uint16_t t_seq = iolink_mseq_seq_bittime (0, 0, od);
   uint16_t t_min = iolink_mseq_recovery_bittime (od);

   return iolink_mseq_bittime_to_cycletime (
      comrate,
      (t_seq > t_min) ? t_seq : t_min);
}
