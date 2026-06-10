#include "alarm_task.h"

volatile int requestedAlarmThreshold = 45;
extern QueueHandle_t xFilteredTempQueue;

static void vAlarmTask(void *pvParameters) {
  TempData_t tempData;
  char str[10];

  for(;;) {
    // We receive from the filtered queue. Note: if display_task is also reading, we need xQueuePeek or a separate queue.
    // However, peeking might not consume. Actually, the best is to just peek continuously, or the filter task sends to both.
    // Let us just use xQueuePeek to read the latest without consuming, if display is consuming it.
    if(xQueuePeek(xFilteredTempQueue, &tempData, portMAX_DELAY) == pdPASS) {
      if (tempData.temperature >= requestedAlarmThreshold) {
        UARTSendError("CRITICAL ALARM: Temperature above threshold!");
      }
      vTaskDelay(pdMS_TO_TICKS(500)); // Check every 500ms
    } else {
      vTaskDelay(pdMS_TO_TICKS(100));
    }
  }
}

void vStartAlarmTask(void) {
  xTaskCreate(vAlarmTask, "Alarm", ALARM_TASK_STACK_SIZE, NULL, configMAX_PRIORITIES - 1, NULL);
}
