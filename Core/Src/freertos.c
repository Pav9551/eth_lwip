/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          : freertos.c
  * Description        : Code for freertos applications
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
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
#include "lwip/sockets.h"
#include <rmw_microros/rmw_microros.h>
#include <uxr/client/transport.h>
//Publisher microros
#include <rcl/rcl.h>
#include <rclc/rclc.h>
#include <rcutils/allocator.h>
#include <std_msgs/msg/int32.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */
static char agent_ip[] = "192.168.1.122";

volatile int32_t uros_transport_result = -1;
volatile int32_t uros_ping_result = -1;

volatile uint32_t uros_ping_ok = 0;
volatile uint32_t uros_ping_fail = 0;

volatile uint32_t free_heap = 0;
volatile uint32_t min_free_heap = 0;
/* USER CODE END Variables */
/* Definitions for defaultTask */
osThreadId_t defaultTaskHandle;
const osThreadAttr_t defaultTask_attributes = {
  .name = "defaultTask",
  .stack_size = 3000 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};

//Publisher microros
volatile int32_t uros_step = 0;
volatile int32_t uros_rcl_result = -1;
volatile uint32_t uros_publish_ok = 0;
volatile uint32_t uros_publish_fail = 0;
/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */
bool cubemx_transport_open(
    struct uxrCustomTransport *transport);

bool cubemx_transport_close(
    struct uxrCustomTransport *transport);

size_t cubemx_transport_write(
    struct uxrCustomTransport *transport,
    const uint8_t *buf,
    size_t len,
    uint8_t *err);

size_t cubemx_transport_read(
    struct uxrCustomTransport *transport,
    uint8_t *buf,
    size_t len,
    int timeout,
    uint8_t *err);
/* USER CODE END FunctionPrototypes */

void StartDefaultTask(void *argument);

extern void MX_LWIP_Init(void);
void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

/* Hook prototypes */
void vApplicationStackOverflowHook(xTaskHandle xTask, signed char *pcTaskName);
void vApplicationMallocFailedHook(void);

/* USER CODE BEGIN 4 */
void vApplicationStackOverflowHook(xTaskHandle xTask, signed char *pcTaskName)
{
   /* Run time stack overflow checking is performed if
   configCHECK_FOR_STACK_OVERFLOW is defined to 1 or 2. This hook function is
   called if a stack overflow is detected. */
}

//Publisher microros
void *microros_allocate(size_t size, void *state);

void microros_deallocate(void *pointer, void *state);

void *microros_reallocate(
    void *pointer, size_t size, void *state);

void *microros_zero_allocate(
    size_t number_of_elements,
    size_t size_of_element,
    void *state);
/* USER CODE END 4 */

/* USER CODE BEGIN 5 */
void vApplicationMallocFailedHook(void)
{
   /* vApplicationMallocFailedHook() will only be called if
   configUSE_MALLOC_FAILED_HOOK is set to 1 in FreeRTOSConfig.h. It is a hook
   function that will get called if a call to pvPortMalloc() fails.
   pvPortMalloc() is called internally by the kernel whenever a task, queue,
   timer or semaphore is created. It is also called by various parts of the
   demo application. If heap_1.c or heap_2.c are used, then the size of the
   heap available to pvPortMalloc() is defined by configTOTAL_HEAP_SIZE in
   FreeRTOSConfig.h, and the xPortGetFreeHeapSize() API function can be used
   to query the size of free heap space that remains (although it does not
   provide information on how the remaining heap might be fragmented). */
}
/* USER CODE END 5 */

/**
  * @brief  FreeRTOS initialization
  * @param  None
  * @retval None
  */
void MX_FREERTOS_Init(void) {
  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of defaultTask */
  defaultTaskHandle = osThreadNew(StartDefaultTask, NULL, &defaultTask_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

}

/* USER CODE BEGIN Header_StartDefaultTask */
/**
  * @brief  Function implementing the defaultTask thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_StartDefaultTask */
void StartDefaultTask(void *argument)
{
  /* init code for LWIP */
  MX_LWIP_Init();
  /* USER CODE BEGIN StartDefaultTask */
  (void)argument;

  osDelay(1000);

  // =========================================
  // 0. Настройка UDP-транспорта
  // =========================================

  uros_step = 0;

  uros_transport_result = rmw_uros_set_custom_transport(
      false,
      agent_ip,
      cubemx_transport_open,
      cubemx_transport_close,
      cubemx_transport_write,
      cubemx_transport_read
  );

  if (uros_transport_result != RMW_RET_OK)
  {
      for (;;)
          osDelay(1000);
  }

  // =========================================
  // Настройка управления памятью
  // =========================================

  rcl_allocator_t allocator =
      rcutils_get_zero_initialized_allocator();

  allocator.allocate = microros_allocate;
  allocator.deallocate = microros_deallocate;
  allocator.reallocate = microros_reallocate;
  allocator.zero_allocate = microros_zero_allocate;

  if (!rcutils_set_default_allocator(&allocator))
  {
      uros_step = -1;

      for (;;)
          osDelay(1000);
  }

  allocator = rcl_get_default_allocator();

  // =========================================
  // 1. Ожидание micro-ROS Agent
  // =========================================

  uros_step = 1;

  for (;;)
  {
      uros_ping_result = rmw_uros_ping_agent(1000, 1);

      free_heap = xPortGetFreeHeapSize();
      min_free_heap = xPortGetMinimumEverFreeHeapSize();

      if (uros_ping_result == RMW_RET_OK)
      {
          uros_ping_ok++;
          break;
      }

      uros_ping_fail++;

      osDelay(1000);
  }

  // =========================================
  // Объявление объектов micro-ROS
  // =========================================

  rclc_support_t support = {0};

  rcl_node_t node =
      rcl_get_zero_initialized_node();

  rcl_publisher_t publisher =
      rcl_get_zero_initialized_publisher();

  std_msgs__msg__Int32 msg = {0};

  // =========================================
  // 2. Инициализация micro-ROS
  // =========================================

  uros_step = 2;

  uros_rcl_result = rclc_support_init(
      &support,
      0,
      NULL,
      &allocator
  );

  if (uros_rcl_result != RCL_RET_OK)
  {
      for (;;)
          osDelay(1000);
  }

  // =========================================
  // 3. Создание ROS 2 узла
  // =========================================

  uros_step = 3;

  uros_rcl_result = rclc_node_init_default(
      &node,
      "stm32_node",
      "",
      &support
  );

  if (uros_rcl_result != RCL_RET_OK)
  {
      for (;;)
          osDelay(1000);
  }

  // =========================================
  // 4. Создание Publisher
  // =========================================

  uros_step = 4;

  uros_rcl_result = rclc_publisher_init_default(
      &publisher,
      &node,
      ROSIDL_GET_MSG_TYPE_SUPPORT(std_msgs, msg, Int32),
      "stm32_counter"
  );

  if (uros_rcl_result != RCL_RET_OK)
  {
      for (;;)
          osDelay(1000);
  }

  // =========================================
  // 5. Основной цикл публикации
  // =========================================

  uros_step = 5;

  msg.data = 0;

  for (;;)
  {
      uros_rcl_result = rcl_publish(
          &publisher,
          &msg,
          NULL
      );

      if (uros_rcl_result == RCL_RET_OK)
      {
          uros_publish_ok++;
          msg.data++;
      }
      else
      {
          uros_publish_fail++;
      }

      free_heap = xPortGetFreeHeapSize();
      min_free_heap = xPortGetMinimumEverFreeHeapSize();

      osDelay(1000);
  }
  /* USER CODE END StartDefaultTask */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */

/* USER CODE END Application */

