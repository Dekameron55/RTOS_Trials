/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          : freertos.c
  * Description        : Producer-Consumer using Direct Task Notification (Thread Flags).
  * TaskProducer puts data into a Queue and directly notifies the consumer task using `osThreadFlagsSet`.
  * TaskConsumer waits for the notification using `osThreadFlagsWait` and then reads from the Queue.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026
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


/* Private function prototypes -----------------------------------------------*/
void TaskProducer(void *argument);
void TaskConsumer(void *argument);

/* USER CODE END Includes */

/* Private defines -----------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define DATA_QUEUE_SIZE      (1)
#define DATA_AVAILABLE_FLAG  (1U << 0)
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

  console_print("--- Example: Producer-Consumer using Direct Task Notification ---\r\n");

  for(;;)
  {
    /* Attempt to put the current value into the queue.
     * If the queue is full, this call will block indefinitely (osWaitForever)
     * until the consumer makes space. */
    console_print("Producer: Preparing to send value %lu...\r\n", ulCounter);
    status = osMessageQueuePut(DataQueueHandle, &ulCounter, 0U, osWaitForever);

    if (status == osOK)
    {
      console_print("Producer: Value %lu is in the queue. Notifying consumer.\r\n", ulCounter);
      /* Directly notify the consumer task that data is ready. */
      osThreadFlagsSet(TaskConsumerHandle, DATA_AVAILABLE_FLAG);

      /* Only increment to the next value after the current one has been sent. */
      ulCounter++;
    }

    /* This delay controls the production rate.  */
    osDelay(1000);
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

  for(;;)
  {
    /* Wait indefinitely for the producer to set our flag.
     * The task consumes zero CPU while waiting. */
    osThreadFlagsWait(DATA_AVAILABLE_FLAG, osFlagsWaitAny, osWaitForever);

    console_print("Consumer: Notified! Checking queue for data...\r\n");

    /* We were notified, so we know data is in the queue.
     * A timeout of 0 is fine because we don't need to wait. */
    osMessageQueueGet(DataQueueHandle, &ulReceivedValue, NULL, 0U);
    console_print("Consumer: Successfully received value %lu.\r\n", ulReceivedValue);
  }
}

/* USER CODE END Application */
