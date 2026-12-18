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

#include "iolink_isdu.h"

#include "osal.h" /* CC_ASSERT */

/** Length value in the I-Service/Length octet that selects ExtLength */
#define IOLINK_ISDU_LEN_EXTLEN 1

static uint8_t isdu_len (const uint8_t * isdu)
{
   return isdu[0] & 0x0F;
}

uint8_t iolink_isdu_checksum (const uint8_t * isdu, uint8_t len)
{
   uint8_t chksum = 0;
   uint8_t idx;

   for (idx = 0; idx < len; idx++)
   {
      chksum ^= isdu[idx];
   }

   return chksum;
}

iservice_t iolink_isdu_iservice (const uint8_t * isdu)
{
   return (iservice_t)((isdu[0] >> 4) & 0x0F);
}

bool iolink_isdu_valid_response_header (const uint8_t * isdu, bool read)
{
   iservice_t iserv = iolink_isdu_iservice (isdu);
   uint8_t len      = isdu_len (isdu);

   switch (iserv)
   {
   case IOL_ISERVICE_DEVICE_NO_SERVICE:
      return len <= 1;
   case IOL_ISERVICE_DEVICE_READ_RESPONSE_NEG:
   case IOL_ISERVICE_DEVICE_READ_RESPONSE_POS:
      return read && (len != 0);
   case IOL_ISERVICE_DEVICE_WRITE_RESPONSE_NEG:
   case IOL_ISERVICE_DEVICE_WRITE_RESPONSE_POS:
      return !read && (len != 0);
   default:
      return false;
   }
}

uint8_t iolink_isdu_response_header_len (const uint8_t * isdu)
{
   return (isdu_len (isdu) == IOLINK_ISDU_LEN_EXTLEN) ? 2 : 1;
}

bool iolink_isdu_response_total_len (const uint8_t * isdu, uint8_t * total_len)
{
   uint8_t len = isdu_len (isdu);

   if (len == 0)
   {
      return false;
   }

   if (len == IOLINK_ISDU_LEN_EXTLEN)
   {
      len = isdu[1];

      if ((len < IOLINK_ISDU_EXTLEN_MIN) || (len > IOLINK_ISDU_EXTLEN_MAX))
      {
         return false;
      }
   }

   *total_len = len;

   return true;
}

void iolink_isdu_response_data (
   const uint8_t * isdu,
   uint8_t total_len,
   const uint8_t ** data,
   uint8_t * data_len)
{
   uint8_t header_len = iolink_isdu_response_header_len (isdu);

   /* Header and checksum octet */
   CC_ASSERT (total_len > header_len);

   *data     = &isdu[header_len];
   *data_len = total_len - header_len - 1; /* minus the checksum octet */
}

uint8_t iolink_isdu_segments (uint8_t total_len, uint8_t od_len)
{
   return (total_len + od_len - 1) / od_len;
}
