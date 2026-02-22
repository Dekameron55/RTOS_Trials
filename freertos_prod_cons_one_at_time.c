/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          : freertos.c
  * Description        : Code for freertos applications
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "cmsis_os.h"
/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "stdlib.h"
#include "stdio.h"
#include "stdarg.h"
#include "device_a.h"
#include "device_b.h"

/* Private function prototypes -----------------------------------------------*/
void TaskProducer(void *argument);
void TaskConsumer(void *argument);

/* USER CODE END Includes */

/* Private defines -----------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define DATA_QUEUE_SIZE    (10)
/* USER CODE END PD */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */

/* Definitions for ConsoleMutex */
osMutexId_t ConsoleMutexHandle;
const osMutexAttr_t ConsoleMutex_attributes = {
  .name = "ConsoleMutex",
  .attr_bits = osMutexRecursive
};

/* Definitions for DataQueue */
osMessageQueueId_t DataQueueHandle;
const osMessageQueueAttr_t DataQueue_attributes = {
  .name = "DataQueue"
};

/* Definitions for DataSemaphore */
osSemaphoreId_t DataSemaphoreHandle;
const osSemaphoreAttr_t DataSemaphore_attributes = {
  .name = "DataSemaphore"
};


/* Definitions for TaskProducer */
osThreadId_t TaskProducerHandle;
const osThreadAttr_t TaskProducer_attributes = {
  .name = "TaskProducer",
  .stack_size = 256 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};

/* Definitions for TaskConsumer */
osThreadId_t TaskConsumerHandle;
const osThreadAttr_t TaskConsumer_attributes = {
  .name = "TaskConsumer",
  .stack_size = 256 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};

/* USER CODE END Variables */

void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

void MX_FREERTOS_Init(void) {

  /* Create the mutex(es) */
  ConsoleMutexHandle = osMutexNew(&ConsoleMutex_attributes);

  /* Create the queue(s) */
  DataQueueHandle = osMessageQueueNew(DATA_QUEUE_SIZE, sizeof(uint32_t), &DataQueue_attributes);

  /* Create the semaphore(s) */
  DataSemaphoreHandle = osSemaphoreNew(DATA_QUEUE_SIZE, 0, &DataSemaphore_attributes); /* Max count, initial count */

  /* Create the thread(s) */
  TaskProducerHandle = osThreadNew(TaskProducer, NULL, &TaskProducer_attributes);
  TaskConsumerHandle = osThreadNew(TaskConsumer, NULL, &TaskConsumer_attributes);

}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */
void console_print( const char * fmt,
                    ... )
{
    va_list args;

    if( osMutexAcquire( ConsoleMutexHandle, portMAX_DELAY ) == osOK )
    {
        va_start( args, fmt );
        vprintf( fmt, args );
        va_end( args );

        osMutexRelease( ConsoleMutexHandle );
    }
}

/**
  * @brief  Function implementing the TaskProducer thread.
  * @param  argument: Not used
  * @retval None
  */
void TaskProducer(void *argument)
{
  uint32_t ulCounter = 0;
  osStatus_t status;

  for(;;)
  {
    /* Attempt to put the current value into the queue.
     * If the queue is full, this call will block indefinitely (osWaitForever)
     * until the consumer makes space. This prevents data loss. */
    console_print("Producer: Attempting to send value %lu...\r\n", ulCounter);
    status = osMessageQueuePut(DataQueueHandle, &ulCounter, 0U, osWaitForever);

    if (status == osOK)
    {
      console_print("Producer: Successfully sent value %lu.\r\n", ulCounter);
      /* Signal that an item has been added */
      osSemaphoreRelease(DataSemaphoreHandle);

      /* Only increment to the next value after the current one has been sent. */
      ulCounter++;
    }

    /* This delay controls the production rate. */
    osDelay(100);
  }
}

/**
  * @brief  Function implementing the TaskConsumer thread.
  * @param  argument: Not used
  * @retval None
  */
void TaskConsumer(void *argument)
{
  uint32_t ulReceivedValue;
  osStatus_t status;

  for(;;)
  {
    /* Wait indefinitely for the FIRST signal that an item is available */
    status = osSemaphoreAcquire(DataSemaphoreHandle, osWaitForever);

    if (status == osOK)
    {
      /* If we acquired the semaphore, a message is guaranteed to be in the queue. */
      /* Get the message. A timeout of 0 is fine as we know one is there. */
      osMessageQueueGet(DataQueueHandle, &ulReceivedValue, NULL, 0U);
      console_print("Consumer: Received value %lu\r\n", ulReceivedValue);

      /* Simulate a slow processing time for this single item. */
      osDelay(500);
    }
  }
}

/* USER CODE END Application */
