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

#include "osal.h"
#include "osal_irq.h"
#include "iolink_options.h"
#include "cmsis_gcc.h"

/* The number of MAX14819 transceivers per SPI channel */
#define IOLINK_MAX_CHANNELS 3

typedef struct
{
   isr_func_t irq_func;
   void * irq_arg;
   uint16_t irq_pin;
} irq_handler_t;

static int number_of_iolink_channels = 0;
static irq_handler_t irq_handler[IOLINK_MAX_CHANNELS];

void HAL_GPIO_EXTI_Falling_Callback (uint16_t GPIO_Pin)
{
   const int len = number_of_iolink_channels;
   for (int i = 0; i < len; ++i)
   {
      if (GPIO_Pin == irq_handler[i].irq_pin && irq_handler[i].irq_func)
      {
         irq_handler[i].irq_func (irq_handler[i].irq_arg);
      }
   }
}

int _iolink_setup_int (int irq_pin, isr_func_t isr_func, void * irq_arg)
{
   int ret = 0;
   int idx = number_of_iolink_channels;
   if (idx < IOLINK_MAX_CHANNELS)
   {
      irq_handler[idx].irq_pin  = (uint16_t)irq_pin;
      irq_handler[idx].irq_func = isr_func;
      irq_handler[idx].irq_arg  = irq_arg;
      number_of_iolink_channels = idx + 1;
   }
   else
   {
      ret = -1;
   }
   return ret;
}
