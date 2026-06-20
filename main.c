/*
 * Trabajo Práctico N°4: RTOS
 * Facultad de Ciencias Exactas, Físicas y Naturales
 * Universidad Nacional de Córdoba
 *
 * Descripción:
 * Este programa implementa un sistema de tiempo real utilizando FreeRTOS
 * sobre ARM Cortex-M3 (Stellaris LM3S811 en QEMU).
 *
 * Tareas:
 * - Sensor Task: Simula un sensor de temperatura a 10 Hz.
 * - Filter Task: Aplica un filtro pasa bajos de ventana dinámica N.
 * - Display Task: Grafica los valores filtrados en el display OLED.
 * - UART Command Task: Procesa comandos N=X y T=X recibidos por UART.
 * - Top Task: Imprime estadísticas periódicas de CPU, stack y heap libre.
 * - Alarm Task: Monitorea umbral crítico de temperatura vía xQueuePeek.
 *
 * Autor:
 * Ema Rodriguez
 */

/* Environment includes. */
#include "drivers/DriverLib.h"

/* Scheduler includes. */
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"

/* Application includes. */
#include "utils.h"
#include "sensor_task.h"
#include "filter_task.h"
#include "display_task.h"
#include "uart_cmd_task.h"
#include "top_task.h"
#include "alarm_task.h"

void vWelcomeMessage(void);

/* Colas y mutex globales */
QueueHandle_t xTemperatureQueue = NULL;   // Cola sensor -> filtro
QueueHandle_t xFilteredTempQueue = NULL;  // Cola filtro -> display / alarma
SemaphoreHandle_t xUartMutex = NULL;      // Mutex de exclusión mutua para UART0

int main(void) {
  /* Mensaje de bienvenida por UART (previo al scheduler) */
  vWelcomeMessage();

  /* Crear colas de comunicación IPC */
  xTemperatureQueue = xQueueCreate(10, sizeof(int));
  xFilteredTempQueue = xQueueCreate(10, sizeof(TempData_t));

  /* Crear mutex para acceso atómico a UART0 */
  xUartMutex = xSemaphoreCreateMutex();

  /* Verificar creación de recursos */
  if (xTemperatureQueue == NULL || xFilteredTempQueue == NULL || xUartMutex == NULL) {
    UARTSendRaw("[ERROR] Fallo al inicializar colas o mutex UART\r\n");
    while (1);
  }

  /* Iniciar tareas del sistema */
  vStartSensorTask();
  vStartFilterTask();
  vStartDisplayTask();
  vStartUartCmdTask();
  vStartTopTask();
  vStartAlarmTask();

  /* Iniciar el scheduler de FreeRTOS */
  vTaskStartScheduler();

  /* Solo llega aquí si no hubo heap suficiente para la tarea IDLE */
  UARTSendRaw("[ERROR] Memoria insuficiente al iniciar el scheduler\r\n");
  while (1);

  return 0;
}

/* Hook invocado automáticamente por FreeRTOS ante desbordamiento de stack */
void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName) {
  (void)xTask;
  taskDISABLE_INTERRUPTS();
  UARTSendRaw("\r\n[FATAL] Stack overflow detectado en tarea: ");
  UARTSendRaw(pcTaskName);
  UARTSendRaw("\r\n");
  for (;;);
}

void vWelcomeMessage(void) {
  UARTSendRaw("\r\n\r\nBienvenidos al Trabajo Practico N°4: RTOS (FreeRTOS)\r\n");
  UARTSendRaw("FCEFyN - UNC | Sistemas Operativos II\r\n");
  UARTSendRaw("Autor: Ema Rodriguez\r\n");
  UARTSendRaw("Comandos UART disponibles:\r\n");
  UARTSendRaw("  - N=X : Cambia la ventana del filtro pasa bajos (1..100, default N=10)\r\n");
  UARTSendRaw("  - T=X : Cambia el umbral de alarma critica en C (default T=45)\r\n\r\n");
}
