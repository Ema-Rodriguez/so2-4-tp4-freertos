#include "utils.h"

void UARTLock(void)
{
  if (xUartMutex != NULL) {
    xSemaphoreTake(xUartMutex, portMAX_DELAY);
  }
}

void UARTUnlock(void)
{
  if (xUartMutex != NULL) {
    xSemaphoreGive(xUartMutex);
  }
}

void UARTSendRaw(const char *str)
{
  while (*str) {
    UARTCharPut(UART0_BASE, *str++);
  }
}

void UARTSend(const char *str)
{
  UARTLock();
  UARTSendRaw(str);
  UARTUnlock();
}

void UARTSendError(const char *errorMsg)
{
  UARTLock();
  UARTSendRaw("[ERROR] ");
  UARTSendRaw(errorMsg);
  UARTSendRaw("\r\n");
  UARTUnlock();
}

void int_to_string(int value, char *str)
{
  long_to_string((long)value, str);
}

void long_to_string(long value, char *str)
{
  int i = 0;
  int isNegative = 0;

  if (value == 0) {
    str[0] = '0';
    str[1] = '\0';
    return;
  }

  if (value < 0) {
    isNegative = 1;
    value = -value;
  }

  while (value > 0) {
    str[i++] = '0' + (value % 10);
    value /= 10;
  }

  if (isNegative) {
    str[i++] = '-';
  }

  str[i] = '\0';

  for (int j = 0; j < i / 2; j++) {
    char temp = str[j];
    str[j] = str[i - 1 - j];
    str[i - 1 - j] = temp;
  }
}
