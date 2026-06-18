#ifndef UTILS_H
#define UTILS_H

#include "DriverLib.h"
#include "FreeRTOS.h"
#include "queue.h"
#include "semphr.h"

extern SemaphoreHandle_t xUartMutex;

#include  <string.h>

#define TEMP_MIN        20  // Temperatura mínima
#define TEMP_MAX        30  // Temperatura máxima

// Tamaños de stack para cada tarea (en palabras de 32 bits, con >= 20% margen)
#define SENSOR_TASK_STACK_SIZE 48
#define FILTER_TASK_STACK_SIZE 64
#define DISPLAY_TASK_STACK_SIZE 64
#define UART_CMD_TASK_STACK_SIZE 56
#define TOP_TASK_STACK_SIZE 64
#define ALARM_TASK_STACK_SIZE 56

// Funciones de sincronización y envío por UART
void UARTLock(void);
void UARTUnlock(void);
void UARTSendRaw(const char *str);
void UARTSend(const char *str);

// Función para enviar mensajes de error (atómico)
void UARTSendError(const char *errorMsg);

// Función para convertir int a string
void int_to_string(int value, char* str);

// Función para convertir long a string
void long_to_string(long value, char* str);

// Estructura para pasar datos del filtro al display
typedef struct {
  int temperature;
  long time_ms;
} TempData_t;

#endif /* UTILS_H */