#include <gsKit.h>
#include <dmaKit.h>
#include <libpad.h>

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

        for(int
