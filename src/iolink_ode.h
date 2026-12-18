/*********************************************************************
 *        _       _         _
 *  _ __ | |_  _ | |  __ _ | |__   ___
 * | '__|| __|(_)| | / _` || '_ \ / __|
 * | |   | |_  _ | || (_| || |_) |\__ \
 * |_|    \__|(_)|_| \__,_||_.__/ |___/
 *
 * www.rt-labs.com
 * Copyright 2019 rt-labs AB, Sweden.
 *
 * This software is dual-licensed under GPLv3 and a commercial
 * license. See the file LICENSE.md distributed with this software for
 * full license information.
 ********************************************************************/

/**
 * @file
 * @brief On-request Data Exchange layer
 *
 */

#ifndef IOLINK_ODE_H
#define IOLINK_ODE_H

#include "iolink_main.h" /* iolink_job_t */
#include "iolink_types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum iolink_ode_state
{
   ODE_STATE_Inactive = 0,
   ODE_STATE_ODactive,
   ODE_STATE_ODblocked,
   ODE_STATE_LAST
} iolink_ode_state_t;

#define IOLINK_SMI_PARAM_BATCH_MAX_ENTRIES 255

typedef struct iolink_ode_batch_entry
{
   uint16_t index;
   uint8_t subindex;
   uint8_t data_len;
   iolink_smi_errortypes_t errortype;
} iolink_ode_batch_entry_t;

typedef struct iolink_ode_batch_ctx
{
   bool active;
   bool result_ready;
   uint8_t count;
   uint8_t pos;
   iolink_arg_block_id_t ref_arg_block_id;
   uint16_t response_len;
   dev_par_batch_entry_t * write_ptr;
   iolink_ode_batch_entry_t entries[IOLINK_SMI_PARAM_BATCH_MAX_ENTRIES];
} iolink_ode_batch_ctx_t;

typedef struct iolink_ode_port
{
   iolink_ode_state_t state;
   iolink_smi_service_req_t smi_req;
   iolink_job_t * job_smi_req_busy;
   iolink_ode_batch_ctx_t batch;
} iolink_ode_port_t;

void iolink_ode_init (iolink_port_t * port);

iolink_error_t OD_Start (iolink_port_t * port);
iolink_error_t OD_Stop (iolink_port_t * port);

iolink_error_t ode_SMI_DeviceRead_req (
   iolink_port_t * port,
   iolink_arg_block_id_t exp_arg_block_id,
   uint16_t arg_block_len,
   arg_block_t * arg_block);

iolink_error_t ode_SMI_DeviceWrite_req (
   iolink_port_t * port,
   iolink_arg_block_id_t exp_arg_block_id,
   uint16_t arg_block_len,
   arg_block_t * arg_block);

iolink_error_t ode_SMI_ParamReadBatch_req (
   iolink_port_t * port,
   iolink_arg_block_id_t exp_arg_block_id,
   uint16_t arg_block_len,
   arg_block_t * arg_block);

iolink_error_t ode_SMI_ParamWriteBatch_req (
   iolink_port_t * port,
   iolink_arg_block_id_t exp_arg_block_id,
   uint16_t arg_block_len,
   arg_block_t * arg_block);
#ifdef __cplusplus
}
#endif

#endif /* IOLINK_ODE_H */
