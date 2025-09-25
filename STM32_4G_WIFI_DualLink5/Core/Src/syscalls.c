#include <sys/stat.h>
#include <stdlib.h>
#include <errno.h>
#include <stdio.h>
#include "stm32f1xx_hal.h"
#include "main.h"

int _write(int fd, char *ptr, int len)
{
    HAL_UART_Transmit(&huart1, (uint8_t*)ptr, len, 100);
    return len;
}

void _exit(int status) { while (1); }
void _kill(int pid, int sig) { (void)pid; (void)sig; }
int _getpid(void) { return 1; }
