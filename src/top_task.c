#include "top_task.h"

static void vTopTask(void *pvParameters) {
  (void)pvParameters;
  char str[12];
  TaskStatus_t *pxTaskStatusArray;
  UBaseType_t uxAllocatedSize, uxArraySize, x;
  unsigned long ulTotalRunTime, ulStatsAsPercentage;

  uxAllocatedSize = uxTaskGetNumberOfTasks();
  pxTaskStatusArray = pvPortMalloc(uxAllocatedSize * sizeof(TaskStatus_t));

  if (pxTaskStatusArray == NULL) {
    UARTSendError("Error al asignar memoria para TaskStatusArray");
    for (;;) {
      vTaskDelay(portMAX_DELAY);
    }
  }

  for (;;) {
    uxArraySize = uxTaskGetSystemState(pxTaskStatusArray, uxAllocatedSize, &ulTotalRunTime);

    UARTLock();
    UARTSendRaw("\r\n----- Task Statistics (Total: ");
    int_to_string((int)uxArraySize, str);
    UARTSendRaw(str);
    UARTSendRaw(" | Free Heap: ");
    long_to_string((long)xPortGetFreeHeapSize(), str);
    UARTSendRaw(str);
    UARTSendRaw(" B) -----\r\n");
    UARTSendRaw("Name\t\tState\tStack\tPrio\tCPU%\r\n");

    for (x = 0; x < uxArraySize; x++) {
      UARTSendRaw(pxTaskStatusArray[x].pcTaskName);
      if (strlen(pxTaskStatusArray[x].pcTaskName) < 8) {
        UARTSendRaw("\t\t");
      } else {
        UARTSendRaw("\t");
      }

      switch (pxTaskStatusArray[x].eCurrentState) {
        case eRunning:   UARTSendRaw("RUN"); break;
        case eReady:     UARTSendRaw("RDY"); break;
        case eBlocked:   UARTSendRaw("BLK"); break;
        case eSuspended: UARTSendRaw("SUS"); break;
        default:         UARTSendRaw("???"); break;
      }
      UARTSendRaw("\t");

      int_to_string((int)pxTaskStatusArray[x].usStackHighWaterMark, str);
      UARTSendRaw(str);
      UARTSendRaw("\t");

      int_to_string((int)pxTaskStatusArray[x].uxCurrentPriority, str);
      UARTSendRaw(str);
      UARTSendRaw("\t");

      if (ulTotalRunTime > 0) {
        ulStatsAsPercentage = (pxTaskStatusArray[x].ulRunTimeCounter * 100UL) / ulTotalRunTime;
        long_to_string((long)ulStatsAsPercentage, str);
        UARTSendRaw(str);
        UARTSendRaw("%");
      } else {
        UARTSendRaw("0%");
      }

      UARTSendRaw("\r\n");
    }
    UARTUnlock();

    vTaskDelay(pdMS_TO_TICKS(TOP_DELAY_MS));
  }
}

void vStartTopTask(void) {
  xTaskCreate(vTopTask, "Top", TOP_TASK_STACK_SIZE, NULL, configMAX_PRIORITIES - 3, NULL);
}
