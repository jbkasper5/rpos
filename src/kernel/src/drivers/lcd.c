#include "drivers/mailbox.h"
#include "drivers/lcd.h"
#include "utils/kprintf.h"
#include "mem/mem.h"
#include "macros.h"
#include "mem/mmap.h"

#define NUM_LINES 24
#define LINE_WIDTH 100

frame_t frame;
bool LCD_READY = FALSE;

static u32 mailbox[1024] __attribute__((aligned(16)));

static void _init_framebuffer(u32* mb, u32 width, u32 height, u32 depth) {
    u32 i = 0;

    mb[i++] = 104;       // Total size in bytes
    mb[i++] = 0;           // Request code

    // Tag: set physical size
    mb[i++] = TAG_SET_PHYSICAL_SIZE;
    mb[i++] = 8;
    mb[i++] = 0;
    mb[i++] = width;
    mb[i++] = height;

    // Tag: set virtual size
    mb[i++] = TAG_SET_VIRTUAL_SIZE;
    mb[i++] = 8;
    mb[i++] = 0;
    mb[i++] = width;
    mb[i++] = height;

    // Tag: set depth
    mb[i++] = TAG_SET_DEPTH;
    mb[i++] = 4;
    mb[i++] = 0;
    mb[i++] = depth;

    // Tag: allocate buffer
    mb[i++] = TAG_ALLOCATE_BUFFER;
    mb[i++] = 8;
    mb[i++] = 0;
    mb[i++] = 16; // alignment
    mb[i++] = 0;  // returned framebuffer size

    // Tag: get pitch
    mb[i++] = TAG_GET_PITCH;
    mb[i++] = 4;
    mb[i++] = 0;
    mb[i++] = 0;

    // End tag
    mb[i++] = TAG_END;

    // Send request
    mailbox_write(CHANNEL_PROP, (u64)mb & ~0xF);

    // Wait for response
    mailbox_read(CHANNEL_PROP);

    u64 fb_addr = mb[19] & 0x3FFFFFFF;  // clear high flags
    // u32 fb_size = mb[20] & 0x3FFFFFFF;
    u32 pitch   = mb[23] & 0x7FFFFFFF;


    // display uses AARRGGBB
    u32* fb_bytes = (u32 *)GPU_BUS_TO_ARM(fb_addr);

    frame.fb = (u32*) (fb_bytes ? pa_to_va((u64) fb_bytes) : 0);
    frame.width = width;
    frame.height = height;
    frame.pitch = pitch;
}

void write_pixel(u64 idx, u32 argb){
    frame.fb[idx] = argb;
}

int panel_ready(){
    return LCD_READY;
}

static void fill_screen(frame_t* f, u32 argb){
    // frame width = 800
    // frame hieght = 480
    // sizeof(argb) = 4
    memset(f->fb, argb, f->width * f->height * sizeof(argb));
}

int init_framebuffer(){
    _init_framebuffer(mailbox, 800, 480, 32);
    DEBUG("Frame buffer address: 0x%x\n", frame.fb);
    LCD_READY = (frame.fb) ? TRUE : FALSE;

    if(frame.fb){
        map_pages((u64) frame.fb, va_to_pa((u64) frame.fb), 376, MAP_KERNEL | MAP_READ | MAP_WRITE | MAP_NOCACHE, (u64) L0_TABLE);
        fill_screen(&frame, 0xFF000000);
    }

    return LCD_READY;
}