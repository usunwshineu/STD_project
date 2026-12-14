/*
 * read target frames from radar
 */
#include <stdio.h>
#include "acia.h"
#include "ld2450.h"

#define FRAME_LEN 30

static const uint8_t header[4] = {0xAA, 0xFF, 0x03, 0x00};

static uint8_t frame[FRAME_LEN];
static int frame_pos = 0;

// counters
uint32_t ld2450_bytes = 0;
uint32_t ld2450_frames = 0;
uint32_t ld2450_bad_frames = 0;


static int16_t decode(uint8_t low, uint8_t high)
{
    int16_t value = ((high & 0x7F ) << 8) | low;

    if(high & 0x80)
    {
        return value;
    }
    else
    {
        return -value;
    }
}

static void read_frame(radar_target_t targets[3], int * count)
{
    int n = 0;

    for(int i = 0; i < 3; i++)
    {
        uint8_t * t = &frame[4 + i * 8];
        int empty = 1;
        int k;

        for(k = 0; k < 8; k++)
        {
            if(t[k] != 0)
            {
                empty = 0;
            }
        }

        if(!empty)
        {
            targets[n].x = decode(t[0], t[1]);
            targets[n].y = decode(t[2], t[3]);
            targets[n].speed = decode(t[4], t[5]);
            n++;
        }
    }

    *count = n;
}

int ld2450_poll(radar_target_t targets[3], int * count)
{
    int c;
    int got_frame = 0;

    while((c = acia_getc()) != EOF)
    {
        uint8_t b = (uint8_t) c;

        ld2450_bytes++;

        if(frame_pos < 4)
        {
            if(b == header[frame_pos])
            {
                frame[frame_pos] = b;
                frame_pos++;
            }
            else if(b == header[0])
            {
                frame[0] = b; 
                frame_pos = 1;
            }
            else
            {
                frame_pos = 0;
            }
            continue;
        }

        frame[frame_pos] = b;
        frame_pos++;

        if(frame_pos == FRAME_LEN)
        {
            if(frame[28] == 0x55 && frame[29] == 0xCC)
            {
                read_frame(targets, count);
                got_frame = 1;
                ld2450_frames++;
            }
            else
            {
                ld2450_bad_frames++;
            }
            frame_pos = 0;
        }
    }

    return got_frame;
}
