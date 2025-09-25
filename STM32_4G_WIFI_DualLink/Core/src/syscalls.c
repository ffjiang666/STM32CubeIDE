#include <sys/stat.h>
#include <stdlib.h>
#include <errno.h>
#include <stdio.h>

int _write(int fd, char *ptr, int len)
{
    extern UART_HandleTypeDef huart1;
    HAL_UART_Transmit(&huart1, (uint8_t*)ptr, len, 100);
    return len;
}

// 其他弱函数（避免链接错误）
void _exit(int status) { while (1); }
void _kill(int pid, int sig) { (void)pid; (void)sig; }
int _getpid(void) { return 1; }
