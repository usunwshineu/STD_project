/*
 * FreeRTOSConfig.h
 * VexRiscv on iCE40UP5K, emeb up5k_riscv SoC
 *
 * Kernel:  FreeRTOS-Kernel V11.1
 * Port:    portable/GCC/RISC-V
 * Chip:    portable/GCC/RISC-V/chip_specific_extensions/RV32I_CLINT_no_extensions
 * Heap:    portable/MemMang/heap_4.c
 * Build:   see Makefile in this folder
 */
#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

#define configCPU_CLOCK_HZ                      (12000000UL)
#define configTICK_RATE_HZ                      (1000)

#define configMTIME_BASE_ADDRESS                (0x70000000UL)
#define configMTIMECMP_BASE_ADDRESS             (0x70000008UL)

// Scheduler
#define configUSE_PREEMPTION                    1
#define configUSE_TIME_SLICING                  1
#define configUSE_PORT_OPTIMISED_TASK_SELECTION 0
#define configMAX_PRIORITIES                    5
#define configMINIMAL_STACK_SIZE                (128)     
#define configMAX_TASK_NAME_LEN                 8
#define configTICK_TYPE_WIDTH_IN_BITS           TICK_TYPE_WIDTH_32_BITS
#define configIDLE_SHOULD_YIELD                 1

// Memory
#define configSUPPORT_DYNAMIC_ALLOCATION        1
#define configSUPPORT_STATIC_ALLOCATION         0
#define configTOTAL_HEAP_SIZE                   (16 * 1024)
#define configISR_STACK_SIZE_WORDS              256       

// Features
#define configUSE_MUTEXES                       1
#define configUSE_COUNTING_SEMAPHORES           1
#define configUSE_RECURSIVE_MUTEXES             0
#define configUSE_QUEUE_SETS                    0
#define configQUEUE_REGISTRY_SIZE               0
#define configUSE_TASK_NOTIFICATIONS            1
#define configUSE_TIMERS                        0
#define configUSE_CO_ROUTINES                   0

// Hooks and debugging
#define configUSE_IDLE_HOOK                     0
#define configUSE_TICK_HOOK                     0
#define configUSE_MALLOC_FAILED_HOOK            1   
#define configCHECK_FOR_STACK_OVERFLOW          2 
#define configUSE_TRACE_FACILITY                0
#define configGENERATE_RUN_TIME_STATS           0

void vAssertCalled(const char * pcFile, int iLine);
#define configASSERT(x)    do {if((x) == 0) vAssertCalled(__FILE__, __LINE__); } while(0)

// API
#define INCLUDE_vTaskDelay                      1
#define INCLUDE_xTaskDelayUntil                 1
#define INCLUDE_vTaskDelete                     1
#define INCLUDE_vTaskSuspend                    1
#define INCLUDE_uxTaskGetStackHighWaterMark     1
#define INCLUDE_xTaskGetSchedulerState          1

#endif
