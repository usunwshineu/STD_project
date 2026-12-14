/*
 * HLK-LD2450 24 GHz radar, read over the UART (ACIA RX, pin 11)
 */
#ifndef LD2450_H
#define LD2450_H

#include <stdint.h>

typedef struct
{
    int16_t x;          // left/ right in mm
    int16_t y;          // distance in front of the radar mm
    int16_t speed;      // cm/s
} radar_target_t;

int ld2450_poll( radar_target_t targets[3], int * count );

// Counters
extern uint32_t ld2450_bytes;
extern uint32_t ld2450_frames;
extern uint32_t ld2450_bad_frames;

#endif
