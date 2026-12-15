#include <gsKit.h>
#include <dmaKit.h>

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

    int px = 320, py = 240;
    int dirx = 2, diry = 1;
    int zx[10], zy[10];
    for(int i=0;i<10;i++){ zx[i]= (i*60)%600+20; zy[i]= (i*40)%400+20; }

    while (1) {
        px += dirx; py += diry;
        if(px<20 || px>600) dirx = -dirx;
        if(py<20 || py>400) diry = -diry;

        for(int i=0;i<10;i++){
            if(zx[i] < px) zx[i] += 1;
            if(zx[i] > px) zx[i] -= 1;
            if(zy[i] < py) zy[i] += 1;
            if(zy[i] > py) zy[i] -= 1;
        }

        gsKit_clear(gsGlobal, GS_SETREG_RGBAQ(46, 74, 34, 0x80, 0x00));

        gsKit_prim_quad(gsGlobal, px, py, px+20, py, px, py+20, px+20, py+20, 1, GS_SETREG_RGBAQ(0,153,255,0x80,0x00));

        for(int i=0;i<10;i++){
            gsKit_prim_quad(gsGlobal, zx[i], zy[i], zx[i]+20, zy[i], zx[i], zy[i]+20, zx[i]+20, zy[i]+20, 1, GS_SETREG_RGBAQ(0,204,0,0x80,0x00));
        }

        gsKit_queue_exec(gsGlobal);
        gsKit_sync_flip(gsGlobal);
    }
    return 0;
}
