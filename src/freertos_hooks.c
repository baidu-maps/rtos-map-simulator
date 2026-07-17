#include "FreeRTOS.h"
#include "task.h"

#include <stdio.h>

void vApplicationMallocFailedHook(void) {
    fprintf(stderr, "FreeRTOS malloc failed\n");
    taskDISABLE_INTERRUPTS();
    for (;;) {
    }
}

void vApplicationStackOverflowHook(TaskHandle_t xTask, char* pcTaskName) {
    (void)xTask;
    fprintf(stderr, "FreeRTOS stack overflow: %s\n", pcTaskName ? pcTaskName : "unknown");
    taskDISABLE_INTERRUPTS();
    for (;;) {
    }
}
