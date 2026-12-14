1 #include <tamtypes.h>
2 #include <stdlib.h>
3 #include <kernel.h>
4 #include <gsKit.h>
5 #include <dmaKit.h>
6 #include <libpad.h>
GSGLOBAL *gsGlobal;
int padBuf[256] __attribute__((aligned(64)));
int padBuf2[256] __attribute__((aligned(64)));

typedef struct { int x, y, hp, max_hp, vivo, jefe, gordo, rapido, disparo; } Zombie;
typedef struct { int x, y, dx, dy, vivo, from; } Bala;
typedef struct { int x, y, dx, dy, t, vivo; } Granada;
typedef struct { int x, y, t, vivo, lado; } Lobo;
typedef struct { int x, y, hp, vivo, dir_x, dir_y, arma, balas_arma, cooldown, dashT, dashCd, granadas, torretas, imanes; } Jugador;
typedef struct { int x, y, hp, t, vivo; } Torreta;
typedef struct { int x, y, t, vivo; } Iman;

Jugador P1, P2;
int players = 1, nivel = 1, kills = 0, lastHeliKill = 0;
int tri_antes=0, tri2_antes=0, cuad_antes=0, r1_antes=0, r1_2_antes=0, circ_antes=0, start_antes=0, l1_antes=0, l2_antes=0;
int jugando = 0;
int casa_x=250, casa_y=60, casa_w=140, casa_h=100;
int heli_activo=0, heli_x=0, heli_y=0, heli_t=0;
Lobo lobos[2];
Zombie zombies[30];
Bala balas[100];
Bala balasEnemigas[30];
Granada granadasArr[10];
Torreta torretas[6];
Iman imanesArr[6];

void crear_zombies(){
 int es_jefe=(nivel%5==0); int total=14;
 for(int i=0;i<30;i++) zombies[i].vivo=0;
 for(int i=0;i<total;i++){
  zombies[i].x=rand()%600+20; zombies[i].y=rand()%400+20; zombies[i].vivo=1;
  zombies[i].jefe=0; zombies[i].gordo=0; zombies[i].rapido=0; zombies[i].disparo=0;
  if(es_jefe&&i==0){zombies[i].jefe=1; zombies[i].hp=120; zombies[i].max_hp=120;}
  else if(nivel>=8&&i%3==0){zombies[i].gordo=1; zombies[i].hp=18; zombies[i].max_hp=18;}
  else if(nivel>=3&&i%4==0){zombies[i].rapido=1; zombies[i].hp=2; zombies[i].max_hp=2;}
  else {zombies[i].hp=4; zombies[i].max_hp=4;}
 }
 for(int i=0;i<100;i++) balas[i].vivo=0;
 for(int i=0;i<30;i++) balasEnemigas[i].vivo=0;
 for(int i=0;i<10;i++) granadasArr[i].vivo=0;
 for(int i=0;i<6;i++){torretas[i].vivo=0; imanesArr[i].vivo=0;}
}
void reset_jugadores(){
 P1.x=300; P1.y=300; P1.hp=100; P1.vivo=1; P1.dir_x=1; P1.dir_y=0; P1.arma=0; P1.balas_arma=100; P1.cooldown=0; P1.dashT=0; P1.dashCd=0; P1.granadas=5; P1.torretas=3; P1.imanes=3;
 P2.x=340; P2.y=300; P2.hp=100; P2.vivo=(players==2); P2.dir_x=-1; P2.dir_y=0; P2.arma=0; P2.balas_arma=100; P2.cooldown=0; P2.dashT=0; P2.dashCd=0; P2.granadas=5; P2.torretas=3; P2.imanes=3;
}
void disparar(Jugador *pl,int from){
 if(pl->cooldown>0) return;
 if(pl->arma==0) pl->cooldown=14; if(pl->arma==1) pl->cooldown=28; if(pl->arma==2) pl->cooldown=7;
 int n=(pl->arma==1)?5:1;
 for(int b=0;b<n;b++){ for(int i=0;i<100;i++) if(!balas[i].vivo){ balas[i].vivo=1; balas[i].from=from; balas[i].x=pl->x+10; balas[i].y=pl->y+10; int ox=(pl->arma==1)?(b-2)*2:0; balas[i].dx=pl->dir_x*8+ox; balas[i].dy=pl->dir_y*8+ox; break; } }
 if(pl->arma!=0){ pl->balas_arma--; if(pl->balas_arma<=0){pl->arma=0; pl->balas_arma=100;} }
}
void crear_lobos(){ lobos[0].x=P1.x-60; lobos[0].y=P1.y-40; lobos[0].t=900; lobos[0].vivo=1; lobos[0].lado=0; lobos[1].x=P1.x+60; lobos[1].y=P1.y-40; lobos[1].t=900; lobos[1].vivo=1; lobos[1].lado=1; }int main(int argc,char *argv[]){
 gsGlobal=gsKit_init_global(); gsGlobal->Mode=GS_MODE_NTSC; gsGlobal->Width=640; gsGlobal->Height=448; gsGlobal->PSM=GS_PSM_CT24; gsGlobal->PSMZ=GS_PSMZ_16S; gsGlobal->ZBuffering=GS_SETTING_ON; gsGlobal->DoubleBuffering=GS_SETTING_ON; gsGlobal->PrimAlphaEnable=GS_SETTING_ON;
 dmaKit_init(D_CTRL_RELE_OFF,D_CTRL_MFD_OFF,D_CTRL_STS_UNSPEC,D_CTRL_STD_OFF,D_CTRL_RCYC_8,1<<DMA_CHANNEL_GIF);
 dmaKit_chan_init(DMA_CHANNEL_GIF); dmaKit_chan_init(DMA_CHANNEL_FROMSPR); dmaKit_chan_init(DMA_CHANNEL_TOSPR);
 gsKit_init_screen(gsGlobal); gsKit_set_clipping(gsGlobal); gsKit_mode_switch(gsGlobal,GS_ONESHOT);
 padInit(0); padPortOpen(0,0,padBuf); padPortOpen(1,0,padBuf2);
 crear_zombies(); reset_jugadores(); lobos[0].vivo=0; lobos[1].vivo=0;
 while(1){
  u32 p1data=0,p2data=0; u8 *pad=(u8*)padBuf; u8 *pad2=(u8*)padBuf2;
  if(padRead(0,0,pad)>0) p1data=0xffff^((pad[3]<<8)|pad[2]);
  if(padRead(1,0,pad2)>0) p2data=0xffff^((pad2[3]<<8)|pad2[2]);
  int start_ahora=(p1data&PAD_START)?1:0;
  if(!jugando){
   if(p1data&PAD_CROSS) players=1;
   if(p1data&PAD_SQUARE) players=2;
   if(start_ahora&&!start_antes){ jugando=1; nivel=1; kills=0; reset_jugadores(); crear_zombies(); }
  }
  start_antes=start_ahora;
  if(jugando){
   if(P1.vivo){
    int vel=(P1.dashT>0)?9:3;
    if(p1data&PAD_LEFT){P1.x-=vel; P1.dir_x=-1; P1.dir_y=0;}
    if(p1data&PAD_RIGHT){P1.x+=vel; P1.dir_x=1; P1.dir_y=0;}
    if(p1data&PAD_UP){P1.y-=vel; P1.dir_x=0; P1.dir_y=-1;}
    if(p1data&PAD_DOWN){P1.y+=vel; P1.dir_x=0; P1.dir_y=1;}
    if(p1data&PAD_CROSS) disparar(&P1,1);
    int tri=(p1data&PAD_TRIANGLE)?1:0; if(tri&&!tri_antes){P1.arma++; if(P1.arma>2)P1.arma=0; P1.balas_arma=100;} tri_antes=tri;
    int cuad=(p1data&PAD_SQUARE)?1:0; if(cuad&&!cuad_antes&&P1.granadas>0){P1.granadas--; for(int i=0;i<10;i++) if(!granadasArr[i].vivo){granadasArr[i].vivo=1; granadasArr[i].x=P1.x; granadasArr[i].y=P1.y; granadasArr[i].dx=P1.dir_x*5; granadasArr[i].dy=P1.dir_y*5; granadasArr[i].t=35; break;}} cuad_antes=cuad;
    int r1=(p1data&PAD_R1)?1:0; if(r1&&!r1_antes&&P1.dashCd<=0){P1.dashT=12; P1.dashCd=180;} r1_antes=r1;
    int circ=(p1data&PAD_CIRCLE)?1:0; if(circ&&!circ_antes) crear_lobos(); circ_antes=circ;
    int l1=(p1data&PAD_L1)?1:0; if(l1&&!l1_antes&&P1.torretas>0){P1.torretas--; for(int i=0;i<6;i++) if(!torretas[i].vivo){torretas[i].vivo=1; torretas[i].x=P1.x+40; torretas[i].y=P1.y; torretas[i].hp=50; torretas[i].t=0; break;}} l1_antes=l1;
    int l2=(p1data&PAD_L2)?1:0; if(l2&&!l2_antes&&P1.imanes>0){P1.imanes--; for(int i=0;i<6;i++) if(!imanesArr[i].vivo){imanesArr[i].vivo=1; imanesArr[i].x=P1.x; imanesArr[i].y=P1.y; imanesArr[i].t=300; break;}} l2_antes=l2;
   }
   if(players==2&&P2.vivo){
    int vel2=(P2.dashT>0)?9:3;
    if(p2data&PAD_LEFT){P2.x-=vel2; P2.dir_x=-1; P2.dir_y=0;}
    if(p2data&PAD_RIGHT){P2.x+=vel2; P2.dir_x=1; P2.dir_y=0;}
    if(p2data&PAD_UP){P2.y-=vel2; P2.dir_x=0; P2.dir_y=-1;}
    if(p2data&PAD_DOWN){P2.y+=vel2; P2.dir_x=0; P2.dir_y=1;}
    if(p2data&PAD_CROSS) disparar(&P2,2);
    int tri2=(p2data&PAD_TRIANGLE)?1:0; if(tri2&&!tri2_antes){P2.arma++; if(P2.arma>2)P2.arma=0; P2.balas_arma=100;} tri2_antes=tri2;
    int r1b=(p2data&PAD_R1)?1:0; if(r1b&&!r1_2_antes&&P2.dashCd<=0){P2.dashT=12; P2.dashCd=180;} r1_2_antes=r1b;
   }
   if(P1.x<20)P1.x=20; if(P1.x>620)P1.x=620; if(P1.y<20)P1.y=20; if(P1.y>428)P1.y=428;
   if(P2.x<20)P2.x=20; if(P2.x>620)P2.x=620; if(P2.y<20)P2.y=20; if(P2.y>428)P2.y=428;
   if(P1.cooldown>0)P1.cooldown--; if(P2.cooldown>0)P2.cooldown--;
   if(P1.dashT>0)P1.dashT--; if(P2.dashT>0)P2.dashT--;
   if(P1.dashCd>0)P1.dashCd--; if(P2.dashCd>0)P2.dashCd--;
   if(P1.x>casa_x&&P1.x<casa_x+casa_w&&P1.y>casa_y&&P1.y<casa_y+casa_h){if(P1.hp<100)P1.hp++;}
   if(players==2&&P2.x>casa_x&&P2.x<casa_x+casa_w&&P2.y>casa_y&&P2.y<casa_y+casa_h){if(P2.hp<100)P2.hp++;}
   if(kills>0&&kills%25==0&&kills!=lastHeliKill){lastHeliKill=kills; heli_activo=1; heli_x=P1.x; heli_y=P1.y-100; heli_t=900;}
   if(heli_activo){heli_t--; heli_x+=2; if(heli_x>640)heli_x=0; if(heli_t%15==0){for(int z=0;z<30;z++) if(zombies[z].vivo){for(int i=0;i<100;i++) if(!balas[i].vivo){balas[i].vivo=1; balas[i].from=1; balas[i].x=heli_x; balas[i].y=heli_y; balas[i].dx=(zombies[z].x>heli_x)?8:-8; balas[i].dy=(zombies[z].y>heli_y)?8:-8; break;} break;}} if(heli_t<=0)heli_activo=0;}
   for(int l=0;l<2;l++){if(!lobos[l].vivo)continue; lobos[l].t--; if(lobos[l].t<=0){lobos[l].vivo=0; continue;} int target=-1,md=1000000; for(int z=0;z<30;z++){if(!zombies[z].vivo)continue; if(l==0&&z%2==1)continue; if(l==1&&z%2==0)continue; int dx=zombies[z].x-lobos[l].x; int dy=zombies[z].y-lobos[l].y; int d=dx*dx+dy*dy; if(d<md){md=d; target=z;}} if(target!=-1){if(zombies[target].x>lobos[l].x)lobos[l].x+=4; else lobos[l].x-=4; if(zombies[target].y>lobos[l].y)lobos[l].y+=4; else lobos[l].y-=4; if(md<784){zombies[target].hp--; if(zombies[target].hp<=0){zombies[target].vivo=0; kills++;}}} else {if(P1.x>lobos[l].x)lobos[l].x+=3; else lobos[l].x-=3; if(P1.y>lobos[l].y)lobos[l].y+=3; else lobos[l].y-=3;}}
   for(int i=0;i<6;i++){if(!torretas[i].vivo)continue; torretas[i].t--; int zz=-1; for(int z=0;z<30;z++) if(zombies[z].vivo){zz=z; break;} if(zz!=-1&&torretas[i].t<=0){torretas[i].t=20; for(int b=0;b<100;b++) if(!balas[b].vivo){balas[b].vivo=1; balas[b].from=1; balas[b].x=torretas[i].x; balas[b].y=torretas[i].y; balas[b].dx=(zombies[zz].x>torretas[i].x)?8:-8; balas[b].dy=(zombies[zz].y>torretas[i].y)?8:-8; break;}}}
   for(int i=0;i<6;i++){if(!imanesArr[i].vivo)continue; imanesArr[i].t--; for(int z=0;z<30;z++){if(!zombies[z].vivo)continue; int dx=zombies[z].x-imanesArr[i].x; int dy=zombies[z].y-imanesArr[i].y; if(dx*dx+dy*dy<40000){if(zombies[z].x<imanesArr[i].x)zombies[z].x+=2; else zombies[z].x-=2; if(zombies[z].y<imanesArr[i].y)zombies[z].y+=2; else zombies[z].y-=2;}} if(imanesArr[i].t<=0)imanesArr[i].vivo=0;}
   for(int i=0;i<10;i++){if(!granadasArr[i].vivo)continue; granadasArr[i].x+=granadasArr[i].dx; granadasArr[i].y+=granadasArr[i].dy; granadasArr[i].t--; if(granadasArr[i].t<=0){granadasArr[i].vivo=0; for(int z=0;z<30;z++){if(!zombies[z].vivo)continue; int dx=zombies[z].x-granadasArr[i].x; int dy=zombies[z].y-granadasArr[i].y; if(dx*dx+dy*dy<14400){zombies[z].hp-=5; if(zombies[z].hp<=0){zombies[z].vivo=0; kills++;}}} int d1=(P1.x-granadasArr[i].x)*(P1.x-granadasArr[i].x)+(P1.y-granadasArr[i].y)*(P1.y-granadasArr[i].y); if(d1<6400)P1.hp-=10; if(players==2){int d2=(P2.x-granadasArr[i].x)*(P2.x-granadasArr[i].x)+(P2.y-granadasArr[i].y)*(P2.y-granadasArr[i].y); if(d2<6400)P2.hp-=10;}}}
   for(int i=0;i<100;i++){if(!balas[i].vivo)continue; balas[i].x+=balas[i].dx; balas[i].y+=balas[i].dy; if(balas[i].x<0||balas[i].x>640||balas[i].y<0||balas[i].y>448){balas[i].vivo=0; continue;} if(balas[i].from==1&&players==2&&P2.vivo){int dx=balas[i].x-P2.x; int dy=balas[i].y-P2.y; if(dx*dx+dy*dy<400){P2.hp-=5; balas[i].vivo=0; if(P2.hp<=0)P2.vivo=0; continue;}} if(balas[i].from==2&&P1.vivo){int dx=balas[i].x-P1.x; int dy=balas[i].y-P1.y; if(dx*dx+dy*dy<400){P1.hp-=5; balas[i].vivo=0; if(P1.hp<=0)P1.vivo=0; continue;}} for(int z=0;z<30;z++){if(!zombies[z].vivo)continue; int tam=zombies[z].jefe?38:zombies[z].gordo?30:20; int dx=balas[i].x-zombies[z].x; int dy=balas[i].y-zombies[z].y; if(dx*dx+dy*dy<tam*tam){zombies[z].hp-=1; if(balas[i].from==1&&P1.arma==0) zombies[z].hp-=1; if(balas[i].from==2&&P2.arma==0) zombies[z].hp-=1; balas[i].vivo=0; if(zombies[z].hp<=0){zombies[z].vivo=0; kills++;} break;}}}
   for(int i=0;i<30;i++){if(!zombies[i].vivo)continue; int vel=zombies[i].jefe?1:zombies[i].gordo?1:zombies[i].rapido?3:2; int tx=P1.x,ty=P1.y; if(players==2&&P2.vivo){int d1=(zombies[i].x-P1.x)*(zombies[i].x-P1.x)+(zombies[i].y-P1.y)*(zombies[i].y-P1.y); int d2=(zombies[i].x-P2.x)*(zombies[i].x-P2.x)+(zombies[i].y-P2.y)*(zombies[i].y-P2.y); if(d2<d1){tx=P2.x; ty=P2.y;}} if(zombies[i].x<tx)zombies[i].x+=vel; if(zombies[i].x>tx)zombies[i].x-=vel; if(zombies[i].y<ty)zombies[i].y+=vel; if(zombies[i].y>ty)zombies[i].y-=vel; if(zombies[i].jefe&&nivel>=10){zombies[i].disparo++; if(zombies[i].disparo>70){zombies[i].disparo=0; for(int b=0;b<30;b++) if(!balasEnemigas[b].vivo){balasEnemigas[b].vivo=1; balasEnemigas[b].x=zombies[i].x; balasEnemigas[b].y=zombies[i].y; balasEnemigas[b].dx=(tx>zombies[i].x)?4:-4; balasEnemigas[b].dy=(ty>zombies[i].y)?4:-4; break;}}} int dx1=zombies[i].x-P1.x; int dy1=zombies[i].y-P1.y; if(P1.vivo&&dx1*dx1+dy1*dy1<400){P1.hp--; if(P1.hp<=0)P1.vivo=0;} if(players==2&&P2.vivo){int dx2=zombies[i].x-P2.x; int dy2=zombies[i].y-P2.y; if(dx2*dx2+dy2*dy2<400){P2.hp--; if(P2.hp<=0)P2.vivo=0;}}}
   for(int i=0;i<30;i++){if(!balasEnemigas[i].vivo)continue; balasEnemigas[i].x+=balasEnemigas[i].dx; balasEnemigas[i].y+=balasEnemigas[i].dy; if(balasEnemigas[i].x<0||balasEnemigas[i].x>640||balasEnemigas[i].y<0||balasEnemigas[i].y>448){balasEnemigas[i].vivo=0; continue;} int dx=balasEnemigas[i].x-P1.x; int dy=balasEnemigas[i].y-P1.y; if(P1.vivo&&dx*dx+dy*dy<324){P1.hp-=8; balasEnemigas[i].vivo=0; if(P1.hp<=0)P1.vivo=0;} if(players==2&&P2.vivo){int dx2=balasEnemigas[i].x-P2.x; int dy2=balasEnemigas[i].y-P2.y; if(dx2*dx2+dy2*dy2<324){P2.hp-=8; balasEnemigas[i].vivo=0; if(P2.hp<=0)P2.vivo=0;}}}
   if(!P1.vivo&&(players==1||!P2.vivo)){jugando=0;}
   int vivos=0; for(int i=0;i<30;i++) if(zombies[i].vivo) vivos++;
   if(vivos==0){nivel++; P1.granadas=5; P1.torretas=3; P1.imanes=3; P2.granadas=5; if(nivel>20){jugando=0; nivel=1;} crear_zombies();}
  }
  if(!jugando){ gsKit_clear(gsGlobal,GS_SETREG_RGBAQ(0x00,0x00,0x80,0x00,0x00)); gsKit_prim_quad_gouraud(gsGlobal,270,150,370,150,270,250,370,250,GS_SETREG_RGBAQ(0xFF,0xFF,0xFF,0x80,0x00),GS_SETREG_RGBAQ(0xFF,0xFF,0xFF,0x80,0x00),GS_SETREG_RGBAQ(0xFF,0xFF,0xFF,0x80,0x00),GS_SETREG_RGBAQ(0xFF,0xFF,0xFF,0x80,0x00)); }
  else {
   gsKit_clear(gsGlobal,GS_SETREG_RGBAQ(0x2E,0x4A,0x22,0x00,0x00));
   gsKit_prim_quad_gouraud(gsGlobal,casa_x,casa_y,casa_x+casa_w,casa_y,casa_x,casa_y+casa_h,casa_x+casa_w,casa_y+casa_h,GS_SETREG_RGBAQ(0x8A,0x5A,0x2B,0x80,0x00),GS_SETREG_RGBAQ(0x8A,0x5A,0x2B,0x80,0x00),GS_SETREG_RGBAQ(0x8A,0x5A,0x2B,0x80,0x00),GS_SETREG_RGBAQ(0x8A,0x5A,0x2B,0x80,0x00));
   if(P1.vivo) gsKit_prim_quad_gouraud(gsGlobal,P1.x,P1.y,P1.x+20,P1.y,P1.x,P1.y+20,P1.x+20,P1.y+20,GS_SETREG_RGBAQ(0x00,0x99,0xFF,0x80,0x00),GS_SETREG_RGBAQ(0x00,0x99,0xFF,0x80,0x00),GS_SETREG_RGBAQ(0x00,0x99,0xFF,0x80,0x00),GS_SETREG_RGBAQ(0x00,0x99,0xFF,0x80,0x00));
   if(players==2&&P2.vivo) gsKit_prim_quad_gouraud(gsGlobal,P2.x,P2.y,P2.x+20,P2.y,P2.x,P2.y+20,P2.x+20,P2.y+20,GS_SETREG_RGBAQ(0xFF,0x33,0x33,0x80,0x00),GS_SETREG_RGBAQ(0xFF,0x33,0x33,0x80,0x00),GS_SETREG_RGBAQ(0xFF,0x33,0x33,0x80,0x00),GS_SETREG_RGBAQ(0xFF,0x33,0x33,0x80,0x00));
   for(int i=0;i<30;i++){if(!zombies[i].vivo)continue; int tam=zombies[i].jefe?38:zombies[i].gordo?30:zombies[i].rapido?14:20; int r=0,g=204,b=0; if(zombies[i].jefe){r=128;g=0;b=128;} if(zombies[i].gordo){r=160;g=32;b=240;} if(zombies[i].rapido){r=255;g=255;b=0;} gsKit_prim_quad_gouraud(gsGlobal,zombies[i].x,zombies[i].y,zombies[i].x+tam,zombies[i].y,zombies[i].x,zombies[i].y+tam,zombies[i].x+tam,zombies[i].y+tam,GS_SETREG_RGBAQ(r,g,b,0x80,0x00),GS_SETREG_RGBAQ(r,g,b,0x80,0x00),GS_SETREG_RGBAQ(r,g,b,0x80,0x00),GS_SETREG_RGBAQ(r,g,b,0x80,0x00));}
   for(int i=0;i<100;i++) if(balas[i].vivo) gsKit_prim_quad_gouraud(gsGlobal,balas[i].x,balas[i].y,balas[i].x+6,balas[i].y,balas[i].x,balas[i].y+6,balas[i].x+6,balas[i].y+6,GS_SETREG_RGBAQ(0xFF,0xFF,0x00,0x80,0x00),GS_SETREG_RGBAQ(0xFF,0xFF,0x00,0x80,0x00),GS_SETREG_RGBAQ(0xFF,0xFF,0x00,0x80,0x00),GS_SETREG_RGBAQ(0xFF,0xFF,0x00,0x80,0x00));
   for(int i=0;i<30;i++) if(balasEnemigas[i].vivo) gsKit_prim_quad_gouraud(gsGlobal,balasEnemigas[i].x,balasEnemigas[i].y,balasEnemigas[i].x+10,balasEnemigas[i].y,balasEnemigas[i].x,balasEnemigas[i].y+10,balasEnemigas[i].x+10,balasEnemigas[i].y+10,GS_SETREG_RGBAQ(0xFF,0x00,0x00,0x80,0x00),GS_SETREG_RGBAQ(0xFF,0x00,0x00,0x80,0x00),GS_SETREG_RGBAQ(0xFF,0x00,0x00,0x80,0x00),GS_SETREG_RGBAQ(0xFF,0x00,0x00,0x80,0x00));
   for(int i=0;i<10;i++) if(granadasArr[i].vivo) gsKit_prim_quad_gouraud(gsGlobal,granadasArr[i].x,granadasArr[i].y,granadasArr[i].x+10,granadasArr[i].y,granadasArr[i].x,granadasArr[i].y+10,granadasArr[i].x+10,granadasArr[i].y+10,GS_SETREG_RGBAQ(0x00,0x00,0x00,0x80,0x00),GS_SETREG_RGBAQ(0x00,0x00,0x00,0x80,0x00),GS_SETREG_RGBAQ(0x00,0x00,0x00,0x80,0x00),GS_SETREG_RGBAQ(0x00,0x00,0x00,0x80,0x00));
   for(int l=0;l<2;l++) if(lobos[l].vivo) gsKit_prim_quad_gouraud(gsGlobal,lobos[l].x,lobos[l].y,lobos[l].x+18,lobos[l].y,lobos[l].x,lobos[l].y+18,lobos[l].x+18,lobos[l].y+18,GS_SETREG_RGBAQ(0x99,0x99,0x99,0x80,0x00),GS_SETREG_RGBAQ(0x99,0x99,0x99,0x80,0x00),GS_SETREG_RGBAQ(0x99,0x99,0x99,0x80,0x00),GS_SETREG_RGBAQ(0x99,0x99,0x99,0x80,0x00));
   for(int i=0;i<6;i++) if(torretas[i].vivo) gsKit_prim_quad_gouraud(gsGlobal,torretas[i].x-12,torretas[i].y-12,torretas[i].x+12,torretas[i].y-12,torretas[i].x-12,torretas[i].y+12,torretas[i].x+12,torretas[i].y+12,GS_SETREG_RGBAQ(0x00,0xAA,0x77,0x80,0x00),GS_SETREG_RGBAQ(0x00,0xAA,0x77,0x80,0x00),GS_SETREG_RGBAQ(0x00,0xAA,0x77,0x80,0x00),GS_SETREG_RGBAQ(0x00,0xAA,0x77,0x80,0x00));
   for(int i=0;i<6;i++) if(imanesArr[i].vivo) gsKit_prim_quad_gouraud(gsGlobal,imanesArr[i].x-15,imanesArr[i].y-15,imanesArr[i].x+15,imanesArr[i].y-15,imanesArr[i].x-15,imanesArr[i].y+15,imanesArr[i].x+15,imanesArr[i].y+15,GS_SETREG_RGBAQ(0xE0,0x40,0xFB,0x80,0x00),GS_SETREG_RGBAQ(0xE0,0x40,0xFB,0x80,0x00),GS_SETREG_RGBAQ(0xE0,0x40,0xFB,0x80,0x00),GS_SETREG_RGBAQ(0xE0,0x40,0xFB,0x80,0x00));
   if(heli_activo) gsKit_prim_quad_gouraud(gsGlobal,heli_x-30,heli_y-15,heli_x+30,heli_y-15,heli_x-30,heli_y+15,heli_x+30,heli_y+15,GS_SETREG_RGBAQ(0x00,0xAA,0x77,0x80,0x00),GS_SETREG_RGBAQ(0x00,0xAA,0x77,0x80,0x00),GS_SETREG_RGBAQ(0x00,0xAA,0x77,0x80,0x00),GS_SETREG_RGBAQ(0x00,0xAA,0x77,0x80,0x00));
  }
  gsKit_sync_flip(gsGlobal); gsKit_queue_exec(gsGlobal); gsKit_queue_reset(gsGlobal->CurQueue);
 }
 return 0;
}
