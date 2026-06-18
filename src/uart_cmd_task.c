#include "uart_cmd_task.h"
#include "alarm_task.h"

static bool parsePositiveInt(const char *s, int *out) {
  if (s[0] == '\0') {
    return false;
  }
  int number = 0;
  for (int i = 0; s[i] != '\0'; i++) {
    if (s[i] >= '0' && s[i] <= '9') {
      number = number * 10 + (s[i] - '0');
    } else {
      return false;
    }
  }
  if (number <= 0) {
    return false;
  }
  *out = number;
  return true;
}

static void vUartCmdTask(void *pvParameters) {
  (void)pvParameters;
  char cmd[CMD_BUFFER_SIZE];
  char numStr[12];
  int index = 0;
  int number = 0;

  for (;;) {
    // Procesar todos los caracteres disponibles en el FIFO RX de UART0
    while (!(HWREG(UART0_BASE + UART_O_FR) & UART_FR_RXFE)) {
      char c = UARTCharGet(UART0_BASE);

      // Soportar Backspace / Delete
      if (c == '\b' || c == 0x7F) {
        if (index > 0) {
          index--;
        }
        continue;
      }

      // Si es retorno de carro o nueva línea, procesar comando completo
      if (c == '\r' || c == '\n') {
        if (index > 0) {
          cmd[index] = '\0';

          if (cmd[0] == 'N' && cmd[1] == '=') {
            if (parsePositiveInt(&cmd[2], &number) && number <= FILTER_N_MAX) {
              requestedN = number;
              int_to_string(number, numStr);
              UARTLock();
              UARTSendRaw("[OK] Filtro N actualizado a: ");
              UARTSendRaw(numStr);
              UARTSendRaw("\r\n");
              UARTUnlock();
            } else {
              UARTSendError("N invalido (use un entero entre 1 y 100)");
            }
          } else if (cmd[0] == 'T' && cmd[1] == '=') {
            if (parsePositiveInt(&cmd[2], &number)) {
              requestedAlarmThreshold = number;
              int_to_string(number, numStr);
              UARTLock();
              UARTSendRaw("[OK] Umbral de alarma T actualizado a: ");
              UARTSendRaw(numStr);
              UARTSendRaw(" C\r\n");
              UARTUnlock();
            } else {
              UARTSendError("T invalido (use un entero positivo)");
            }
          } else {
            UARTSendError("Comando invalido. Use N=X o T=X");
          }

          index = 0;
        }
      } else if (index < CMD_BUFFER_SIZE - 1) {
        cmd[index++] = c;
      }
    }

    // Evita busy-waiting al 49% de CPU cediendo el procesador 15ms entre sondeos
    vTaskDelay(pdMS_TO_TICKS(15));
  }
}

void vStartUartCmdTask(void) {
  xTaskCreate(vUartCmdTask, "UARTCmd", UART_CMD_TASK_STACK_SIZE, NULL, tskIDLE_PRIORITY + 1, NULL);
}
