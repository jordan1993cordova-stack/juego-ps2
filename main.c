#include <stdio.h>
#include <gsKit.h>
#include <dmaKit.h>
#include <libpad.h>
#include <kernel.h>

#define MAX_ZOMBIES 10

typedef struct {
    int x;
    int y;
    int speed;
    int alive;
} Zombie;

int main() {
    GSGLOBAL *gsGlobal = gsKit_init_global();

    gsGlobal->Mode = GS_MODE_NTSC;
    gsGlobal->Interlace = GS_INTERLACED;
    gsGlobal->Field = GS_FRAME;
    gsGlobal->Width = 640;
    gsGlobal->Height = 448;

    dmaKit_init(D_CTRL_RELE_OFF, D_CTRL_MFD_OFF, D_CTRL_STS_UNSPEC,
                D_CTRL_STD_OFF, D_CTRL_RCYC_8, 1 << DMA_CHANNEL_GIF);

    dmaKit_chan_init(DMA_CHANNEL_GIF);

    gsKit_init_screen(gsGlobal);
    gsKit_mode_switch(gsGlobal, GS_PERSISTENT);

    // Pad init
    static char padBuf[256] __attribute__((aligned(64)));
    padInit(0);
    padPortOpen(0, 0, padBuf);

    int player_x = 320;
    int player_y = 224;
    int player_speed = 4;

    Zombie zombies[MAX_ZOMBIES];

    for (int i = 0; i < MAX_ZOMBIES; i++) {
        zombies[i].x = (i * 60) % 640;
        zombies[i].y = (i * 40) % 448;
        zombies[i].speed = 1 + (i % 2);
        zombies[i].alive = 1;
    }

    struct padButtonStatus buttons;
    u32 paddata;
    u32 old_pad = 0;

    while (1) {
        // Read pad
        if (padRead(0, 0, &buttons) != 0) {
            paddata = 0xffff ^ buttons.btns;

            if (paddata & PAD_LEFT) player_x -= player_speed;
            if (paddata & PAD_RIGHT) player_x += player_speed;
            if (paddata & PAD_UP) player_y -= player_speed;
            if (paddata & PAD_DOWN) player_y += player_speed;

            // Left analog stick
            if (buttons.ljoy_h < 100) player_x -= player_speed;
            if (buttons.ljoy_h > 150) player_x += player_speed;
            if (buttons.ljoy_v < 100) player_y -= player_speed;
            if (buttons.ljoy_v > 150) player_y += player_speed;
        }

        if (player_x < 0) player_x = 0;
        if (player_x > 620) player_x = 620;
        if (player_y < 0) player_y = 0;
        if (player_y > 428) player_y = 428;

        // Move zombies toward player
        for (int i = 0; i < MAX_ZOMBIES; i++) {
            if (!zombies[i].alive) continue;
            if (zombies[i].x < player_x) zombies[i].x += zombies[i].speed;
            if (zombies[i].x > player_x) zombies[i].x -= zombies[i].speed;
            if (zombies[i].y < player_y) zombies[i].y += zombies[i].speed;
            if (zombies[i].y > player_y) zombies[i].y -= zombies[i].speed;
        }

        // Clear screen - dark blue background
        gsKit_clear(gsGlobal, GS_SETREG_RGBAQ(0, 0, 80, 0x80, 0x00));

        // Draw zombies - green squares
        for (int i = 0; i < MAX_ZOMBIES; i++) {
            if (!zombies[i].alive) continue;
            gsKit_prim_sprite(gsGlobal,
                zombies[i].x, zombies[i].y,
                zombies[i].x + 20, zombies[i].y + 20,
                1, GS_SETREG_RGBAQ(0, 255, 0, 0x80, 0x00));
        }

        // Draw player - red square
        gsKit_prim_sprite(gsGlobal,
            player_x, player_y,
            player_x + 20, player_y + 20,
            1, GS_SETREG_RGBAQ(255, 0, 0, 0x80, 0x00));

        gsKit_queue_exec(gsGlobal);
        gsKit_sync_flip(gsGlobal);
    }

    return 0;
}
