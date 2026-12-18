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
 * @brief ISDU coding
 *
 * Decodes the header of ISDU responses received from a Device, and
 * calculates the ISDU checksum and segment count. Based on IO-Link Interface
 * Spec v1.1.3, A.5. Tables A.12 to A.14 are the same in v1.1.4.
 *
 * All functions take the ISDU as an octet buffer starting with the
 * I-Service/Length octet. They do not keep any state.
 */

#ifndef IOLINK_ISDU_H
#define IOLINK_ISDU_H

#include "iolink_main.h" /* iservice_t */

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Minimum permitted ISDU ExtLength, see Table A.14 */
#define IOLINK_ISDU_EXTLEN_MIN 17
/** Maximum permitted ISDU ExtLength, see Table A.14 */
#define IOLINK_ISDU_EXTLEN_MAX 238
/**
 * Calculate the ISDU checksum (CHKPDU, A.5.6)
 *
 * The checksum is the XOR of all octets. For a complete ISDU, including its
 * checksum octet, the result is 0.
 *
 * @param isdu        ISDU octets
 * @param len         number of octets
 * @return            checksum
 */
uint8_t iolink_isdu_checksum (const uint8_t * isdu, uint8_t len);

/**
 * Get the I-Service of an ISDU
 *
 * @param isdu        ISDU octets
 * @return            I-Service
 */
iservice_t iolink_isdu_iservice (const uint8_t * isdu);

/**
 * Check the header of an ISDU response from a Device
 *
 * The I-Service shall be a Device response matching the direction of the
 * request, or "no service" (Table A.12). The length shall be permitted for
 * the I-Service (Table A.14).
 *
 * @param isdu        ISDU octets
 * @param read        true if the request was a read, false for a write
 * @return            true if the header is valid
 */
bool iolink_isdu_valid_response_header (const uint8_t * isdu, bool read);

/**
 * Get the length of the header of an ISDU response
 *
 * The header is the I-Service/Length octet, followed by the ExtLength octet
 * when the length is 1 (Table A.13). The data follows the header.
 *
 * Only the first octet is needed, so this can be used to find out how much
 * of the ISDU must be received before iolink_isdu_response_total_len() can
 * be used.
 *
 * @param isdu        ISDU octets, at least the first one
 * @return            header length, in octets
 */
uint8_t iolink_isdu_response_header_len (const uint8_t * isdu);

/**
 * Get the total length of an ISDU response
 *
 * The total length includes the header and the checksum. It is either the
 * length in the I-Service/Length octet, or ExtLength (Table A.14) when the
 * length is 1.
 *
 * @param isdu        ISDU octets, at least the whole header as given by
 *                    iolink_isdu_response_header_len()
 * @param total_len   output: total length of the ISDU, in octets
 * @return            false if the length is not permitted
 */
bool iolink_isdu_response_total_len (const uint8_t * isdu, uint8_t * total_len);

/**
 * Get the data of an ISDU response
 *
 * The data is what follows the header, up to the checksum (Table A.13).
 *
 * The whole header must be in isdu, and total_len must cover the header and
 * the checksum octet. Both hold once iolink_isdu_response_total_len() has
 * accepted the header. This is asserted.
 *
 * @param isdu        ISDU octets
 * @param total_len   total length of the ISDU, as given by
 *                    iolink_isdu_response_total_len()
 * @param data        output: first data octet, within isdu
 * @param data_len    output: number of data octets
 */
void iolink_isdu_response_data (
   const uint8_t * isdu,
   uint8_t total_len,
   const uint8_t ** data,
   uint8_t * data_len);

/**
 * Get the number of segments needed to transfer an ISDU
 *
 * @param total_len   total length of the ISDU, in octets
 * @param od_len      number of On-request Data octets per message
 * @return            number of segments
 */
uint8_t iolink_isdu_segments (uint8_t total_len, uint8_t od_len);

#ifdef __cplusplus
}
#endif

#endif /* IOLINK_ISDU_H */
