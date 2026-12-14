/*
 * street light - only the radar
 * One task, every 20 ms:
 *   - reads what the radar has sent (ld2450_poll)
 *   - prints every target it sees on the UART
 *   - LED d4 (pin 43) on while someone is seen
 *   - once per second prints how many bytes and frames arrived
 *
 * UART: 256000 baud
 */

#include <stdint.h>
#include "FreeRTOS.h"
#include "task.h"
#include "up5k_riscv.h"
#include "acia.h" //for UART
#include "printf.h"
#include "ld2450.h"

#define LED_RADAR           LED_D4
#define LED_ERROR           LED_D3

#define PERIOD_MS           20

// class from speed (cm/s)
#define PERSON_MAX_SPEED    250         //9 km/h
#define BICYCLE_MAX_SPEED   700         //25 km/h
static const char * class_name(int speed)
{
    if(speed < 0)
    {
        speed = -speed;
    }

    if(speed < PERSON_MAX_SPEED)
    {
        return "person";
    }
    if(speed < BICYCLE_MAX_SPEED)
    {
        return "bicycle";
    }
    return "car";
}

static void print_time(void)
{
    uint32_t ms = xTaskGetTickCount() * portTICK_PERIOD_MS;

    printf("t=%u.%03us  ", (unsigned) (ms / 1000), (unsigned) (ms % 1000));
}

static void radar_task(void * pv)
{
    TickType_t last_wake = xTaskGetTickCount();
    radar_target_t targets[3];
    int count;
    int someone_before = 0;
    int loop = 0;

    while(1)
    {
        xTaskDelayUntil(&last_wake, pdMS_TO_TICKS(PERIOD_MS)); //20ms wait before reading again
        loop++;

        //once every 20 ms: check radar
        if(ld2450_poll(targets, &count))
        {
            if(count > 0)
            {
                gp_out = gp_out & ~LED_RADAR;       // LED active low

                for(int i = 0; i < count; i++)
                {
                    print_time();
                    printf("target %d: x=%d mm  y=%d mm  speed=%d cm/s  -> %s\r\n",
                           i + 1,
                           (int) targets[i].x,
                           (int) targets[i].y,
                           (int) targets[i].speed,
                           class_name(targets[i].speed));
                }
                someone_before = 1;
            }
            else
            {
                gp_out = gp_out | LED_RADAR;        // LED off

                if(someone_before)
                {
                    print_time();
                    printf("nobody\r\n");          
                }
                someone_before = 0;
            }
        }

        // once per second: check frames and bytes received
        if(loop % (1000 / PERIOD_MS) == 0)
        {
            print_time();
            printf("[radar] bytes=%u  frames=%u  bad=%u\r\n",
                   (unsigned) ld2450_bytes,
                   (unsigned) ld2450_frames,
                   (unsigned) ld2450_bad_frames);
        }
    }
}

int main(void)
{
    init_printf(0, acia_printf_putc);
    printf("\r\n\r\nStreet light: radar test\r\n");

    gp_out = LED_D1 | LED_D2 | LED_D3 | LED_D4;     // all LEDs off (active-low)

    configASSERT(xTaskCreate(radar_task, "RADAR", 256, NULL, 2, NULL) == pdPASS);

    vTaskStartScheduler();          // never returns
    return 0;
}

// a configASSERT() failed
void vAssertCalled(const char * file, int line)
{
    taskDISABLE_INTERRUPTS();
    printf("\r\nERROR: assert failed in %s line %d\r\n", (char *) file, line);
    gp_out = gp_out & ~LED_ERROR;
    while(1)
    {
    }
}

void vApplicationStackOverflowHook(TaskHandle_t task, char * name)
{
    (void) task;
    taskDISABLE_INTERRUPTS();
    printf("\r\nERROR: stack overflow in task %s\r\n", name);
    gp_out = gp_out & ~LED_ERROR;
    while(1)
    {
    }
}