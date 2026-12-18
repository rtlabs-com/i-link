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

#include "osal_spi.h"
#include "iolink_options.h"
#include "osal_log.h"

#include "main.h"
#include "stm32h5xx_hal.h"

#include <stdlib.h>
#include <string.h>

typedef struct spi_handler_s
{
   char name[32];
   uint8_t ref_count;          // How many times this channel was initiated
   SPI_HandleTypeDef * handle; // STM32 HAL SPI handler
   GPIO_TypeDef * gpiox;       // CS: GPIO channel
   uint16_t gpio_pin;          // CS: GPIO pin
   os_mutex_t * mutex;
   struct spi_handler_s * next;
} spi_handler_t;

static spi_handler_t * _spi_list_head = NULL;

void * _iolink_pl_hw_spi_init (const char * spi_slave_name)
{
   if (spi_slave_name == NULL)
      return NULL;

   spi_handler_t * current = _spi_list_head;
   while (current != NULL)
   {
      if (strcmp (current->name, spi_slave_name) == 0)
      {
         current->ref_count++;
         return current;
      }
      current = current->next;
   }

   spi_handler_t * new_spi = (spi_handler_t *)malloc (sizeof (spi_handler_t));
   if (new_spi == NULL)
   {
      LOG_WARNING (LOG_STATE_ON, "Failed to allocate memory for SPI handler\n");
      return NULL;
   }

   strncpy (new_spi->name, spi_slave_name, sizeof (new_spi->name) - 1);
   new_spi->name[sizeof (new_spi->name) - 1] = '\0';
   new_spi->ref_count                        = 1;

   if (strcmp (spi_slave_name, "IOLINK_SPI_CHANNEL_3") == 0)
   {
      new_spi->handle   = &hspi3;
      new_spi->gpiox    = IOL_COM_SPI_CS_GPIO_Port;
      new_spi->gpio_pin = IOL_COM_SPI_CS_Pin;
   }
   else
   {
      LOG_WARNING (LOG_STATE_ON, "Unknown SPI slave name: %s\n", spi_slave_name);
      free (new_spi);
      return NULL;
   }

   new_spi->mutex = os_mutex_create();
   if (new_spi->mutex == NULL)
   {
      LOG_WARNING (LOG_STATE_ON, "Failed to create mutex for SPI handler\n");
      free (new_spi);
      return NULL;
   }

   new_spi->next  = _spi_list_head;
   _spi_list_head = new_spi;

   return new_spi;
}

void _iolink_pl_hw_spi_close (void * fd)
{
   if (fd == NULL)
      return;

   spi_handler_t * spi = (spi_handler_t *)fd;

   if (spi->ref_count > 0)
   {
      spi->ref_count--;
   }

   if (spi->ref_count > 0)
   {
      return;
   }

   spi_handler_t ** curr = &_spi_list_head;
   while (*curr != NULL)
   {
      if (*curr == spi)
      {
         *curr = spi->next;
         break;
      }
      curr = &(*curr)->next;
   }

   os_mutex_destroy (spi->mutex);

   free (spi);
}

void _iolink_pl_hw_spi_transfer (
   void * fd,
   void * data_read,
   const void * data_written,
   size_t n_bytes)
{
   if (n_bytes == 0 || fd == NULL)
      return;

   if (data_read == NULL && data_written == NULL)
      return;

   const uint32_t timeout = 1000;
   spi_handler_t * spi    = (spi_handler_t *)fd;
   HAL_StatusTypeDef st;

   os_mutex_lock (spi->mutex);

   HAL_GPIO_WritePin (spi->gpiox, spi->gpio_pin, GPIO_PIN_RESET); /* CS low */

   if (data_read == NULL)
   {
      st =
         HAL_SPI_Transmit (spi->handle, (uint8_t *)data_written, n_bytes, timeout);
   }
   else if (data_written == NULL)
   {
      st = HAL_SPI_Receive (spi->handle, (uint8_t *)data_read, n_bytes, timeout);
   }
   else
   {
      st = HAL_SPI_TransmitReceive (
         spi->handle,
         (uint8_t *)data_written,
         (uint8_t *)data_read,
         n_bytes,
         timeout);
   }

   HAL_GPIO_WritePin (spi->gpiox, spi->gpio_pin, GPIO_PIN_SET); /* CS high */

   os_mutex_unlock (spi->mutex);

   if (st != HAL_OK)
   {
      LOG_WARNING (LOG_STATE_ON, "SPI TRX failed (%d)\n", st);
   }
}
