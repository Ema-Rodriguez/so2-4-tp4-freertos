#include "uart_cmd_task.h"

static void vUartCmdTask(void *pvParameters) {
  char cmd[CMD_BUFFER_SIZE];
  int index = 0;
  int number = 0;
  bool isNumber = true;

  for (;;) {
    // Chequear si hay datos en el buffer de recepción
    if (!(HWREG(UART0_BASE + UART_O_FR) & UART_FR_RXFE)) {
      // Obtener desde el UART caracter por caracter
      char c = UARTCharGet(UART0_BASE);

      // Si es un retorno de carro o nueva línea, procesar comando completo
      if (c == '\r' || c == '\n') {
        if (index > 0) {
          cmd[index] = '\0'; // Terminar el string

          if (cmd[0] == 'N' && cmd[1] == '=') {
            number = 0;  // Reiniciar el número
            isNumber = true;

            for (int i = 2; cmd[i] != '\0'; i++) {
              if (cmd[i] >= '0' && cmd[i] <= '9')
                number = number * 10 + (cmd[i] - '0');
              else {
                isNumber = false;
                break;
              }
            }
            if (isNumber) {
              if (number > 0) requestedN = number;
            } else UARTSend("Error: Entrada no numerica\r\n");
          } 
          else if (cmd[0] == 'T' && cmd[1] == '=') {
            number = 0;
            isNumber = true;

            for (int i = 2; cmd[i] != '\0'; i++) {
              if (cmd[i] >= '0' && cmd[i] <= '9')
                number = number * 10 + (cmd[i] - '0');
              else {
                isNumber = false;
                break;
              }
            }
            if (isNumber) {
              if (number > 0) {
                 extern volatile int requestedAlarmThreshold;
                 requestedAlarmThreshold = number;
              }
            } else UARTSend("Error: Entrada no numerica\r\n");
          }
          
          index = 0;
        }
      }
      else if (index < CMD_BUFFER_SIZE - 1)
        cmd[index++] = c;
    }
  }
}


void vStartUartCmdTask(void) {
  xTaskCreate(vUartCmdTask, "UARTCmd", UART_CMD_TASK_STACK_SIZE, NULL, tskIDLE_PRIORITY, NULL);
}
