#include <gsKit.h>
#include <dmaKit.h>
#include <pad.h>

int padBuf[256] __attribute__((aligned(64)));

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

    padInit(0);
    padPortOpen(0, 0, padBuf);

    int px = 320, py = 240;
    int zx[10], zy[10];
    for(int i=0;i<10;i++){ zx[i]= (i*60)%600+20; zy[i]= (i*40)%400+20; }

    while (1) {
        // CONTROL
        u8 *pad = (u8*)padBuf;
        u32 paddata = 0;
        if(padRead(0, 0, pad) > 0) {
            paddata = 0xffff ^ ((pad[3] << 8) | pad[2]);
            if(paddata & PAD_LEFT) px -= 3;
            if(paddata & PAD_RIGHT) px += 3;
            if(paddata & PAD_UP) py -= 3;
            if(paddata & PAD_DOWN) py += 3;
        }
        if(px<20) px=20; if(px>600) px=600;
        if(py<20) py=20; if(py>400) py=400;

        // ZOMBIES TE SIGUEN
        for(int i=0;i<10;i++){
            if(zx[i] < px) zx[i] += 1;
            if(zx[i] > px) zx[i] -= 1;
            if(zy[i] < py) zy[i] += 1;
            if(zy[i] > py) zy[i] -= 1;
        }

        // FONDO VERDE PASTO
        gsKit_clear(gsGlobal, GS_SETREG_RGBAQ(46, 74, 34, 0x80, 0x00));

        // JUGADOR AZUL
        gsKit_prim_quad_gouraud(gsGlobal, px, py, px+20, py, px, py+20, px+20, py+20,
            GS_SETREG_RGBAQ(0,153,255,0x80,0x00), GS_SETREG_RGBAQ(0,153,255,0x80,0x00),
            GS_SETREG_RGBAQ(0,153,255,0x80,0x00), GS_SETREG_RGBAQ(0,153,255,0x80,0x00));

        // ZOMBIES VERDES
        for(int i=0;i<10;i++){
            gsKit_prim_quad_gouraud(gsGlobal, zx[i], zy[i], zx[i]+20, zy[i], zx[i], zy[i]+20, zx[i]+20, zy[i]+20,
                GS_SETREG_RGBAQ(0,204,0,0x80,0x00), GS_SETREG_RGBAQ(0,204,0,0x80,0x00),
                GS_SETREG_RGBAQ(0,204,0,0x80,0x00), GS_SETREG_RGBAQ(0,204,0,0x80,0x00));
        }

        gsKit_queue_exec(gsGlobal);
        gsKit_sync_flip(gsGlobal);
    }
    return 0;
}
