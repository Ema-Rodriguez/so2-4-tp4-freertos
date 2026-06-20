#include "alarm_task.h"

volatile int requestedAlarmThreshold = 45;
extern QueueHandle_t xFilteredTempQueue;

static void vAlarmTask(void *pvParameters) {
  (void)pvParameters;
  TempData_t tempData;
  char str[12];

  for (;;) {
    // Inspecciona el último dato filtrado sin consumirlo (DisplayTask lo consume)
    if (xQueuePeek(xFilteredTempQueue, &tempData, portMAX_DELAY) == pdPASS) {
      int threshold = requestedAlarmThreshold;
      if (tempData.temperature >= threshold) {
        UARTLock();
        UARTSendRaw("[ALARM] CRITICAL: Temp=");
        int_to_string(tempData.temperature, str);
        UARTSendRaw(str);
        UARTSendRaw("C >= Threshold=");
        int_to_string(threshold, str);
        UARTSendRaw(str);
        UARTSendRaw("C!\r\n");
        UARTUnlock();
      }
      vTaskDelay(pdMS_TO_TICKS(500));
    } else {
      vTaskDelay(pdMS_TO_TICKS(100));
    }
  }
}

void vStartAlarmTask(void) {
  xTaskCreate(vAlarmTask, "Alarm", ALARM_TASK_STACK_SIZE, NULL, configMAX_PRIORITIES - 1, NULL);
}
