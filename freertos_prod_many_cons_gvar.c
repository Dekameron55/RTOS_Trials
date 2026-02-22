/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          : freertos.c
  * Description        : Setup: We now have three tasks:
  * TaskProducer (Priority: Normal)
  * HighPrioConsumer (Priority: High)
  * LowPrioConsumer (Priority: Low)
  * Data Transfer: Uses a global variable `g_ulSharedData` to pass data.
  * Synchronization: Uses Event Flags (`osEventFlags`) to signal data availability and a Mutex to ensure thread-safe access to the shared data.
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

/* Definitions for DataEvent */
osEventFlagsId_t DataEventHandle;
const osEventFlagsAttr_t DataEvent_attributes = {
  .name = "DataEvent"
};
/* Definitions for TaskProducer */

/* Definitions for SharedDataMutex */
osMutexId_t SharedDataMutexHandle;
const osMutexAttr_t SharedDataMutex_attributes = {
  .name = "SharedDataMutex"
};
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

uint32_t g_ulSharedData = 0;

/* USER CODE END Variables */

void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

void MX_FREERTOS_Init(void) {

  /* Create the mutex(es) */
  ConsoleMutexHandle = osMutexNew(&ConsoleMutex_attributes);
  SharedDataMutexHandle = osMutexNew(&SharedDataMutex_attributes);

  /* Create the queue(s) */
  DataQueueHandle = osMessageQueueNew(DATA_QUEUE_SIZE, sizeof(uint32_t), &DataQueue_attributes);

  /* Create the event(s) */
  DataEventHandle = osEventFlagsNew(&DataEvent_attributes);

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

  /* This task is no longer needed for this example, we use a global variable */
  (void)status;

  console_print("--- Example: Shared Memory & Event Groups ---\r\n");

  for(;;)
  {
      console_print("Producer: Updating shared data to %lu and notifying consumers.\r\n", ulCounter);

      /* Lock the mutex before accessing the shared resource */
      osMutexAcquire(SharedDataMutexHandle, osWaitForever);
      g_ulSharedData = ulCounter;
      osMutexRelease(SharedDataMutexHandle);
      /* Set a flag on the public event group to signal data is ready. */
      osEventFlagsSet(DataEventHandle, DATA_AVAILABLE_FLAG);

      /* Only increment to the next value after the current one has been sent. */
      ulCounter++;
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
    /* Wait indefinitely for a flag to be set on the event group. */
    osEventFlagsWait(DataEventHandle, DATA_AVAILABLE_FLAG, osFlagsWaitAny, osWaitForever);

    console_print("\033[0;32mHighPrioConsumer: Woke up! Getting data...\033[0m\r\n");

    /* Lock the mutex before accessing the shared resource */
    osMutexAcquire(SharedDataMutexHandle, osWaitForever);
    ulReceivedValue = g_ulSharedData;
    osMutexRelease(SharedDataMutexHandle);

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
    /* Wait indefinitely for a flag to be set on the event group. */
    osEventFlagsWait(DataEventHandle, DATA_AVAILABLE_FLAG, osFlagsWaitAny, osWaitForever);

    console_print("\033[0;31mLowPrioConsumer: Woke up! Getting data...\033[0m\r\n");

    /* Lock the mutex before accessing the shared resource */
    osMutexAcquire(SharedDataMutexHandle, osWaitForever);
    ulReceivedValue = g_ulSharedData;
    osMutexRelease(SharedDataMutexHandle);
    console_print("\033[0;31mLowPrioConsumer: Successfully received value %lu.\033[0m\r\n", ulReceivedValue);
  }
}

/* USER CODE END Application */
