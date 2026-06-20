#include "filter_task.h"

static int *samples = NULL;            // Buffer circular dinámico
static int samplesCount = 0;           // Cantidad de muestras válidas en el buffer
static int currentIndex = 0;           // Índice de inserción en el buffer circular
volatile int currentN = FILTER_N_DEFAULT;
volatile int requestedN = FILTER_N_DEFAULT;

// Redimensiona el buffer circular preservando las muestras más recientes (usa heap_4)
static void resizeBuffer(int newSize) {
  if (newSize < 1 || newSize > FILTER_N_MAX) {
    UARTSendError("Valor de N fuera de rango (1..100)");
    requestedN = currentN;
    return;
  }

  int *newBuffer = pvPortMalloc(newSize * sizeof(int));
  if (newBuffer == NULL) {
    UARTSendError("Error de memoria al redimensionar buffer");
    requestedN = currentN;
    return;
  }

  for (int i = 0; i < newSize; i++) {
    newBuffer[i] = 0;
  }

  int keptSamples = 0;
  if (samples != NULL) {
    // Copiar las muestras más recientes en orden cronológico
    keptSamples = samplesCount < newSize ? samplesCount : newSize;
    int startIdx = (currentIndex - keptSamples + currentN) % currentN;

    for (int i = 0; i < keptSamples; i++) {
      newBuffer[i] = samples[(startIdx + i) % currentN];
    }

    // Liberar memoria del buffer anterior (efectivo gracias a heap_4)
    vPortFree(samples);
  }

  samples = newBuffer;
  currentN = newSize;
  samplesCount = keptSamples;
  currentIndex = keptSamples % newSize;
}

static void vFilterTask(void *pvParameters) {
  (void)pvParameters;
  int newTemp, sum, average;
  TempData_t filteredData;
  TickType_t startTime = xTaskGetTickCount();

  // Asignar memoria inicial para el buffer circular
  samples = pvPortMalloc(FILTER_N_DEFAULT * sizeof(int));
  if (samples == NULL) {
    UARTSendError("Error de memoria al asignar buffer 'samples'");
    for (;;) {
      vTaskDelay(portMAX_DELAY);
    }
  }

  for (int i = 0; i < FILTER_N_DEFAULT; i++) {
    samples[i] = 0;
  }

  for (;;) {
    // Verificar si se solicitó un cambio de N desde UARTCmd
    int targetN = requestedN;
    if (targetN != currentN) {
      resizeBuffer(targetN);
    }

    if (xQueueReceive(xTemperatureQueue, &newTemp, portMAX_DELAY) == pdPASS) {
      // Volver a chequear por si N cambió mientras esperábamos en la cola
      targetN = requestedN;
      if (targetN != currentN) {
        resizeBuffer(targetN);
      }

      // Actualizar buffer circular
      samples[currentIndex] = newTemp;
      currentIndex = (currentIndex + 1) % currentN;
      if (samplesCount < currentN) {
        samplesCount++;
      }

      // Calcular promedio móvil de las últimas samplesCount muestras
      sum = 0;
      for (int i = 0; i < samplesCount; i++) {
        sum += samples[i];
      }
      average = sum / samplesCount;

      // Preparar dato filtrado con timestamp actual
      filteredData.temperature = average;
      filteredData.time_ms = (long)((xTaskGetTickCount() - startTime) * portTICK_PERIOD_MS);

      // Enviar a la cola del display / alarma
      if (xQueueSend(xFilteredTempQueue, &filteredData, portMAX_DELAY) != pdPASS) {
        UARTSendError("Fallo al enviar a cola filtrada");
      }
    } else {
      UARTSendError("Error al recibir de la cola del sensor");
    }
  }
}

void vStartFilterTask(void) {
  xTaskCreate(vFilterTask, "Filter", FILTER_TASK_STACK_SIZE, NULL, configMAX_PRIORITIES - 2, NULL);
}
