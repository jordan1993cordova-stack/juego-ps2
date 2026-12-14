#include <tamtypes.h>
#include <stdlib.h>
#include <kernel.h>
#include <gsKit.h>
#include <dmaKit.h>
#include <libpad.h>

GSGLOBAL *gsGlobal;

typedef struct { int x, y, vivo; } Zombie;
Zombie zombies[10];
int jugador_x = 320, jugador_y = 400;
int balas[20][2];

void crear_zombies() {
    for (int i = 0; i < 10; i++) {
        zombies[i].x = rand() % 600 + 20;
        zombies[i].y = rand() % 400 + 20;
        zombies[i].vivo = 1;
    }
    for (int i = 0; i < 20; i++) balas[i][0] = -100;
}

void disparar() {
    for (int i = 0; i < 20; i++) {
        if (balas[i][0] == -100) {
            balas[i][0] = jugador_x;
            balas[i][1] = jugador_y;
            break;
        }
    }
}

int main(int argc, char *argv[]) {
    u64 Blanco = GS_SETREG_RGBAQ(0xFF, 0xFF, 0xFF, 0x80, 0x00);
    u64 Verde = GS_SETREG_RGBAQ(0x00, 0xFF, 0x00, 0x80, 0x00);
    u64 Rojo = GS_SETREG_RGBAQ(0xFF, 0x00, 0x00, 0x80, 0x00);
    u64 Azul = GS_SETREG_RGBAQ(0x00, 0x00, 0xFF, 0x80, 0x00);

    dmaKit_init(D_CTRL_RELE_OFF, D_CTRL_MFD_OFF, D_CTRL_STS_UNSPEC, D_CTRL_STD_OFF, D_CTRL_RCYC_8, 1 << DMA_CHANNEL_GIF);
    dmaKit_chan_init(DMA_CHANNEL_GIF);

    gsGlobal = gsKit_init_global();
    gsGlobal->PrimAlphaEnable = GS_SETTING_ON;
    gsKit_init_screen(gsGlobal);
    gsKit_mode_switch(gsGlobal, GS_PERSISTENT);
    gsKit_set_clipping(gsGlobal);
    gsKit_set_test(gsGlobal, GS_ZTEST_OFF);

    padInit(0);
    padPortOpen(0, 0, 0);
    padStartCom();
    padSetMainMode(0, 0, PAD_MMODE_DIGITAL, PAD_MMODE_LOCK);
    while(padGetReqState(0, 0) != PAD_STATE_STABLE) {}

    crear_zombies();

    while(1) {
        struct padButtonStatus botones_pad;
        padRead(0, 0, &botones_pad);
        u16 botones = 0xffff ^ botones_pad.btns;
        if (botones & PAD_LEFT) jugador_x -= 4;
        if (botones & PAD_RIGHT) jugador_x += 4;
        if (botones & PAD_UP) jugador_y -= 4;
        if (botones & PAD_DOWN) jugador_y += 4;
        if (botones & PAD_CROSS) disparar();

        for (int i = 0; i < 20; i++) {
            if (balas[i][0] != -100) {
                balas[i][1] -= 8;
                if (balas[i][1] < 0) balas[i][0] = -100;
            }
        }

        gsKit_clear(gsGlobal, Blanco);
        gsKit_prim_quad_gouraud_3d(gsGlobal, jugador_x, jugador_y, 0, jugador_x+20, jugador_y, 0, jugador_x, jugador_y+20, 0, jugador_x+20, jugador_y+20, 0, Azul, Azul, Azul, Azul);
        for (int i = 0; i < 10; i++) {
            if (zombies[i].vivo) {
                gsKit_prim_quad_gouraud_3d(gsGlobal, zombies[i].x, zombies[i].y, 0, zombies[i].x+20, zombies[i].y, 0, zombies[i].x, zombies[i].y+20, 0, zombies[i].x+20, zombies[i].y+20, 0, Verde, Verde, Verde, Verde);
            }
        }
        for (int i = 0; i < 20; i++) {
            if (balas[i][0] != -100) {
                gsKit_prim_quad_gouraud_3d(gsGlobal, balas[i][0], balas[i][1], 0, balas[i][0]+4, balas[i][1], 0, balas[i][0], balas[i][1]+8, 0, balas[i][0]+4, balas[i][1]+8, 0, Rojo, Rojo, Rojo, Rojo);
            }
        }
        gsKit_sync_flip(gsGlobal);
    }
    return 0;
}
