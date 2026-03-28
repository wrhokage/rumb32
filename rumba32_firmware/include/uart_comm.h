#ifndef UART_COMM_H
#define UART_COMM_H

#include <Arduino.h>

void initUART();
void processUARTCommands();
void sendStatus(bool isCutting);
void sendEvent(const char* event_type, const char* msg);

#endif