#ifndef FILTER_TASK_H
#define FILTER_TASK_H

#include "FreeRTOS.h"
#include "task.h"
#include "utils.h"

// Tamaño default y límite seguro del filtro pasa bajos
#define FILTER_N_DEFAULT   10
#define FILTER_N_MAX       100

extern QueueHandle_t xTemperatureQueue;
extern QueueHandle_t xFilteredTempQueue;
extern volatile int currentN;    // Número de muestras actual para el filtro
extern volatile int requestedN;  // Nuevo número de muestras solicitado por UART

// Función para crear la tarea
void vStartFilterTask(void);

#endif /* FILTER_TASK_H */
