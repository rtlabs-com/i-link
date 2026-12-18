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

#include <gtest/gtest.h>

#include "iolink_mseq_time.h"

TEST (MseqTime, msg_bittime)
{
   // 12*m + 14*n + 6
   EXPECT_EQ (6 + 12 + 14, iolink_mseq_msg_bittime (1, 1));
   EXPECT_EQ (24 + 28 + 6, iolink_mseq_msg_bittime (2, 2));
   EXPECT_EQ (12 * 34 + 14 * 33 + 6, iolink_mseq_msg_bittime (34, 33));
}

TEST (MseqTime, seq_bittime_type0)
{
   // TYPE_0: read m=2 n=2 -> 58, write m=3 n=1 -> 56
   EXPECT_EQ (58, iolink_mseq_seq_bittime (0, 0, 1));
}

TEST (MseqTime, seq_bittime_type1_v)
{
   // read m=2 n=9 -> 156, write m=10 n=1 -> 140
   EXPECT_EQ (156, iolink_mseq_seq_bittime (0, 0, 8));
   // read m=2 n=33 -> 492, write m=34 n=1 -> 428
   EXPECT_EQ (492, iolink_mseq_seq_bittime (0, 0, 32));
}

TEST (MseqTime, seq_bittime_with_process_data)
{
   // pdout=4, od=2: read m=6 n=3 -> 120, write m=8 n=1 -> 116
   EXPECT_EQ (120, iolink_mseq_seq_bittime (0, 4, 2));
   // pdin=2, pdout=2, od=1: read m=4 n=4 -> 110, write m=5 n=3 -> 108
   EXPECT_EQ (110, iolink_mseq_seq_bittime (2, 2, 1));
   // od=0: read and write are identical, m=2 n=1 -> 44
   EXPECT_EQ (44, iolink_mseq_seq_bittime (0, 0, 0));
}

TEST (MseqTime, mhmode_to_rate)
{
   EXPECT_EQ (4800u, iolink_mseq_mhmode_to_rate (IOLINK_MHMODE_COM1));
   EXPECT_EQ (38400u, iolink_mseq_mhmode_to_rate (IOLINK_MHMODE_COM2));
   EXPECT_EQ (230400u, iolink_mseq_mhmode_to_rate (IOLINK_MHMODE_COM3));
   // Unknown rates use the slowest rate
   EXPECT_EQ (4800u, iolink_mseq_mhmode_to_rate (IOLINK_MHMODE_COMLOST));
}

TEST (MseqTime, ms01_to_cycletime_base00)
{
   // Below 0.4 ms is raised to 0.4 ms (Table B.3)
   EXPECT_EQ (4, iolink_mseq_ms01_to_cycletime (0));
   EXPECT_EQ (4, iolink_mseq_ms01_to_cycletime (3));
   EXPECT_EQ (4, iolink_mseq_ms01_to_cycletime (4));
   EXPECT_EQ (5, iolink_mseq_ms01_to_cycletime (5));
   EXPECT_EQ (63, iolink_mseq_ms01_to_cycletime (63));
}

TEST (MseqTime, ms01_to_cycletime_base01)
{
   // 6.4 ms + multiplier * 0.4 ms, rounded up
   EXPECT_EQ (0x40, iolink_mseq_ms01_to_cycletime (64));
   EXPECT_EQ (0x41, iolink_mseq_ms01_to_cycletime (65));
   EXPECT_EQ (0x41, iolink_mseq_ms01_to_cycletime (68));
   EXPECT_EQ (0x42, iolink_mseq_ms01_to_cycletime (69));
   EXPECT_EQ (0x7F, iolink_mseq_ms01_to_cycletime (316));
}

TEST (MseqTime, ms01_to_cycletime_base10)
{
   // 31.7 to 32.0 ms rounds up to base 10, multiplier 0
   EXPECT_EQ (0x80, iolink_mseq_ms01_to_cycletime (317));
   EXPECT_EQ (0x80, iolink_mseq_ms01_to_cycletime (320));
   // 32.0 ms + multiplier * 1.6 ms, rounded up
   EXPECT_EQ (0x81, iolink_mseq_ms01_to_cycletime (321));
   EXPECT_EQ (0x81, iolink_mseq_ms01_to_cycletime (336));
   EXPECT_EQ (0x82, iolink_mseq_ms01_to_cycletime (337));
   EXPECT_EQ (0xBF, iolink_mseq_ms01_to_cycletime (1328));
}

TEST (MseqTime, ms01_to_cycletime_clamped)
{
   EXPECT_EQ (0xBF, iolink_mseq_ms01_to_cycletime (1329));
   EXPECT_EQ (0xBF, iolink_mseq_ms01_to_cycletime (100000));
}

TEST (MseqTime, bittime_to_cycletime)
{
   // 58 T_BIT at 4800 bit/s = 12.08 ms -> 12.4 ms (base 01, mult 15)
   EXPECT_EQ (0x4F, iolink_mseq_bittime_to_cycletime (IOLINK_MHMODE_COM1, 58));
   // 58 T_BIT at 38400 bit/s = 1.51 ms -> 1.6 ms
   EXPECT_EQ (16, iolink_mseq_bittime_to_cycletime (IOLINK_MHMODE_COM2, 58));
   // 58 T_BIT at 230400 bit/s = 0.25 ms -> 0.4 ms (minimum)
   EXPECT_EQ (4, iolink_mseq_bittime_to_cycletime (IOLINK_MHMODE_COM3, 58));
   // Exact: 48 T_BIT at 4800 bit/s = 10.0 ms (base 01, mult 9)
   EXPECT_EQ (0x49, iolink_mseq_bittime_to_cycletime (IOLINK_MHMODE_COM1, 48));
}

TEST (MseqTime, mincycle)
{
   // TYPE_2_1 (1 octet PDIn, 1 octet OD): 72 T_BIT at COM2 = 1.875 -> 1.9 ms
   EXPECT_EQ (19, iolink_mseq_mincycle (IOLINK_MHMODE_COM2, 1, 0, 1));
   EXPECT_EQ (4, iolink_mseq_mincycle (IOLINK_MHMODE_COM3, 0, 0, 1));
}

TEST (MseqTime, recovery_bittime_table_a8)
{
   EXPECT_EQ (100, iolink_mseq_recovery_bittime (1));
   EXPECT_EQ (100, iolink_mseq_recovery_bittime (2));
   EXPECT_EQ (210, iolink_mseq_recovery_bittime (8));
   EXPECT_EQ (550, iolink_mseq_recovery_bittime (32));
}

TEST (MseqTime, recoverytime)
{
   // TYPE_0: 100 T_BIT (Table A.8) dominates the 58 T_BIT M-sequence
   // COM1: 20.83 ms -> 21.2 ms (base 01, mult 37)
   EXPECT_EQ (0x65, iolink_mseq_recoverytime (IOLINK_MHMODE_COM1, 1));
   // COM2: 2.604 ms -> 2.7 ms
   EXPECT_EQ (27, iolink_mseq_recoverytime (IOLINK_MHMODE_COM2, 1));
   // COM3: 0.434 ms -> 0.5 ms
   EXPECT_EQ (5, iolink_mseq_recoverytime (IOLINK_MHMODE_COM3, 1));

   // TYPE_1_V 8 octets: 210 T_BIT at COM3 = 0.911 ms -> 1.0 ms
   EXPECT_EQ (10, iolink_mseq_recoverytime (IOLINK_MHMODE_COM3, 8));
   // TYPE_1_V 32 octets: 550 T_BIT at COM3 = 2.387 ms -> 2.4 ms
   EXPECT_EQ (24, iolink_mseq_recoverytime (IOLINK_MHMODE_COM3, 32));
}
