/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          : freertos.c
  * Description        : Setup: We now have three tasks:
  * TaskProducer (Priority: Normal)
  * HighPrioConsumer (Priority: High)
  * LowPrioConsumer (Priority: Low)
  * Waiting: Both HighPrioConsumer and LowPrioConsumer start by calling osSemaphoreAcquire.
  * The RTOS puts them both into the BLOCKED state, waiting on the same semaphore.
  * Notification: TaskProducer puts a value in the queue and then calls osSemaphoreRelease.
  * Scheduler Decision: The RTOS scheduler sees that the semaphore has been released and checks
  * which tasks were waiting for it. It finds both consumers. Because HighPrioConsumer has a higher priority than LowPrioConsumer,
  * the scheduler guarantees that it will unblock HighPrioConsumer and move it to the READY state. The LowPrioConsumer remains BLOCKED.
  * Execution: Since HighPrioConsumer is now the highest-priority ready task in the system,
  * it will preempt the TaskProducer (which is at normal priority) and run immediately. 
  * It will print its message in green and consume the data from the queue.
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
void HighPrioConsumer(void *argument);
void LowPrioConsumer(void *argument);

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

/* Definitions for HighPrioConsumer */
osThreadId_t HighPrioConsumerHandle;
const osThreadAttr_t HighPrioConsumer_attributes = {
  .name = "HighPrioConsumer",
  .stack_size = 256 * 4,
  .priority = (osPriority_t) osPriorityHigh,
};

/* Definitions for LowPrioConsumer */
osThreadId_t LowPrioConsumerHandle;
const osThreadAttr_t LowPrioConsumer_attributes = {
  .name = "LowPrioConsumer",
  .stack_size = 256 * 4,
  .priority = (osPriority_t) osPriorityLow,
};

/* USER CODE END Variables */

void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

void MX_FREERTOS_Init(void) {

  /* Create the mutex(es) */
  ConsoleMutexHandle = osMutexNew(&ConsoleMutex_attributes);

  /* Create the queue(s) */
  DataQueueHandle = osMessageQueueNew(DATA_QUEUE_SIZE, sizeof(uint32_t), &DataQueue_attributes);

  /* Create the semaphore(s) */
  DataSemaphoreHandle = osSemaphoreNew(1, 0, &DataSemaphore_attributes); /* Max count=1, Initial count=0 */

  /* Create the thread(s) */
  TaskProducerHandle = osThreadNew(TaskProducer, NULL, &TaskProducer_attributes);
  HighPrioConsumerHandle = osThreadNew(HighPrioConsumer, NULL, &HighPrioConsumer_attributes);
  LowPrioConsumerHandle = osThreadNew(LowPrioConsumer, NULL, &LowPrioConsumer_attributes);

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

  console_print("--- Example: Priority-based Preemption ---\r\n");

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
      /* Release the semaphore to signal that data is ready. */
      osSemaphoreRelease(DataSemaphoreHandle);

      /* Only increment to the next value after the current one has been sent. */
      ulCounter++;
    }

    /* This delay controls the production rate.  */
    osDelay(1000);
  }
}

/**
  * @brief  Function implementing the HighPrioConsumer thread.
  * @param  argument: Not used
  * @retval None
  */
void HighPrioConsumer(void *argument)
{
  uint32_t ulReceivedValue;

  for(;;)
  {
    /* Wait indefinitely for a signal that an item is available */
    osSemaphoreAcquire(DataSemaphoreHandle, osWaitForever);

    console_print("\033[0;32mHighPrioConsumer: Woke up! Getting data...\033[0m\r\n");

    /* We were unblocked, so we get the data. */
    osMessageQueueGet(DataQueueHandle, &ulReceivedValue, NULL, 0U);
    console_print("\033[0;32mHighPrioConsumer: Successfully received value %lu.\033[0m\r\n", ulReceivedValue);
  }
}

/**
  * @brief  Function implementing the LowPrioConsumer thread.
  * @param  argument: Not used
  * @retval None
  */
void LowPrioConsumer(void *argument)
{
  uint32_t ulReceivedValue;

  for(;;)
  {
    /* Wait indefinitely for a signal that an item is available */
    osSemaphoreAcquire(DataSemaphoreHandle, osWaitForever);

    /* This task should ideally never get here */
    console_print("\033[0;31mLowPrioConsumer: Woke up! Getting data...\033[0m\r\n");
    osMessageQueueGet(DataQueueHandle, &ulReceivedValue, NULL, 0U);
    console_print("\033[0;31mLowPrioConsumer: Successfully received value %lu.\033[0m\r\n", ulReceivedValue);
  }
}

/* USER CODE END Application */
