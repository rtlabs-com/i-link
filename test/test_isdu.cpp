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

#include "iolink_isdu.h"

#include <string.h> /* memcpy */

/* I-Service/Length octets for Device responses */
#define READ_POS(len)                                                          \
   ((uint8_t)((IOL_ISERVICE_DEVICE_READ_RESPONSE_POS << 4) | (len)))
#define READ_NEG(len)                                                          \
   ((uint8_t)((IOL_ISERVICE_DEVICE_READ_RESPONSE_NEG << 4) | (len)))
#define WRITE_POS(len)                                                         \
   ((uint8_t)((IOL_ISERVICE_DEVICE_WRITE_RESPONSE_POS << 4) | (len)))
#define WRITE_NEG(len)                                                         \
   ((uint8_t)((IOL_ISERVICE_DEVICE_WRITE_RESPONSE_NEG << 4) | (len)))

TEST (IsduTest, checksum)
{
   const uint8_t isdu[] = {READ_POS (4), 0x12, 0x34, 0x00};
   uint8_t complete[4];

   EXPECT_EQ (0, iolink_isdu_checksum (isdu, 0));
   EXPECT_EQ (READ_POS (4) ^ 0x12 ^ 0x34, iolink_isdu_checksum (isdu, 3));

   // A complete ISDU, including its checksum, gives 0
   memcpy (complete, isdu, sizeof (complete));
   complete[3] = iolink_isdu_checksum (complete, 3);
   EXPECT_EQ (0, iolink_isdu_checksum (complete, sizeof (complete)));
}

TEST (IsduTest, iservice)
{
   const uint8_t read_pos[]  = {READ_POS (3)};
   const uint8_t write_neg[] = {WRITE_NEG (4)};

   EXPECT_EQ (
      IOL_ISERVICE_DEVICE_READ_RESPONSE_POS,
      iolink_isdu_iservice (read_pos));
   EXPECT_EQ (
      IOL_ISERVICE_DEVICE_WRITE_RESPONSE_NEG,
      iolink_isdu_iservice (write_neg));
}

TEST (IsduTest, valid_response_header_direction)
{
   const uint8_t read_pos[]  = {READ_POS (3)};
   const uint8_t read_neg[]  = {READ_NEG (4)};
   const uint8_t write_pos[] = {WRITE_POS (2)};
   const uint8_t write_neg[] = {WRITE_NEG (4)};

   EXPECT_TRUE (iolink_isdu_valid_response_header (read_pos, true));
   EXPECT_TRUE (iolink_isdu_valid_response_header (read_neg, true));
   EXPECT_FALSE (iolink_isdu_valid_response_header (read_pos, false));
   EXPECT_FALSE (iolink_isdu_valid_response_header (read_neg, false));

   EXPECT_TRUE (iolink_isdu_valid_response_header (write_pos, false));
   EXPECT_TRUE (iolink_isdu_valid_response_header (write_neg, false));
   EXPECT_FALSE (iolink_isdu_valid_response_header (write_pos, true));
   EXPECT_FALSE (iolink_isdu_valid_response_header (write_neg, true));
}

TEST (IsduTest, valid_response_header_length)
{
   const uint8_t read_len0[]  = {READ_POS (0)};
   const uint8_t read_ext[]   = {READ_POS (1)};
   const uint8_t read_len15[] = {READ_POS (15)};

   EXPECT_FALSE (iolink_isdu_valid_response_header (read_len0, true));
   EXPECT_TRUE (iolink_isdu_valid_response_header (read_ext, true));
   EXPECT_TRUE (iolink_isdu_valid_response_header (read_len15, true));
}

TEST (IsduTest, valid_response_header_no_service)
{
   const uint8_t no_service[] = {0x00};
   const uint8_t busy[]       = {0x01};
   const uint8_t bad[]        = {0x02};

   EXPECT_TRUE (iolink_isdu_valid_response_header (no_service, true));
   EXPECT_TRUE (iolink_isdu_valid_response_header (busy, false));
   EXPECT_FALSE (iolink_isdu_valid_response_header (bad, true));
}

TEST (IsduTest, valid_response_header_master_service)
{
   // A Master request is not a valid response
   const uint8_t master_read[] = {
      (uint8_t)((IOL_ISERVICE_MASTER_READ_8I << 4) | 3)};

   EXPECT_FALSE (iolink_isdu_valid_response_header (master_read, true));
}

TEST (IsduTest, header_len)
{
   // Only the first octet is needed, the second one may not be received yet
   const uint8_t isdu_short[] = {READ_POS (5)};
   const uint8_t isdu_ext[]   = {READ_POS (1)};

   EXPECT_EQ (1, iolink_isdu_response_header_len (isdu_short));
   EXPECT_EQ (2, iolink_isdu_response_header_len (isdu_ext));
}

TEST (IsduTest, total_len_short)
{
   const uint8_t isdu[] = {READ_POS (5)};
   uint8_t total_len    = 0;

   EXPECT_TRUE (iolink_isdu_response_total_len (isdu, &total_len));
   EXPECT_EQ (5, total_len);
}

TEST (IsduTest, total_len_zero_rejected)
{
   const uint8_t isdu[] = {READ_POS (0)};
   uint8_t total_len    = 0;

   EXPECT_FALSE (iolink_isdu_response_total_len (isdu, &total_len));
}

TEST (IsduTest, total_len_extlength)
{
   const uint8_t isdu[] = {READ_POS (1), 20};
   uint8_t total_len    = 0;

   EXPECT_TRUE (iolink_isdu_response_total_len (isdu, &total_len));
   EXPECT_EQ (20, total_len);
}

TEST (IsduTest, total_len_extlength_range)
{
   uint8_t isdu[]    = {READ_POS (1), 0};
   uint8_t total_len = 0;

   isdu[1] = IOLINK_ISDU_EXTLEN_MIN;
   EXPECT_TRUE (iolink_isdu_response_total_len (isdu, &total_len));
   EXPECT_EQ (IOLINK_ISDU_EXTLEN_MIN, total_len);

   isdu[1] = IOLINK_ISDU_EXTLEN_MAX;
   EXPECT_TRUE (iolink_isdu_response_total_len (isdu, &total_len));
   EXPECT_EQ (IOLINK_ISDU_EXTLEN_MAX, total_len);

   // Values that fit in the short form, or are too large, are not permitted
   const uint8_t rejected[] = {0, 2, 15, 16, IOLINK_ISDU_EXTLEN_MAX + 1, 255};
   for (uint8_t extlen : rejected)
   {
      isdu[1] = extlen;
      EXPECT_FALSE (iolink_isdu_response_total_len (isdu, &total_len))
         << "ExtLength " << (int)extlen;
   }
}

TEST (IsduTest, response_data_short)
{
   // I-Service/Length, 3 data octets, checksum
   const uint8_t isdu[] = {READ_POS (5), 0x11, 0x22, 0x33, 0x00};
   const uint8_t * data = NULL;
   uint8_t data_len     = 0;

   iolink_isdu_response_data (isdu, sizeof (isdu), &data, &data_len);

   EXPECT_EQ (&isdu[1], data);
   EXPECT_EQ (3, data_len);
}

TEST (IsduTest, response_data_extlength)
{
   // I-Service/Length, ExtLength, 17 data octets, checksum
   const uint8_t isdu[20] = {READ_POS (1), 20};
   const uint8_t * data   = NULL;
   uint8_t data_len       = 0;

   iolink_isdu_response_data (isdu, sizeof (isdu), &data, &data_len);

   EXPECT_EQ (&isdu[2], data);
   EXPECT_EQ (17, data_len);
}

TEST (IsduTest, response_data_empty)
{
   // Write Response (+): I-Service/Length and checksum, no data
   const uint8_t isdu[] = {WRITE_POS (2), 0x00};
   const uint8_t * data = NULL;
   uint8_t data_len     = 0xFF;

   iolink_isdu_response_data (isdu, sizeof (isdu), &data, &data_len);

   EXPECT_EQ (&isdu[1], data);
   EXPECT_EQ (0, data_len);
}

TEST (IsduTest, segments)
{
   EXPECT_EQ (1, iolink_isdu_segments (2, 8));
   EXPECT_EQ (1, iolink_isdu_segments (8, 8));
   EXPECT_EQ (2, iolink_isdu_segments (9, 8));
   EXPECT_EQ (5, iolink_isdu_segments (5, 1));
   EXPECT_EQ (9, iolink_isdu_segments (IOLINK_ISDU_EXTLEN_MIN, 2));
   EXPECT_EQ (8, iolink_isdu_segments (IOLINK_ISDU_EXTLEN_MAX, 32));
}
