/* ST@R•FL€X for the FM-1: sound engine and screen, one file, no libraries.
 * Everything here is original code. The outside world calls the sf_* functions:
 *   sf_init, sf_event (a control moved), sf_render (audio), sf_draw (the 240x240 screen).
 * Float only, static memory only, so it can run on the FM-1's chip as it does in a browser. */
typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32; typedef short i16; typedef int i32;
#include "assets.h"
#include "trim.h"
#include "logo.h"
#include "vox.h"
#include "ship.h"
#define SR 44100.0f
#ifdef __wasm_standalone_preview__
#endif
#define EXPORT(n)
#include "sf.h"
/* ---------------------------------------------------------------- maths */
static inline float clampf(float x,float a,float b){return x<a?a:x>b?b:x;}
static inline float absf(float x){return x<0?-x:x;}
static float exp2_(float x){union{float f;i32 i;}u;i32 n;float f;if(x<-60)return 0;if(x>60)x=60;n=(i32)x;if((float)n>x)n--;f=x-n;
 u.f=1.0f+f*(0.693147f+f*(0.240227f+f*(0.0555041f+f*(0.00961813f+f*0.00133336f))));u.i+=n<<23;return u.f;}
static float sin1(float p){p-=(float)(i32)p;if(p<0)p+=1;float x=p<0.5f?p:p-1.0f;float y=8.0f*x-16.0f*x*absf(x);return 0.225f*(y*absf(y)-y)+y;} /* p in turns */
static inline float sat(float x){x=clampf(x,-3,3);return x*(27.0f+x*x)/(27.0f+9.0f*x*x);}
static u32 rs=0x1234567;static inline u32 rnd(void){rs^=rs<<13;rs^=rs>>17;rs^=rs<<5;return rs;}
static inline float rndf(void){return (float)(i32)rnd()*(1.0f/2147483648.0f);}

/* --------------------------------------------------------------- sounds */
enum{WAVE,MIX2,SEMI2,DET,SUB,NOIS,CUT,RES,FENV,FDEC,ATK,DEC,SUS,REL,LRATE,LCUT,LPIT,DRV,CHO,DTIM,DFB,DMIX,REV,MODE,GLI,FMI,ARPM,TEMPO,WID,FAT,NP};   /* WID: how far left and right it reaches. FAT: ummph */
enum{SAW,PUL,TRI,SUP,FMS,ORG,VOX};              /* oscillator models */
enum{POLY,MONO,UNI};
typedef struct{const char*n;u8 p[NP];}snd_t;
#define BANKS 8
#define PER 10
#define SFVER "1.6.0"
#define CHM 0.350f
#define CHB 40                               /* choir and drum levels: boot songs, then loops */
#define DGB 1.150f
#define CHL 0.450f
#define DGL 1.050f
#define FXB 1.90f                          /* the FILEX lead: boot song, then loop */
#define FXL 1.90f
#define NC1 80                              /* the choirs: four more for First Flight, four for Going Home */
#define NS (BANKS*PER+32)                       /* 14 a track */
static const unsigned char XB[22]={0,0,0,0,2,2,3,3,3,3,4,4,4,4,6,6,6,6,7,7,7,7};
#define BKOF(i) ((i)<NC1?(i)/PER:(i)<NC1+4?1:(i)<NC1+8?5:(i)<NC1+10?2:XB[(i)-NC1-10])
/* The numbers the world knows a sound by: 0-89, then the eight logs, then the kit, then the 22 that came in 1.5. A loop kept by an
 * older version opens with the right names, and program changes stay where they were. */
#define EXT(i) ((i)<90?(i):(i)<NS?(i)+9:(i)-22)
#define INT(i) ((i)<90?(i):(i)<99?(i)+22:(i)<121?(i)-9:0)
#define USERS 8
static const char*const BANKN[BANKS+1]={"ABOUT LAST NIGHT","FIRST FLIGHT","MONSTRO","REBOOT & RECREWT","F.I.L.E.X.","GOING HOME","BIRTH OF A STAR","RmR","YOUR LOG"};
/*            wav mix sem det sub noi cut res fen fdc atk dec sus rel lrt lcu lpi drv cho dtm dfb dmx rev mod gli fmi arp tmp */
static const snd_t SND[NS]={
{"NIGHT PRIOR",{SUP,70,64,38,30,0,62,20,40,58,22,70,90,62,40,8,4,18,70,3,50,30,52,POLY,0,0,0,104,70,30}},
{"THE TOAST",{PUL,60,76,14,0,0,62,34,60,38,0,52,20,44,50,0,6,20,64,2,48,34,36,POLY,0,0,0,112,66,42}},
{"RUSTED BASS",{SAW,96,52,10,90,0,46,40,66,40,0,58,60,24,40,0,0,82,10,2,30,6,10,MONO,18,0,0,112,24,96}},
{"PREFLIGHT",{TRI,50,83,8,0,4,80,10,20,40,2,50,30,56,60,0,8,8,60,3,58,46,50,POLY,0,0,0,104,62,30}},
{"HANGAR KEYS",{FMS,40,76,8,20,0,90,0,10,40,0,66,36,52,44,0,0,14,56,3,40,22,40,POLY,0,46,0,104,64,44}},
{"FULL POWNER",{SUP,90,76,54,64,6,98,14,20,50,0,60,100,40,60,0,4,70,50,2,46,28,34,UNI,10,0,0,120,112,96}},
{"LAST CALL",{PUL,63,71,29,32,1,90,16,63,36,0,48,30,28,40,0,0,20,60,2,44,26,24,POLY,0,0,0,112,66,46}},
{"GARAGE BASS",{SAW,70,57,16,92,0,54,30,62,44,0,60,70,26,40,0,0,78,16,2,20,4,8,MONO,12,0,0,112,24,96}},
{"NEON SPILL",{PUL,62,64,14,44,7,102,30,45,50,2,60,90,36,70,0,14,56,56,3,50,34,34,MONO,40,0,0,112,92,72}},
{"BIG TALK",{SUP,91,76,37,66,1,54,26,74,40,0,54,50,26,50,0,0,62,40,2,40,20,24,POLY,0,0,0,112,84,72}},
{"FIRST LIGHT",{SUP,60,76,44,0,0,74,18,30,64,40,80,90,80,30,14,4,8,72,3,60,40,72,POLY,0,0,0,116,84,34}},
{"LAUNCH ARP",{SAW,70,76,12,34,0,60,44,58,34,0,42,10,34,30,18,0,26,50,3,62,48,40,POLY,0,0,3,124,84,58}},
{"THRUSTERS",{PUL,80,57,20,80,30,54,30,50,60,8,70,90,50,24,20,0,80,20,2,30,10,30,MONO,26,0,0,116,40,92}},
{"SUNRISE GATE",{SUP,80,71,46,22,0,82,20,20,40,0,50,70,30,30,10,0,20,66,3,56,38,56,POLY,0,0,6,124,94,56}},
{"HERO LEAD",{SAW,90,64,22,40,0,88,24,30,54,2,60,100,40,70,0,14,54,44,3,54,40,40,MONO,34,0,0,120,100,86}},
{"STARBOARD",{PUL,64,76,16,30,0,66,36,40,46,0,54,40,40,54,0,4,30,58,2,50,30,34,POLY,0,0,2,124,82,58}},
{"WINDOW SEAT",{TRI,52,83,1,0,0,81,30,16,34,0,50,14,50,40,0,4,40,54,3,64,48,54,POLY,0,0,0,120,64,30}},
{"DEEP BURN",{SAW,80,52,20,124,0,34,8,48,60,4,70,100,40,30,10,0,40,20,2,20,4,14,MONO,20,0,0,120,12,84}},
{"FULL CLIMB",{SUP,96,76,34,44,0,106,13,48,70,10,70,110,50,36,0,2,65,60,3,50,34,44,POLY,0,0,0,120,112,84}},
{"CABIN GLOW",{ORG,43,76,40,2,16,88,26,14,60,30,80,100,80,24,8,6,34,80,3,54,32,70,POLY,0,0,0,120,60,18}},
{"THE MASS",{SUP,90,52,70,110,10,37,58,30,80,6,80,110,50,14,40,0,104,10,2,30,10,30,UNI,20,0,0,92,74,92}},
{"INK GROWL",{PUL,100,57,30,100,8,44,76,40,60,0,70,100,24,62,58,0,110,0,2,20,4,12,MONO,24,0,0,92,30,92}},
{"TENDRILS",{FMS,80,70,30,20,6,60,40,30,80,50,90,80,86,10,40,10,40,40,3,70,50,80,POLY,20,90,0,92,76,44}},
{"RED UNDER",{SAW,70,52,30,60,4,32,60,70,90,60,90,90,80,12,24,0,50,40,3,50,24,70,POLY,0,0,0,92,70,52}},
{"ALARM",{PUL,80,70,6,30,0,80,60,20,30,0,40,80,20,100,0,60,86,0,2,60,44,40,MONO,0,0,8,138,76,76}},
{"IMPACT",{SAW,90,52,40,120,50,50,50,90,34,0,56,0,40,30,0,0,118,0,2,36,14,60,MONO,0,0,0,92,66,88}},
{"BELLY",{TRI,49,52,15,127,0,50,45,34,50,4,70,110,34,20,14,0,108,0,2,20,0,14,MONO,30,0,0,92,16,88}},
{"LULLABY",{FMS,67,83,26,24,14,86,17,25,40,0,70,0,80,24,0,12,0,50,3,66,50,88,POLY,0,70,0,92,56,12}},
{"TEETH",{PUL,104,57,27,71,17,80,88,70,40,0,56,70,24,80,30,4,127,10,2,40,18,20,MONO,16,0,0,92,46,84}},
{"HULL BREACH",{SUP,94,58,84,80,64,76,42,99,80,10,90,100,60,40,40,20,125,20,3,60,34,60,POLY,0,0,0,92,116,84}},
{"FLORA",{FMS,60,83,10,0,0,80,10,20,40,0,64,0,70,40,0,4,4,60,3,62,50,72,POLY,0,60,0,100,64,24}},
{"HULL CHIMES",{FMS,70,95,6,0,0,100,0,0,40,0,74,0,84,30,0,0,0,40,3,58,44,84,POLY,0,96,0,100,66,20}},
{"SPARK",{TRI,60,88,6,0,0,70,40,50,30,0,44,0,50,60,0,10,6,60,3,66,56,60,POLY,0,0,1,112,60,24}},
{"TAPE REELS",{ORG,50,76,20,0,10,60,16,10,40,12,60,90,60,22,8,22,24,70,3,44,24,48,POLY,0,0,0,100,52,34}},
{"ROOTWORK",{PUL,60,59,16,60,6,48,56,60,38,0,50,10,40,40,10,0,36,40,3,56,36,40,POLY,0,0,4,108,66,66}},
{"REBUILD",{SAW,80,76,18,52,0,50,48,66,36,0,46,30,30,36,10,0,44,40,2,50,30,30,POLY,0,0,3,118,82,72}},
{"SPARE PARTS",{PUL,69,64,13,47,3,72,52,72,30,0,38,10,24,40,0,0,50,30,2,50,30,26,POLY,0,0,3,120,82,66}},
{"BILGE PUMP",{SAW,94,52,26,101,1,44,43,72,40,0,46,40,24,56,30,0,74,0,2,40,14,10,MONO,10,0,0,120,24,96}},
{"BACK ONLINE",{SUP,118,71,54,64,19,90,48,83,60,2,70,100,40,40,0,0,102,50,3,50,30,36,POLY,0,0,0,120,116,96}},
{"LOOSE WIRE",{FMS,86,64,23,16,16,89,51,45,30,0,40,30,20,100,40,6,111,10,1,56,34,24,MONO,8,90,0,120,76,64}},
{"FILE X, SIR?",{SUP,100,76,60,64,8,90,30,20,40,0,50,110,36,74,0,8,96,30,2,54,36,34,UNI,22,0,0,132,114,98}},
{"FLUX LEAD",{SAW,100,71,14,40,4,72,64,50,50,0,56,100,34,78,0,16,100,20,2,60,42,30,MONO,30,0,0,132,100,92}},
{"LUMINAL",{SUP,80,76,50,0,0,78,34,40,34,0,46,40,34,40,20,0,50,56,2,60,44,40,POLY,0,0,5,132,94,60}},
{"DISCHARGE",{PUL,100,64,50,90,20,58,80,80,44,0,54,60,30,90,30,0,120,0,2,40,16,24,MONO,14,0,0,132,42,92}},
{"BOSS BASS",{SAW,100,52,20,110,0,52,66,76,36,0,46,40,20,40,0,0,112,0,2,30,8,10,MONO,10,0,0,132,34,106}},
{"OVERLOAD",{FMS,100,57,40,60,20,90,20,10,40,0,50,110,30,60,20,10,120,10,2,50,30,40,UNI,10,110,0,132,96,90}},
{"REACTOR",{SAW,118,52,20,127,11,64,53,80,40,0,48,60,20,70,20,0,114,10,2,30,10,10,MONO,10,0,0,120,36,98}},
{"DUEL",{SAW,99,76,27,44,6,87,44,32,50,0,60,110,30,76,0,16,110,34,2,56,38,28,MONO,24,0,0,120,98,90}},
{"HOLD FIRE",{SUP,69,83,51,0,0,99,21,13,90,40,90,110,90,30,14,6,46,70,3,64,44,70,POLY,0,0,0,120,78,34}},
{"COOLANT",{PUL,71,64,27,75,12,60,71,43,34,0,44,20,24,60,20,0,86,40,1,50,30,24,POLY,0,0,5,120,82,66}},
{"(NOT)",{TRI,60,76,12,20,6,58,10,20,60,30,80,90,80,24,6,8,4,72,3,56,36,84,POLY,0,0,0,84,58,14}},
{"DRIFT CHOIR",{ORG,90,71,40,0,14,52,20,20,80,64,90,110,96,16,14,10,4,90,3,60,34,96,POLY,0,0,0,84,44,8}},
{"COLD PIANO",{FMS,30,76,4,20,2,76,0,20,50,0,80,0,64,30,0,0,8,40,3,40,20,72,POLY,0,30,0,84,48,18}},
{"ENGINE TRY",{PUL,80,54,30,90,40,28,60,50,40,4,50,50,30,34,50,0,84,20,2,56,30,50,MONO,20,0,6,96,30,60}},
{"THE LIFT",{SUP,100,71,60,52,4,70,20,40,90,46,90,110,86,20,16,4,24,80,3,60,40,80,POLY,0,0,0,96,98,54}},
{"HOMESICK",{SAW,80,64,20,0,0,64,24,30,60,16,70,100,60,66,0,16,20,70,3,62,46,70,MONO,50,0,0,84,70,44}},
{"WARM HULL",{TRI,74,64,2,22,16,80,28,44,70,20,80,100,70,24,8,4,28,70,3,50,30,60,POLY,0,0,0,84,64,36}},
{"UNDERTOW",{TRI,30,52,2,127,14,46,16,18,60,8,80,110,50,16,16,0,62,10,2,20,0,20,MONO,40,0,0,84,10,74}},
{"ALONE OUT HERE",{ORG,22,76,30,18,16,84,17,30,60,24,80,100,90,40,0,14,16,60,3,60,40,96,MONO,60,0,0,84,48,16}},
{"KEY CHANGE",{SUP,100,76,75,48,10,89,27,70,80,20,80,120,70,30,8,4,82,80,3,60,40,70,POLY,0,0,0,96,112,84}},
{"NEW LIGHT",{FMS,80,83,12,0,0,90,0,10,60,20,80,60,96,24,6,4,0,80,3,66,50,100,POLY,0,40,0,90,48,10}},
{"NESTED",{TRI,80,76,4,0,0,90,6,10,40,0,60,20,80,30,0,0,0,50,3,74,60,90,POLY,0,0,7,108,52,14}},
{"COLLAPSE",{SUP,90,52,80,80,30,29,50,20,90,80,99,110,110,6,60,6,40,80,3,70,40,110,POLY,0,0,0,90,78,54}},
{"SILENT CORE",{ORG,60,83,10,0,0,44,10,10,80,70,90,110,104,10,8,4,0,80,3,60,30,110,POLY,0,0,0,90,36,8}},
{"GLASS DUST",{FMS,90,100,20,0,6,110,0,0,40,0,60,0,90,40,0,4,0,60,3,76,64,104,POLY,0,80,5,100,52,8}},
{"IGNITION",{SUP,100,76,64,50,10,50,40,90,110,50,90,120,90,14,10,2,40,80,3,64,44,90,UNI,0,0,0,108,110,82}},
{"LAST SPARK",{FMS,54,95,15,24,14,74,17,0,30,0,60,0,80,50,0,6,26,50,3,76,60,96,POLY,0,50,8,100,46,12}},
{"GRAVITY WELL",{SUP,93,52,27,92,14,58,19,50,90,50,90,120,96,10,24,2,53,70,3,56,30,90,POLY,0,0,0,90,80,50}},
{"SLOW BLOOM",{SAW,82,76,24,19,12,72,0,79,110,60,96,110,96,16,10,4,25,80,3,60,40,90,POLY,0,0,0,90,66,34}},
{"HEAVY LIGHT",{ORG,74,64,37,56,4,80,28,0,60,30,80,110,80,20,10,4,56,60,3,50,30,80,POLY,0,0,0,90,74,66}},
{"JUNK SKY",{SAW,100,76,24,60,6,74,50,60,30,0,36,40,18,40,0,0,112,10,2,30,12,16,POLY,0,0,0,122,60,92}},
{"KNUCKLES",{PUL,100,52,14,120,4,50,70,84,30,0,40,20,16,40,0,0,122,0,2,20,4,6,MONO,8,0,0,122,28,104}},
{"NEXT TIME",{SUP,100,71,56,48,6,84,24,30,30,0,40,60,22,40,0,0,80,40,2,50,30,30,POLY,0,0,6,128,94,70}},
{"COORDINATES",{TRI,70,88,6,0,0,84,30,40,26,0,34,0,34,60,0,0,30,30,3,64,50,40,POLY,0,0,5,136,60,34}},
{"SIEGE",{SAW,100,57,30,100,10,46,76,70,34,0,44,30,18,50,20,0,124,0,2,30,10,14,MONO,12,0,4,128,42,98}},
{"SCARRED HULL",{FMS,100,52,30,90,10,88,30,40,36,0,48,60,24,40,10,0,124,0,2,36,14,20,MONO,10,120,0,122,36,96}},
{"SCRAPYARD",{PUL,83,64,33,44,10,76,51,46,36,0,46,50,24,70,10,4,82,20,2,50,28,24,POLY,0,0,0,120,88,84}},
{"RUST SLEEP",{SUP,94,52,44,124,15,48,28,30,90,40,90,110,80,12,30,4,86,40,3,50,26,70,POLY,0,0,0,120,76,56}},
{"NEW PILOT",{SAW,87,76,11,44,14,76,52,59,44,0,56,100,34,72,0,14,86,40,2,54,36,30,MONO,28,0,0,120,96,88}},
{"TRACTOR",{SAW,105,53,0,125,8,56,68,89,40,0,50,60,20,30,10,0,107,0,2,24,6,8,MONO,14,0,4,120,40,92}},
/* the choirs. FMI is the vowel: 0 ooh, 64 ohh, 127 aah. DET is how many people it sounds like, MIX2 the men an octave down */
{"SUNRISE AAHS",{VOX,34,52,70,0,3,104,0,0,60,40,80,112,84,40,0,0,0,50,3,50,28,92,POLY,0,118,0,120,44,12}},
{"FIRST OOHS",{VOX,20,52,60,0,4,96,0,0,60,46,80,116,88,36,0,0,0,56,3,54,34,96,POLY,0,4,0,120,40,10}},
{"DAWN OPERA",{VOX,0,52,0,0,2,112,6,0,60,30,80,118,70,100,0,58,0,16,3,50,34,88,MONO,34,122,0,120,30,14}},
{"ORBIT HYMN",{VOX,90,52,90,0,4,100,0,0,90,58,90,116,94,30,0,0,0,70,3,56,34,112,POLY,0,72,0,120,46,12}},
{"HOME CHOIR",{VOX,60,52,76,0,3,100,0,0,70,44,80,112,86,36,0,0,0,56,3,56,40,96,POLY,0,104,0,84,44,12}},
{"LOST OOHS",{VOX,0,52,34,0,9,84,0,0,80,62,90,104,96,24,0,16,0,60,4,64,48,116,POLY,0,8,0,84,40,8}},
{"LAST ARIA",{VOX,0,52,0,0,2,110,6,0,70,36,80,116,78,99,0,64,0,20,4,56,42,100,MONO,42,96,0,84,30,14}},
{"KYRIE",{VOX,110,52,84,20,5,92,0,0,80,34,80,110,90,30,0,0,14,60,3,50,30,104,POLY,0,88,0,84,48,16}},
/* two for Monstro, in tune with chords: a clawing lead and a bass that can leap octaves */
{"CLAWS",{SAW,90,52,26,44,6,92,34,46,34,0,54,64,24,60,0,0,92,22,2,30,18,24,POLY,0,0,0,92,96,88}},
{"PROWL",{SAW,104,52,18,64,4,62,40,60,40,0,58,84,16,40,0,0,94,6,2,20,4,8,MONO,8,0,0,92,30,96}},
/* 1.5: four more each for the tracks that had ten, two for Monstro. Leads that carry, basses that crunch, basses that go low */
{"BAR LIGHTS",{PUL,96,76,30,56,2,98,34,26,50,0,60,112,36,74,0,12,70,46,3,52,34,30,UNI,16,0,0,120,106,88}},
{"LAST ONE IN",{SUP,100,57,36,60,4,86,30,44,46,0,56,104,32,68,0,10,92,30,2,46,30,26,MONO,26,0,0,120,108,92}},
{"GRAVEL",{PUL,108,57,24,90,40,78,62,60,34,0,50,60,18,40,0,0,127,0,2,20,6,8,MONO,8,0,0,120,38,96}},
{"SUBFLOOR",{FMS,20,52,2,127,0,52,0,40,26,0,56,70,22,20,0,0,54,0,2,20,0,6,MONO,8,52,0,120,0,72}},
{"WAR CRY",{SAW,110,57,40,70,8,74,56,48,50,2,60,110,38,82,0,20,122,18,2,46,30,34,UNI,24,0,0,92,108,94}},
{"THE DEEP",{PUL,64,52,14,127,10,42,60,30,80,4,80,116,36,12,40,0,108,0,2,20,0,16,MONO,34,0,0,92,16,90}},
{"JUMPSTART",{SAW,112,71,18,56,6,90,46,40,34,0,54,104,28,80,0,10,112,20,2,48,32,24,MONO,18,0,0,120,100,94}},
{"SECOND WIND",{SUP,110,76,58,50,0,104,18,30,60,4,64,116,46,64,0,8,60,56,3,54,38,44,UNI,12,0,0,120,112,86}},
{"ANGLE GRIND",{FMS,112,57,40,80,44,96,40,30,36,0,50,70,20,64,16,0,127,0,2,20,8,10,MONO,6,127,0,120,42,96}},
{"KEEL",{TRI,70,52,4,120,0,74,24,20,50,0,70,104,28,16,0,0,104,6,2,20,0,6,MONO,16,0,0,120,14,90}},
{"CHAIN ARC",{PUL,112,71,40,48,10,104,58,30,40,0,56,112,30,88,0,18,108,26,1,56,40,28,MONO,22,0,0,132,104,90}},
{"TESLA",{SUP,112,76,66,70,6,88,44,40,46,0,60,114,34,72,24,6,104,30,2,52,34,32,UNI,14,0,0,132,114,96}},
{"SHORTED",{SAW,116,57,60,96,56,70,96,70,26,0,46,40,14,98,44,0,127,0,2,20,8,8,MONO,6,0,0,132,42,98}},
{"GROUND WIRE",{TRI,10,52,0,127,3,44,10,70,30,0,86,0,70,30,0,0,80,0,2,20,0,4,MONO,24,0,0,132,0,66}},
{"SUPERNOVA",{SUP,118,76,80,64,10,108,16,30,80,4,80,120,64,60,0,8,84,70,3,62,46,76,UNI,18,0,0,90,118,92}},
{"FIRST RAY",{SAW,86,76,14,34,0,92,28,24,70,10,70,110,56,66,0,14,46,60,3,64,50,70,MONO,46,0,0,90,86,66}},
{"CORE BURN",{SAW,110,52,60,124,30,60,66,44,70,2,70,100,36,20,30,0,127,8,3,30,8,26,UNI,20,0,0,90,66,96}},
{"DEAD WEIGHT",{SAW,92,52,52,127,4,37,24,30,90,12,90,118,60,10,10,0,70,10,3,20,0,30,MONO,44,0,0,90,26,90}},
{"CLIFFHANGER",{PUL,104,76,48,56,4,100,36,34,44,0,58,110,30,80,0,16,96,36,2,54,38,30,UNI,20,0,0,120,104,92}},
{"ROLL CREDITS",{SUP,104,71,48,56,0,94,24,36,50,0,60,112,40,68,0,10,74,50,3,56,42,40,MONO,30,0,0,120,108,88}},
{"BENT METAL",{FMS,116,52,50,96,30,88,58,50,34,0,46,50,16,72,30,0,127,0,2,20,8,10,MONO,8,112,0,122,42,96}},
{"LOW ORBIT",{SAW,40,52,12,127,0,40,62,20,46,0,70,112,28,44,70,0,96,0,2,20,0,6,MONO,18,0,0,122,14,90}},
};

/* -------------------------------------------------------------- the state */
#define NV 6
typedef struct{float ph[7],inc,tgt,s1,s2,s3,s4,amp,fe,lp,vel;i32 note,gate,stage;u32 age;float k,g1,g2,g3,g;}voice_t;
static voice_t V[NV+2];static i32 vcap=NV,cpu=-1,sffps;
void sf_fps(i32 n){sffps=n;}
void sf_shed(void){if(vcap>2)vcap--;}
void sf_cpu(i32 p){cpu=p;}
i32 sf_cap(void){return vcap;}
static u8 P[NP];static u8 user[USERS][NP];static u8 userset[USERS],usertrim[USERS]={100,100,100,100,100,100,100,100};
static i32 cur,bank,tune,latch,arpon,oct,vol=90;
static i32 bootf=240;
#define BOOT bootf                         /* pictures in the boot-up: as long as its song */
static float hc;static i32 hfire;static u32 fr;static i32 bootplay,bootarm; static u32 idle;static i32 attract,hush; static i32 page; static void boot_stop(void);                            /* 0 HOME 1 FX 2 ENV 3 LFO 4 EDIT 5 GLO */
static u32 clockn,ages;static float lfo;
/* held notes (keys), for the arp and mono */
static u8 held[32],hvel[32];static i32 nh;static i32 physical;
/* effects */
#define DL 32768
#define RL 2048
static i16 dl[2][DL] SF_POOL;static u32 dw;static float dlpL,dlpR,dsm;
static i16 rv[8][RL] SF_POOL;static u32 rw;static float rlp[8];
static float cb[2048] SF_POOL;static u32 cw;static float cph;static float dcx,dcy,volsm,trem;
static const u16 RT[8]={1123,1277,1409,1553,1669,1783,1913,2017};
/* arp */
static float arpt;static i32 arpi,arpnote[4],arpn,arpgate;
/* looper */
/* The loop. Time is in ticks, 192 a beat, so the tempo can change under it. t is where a note plays, raw where it was
 * played, len how long it was held (its top two bits are the layer). rec 1 is the first take, rec 2 a layer on top. */
#define LMAX 512
#define TPQ 192
typedef struct{u16 t,raw,len;u8 n,v;}lev_t;static lev_t lev[LMAX];static i32 nlev,rec,play,loopi,looplen,ltick,rstart,llay;static float lfr;
#define LYR(e) ((e).len>>14)
static struct{u8 p[NP],on,vol,kit,seq;i16 snd;float g,lf;}LY[4];static u8 lseq,vown[NV+2];static i32 vleft[NV+2];   /* vown: which layer a voice is lent to (0: your hands) */
static const u8 QT[6]={1,24,48,64,96,192};static const char*const QN[6]={"OFF","1/32","1/16","1/8 T","1/8","1/4"};static i32 qi=2,qd;
static const char*const LN[4]={"LAYER F","LAYER L","LAYER €","LAYER X"};
/* Which loop is open: 0-7 a song's demo, 8-15 one of yours, LNEW one that is not kept yet. The flash is app.c's: it asks sf_job
 * what there is to do (1 keep, 2 open, 3 erase) and calls back. lwant is the one to open next, once the knob rests. */
#define LNEW 16
static i32 lcur=LNEW,lwant=-1,lsave,lerase=-1,lrest,lwarn;static u8 ldirty,lused;static i32 lsel,ledit;             /* the layer you touched last, and whether @ turns its voice */
static void touched(i32 own){if(own&&lcur<8)lcur=LNEW;if(lcur>=8)ldirty=1;}
static void demo_load(i32 b);static void lay_wipe(void);
static void lev_add(i32 n,i32 v);static void rec_off(i32 n);static void close_open(void);static i32 lay_next(void);
static float trimg=1;static float level;                         /* the output's level, for the lights and the screen */
#define SCN 240
static i16 scope[SCN];static i32 scn,scdiv;
static struct{u8 n,v;}ev[32];static i32 evw,evr;  /* notes that sounded, for the visuals */
static i32 jbank;static u32 rawd[4];static u8 kmap[128];        /* the keys that are down, and the note each one plays */
/* Leaning on a key: lnt is where the pressure is now, 0 to 1, ln follows it. It opens the filter, shakes the pitch, or both, and
 * only for what your hands play. lnf, lnv and lng are what it comes to while those voices are being made. */
static float lnt,ln,lnph,lnf,lnv,lng=1;
static i32 opt[8]={0,1,2,0,0,0,1,5};         /* the ship's own settings: arcade mode, the boot song, minutes to wait; the song's key, what pressing harder does, how easily */
static i32 uionly;EXPORT(sf_uionly) void sf_uionly(void){uionly=1;}
static void note_in(i32 n,i32 v){ev[evw&31].n=(u8)n;ev[evw&31].v=(u8)v;evw++;}
static void note_seen(i32 n,i32 v){if(!uionly)note_in(n,v);}

static float mtof(float n){return 440.0f*exp2_((n-69.0f)/12.0f)/SR;}
#define MYV (play==2?NV-1:NV)
static u8 LBP[NP];static float lbg;
static void v_on(i32 n,i32 vel){
 i32 i,b=-1,top=vcap<MYV?vcap:MYV;note_seen(n,vel);if(rec){if(P[MODE]!=POLY)close_open();lev_add(n,vel);}
 if(P[MODE]!=POLY){voice_t*v=&V[0];float t=mtof((float)n);i32 was=v->gate;for(i=1;i<MYV;i++)if(!vown[i])V[i].gate=0;
  v->tgt=t;if(!P[GLI]||v->amp<0.001f)v->inc=t;v->note=n;v->gate=1;v->vel=vel/127.0f;if(!was){v->stage=0;v->fe=1;if(P[FAT]>20&&v->amp<0.05f){v->ph[0]=v->ph[1]=v->ph[6]=0;v->ph[2]=0.31f;}}else if(P[GLI]<4)v->fe=1;return;}
 for(i=0;i<top;i++)if(V[i].note==n&&V[i].gate&&!vown[i]){b=i;break;}
 if(b<0)for(i=0;i<top;i++)if(!V[i].gate&&(b<0||V[i].amp<V[b].amp))b=i;
 if(b<0)for(i=0;i<top;i++)if(!vown[i]&&(b<0||V[i].age<V[b].age))b=i;
 if(b<0)b=0;vown[b]=0;
 {voice_t*v=&V[b];if(v->amp<0.002f){for(i=0;i<7;i++)v->ph[i]=(float)(rnd()&0xffff)/65536.0f;v->s1=v->s2=v->s3=v->s4=0;}
  v->tgt=v->inc=mtof((float)n);v->note=n;v->gate=1;v->stage=0;v->fe=1;v->vel=vel/127.0f;v->age=++ages;}}
static void v_off(i32 n){i32 i;if(rec)rec_off(n);for(i=0;i<NV;i++)if(V[i].note==n&&!vown[i])V[i].gate=0;}
static void all_off(void){i32 i;if(rec)close_open();for(i=0;i<NV+2;i++){if(play!=1)vown[i]=0;if(!vown[i])V[i].gate=0;}}
/* a layer's note: any voice but the first, with the layer's own sound, for as long as it was held */
static void lv_on(i32 l,i32 n,i32 vel,i32 len){i32 i,b=-1,m=LY[l].p[MODE]!=POLY,was=0;note_seen(n,vel);
 for(i=NV+1;i>0;i--)if(vown[i]==l+1&&V[i].gate&&(m||V[i].note==n)){b=i;was=m;break;}
 if(b<0)for(i=NV+1;i>0;i--)if(!V[i].gate&&(b<0||V[i].amp<V[b].amp))b=i;
 if(b<0)for(i=NV+1;i>0;i--)if(vown[i]&&(b<0||V[i].age<V[b].age))b=i;
 if(b<0)return;
 {voice_t*v=&V[b];float t=mtof((float)n);if(v->amp<0.002f){for(i=0;i<7;i++)v->ph[i]=(float)(rnd()&0xffff)/65536.0f;v->s1=v->s2=v->s3=v->s4=0;}
  v->tgt=t;if(!was||!LY[l].p[GLI])v->inc=t;v->note=n;v->gate=1;if(!was)v->stage=0;v->fe=1;v->vel=vel/127.0f;v->age=++ages;vown[b]=(u8)(l+1);vleft[b]=len;}}
static void arp_stop(void){i32 i;for(i=0;i<arpn;i++)v_off(arpnote[i]);arpn=0;}
static void hold(i32 n,i32 v){i32 i;
 if(latch&&!physical&&nh){nh=0;if(!arpon)all_off();}
 physical++;
 for(i=0;i<nh;i++)if(held[i]==n)return;
 if(nh<32){held[nh]=(u8)n;hvel[nh++]=(u8)v;}
 if(arpon){if(nh==1&&!arpn){arpt=1;arpi=0;}}else v_on(n,v);}
static void unhold(i32 n,i32 force){i32 i,j;if(!force){if(physical>0)physical--;if(latch)return;}
 for(i=j=0;i<nh;i++)if(held[i]!=n){held[j]=held[i];hvel[j++]=hvel[i];}nh=j;
 if(arpon){if(!nh)arp_stop();return;}
 if(P[MODE]!=POLY&&nh){i32 l=nh-1;if(V[0].note==n){v_on(held[l],hvel[l]);if(!uionly)evw--;}return;}
 v_off(n);}
static void key(i32 n,i32 v);
static void release_all(void){nh=0;physical=0;arp_stop();all_off();}
static void loop_stop(void){play=0;release_all();}

static u32 msgt;static char msg[2][24];
static void cpy(char*d,const char*s){i32 i=0;while(s[i]&&i<22){d[i]=s[i];i++;}d[i]=0;}
static void say(const char*a,const char*b){cpy(msg[0],a);cpy(msg[1],b);msgt=70;}
#define KIT (NS+USERS)
/* A small drum kit for the songs that lean on theirs: kick, snare, two hats and a crash, made of a sine and some noise. */
enum{DK=1,DS=2,DH=4,DO=8,DC=16};
static float dkp,dke,dkf,dse,dsp,dhe,dhr=0.999f,dce,dnl,dnm,dgain=1;
/* The kit you play adds a clap, a rim, a shaker, three toms and a zap. Its four knobs: FAT, LONG, EDGE, XCITE. */
static u8 KP[4]={64,64,64,0};static float padg=1,kfat=1,klong=1,kedge=1,kdrv;
static float dcl,dtp,dte,dtf,dre,drp,dze,dzp,dvk=1,dnb;static i32 dct=9999;static u32 padc[12];
static void drum(i32 b){if(b&DK){dke=1;dkf=1;dkp=0;}if(b&DS)dse=1;if(b&DO){dhe=1;dhr=0.99965f;}else if(b&DH){dhe=0.7f;dhr=0.9984f;}if(b&DC)dce=1;kfat=klong=kedge=1;kdrv=0;}
static const char*const PADN[12]={"KICK","ZAP","SNARE","RIM","CLAP","SHAKER","HAT","OPEN HAT","LOW TOM","TOM","HIGH TOM","CRASH"};   /* from the lowest key, F, up */
static void pad(i32 n,i32 vel){i32 i=(n+7)%12;float v=(0.35f+0.65f*vel/127.0f)*padg;note_seen(n,vel);padc[i]=clockn|1;dgain=1.7f;
 kfat=exp2_((64-KP[0])/80.0f);klong=exp2_((64-KP[1])/32.0f);kedge=KP[2]/64.0f;kdrv=KP[3]/127.0f;
 switch(i){case 0:dke=v;dkf=1;dkp=0;break;case 1:dze=v;dzp=0;break;case 2:dse=v;break;case 3:dre=v;drp=0;break;case 4:dcl=v;dvk=v;dct=0;break;case 5:dhe=0.45f*v;dhr=0.9992f;break;
  case 6:dhe=v;dhr=0.9984f;break;case 7:dhe=v;dhr=0.99965f;break;case 11:dce=v;break;default:dte=v;dtp=0;dtf=i==8?82:i==9?118:165;}}
static inline float drums(void){float n,h,o,x;if(dke+dse+dhe+dce+dcl+dte+dre+dze<0.0004f)return 0;n=rndf();h=n-dnl;dnl=n;dnm+=(n-dnm)*0.35f;dnb+=(dnm-dnb)*0.08f;
 dkp+=(47+165*dkf*dkf+70*dkf)*kfat*(1.0f/44100);if(dkp>=1)dkp-=1;dsp+=(185+60*dse)*(1.0f/44100);if(dsp>=1)dsp-=1;
 o=sat(sin1(dkp)*dke*1.9f+dkf*dkf*dkf*n*0.25f*dke)*0.95f+(dse>0.0005f?(sin1(dsp)*0.5f*dse+(dnm*1.5f+h*0.35f)*kedge)*dse*0.62f:0)+(h*dhe*0.20f+h*dce*0.20f)*kedge;
 if(dte>0.0005f){dtp+=dtf*(1+0.9f*dte*dte)*kfat*(1.0f/44100);if(dtp>=1)dtp-=1;o+=sat(sin1(dtp)*dte*1.6f+dnm*dte*dte*0.2f)*0.75f;dte*=1-0.00022f*klong;}
 if(dcl>0.0005f){o+=(dnm-dnb)*dcl*1.7f*kedge;dct++;if(dct==440||dct==900||dct==1400)dcl=dvk;dcl*=dct<1400?0.9962f:1-0.00050f*klong;}
 if(dre>0.0005f){drp+=1720*(1.0f/44100);if(drp>=1)drp-=1;o+=(sin1(drp)*0.55f+h*0.22f*kedge)*dre;dre*=0.9966f;}
 if(dze>0.0005f){dzp+=(70+3400*dze*dze*dze)*kfat*(1.0f/44100);if(dzp>=1)dzp-=1;x=sin1(dzp);o+=x*dze*0.62f;dze*=1-0.00030f*klong;}
 if(kdrv>0.01f)o=sat(o*(1+3*kdrv))*(1-0.35f*kdrv);
 dke*=1-0.00028f*klong;dkf*=0.99868f;dse*=1-0.00042f*klong;dhe*=1-(1-dhr)*klong;dce*=1-0.000055f*klong;return o*dgain;}
static i32 now_t(void){i32 t=rec==1?ltick-rstart:ltick;return t<0?0:t;}
static i32 quant(i32 t){i32 q=QT[qi];return (t+q/2)/q*q;}
static i32 lay_next(void){i32 i;for(i=0;i<4;i++)if(!LY[i].on){llay=i;return 1;}return 0;}
static void lay_drop(i32 l){i32 i,j;for(i=j=0;i<nlev;i++)if(LYR(lev[i])!=l)lev[j++]=lev[i];nlev=j;LY[l].on=0;for(loopi=0;loopi<nlev&&lev[loopi].t<=ltick;loopi++);for(i=0;i<NV+2;i++)if(vown[i]==l+1)V[i].gate=0;}
static void lay_wipe(void){i32 i;ledit=0;nlev=looplen=loopi=llay=lseq=0;for(i=0;i<4;i++)LY[i].on=0;}
/* puts every note where the quantize setting wants it, and in order */
static void requant(void){i32 i,j;for(i=0;i<nlev;i++){i32 q=quant(lev[i].raw);if(looplen&&q>=looplen)q=0;lev[i].t=(u16)q;lev[i].v&=127;}
 for(i=1;i<nlev;i++){lev_t e=lev[i];for(j=i;j>0&&lev[j-1].t>e.t;j--)lev[j]=lev[j-1];lev[j]=e;}
 for(loopi=0;loopi<nlev&&lev[loopi].t<=ltick;loopi++);}
/* A note that is moved ahead of now (or past the end) has already been heard, so it sits out its first turn: the top bit of v. */
static void lev_add(i32 n,i32 v){i32 t,q,j,wait=0,k=cur==KIT;
 if(rec==1&&!nlev)rstart=(ltick+24)/48*48;
 if(!LY[llay].on){i32 i;for(i=0;i<NP;i++)LY[llay].p[i]=P[i];LY[llay].on=1;LY[llay].vol=100;LY[llay].kit=(u8)k;LY[llay].snd=(i16)cur;LY[llay].g=trimg;LY[llay].lf=lfo;LY[llay].seq=++lseq;lsel=llay;}
 if(LY[llay].kit!=k)return;
 if(nlev>=LMAX){say("LOOP","NO ROOM LEFT");return;}
 t=now_t();q=quant(t);if(rec==2){wait=q>t;if(q>=looplen)q=0;}
 for(j=nlev;j>0&&lev[j-1].t>q;j--)lev[j]=lev[j-1];
 lev[j].t=(u16)q;lev[j].raw=(u16)t;lev[j].len=(u16)(llay<<14|(k?1:0));lev[j].n=(u8)n;lev[j].v=(u8)((v>127?127:v)|(wait?128:0));nlev++;if(rec==2&&q<=ltick)loopi++;touched(1);}
static void lev_len(lev_t*e){i32 l=now_t()-e->raw;if(l<0)l+=looplen;l=l<8?8:l>16383?16383:l;e->len=(u16)((e->len&0xC000)|l);}
static void rec_off(i32 n){i32 i;for(i=0;i<nlev;i++)if(lev[i].n==n&&LYR(lev[i])==llay&&!(lev[i].len&16383))lev_len(&lev[i]);}
static void close_open(void){i32 i;for(i=0;i<nlev;i++)if(!(lev[i].len&16383))lev_len(&lev[i]);}
static void lev_fire(void){lev_t*e=&lev[loopi++];i32 l=LYR(*e);if(e->v&128){e->v&=127;return;}if(!LY[l].vol)return;
 if(LY[l].kit){padg=LY[l].vol*0.01f;pad(e->n,e->v);padg=1;}else lv_on(l,e->n,e->v,(e->len&16383)?(e->len&16383):48);}
static void rec_btn(void){i32 i;ledit=0;
 if(rec==2){close_open();rec=0;if(qd)requant();qd=0;
  if(LY[llay].on)say(LN[llay],"ADDED");
  else{i32 b=-1,c=0;for(i=0;i<4;i++)if(LY[i].on){c++;if(b<0||LY[i].seq>LY[b].seq)b=i;}   /* nothing played: the newest layer goes instead */
   if(c<2){play=0;all_off();lay_wipe();if(lcur>=8&&lcur<LNEW)lerase=lcur-8;lcur=LNEW;ldirty=0;say("LOOP","GONE");}else{lay_drop(b);touched(1);say(LN[b],"GONE");}}}
 else if(rec==1){if(!nlev){rec=0;lay_wipe();say("LOOP","CLEARED");return;}
  close_open();i32 bar=TPQ*4,t=now_t(),l=(t+bar/2)/bar*bar;if(l<bar)l=bar;                  /* whole bars */
  {i32 j;for(i=j=0;i<nlev;i++)if((i32)lev[i].raw<l)lev[j++]=lev[i];nlev=j;}
  looplen=l;ltick=t>=l?t-l:t;rec=0;play=1;requant();
  if(t>=l)for(loopi=0;loopi<nlev&&(i32)lev[loopi].t<ltick-24;loopi++);
  say("LOOP","PLAYING");}
 else if(play==1){if(lay_next()){rec=2;say(LN[llay],"PLAY IT IN");}else say("ALL 4 FULL",lcur<8?"SCROLL TO NEW LOOP":"REC TWICE TAKES 1 OFF");page=7;}
 else{if(lsave)return;play=0;release_all();lay_wipe();lcur=LNEW;lwant=-1;ldirty=0;rec=1;ltick=0;rstart=0;lfr=0;page=7;say("REC",cur==KIT?"HIT A KEY":"PLAY A NOTE");}}
static void key(i32 n,i32 v){
 if(cur==KIT){if(!v)return;if(rec)lev_add(n,v);pad(n,v);say(PADN[(n+7)%12],"DRUM KIT");msgt=24;return;}
 if(v)hold(n,v);else unhold(n,0);}
static u8 CP[NP];static float cgain;
static void choir_on(i32 a,i32 b,i32 vel){i32 i;if(a<=1){V[NV].gate=V[NV+1].gate=0;return;}for(i=0;i<2;i++){voice_t*v=&V[NV+i];i32 n=i?b:a;if(v->amp<0.002f)v->s1=v->s2=v->s3=v->s4=0;v->note=n;v->tgt=v->inc=mtof((float)n);if(!v->gate){v->stage=0;v->fe=1;}else v->fe=0.6f;v->gate=1;v->vel=vel/127.0f;}}
static i32 choir_at(const u8*c,i32 k,i32 vel){for(;*c!=255;c+=3)if(c[0]==k){choir_on(c[1],c[2],vel);return 1;}return 0;}
/* A loop from every track, for PLAY while nothing of yours is recorded. Played by whatever sound is on, at any tempo. */
static const u8 LR_ALP[64]={75,73,1,1,63,59,59,75,75,71,71,1,64,75,59,1,63,63,1,63,63,59,59,75,75,71,71,1,64,75,59,1,59,1,66,1,59,66,1,71,71,66,1,1,66,71,1,1,1,1,1,1,1,1,61,66,66,73,73,1,63,61,61,75},LB_ALP[64]={0,35,47,35,0,35,47,35,0,35,47,35,0,35,47,35,0,28,40,28,0,28,40,28,0,28,40,28,0,28,40,28,0,39,39,39,0,39,39,39,0,39,39,39,0,39,39,39,0,30,42,30,0,30,42,30,0,30,42,30,0,30,42,30};
static const u8 LR_D_ALP[64]={17,0,8,0,3,0,8,4,1,0,8,4,3,0,8,0,1,0,8,0,3,0,8,4,1,0,8,4,3,0,8,0,1,0,8,0,3,0,8,4,1,0,8,4,3,0,8,0,1,0,8,0,3,0,8,4,1,0,8,4,3,0,8,0};
static const u8 LR_FF[64]={54,57,61,66,69,73,78,81,85,81,78,73,69,66,61,57,52,56,59,64,68,71,76,80,83,80,76,71,68,64,59,56,59,63,66,71,75,78,83,87,90,87,83,78,75,71,66,63,59,63,66,71,75,78,83,87,90,87,83,78,75,71,66,63},LB_FF[64]={30,1,1,1,1,1,30,1,30,1,1,1,1,1,30,1,28,1,1,1,1,1,28,1,28,1,1,1,1,1,28,1,35,1,1,1,1,1,35,1,35,1,1,1,1,1,35,1,35,1,1,1,1,1,35,1,35,1,1,1,1,1,35,1};
static const u8 LR_C_FF[13]={0,69,73,16,68,71,32,66,71,48,75,78,255};
static const u8 LR_MOP[128]={54,1,1,0,54,1,54,1,69,1,68,1,64,1,59,1,50,1,50,1,62,1,62,1,52,1,52,1,64,1,64,1,54,1,1,0,54,1,54,1,69,1,68,1,64,1,59,1,50,1,50,1,62,1,62,1,52,1,52,1,64,1,64,1,66,73,66,69,66,66,69,69,73,66,69,73,66,69,1,73,76,69,73,76,69,73,73,76,64,68,71,64,76,68,71,68,71,76,69,1,66,76,69,73,78,78,73,73,76,69,73,76,78,78,69,78,69,78,78,64,64,68,71,64,68,71,64,68},LB_MOP[128]={42,1,1,0,42,1,42,1,57,1,56,1,52,1,47,1,38,1,38,1,50,1,50,1,40,1,40,1,52,1,52,1,42,1,1,0,42,1,42,1,57,1,56,1,52,1,47,1,38,1,38,1,50,1,50,1,40,1,40,1,52,1,52,1,42,1,1,0,42,1,42,1,57,1,56,1,52,1,47,1,38,1,38,1,50,1,50,1,40,1,40,1,52,1,52,1,42,1,1,0,42,1,42,1,57,1,56,1,52,1,47,1,38,1,38,1,50,1,50,1,40,1,40,1,52,1,52,1};
static const u8 LR_D_MOP[128]={21,0,0,0,4,0,0,0,6,0,0,0,4,0,1,0,5,0,0,0,5,0,0,0,6,0,1,0,4,0,0,0,5,0,0,0,4,0,0,0,6,0,0,0,4,0,1,0,5,0,0,0,5,0,0,0,6,0,1,0,6,0,2,2,21,0,0,0,4,0,0,0,6,0,0,0,4,0,1,0,5,0,0,0,5,0,0,0,6,0,1,0,4,0,0,0,5,0,0,0,4,0,0,0,6,0,0,0,4,0,1,0,5,0,0,0,5,0,0,0,6,0,1,0,6,0,2,2};
static const u8 LR_REL[128]={1,1,1,1,65,1,66,1,65,1,63,1,1,78,75,78,75,78,75,78,65,1,66,1,65,1,63,1,61,1,63,1,1,1,1,1,68,1,70,1,68,1,66,1,1,82,78,82,78,82,78,82,68,1,70,1,68,1,66,1,65,1,66,1,1,1,1,1,65,1,66,1,65,1,63,1,1,78,75,78,75,78,75,78,65,1,66,1,65,1,63,1,61,1,63,1,1,1,1,1,65,1,66,1,65,1,63,1,1,78,75,78,75,78,75,78,65,1,66,1,65,1,63,1,61,1,63,1},LB_REL[128]={39,1,1,1,39,1,1,1,41,1,39,1,1,1,1,1,39,1,1,1,39,1,1,1,41,1,39,1,37,1,39,1,32,1,1,1,44,1,1,1,46,1,44,1,1,1,1,1,32,1,1,1,44,1,1,1,46,1,44,1,42,1,44,1,39,1,1,1,39,1,1,1,41,1,39,1,1,1,1,1,39,1,1,1,39,1,1,1,41,1,39,1,37,1,39,1,39,1,1,1,39,1,1,1,41,1,39,1,1,1,1,1,39,1,1,1,39,1,1,1,41,1,39,1,37,1,39,1};
static const u8 LR_FIP[128]={0,0,0,0,69,71,72,57,76,57,72,74,71,57,72,57,69,57,69,71,72,1,72,74,57,71,72,74,57,71,72,69,1,69,69,55,67,55,67,71,55,72,71,74,55,71,74,55,71,55,69,71,55,55,69,71,55,74,76,55,71,69,72,74,55,71,57,67,72,1,69,1,65,1,72,1,69,1,69,1,65,1,69,1,74,1,69,1,65,1,74,1,72,1,69,1,65,1,72,1,71,1,67,1,64,1,71,1,67,1,67,1,64,1,67,1,72,1,67,1,64,1,71,1,0,0,0,0},LB_FIP[128]={0,1,40,1,0,1,33,1,0,1,33,1,0,1,33,1,0,1,33,1,0,1,33,1,0,1,33,1,0,1,33,1,0,1,33,1,0,1,31,1,0,1,31,1,0,1,31,1,0,1,31,1,0,1,31,1,0,1,31,1,0,1,31,1,0,1,31,1,0,1,38,1,0,1,38,1,0,1,38,1,0,1,38,1,0,1,41,1,0,1,41,1,0,1,41,1,0,1,41,1,0,1,36,1,0,1,36,1,0,1,36,1,0,1,36,1,0,1,40,1,0,1,40,1,0,1,40,1};
static const u8 LR_D_FIP[128]={5,0,4,0,17,0,4,0,5,0,4,0,1,0,4,0,5,0,4,0,1,0,4,0,5,0,4,0,1,0,4,0,5,0,4,0,1,0,4,0,5,0,4,0,1,0,4,0,5,0,4,0,1,0,4,0,5,0,4,0,1,0,4,0,7,0,6,2,17,4,8,4,3,4,8,4,1,4,8,4,3,4,8,4,1,4,8,4,3,4,8,4,1,4,8,4,3,4,8,4,1,4,8,4,3,4,8,4,1,4,8,4,3,4,8,4,1,4,8,4,3,4,8,4,1,0,4,0};
static const u8 LR_C_FIP[64]={0,83,86,4,84,88,12,81,84,14,84,88,20,84,89,28,81,84,30,84,88,36,83,86,44,79,83,46,83,86,50,83,88,52,83,88,60,79,83,62,83,86,68,81,84,84,81,86,92,81,84,100,79,83,116,79,84,124,79,83,126,83,86,255};
static const u8 LR_HOP[128]={81,1,1,1,1,1,1,1,1,1,74,1,1,78,1,1,79,1,1,1,1,1,1,1,1,1,79,1,1,81,1,1,84,1,1,1,1,1,1,1,1,1,84,1,1,86,1,1,83,1,1,1,1,1,1,1,1,1,83,1,1,84,1,1,81,1,1,1,1,1,1,1,1,1,74,1,1,78,1,1,79,1,1,1,1,1,1,1,1,1,79,1,1,81,1,1,84,1,1,1,1,1,1,1,1,1,84,1,1,86,1,1,83,1,1,1,1,1,1,1,1,1,83,1,1,84,1,1},LB_HOP[128]={38,1,1,1,1,1,38,1,1,1,1,1,1,1,1,1,38,1,1,1,1,1,38,1,1,1,1,1,1,1,1,1,33,1,1,1,1,1,33,1,1,1,1,1,1,1,1,1,40,1,1,1,1,1,40,1,1,1,1,1,1,1,1,1,38,1,1,1,1,1,38,1,1,1,1,1,1,1,1,1,38,1,1,1,1,1,38,1,1,1,1,1,1,1,1,1,33,1,1,1,1,1,33,1,1,1,1,1,1,1,1,1,40,1,1,1,1,1,40,1,1,1,1,1,1,1,1,1};
static const u8 LR_D_HOP[128]={5,0,0,0,4,0,1,0,6,0,0,0,0,0,1,0,5,0,0,0,5,0,0,0,6,0,0,0,0,0,1,0,5,0,0,0,4,0,1,0,6,0,0,0,0,0,1,0,5,0,0,0,5,0,0,0,6,0,0,0,0,0,1,0,21,0,0,0,4,0,1,0,6,0,0,0,8,0,1,0,5,0,0,0,5,0,0,0,6,0,0,0,8,0,1,0,5,0,0,0,4,0,1,0,6,0,0,0,8,0,1,0,5,0,0,0,5,0,0,0,6,0,0,0,8,0,1,0};
static const u8 LR_C_HOP[25]={0,57,66,16,57,66,32,57,64,48,59,67,64,57,66,80,57,66,96,57,64,112,59,67,255};
static const u8 LR_BOA[64]={59,1,1,1,76,1,64,1,80,1,64,1,68,76,59,1,61,1,73,1,76,1,64,1,80,1,61,1,68,61,76,1,57,1,64,1,76,1,64,1,80,1,68,1,76,1,68,1,59,1,76,1,1,75,1,66,78,1,59,1,66,75,71,1},LB_BOA[64]={40,1,1,1,1,1,40,1,40,1,1,1,1,1,1,1,37,1,1,1,37,1,1,1,37,1,1,1,1,1,1,1,33,1,1,1,33,1,1,1,33,1,1,1,1,1,1,1,35,1,1,1,35,1,1,1,35,1,1,1,1,1,1,1};
static const u8 LR_C_BOA[25]={0,59,64,8,64,68,16,56,61,24,61,64,32,57,64,40,64,68,48,54,59,56,59,66,255};
static const u8 LR_RMR[128]={72,1,72,1,1,1,72,1,1,1,72,1,1,74,76,77,79,1,79,1,79,1,77,1,1,77,1,1,76,1,76,1,74,1,74,1,1,1,74,1,1,1,74,1,1,1,74,1,77,1,77,1,77,1,76,1,1,76,1,1,74,1,71,1,72,1,72,1,1,1,72,1,1,1,72,1,1,74,76,77,79,1,79,1,79,1,77,1,1,77,1,1,76,1,76,1,81,1,81,1,1,1,81,1,1,1,81,1,1,1,81,1,79,1,79,1,1,1,79,1,1,1,79,1,67,1,71,1},LB_RMR[128]={0,38,38,38,0,38,38,38,0,38,38,38,0,38,38,38,0,41,41,41,0,41,41,41,0,41,41,41,0,41,41,41,0,43,43,43,0,36,36,36,0,36,36,36,0,43,43,43,0,43,43,43,0,43,41,41,0,41,41,41,0,40,40,40,0,38,38,38,0,38,38,38,0,38,38,38,0,38,38,38,0,41,41,41,0,41,41,41,0,41,41,41,0,41,41,41,0,43,43,43,0,36,36,36,0,36,36,36,0,43,43,43,0,43,43,43,0,43,43,43,0,43,43,43,0,43,43,43};
static const u8 LR_D_RMR[128]={17,0,4,0,3,0,4,0,1,0,4,0,3,0,8,0,1,0,4,0,3,0,4,0,1,0,4,0,3,0,8,0,1,0,4,0,3,0,4,0,1,0,4,0,3,0,8,0,1,0,4,0,3,0,4,0,1,0,4,0,3,0,9,0,17,0,4,0,3,0,4,0,1,0,4,0,3,0,8,0,1,0,4,0,3,0,4,0,1,0,4,0,3,0,8,0,1,0,4,0,3,0,4,0,1,0,4,0,3,0,8,0,1,0,4,0,3,0,4,0,1,0,4,0,3,0,10,2};
static const u8 LR_C_RMR[31]={0,57,60,16,53,60,32,55,62,48,59,62,54,57,60,60,52,59,64,57,60,80,53,60,96,55,62,112,59,62,255};
static const struct{const u8*r,*b;u8 n,bpm,snd,bass,mul;const u8*d,*c;}LOOPS[BANKS]={{LR_ALP,LB_ALP,64,120,8,7,1,LR_D_ALP,0},{LR_FF,LB_FF,64,120,11,2,1,0,LR_C_FF},{LR_MOP,LB_MOP,128,70,88,89,2,LR_D_MOP,0},{LR_REL,LB_REL,128,120,38,44,1,0,0},{LR_FIP,LB_FIP,128,120,44,46,1,LR_D_FIP,LR_C_FIP},{LR_HOP,LB_HOP,128,125,55,2,1,LR_D_HOP,LR_C_HOP},{LR_BOA,LB_BOA,64,73,61,57,1,0,LR_C_BOA},{LR_RMR,LB_RMR,128,120,78,79,1,LR_D_RMR,LR_C_RMR}};
static i32 lsong,lstep,lr,lb,lrt,lbt;static float lphase;
static i32 learn,ltgt,lnum,lmiss,lrun,lwt;static u32 ldark;      /* learning a riff: the step it waits for, how many you have, misses, in a row */
#define LCHK if(learn&&play!=2)learn=0;
static void bass_on(i32 n,i32 vel){voice_t*v=&V[NV-1];note_seen(n,vel);if(v->amp<0.002f)v->s1=v->s2=v->s3=v->s4=0;v->note=n;v->tgt=v->inc=mtof((float)n);v->gate=1;v->stage=0;v->fe=1;v->vel=vel/127.0f;v->age=++ages;}
static void song_step(void){i32 k=lstep;if(LOOPS[lsong].d)drum(LOOPS[lsong].d[k]);if(LOOPS[lsong].c&&choir_at(LOOPS[lsong].c,k,104))CP[FMI]=(u8)(k*2<LOOPS[lsong].n?10:112);
 i32 r=LOOPS[lsong].r[k],b=LOOPS[lsong].b[k];if(!b)V[NV-1].gate=0;lstep=(k+1)%LOOPS[lsong].n;
 if(lr&&(r!=1||++lrt>4)){v_off(lr);lr=0;}if(lb&&(b!=1||++lbt>8)){V[NV-1].gate=0;lb=0;}
 if(b>1){bass_on(b,k&3?84:104);lb=b;lbt=0;}                 /* the bass keeps its own sound and the last voice */
 if(r>1&&!learn){v_on(r,k&3?88:112);lr=r;lrt=0;}}
static i32 sndat(i32 p){i32 b,i;for(b=0;b<BANKS;b++){if(p<PER)return b*PER+p;p-=PER;for(i=NC1;i<NS;i++)if(BKOF(i)==b&&!p--)return i;}return p==0?KIT:NS+p-1;}
static i32 sndpos(i32 i){i32 p;for(p=0;p<NS;p++)if(sndat(p)==i)return p;return i==KIT?NS:i+1;}
static i32 nsounds(void){return NS+USERS+1;}
static void load(i32 i){i32 k,n=nsounds();const u8*s;i32 a=arpon;
 i=(i%n+n)%n;if(rec==2&&LY[llay].on&&i!=cur){close_open();if(!lay_next())rec=0;}cur=i;bank=i<NS?BKOF(i):BANKS;if(bank<BANKS)jbank=bank;if(i==KIT)return;
 if(i<NS)s=SND[i].p;else if(userset[i-NS])s=user[i-NS];else s=SND[0].p;
 for(k=0;k<NP;k++)if(!(k==TEMPO&&(play||rec)))P[k]=s[k];
 trimg=i<NS?TRIM[i]*0.01f:userset[i-NS]?usertrim[i-NS]*0.01f:TRIM[0]*0.01f;
 arpon=P[ARPM]!=0;if(!arpon)P[ARPM]=1;
 if(a!=arpon){arp_stop();if(!arpon&&!nh)all_off();else if(arpon)all_off();}
 {i32 j;for(j=1;j<NV;j++)if(P[MODE]!=POLY&&!vown[j])V[j].gate=0;}}

/* the four values under F L € X on each page */
#define NT 7
static const char*const TN[NT]={"FIRST FLIGHT","F.I.L.E.X.","ABOUT LAST NIGHT","MONSTRO","WE'RE (NOT) GOING HOME","REBOOT & RECREWT","RmR"};static const char*const TS[NT+2]={"OFF","MIX","FLITE","FILEX","LAST","MONST","HOME","REBOOT","RMR"};
static i32 tn,tlast=-1;static u32 tseed,boots;
enum{OARC=NP+1,OMUS,OWAIT,OVER,OKEY,OLRN,OLEAN,OSEN,KFAT,KVOL=KFAT+4};
#define PGP(i) (page==7?KVOL+(i):cur==KIT&&!page?KFAT+(i):PG[page][i])
static const char*const KN[4]={"FAT","LONG","EDGE","XCITE"};static const i32 OMAX[8]={1,NT+1,10,0,2,1,3,10};static const char*const LEANN[4]={"OFF","OPEN","WAVE","BOTH"};
static const u8 PG[10][4]={{CUT,LCUT,DMIX,DRV},{CHO,DTIM,DFB,REV},{ATK,DEC,SUS,REL},{LRATE,LCUT,LPIT,FENV},{RES,DET,SUB,NOIS},{MODE,GLI,WAVE,NP},{OARC,OMUS,OWAIT,OVER},{0,0,0,0},{OKEY,OLRN,OLEAN,OSEN},{FAT,WID,SUB,DRV}};
static const char*const PL[10][4]={{"FILTER","LFO","ECHO","XCITE"},{"CHORUS","TIME","REPEAT","SPACE"},{"ATTACK","DECAY","SUSTAIN","RELEASE"},{"RATE","WOBBLE","VIBRATO","SWEEP"},{"RESO","DETUNE","SUB","NOISE"},{"VOICE","GLIDE","WAVE","TUNE"},{"ARCADE","SONG","WAIT","VERSION"},{"LEVEL","LEVEL","LEVEL","LEVEL"},{"KEY","LEARN","PRESS","TOUCH"},{"UMMPH","WIDE","SUB","BITE"}};
static const char*const PN[10]={"HOME","FX","ENVELOPE","LFO","EDIT","GLOBAL","SHIP","LOOP","JAM","FULL POWNER"};
static const char*const ARPN[9]={"OFF","UP","DOWN","UP + DOWN","AS PLAYED","CHAOS","GATE","GLYPH","OCTAVES"};
static i32 pmax(i32 p){return p==MODE?2:p==WAVE?6:p==DTIM?4:127;}
/* lights and messages the screen shows */
static u32 turned[4],uit;static i32 warp;
static void num(i32 v,char*o){char t[12];i32 n=0,k=0;if(v<0){o[k++]='-';v=-v;}do{t[n++]=(char)('0'+v%10);v/=10;}while(v);while(n)o[k++]=t[--n];o[k]=0;}

enum{E_KEY,E_KNOB,E_BTN,E_LOAD,E_VOL,E_SETP,E_USER,E_PRESS};
enum{BFX,BSEL,BENV,BLFO,BEDIT,BGLO,BHOME,BSAVE,BARP,BSEQ,BPLAY,BREC,BOCD,BOCU};
static void song_loop(i32 b){i32 k,same=cur<NC1&&cur%PER==0;for(k=0;same&&k<NP;k++)if(k!=TEMPO&&k!=ARPM&&P[k]!=SND[cur].p[k])same=0;   /* a sound you picked or changed stays on */
 release_all();lsong=b;lstep=lr=lb=0;lphase=1;if(same)load(LOOPS[b].snd);P[TEMPO]=LOOPS[b].bpm;memcpy(LBP,SND[LOOPS[b].bass].p,NP);memcpy(CP,SND[b==4?42:b==5?84:80].p,NP);dgain=DGL;play=2;say("SONG LOOP",BANKN[b]);}
/* A song's loop, taken apart: F the drums, L the bass, € the riff, X the choir. Your hands get the riff's sound, so the echo and
 * the space are the song's. */
static void lay_set(i32 l,i32 snd,i32 vol,i32 kit){i32 i;for(i=0;i<NP;i++)LY[l].p[i]=SND[kit?0:snd].p[i];LY[l].on=1;LY[l].kit=(u8)kit;LY[l].snd=(i16)(kit?KIT:snd);LY[l].vol=(u8)(vol>127?127:vol);LY[l].g=kit?1:TRIM[snd]*0.01f;LY[l].lf=0;LY[l].seq=++lseq;}
static void lev_put(i32 l,i32 t,i32 n,i32 v,i32 len){lev_t*e=&lev[nlev];if(nlev>=LMAX)return;nlev++;e->t=e->raw=(u16)t;e->len=(u16)(l<<14|(len<1?1:len>16383?16383:len));e->n=(u8)n;e->v=(u8)v;}
static i32 lasts(const u8*a,i32 k,i32 n,i32 top){i32 i=1;while(i<top&&k+i<n&&a[k+i]==1)i++;return i;}
static void demo_load(i32 b){i32 k,i,n=LOOPS[b].n,u=TPQ/4/LOOPS[b].mul,was=play;const u8*c,*d=LOOPS[b].d;
 play=play==1?1:0;for(i=0;i<NV+2;i++)if(vown[i])V[i].gate=0;lay_wipe();lcur=b;ldirty=0;lwant=-1;qi=LOOPS[b].mul>1?1:2;
 play=0;load(LOOPS[b].snd);play=was==1;P[TEMPO]=LOOPS[b].bpm;
 if(d)lay_set(0,0,62,1);lay_set(1,LOOPS[b].bass,b==6?52:75,0);lay_set(2,LOOPS[b].snd,100,0);
 if(LOOPS[b].c)lay_set(3,b==4?42:b==5?84:80,(i32)(100*CHL*(b==4?FXL:b==5?0.45f:b==6?0.55f:1)),0);
 for(k=0;k<n;k++){i32 t=k*u,q=LOOPS[b].b[k],r=LOOPS[b].r[k];
  if(d){static const u8 M[5]={0,2,6,7,11};for(i=0;i<5;i++)if(d[k]>>i&1)lev_put(0,t,53+M[i],i==2?60:127,1);}
  if(q>1)lev_put(1,t,q,k&3?84:104,lasts(LOOPS[b].b,k,n,9)*u-2);
  if(r>1)lev_put(2,t,r,k&3?88:112,lasts(LOOPS[b].r,k,n,5)*u-2);
  if((c=LOOPS[b].c))for(;*c!=255;c+=3)if(c[0]==k&&c[1]>1){i32 e=c[3]==255?n:c[3];lev_put(3,t,c[1],104,(e-k)*u-2);lev_put(3,t,c[2],104,(e-k)*u-2);}}
 looplen=n*u;ltick=loopi=0;lfr=0;}
/* the layer's notes stay; its voice is the next one along (logs with something in them too, never the kit) */
static void hands(i32 q){i32 t=P[TEMPO];release_all();load(q);P[TEMPO]=(u8)t;}
static void lay_voice(i32 q){char t[24];i32 i,n=0,w=1,l=lsel;const u8*p=q<NS?SND[q].p:user[q-NS];LY[l].snd=(i16)q;LY[l].g=(q<NS?TRIM[q]:usertrim[q-NS])*0.01f;for(i=0;i<NP;i++)LY[l].p[i]=p[i];
 for(i=1;i<NV+2;i++)if(vown[i]==l+1)V[i].gate=0;touched(1);hands(q);
 if(q<NS){for(i=0;i<NS;i++)if(BKOF(sndat(i))==BKOF(q)){n++;if(sndat(i)==q)w=n;}cpy(t,LN[l]);i=0;while(t[i])i++;cpy(t+i,"  ");num(w,t+i+2);while(t[i])i++;cpy(t+i," OF ");num(n,t+i+4);say(SND[q].n,t);}
 else{cpy(t,"LOG ");num(q-NS+1,t+4);say(t,LN[l]);}}
/* The key of each song, from the notes of its own loop: a home note and a scale. SONG KEY moves every key you press to the nearest
 * note of it, or of its five safest notes. */
enum{MAJ,MIN,DOR,MIX};
static const u16 SCL[4][2]={{0xAB5,0x295},{0x5AD,0x4A9},{0x6AD,0x4A9},{0x6B5,0x295}};
static const struct{u8 root,mode;const char*n,*l;}SKEY[BANKS]={{11,MAJ,"B","B MAJOR"},{6,DOR,"F#m","F# MINOR"},{6,MIN,"F#m","F# MINOR"},{3,MIN,"D#m","D# MINOR"},{9,MIN,"Am","A MINOR"},{2,MIX,"D","D MAJOR"},{4,MAJ,"E","E MAJOR"},{2,DOR,"Dm","D MINOR"}};
static i32 song_of(void){return play==2?lsong:play==1&&lcur<8?lcur:bank<BANKS?bank:jbank;}
static i32 in_key(i32 n){i32 k=song_of(),d;u32 m=SCL[SKEY[k].mode][opt[4]==2];if(!opt[4])return n;
 for(d=0;d<4;d++){if(m>>((n-d-SKEY[k].root+144)%12)&1)return n-d;if(m>>((n+d-SKEY[k].root+144)%12)&1)return n+d;}return n;}
/* Learning a riff: the song's loop plays, but the riff is yours. The next note's key is lit, and the song waits at it. Any octave
 * will do. You can also run ahead: the song only stops at a note you haven't played yet. */
static i32 lnext(i32 k){i32 i,n=LOOPS[lsong].n;for(i=1;i<=n;i++)if(LOOPS[lsong].r[(k+i+n)%n]>1)return (k+i+n)%n;return 0;}
static i32 lcount(void){i32 i,c=0;for(i=0;i<LOOPS[lsong].n;i++)c+=LOOPS[lsong].r[i]>1;return c;}
static void learn_go(i32 b){if(rec){say("REC","FINISH IT FIRST");return;}if(play==1&&ldirty)lsave=1;loop_stop();load(LOOPS[b].snd);song_loop(b);arpon=0;learn=1;ltgt=lnext(-1);lnum=lmiss=lrun=lwt=0;page=0;say("LEARN THE RIFF","HIT THE LIT KEY");}
static i32 learn_key(i32 n,i32 v){char t[24];i32 g=LOOPS[lsong].r[ltgt],q;
 if((n-g)%12){lmiss++;lrun=0;n=in_key(n);v_on(n,v);if(!uionly)evw--;return n;}          /* a wrong one sounds, but the ship doesn't answer it */
 v_on(g,v);lnum++;lrun++;ldark=clockn|1;q=lnext(ltgt);
 if(q<=ltgt){if(!lmiss){say("FULL POWNER","NOT ONE MISS");warp=90;}else{num(lmiss,t);q=0;while(t[q])q++;cpy(t+q,lmiss==1?" MISS":" MISSES");say("RIFF DONE",t);warp=40;q=lnext(-1);}lnum=lmiss=0;}
 ltgt=q;return g;}
static i32 other_key(i32 a){i32 i;for(i=0;i<128;i++)if(i!=a&&(rawd[i>>5]>>(i&31)&1)&&kmap[i]==kmap[a])return 1;return 0;}
static void press(i32 n,i32 v){n&=127;
 if(v){i32 q=n;if(learn)q=learn_key(n,v);else{if(cur!=KIT)q=in_key(n);q=q<0?0:q>127?127:q;}rawd[n>>5]|=1u<<(n&31);kmap[n]=(u8)q;if(!learn||play!=2)key(q,v);return;}
 if(!(rawd[n>>5]>>(n&31)&1)){key(n,0);return;}
 rawd[n>>5]&=~(1u<<(n&31));
 if(other_key(n)){if(!learn&&physical>0)physical--;}else if(learn)v_off(kmap[n]);else key(kmap[n],0);}
static void btn(i32 b){char t[24];i32 i;
 switch(b){
 case BFX:page=page==1?9:page==9?0:1;break;case BENV:page=page==2?0:2;break;case BLFO:page=page==3?0:3;break;case BEDIT:if(page==7){if(ledit){ledit=0;cpy(t,"KEPT ON ");cpy(t+8,LN[lsel]);if(LY[lsel].snd<NS)say(SND[LY[lsel].snd].n,t);else say(LN[lsel],"KEPT");break;}if(rec){say("REC","FINISH IT FIRST");break;}
   if(!LY[lsel].on)for(i=0;i<4;i++)if(LY[i].on)lsel=i;if(!LY[lsel].on){say("NEW LOOP","PRESS REC");break;}
   if(LY[lsel].kit){say(LN[lsel],"DRUMS STAY DRUMS");break;}ledit=1;hands(LY[lsel].snd);say(LN[lsel],"TURN @: ITS VOICE");break;}page=page==4?0:4;break;case BGLO:page=page==5?8:page==8?6:page==6?0:5;break;
 case BHOME:ledit=0;if(page){page=0;break;}page=7;if(learn)loop_stop();
  if(play==2){i32 q=lsong,k=(lstep+LOOPS[q].n-1)%LOOPS[q].n,u=TPQ/4/LOOPS[q].mul;release_all();play=0;demo_load(q);ltick=k*u+(i32)(lphase*u);for(loopi=0;loopi<nlev&&lev[loopi].t<=ltick;loopi++);play=1;say("DEMO",BANKN[q]);}   /* the song goes on, in layers */
  else if(!looplen&&!rec){demo_load(bank<BANKS?bank:0);say("DEMO","PRESS PLAY");}break;
 case BSEL:if(learn){learn_go((lsong+1)%BANKS);warp=40;break;}if(page==7&&ledit){i32 q=LY[lsel].snd;lay_voice(((q<NS?BKOF(q)+1:0)%BANKS)*PER);break;}if(play==1&&lcur<8&&!rec){i32 q=(lcur+1)%BANKS;demo_load(q);say("DEMO",BANKN[q]);warp=40;break;}if(play==2){i32 q=((bank<BANKS?bank:lsong)+1)%BANKS;release_all();load(q*PER);song_loop(q);warp=40;break;}release_all();load(cur==KIT?NS:cur>=NS?0:bank==BANKS-1?KIT:(bank+1)*PER);warp=40;break;
 case BARP:arpon=!arpon;if(arpon){i32 k=nh;all_off();nh=k;arpt=1;arpi=0;say("ARP",ARPN[P[ARPM]]);}else{arp_stop();if(latch){nh=0;}else for(i=0;i<nh;i++)v_on(held[i],hvel[i]);say("ARP","OFF");}break;
 case BSEQ:latch=!latch;if(!latch&&!physical)release_all();say("HOLD",latch?"ON":"OFF");break;
 case BSAVE:if(page==7){if(rec)rec_btn();if(looplen&&lcur<8){say("DEMO","ADD A LAYER FIRST");}else if(looplen){ldirty=1;lsave=2;}break;}if(cur==KIT){say("DRUM KIT","LOOPS, NOT LOGS");break;}for(i=0;i<USERS-1&&userset[i];i++);if(cur>=NS)i=cur-NS;{i32 k;for(k=0;k<NP;k++)user[i][k]=P[k];if(!arpon)user[i][ARPM]=0;userset[i]=1;usertrim[i]=(u8)(trimg*100);}cur=NS+i;bank=BANKS;num(i+1,t);say("LOG SAVED",t);break;
 case BREC:rec_btn();break;
 case BPLAY:if(rec){rec_btn();return;}if(play){i32 q=learn;loop_stop();if(ldirty)lsave=1;say(q?"LEARN":"LOOP",q?"OFF":"STOPPED");}else if(looplen&&(page==7||lcur>=8)){release_all();play=1;ltick=loopi=0;lfr=0;say("LOOP","PLAYING");}else song_loop(bank<BANKS?bank:lsong);break;
 case BOCD:if(oct>-2){oct--;}num(oct,t);say("OCTAVE",t);break;
 case BOCU:if(oct<2){oct++;}num(oct,t);say("OCTAVE",t);break;}
}
static void knob(i32 k,i32 d){char t[24];             /* 0 T, 1 @, 2 R, 3..6 F L € X */
 if(k==0&&page==7){i32 w=lwant>=0?lwant:lcur,n=17;if(rec){say("REC","FINISH IT FIRST");return;}
  if(ldirty&&lused==255&&lcur==LNEW&&!(lwarn&&msgt)){lwarn=1;say("NO ROOM","8 LOOPS KEPT");return;}   /* once more lets it go */
  if(lwarn&&lused==255&&lcur==LNEW)ldirty=0;lwarn=0;
  do{w=(w+(d>0?1:16))%17;}while(--n&&w>=8&&w<LNEW&&!(lused>>(w-8)&1));
  lwant=w;lrest=6;if(ldirty)lsave=1;if(w<8)say("DEMO",BANKN[w]);else if(w==LNEW)say("NEW LOOP","PRESS REC");else{num(w-7,t);say("YOUR LOOP",t);}}
 else if(k==0){i32 v=P[TEMPO]+d;if(play==1)touched(0);P[TEMPO]=(u8)(v<50?50:v>200?200:v);num(P[TEMPO],t);say("TEMPO",t);}
 else if(k==1&&page==7&&ledit){i32 q=sndpos(LY[lsel].snd),n=nsounds();do q=(q+(d>0?1:-1)+n)%n;while(sndat(q)==KIT||(sndat(q)>=NS&&!userset[sndat(q)-NS]));lay_voice(sndat(q));}
 else if(k==1){release_all();lr=lb=0;{i32 b=cur<NS?bank:BANKS,w=1,n=0,q;q=(sndpos(cur)+(d>0?1:-1)+nsounds())%nsounds();q=sndat(q);warp=18;
   if((q<NS?BKOF(q):BANKS)!=b){warp=40;}load(q);
   if(cur<NS){for(q=0;q<NS;q++){i32 i=sndat(q);if(BKOF(i)==bank){n++;if(i==cur)w=n;}}num(w,t);{i32 z=0;while(t[z])z++;cpy(t+z," OF ");num(n,t+z+4);}say(SND[cur].n,t);}else if(cur==KIT)say("DRUM KIT","ONE DRUM A KEY");else msgt=0;}}
 else if(k==2&&page==7){qi+=d>0?1:-1;qi=qi<0?0:qi>5?5:qi;if(rec)qd=1;else requant();touched(0);say("QUANTIZE",QN[qi]);}
 else if(k==2){i32 v=(P[ARPM]-1+(d>0?1:7))%8;P[ARPM]=(u8)(v+1);if(!arpon)btn(BARP);say("ARP",ARPN[P[ARPM]]);}
 else{i32 i=k-3,p=PGP(i);turned[i]=40;
  if(p>=KVOL){if(LY[i].on){if(ledit&&lsel!=i)ledit=0;lsel=i;i32 v=LY[i].vol+d*3;LY[i].vol=(u8)(v<0?0:v>127?127:v);touched(0);}return;}
  if(p>=KFAT){i32 v=KP[i]+d*3;KP[i]=(u8)(v<0?0:v>127?127:v);return;}
  if(p==NP){tune+=d;if(tune<-12)tune=-12;if(tune>12)tune=12;return;}
  if(p==OLRN){if(d>0&&!learn)learn_go(song_of());else if(d<0&&learn){loop_stop();say("LEARN","OFF");}return;}
  if(p>NP){i32 o=p-OARC,v=opt[o]+(d>0?1:-1);if(o==3){say("STARFLEX","VERSION " SFVER);return;}opt[o]=v<(o==2)?(o==2):v>OMAX[o]?OMAX[o]:v;if(o==0)say("ARCADE",opt[0]?"ON":"OFF");else if(o==1)say("BOOT SONG",opt[1]>1?TN[opt[1]-2]:opt[1]?"SURPRISE ME":"OFF");
   else if(o==4){if(opt[4]){cpy(t,SKEY[song_of()].l);if(opt[4]==2){i32 z=0;while(t[z])z++;cpy(t+z,", 5 NOTES");}}say("SONG KEY",opt[4]?t:"OFF");}
   else if(o==6)say("PRESS HARDER",opt[6]==1?"OPENS THE FILTER":opt[6]==2?"ADDS VIBRATO":opt[6]?"FILTER AND VIBRATO":"DOES NOTHING");
   else if(o==7)say("TOUCH",opt[7]<5?"PUSH HARDER":opt[7]>5?"LIGHTER":"AS IT CAME");return;}
  i32 m=pmax(p),v=P[p]+(m<8?(d>0?1:-1):d*3);P[p]=(u8)(v<0?0:v>m?m:v);
  if(p==MODE)release_all();}}
static void egg(i32 k){static i32 st;static u32 t0;       /* F, L, €, X, one after another */
 if(k==0&&P[TEMPO]==147&&!play&&!rec)say("147","PATTERN 47A");
 if(k<3||page){st=0;return;}k-=3;if(k==0){st=1;t0=uit;}else if(st&&k==st&&uit-t0<150){if(++st==4){st=0;say("F.I.L.E.X.","FULL POWNER");warp=90;}}else if(k!=st-1)st=0;}
EXPORT(sf_event) void sf_event(i32 e,i32 a,i32 b){if(e==E_PRESS){lnt=a<0?0:a>127?1:a/127.0f;return;}LCHK if((bootplay||bootarm||(uionly&&(i32)fr<BOOT))&&e!=E_VOL&&e!=E_USER&&(e!=E_KEY||b))fr=(u32)BOOT,hush=15,boot_stop();
 if(e!=E_VOL&&e!=E_USER)idle=0;
 if(e==E_KEY){static i32 was;i32 i,m=0;press(a,b);for(i=0;i<128;i++)if(rawd[i>>5]>>(i&31)&1)m|=1<<(i%12);if(m==(1<<11|1<<3|1<<6)&&!was){say("HOME","WELCOME BACK");if(bank==5&&!hfire)hc=1;warp=60;}was=m==(1<<11|1<<3|1<<6);}else if(e==E_KNOB){knob(a,b);egg(a);}else if(e==E_BTN)btn(a);else if(e==E_LOAD){release_all();load(a<0?0:INT(a));warp=18;}
 else if(e==E_VOL)vol=b;else if(e==E_USER&&a<USERS){userset[a]=b!=0;if(b)usertrim[a]=(u8)b;}}
EXPORT(sf_get) i32 sf_get(i32 w){switch(w){case 0:return EXT(cur);case 1:return page;case 2:return arpon;case 3:return latch;case 4:return play;case 5:return rec;case 6:return oct;case 7:return evw;case 8:return (i32)(level*1000);case 9:return nh;case 10:return P[TEMPO];case 11:return oct;case 12:return opt[7];case 13:return learn?1+ltgt:0;case 14:return lnum;case 15:return lmiss;case 16:return (i32)(ln*100);case 17:return play==2?lstep:-1;}
 if(w>=200&&w<208)return userset[w-200]?usertrim[w-200]:0;
 if(w>=100&&w<132)return ev[w-100].n|ev[w-100].v<<8;return 0;}
EXPORT(sf_plays) i32 sf_plays(i32 n){return kmap[n&127];}
EXPORT(sf_held) i32 sf_held(i32 n){i32 i,g=0;for(i=0;i<NV;i++)if(V[i].gate&&V[i].note==n)g=1;return g;}
EXPORT(sf_lights) u32 sf_lights(i32 o){u32 m=0;i32 i,k;
 if(learn&&play==2){i32 n=LOOPS[lsong].r[ltgt];if(ldark&&clockn-ldark<3500)return 0;while(n<o)n+=12;while(n>o+26)n-=12;return 1u<<(n-o);}   /* only the key to hit, off for a moment so the same one twice shows */
for(i=0;i<NV+2;i++)if(V[i].gate){i32 n=V[i].note;if(!(play==2&&i==NV-1)){while(n<o)n+=12;while(n>o+26)n-=12;}if(n>=o&&n<=o+26)m|=1u<<(n-o);}
 for(i=0;i<12;i++)if(padc[i]&&clockn-padc[i]<5000){k=(i+53-o)%12;m|=1u<<(k<0?k+12:k);}return m;}
/* ---- keeping them: app.c does the reading and writing, between two pictures */
EXPORT(sf_used) void sf_used(i32 slot,i32 on){lused=(u8)(on?lused|1<<slot:lused&~(1<<slot));}
EXPORT(sf_job) i32 sf_job(void){i32 i;if(bootplay||bootarm)return 0;                    /* what to do now: 1 keep, 2 open, 3 erase, with the place in the bits above */
 if(lerase>=0)return 3|lerase<<4;
 if(lsave&&!rec){if(!ldirty||!looplen){lsave=0;return 0;}if(lcur>=8&&lcur<LNEW)return 1|(lcur-8)<<4;for(i=0;i<8;i++)if(!(lused>>i&1))return 1|i<<4;lsave=0;say("NO ROOM","8 LOOPS KEPT");return 0;}
 if(lwant>=0&&!rec){if(lrest>0){lrest--;return 0;}if(lwant==lcur){lwant=-1;return 0;}
  if(lwant<8){demo_load(lwant);return 0;}
  if(lwant==LNEW){i32 q=play;play=0;if(q!=2)all_off();else play=q;lay_wipe();lcur=LNEW;ldirty=0;lwant=-1;return 0;}
  return 2|(lwant-8)<<4;}
 return 0;}
#define PUT(x,n) {const u8*q_=(const u8*)(x);i32 j_;for(j_=0;j_<(i32)(n);j_++)*o++=q_[j_];}
#define GET(x,n) {u8*q_=(u8*)(x);i32 j_;for(j_=0;j_<(i32)(n);j_++)q_[j_]=*o++;}
EXPORT(sf_pack) i32 sf_pack(u8*o){u8*a=o;i32 i;u8 h[6]={'S','F','L','1',NP,(u8)qi};i16 w[3];w[0]=(i16)looplen;w[1]=(i16)nlev;w[2]=(i16)EXT(cur);PUT(h,6)PUT(w,6)PUT(&trimg,4)PUT(P,NP)
 for(i=0;i<4;i++){u8 b[4]={LY[i].on,LY[i].vol,LY[i].kit,LY[i].seq};i16 e=(i16)EXT(LY[i].snd);PUT(b,4)PUT(&e,2)PUT(&LY[i].g,4)PUT(LY[i].p,NP)}
 for(i=0;i<nlev;i++){PUT(&lev[i].raw,2)PUT(&lev[i].len,2)PUT(&lev[i].n,1){u8 v=lev[i].v&127;PUT(&v,1)}}return (i32)(o-a);}
EXPORT(sf_kept) void sf_kept(i32 slot,i32 ok){char t[4];i32 loud=lsave==2;lsave=0;if(!ok){say("LOOP","NOT KEPT");return;}lused|=(u8)(1<<slot);if(lcur>=8)lcur=8+slot;ldirty=0;if(loud||!msgt||lwant<0){num(slot+1,t);say("KEPT AS LOOP",t);}}
EXPORT(sf_gone) void sf_gone(i32 slot){lused&=(u8)~(1<<slot);lerase=-1;}
EXPORT(sf_unpack) void sf_unpack(const u8*o,i32 n){i32 i,was=play,np=n>4?o[4]:0,ok=n>=16+np&&o[0]=='S'&&o[1]=='F'&&o[2]=='L'&&o[3]=='1'&&(np==NP||np==28)&&o[5]<6,slot=lwant;i16 w[3];lwant=-1;
 if(ok){const u8*k=o+6;i16 c=(i16)(k[2]|k[3]<<8);ok=c>0&&c<=LMAX&&n==16+np+4*(10+np)+c*6;}
 if(!ok){if(slot>=8)lused&=(u8)~(1<<(slot-8));say("LOOP","CAN'T READ IT");return;}
 play=0;all_off();lay_wipe();qi=o[5];o+=6;GET(w,6)GET(&trimg,4)P[WID]=P[FAT]=0;GET(P,np)
 cur=w[2]<0?0:INT(w[2]);bank=cur<NS?BKOF(cur):BANKS;arpon=0;if(!P[ARPM]||P[ARPM]>8)P[ARPM]=1;for(i=0;i<NP;i++)if(P[i]>127&&i!=TEMPO)P[i]=127;if(P[TEMPO]<50||P[TEMPO]>200)P[TEMPO]=120;if(P[WAVE]>6)P[WAVE]=0;if(P[MODE]>2)P[MODE]=0;
 for(i=0;i<4;i++){u8 b[4];GET(b,4)GET(&LY[i].snd,2)GET(&LY[i].g,4)LY[i].p[WID]=LY[i].p[FAT]=0;GET(LY[i].p,np)LY[i].on=b[0]&1;LY[i].vol=b[1]&127;LY[i].kit=b[2]&1;LY[i].seq=b[3];if(b[3]>lseq)lseq=b[3];LY[i].lf=0;LY[i].snd=(i16)(LY[i].snd<0?0:INT(LY[i].snd));if(!(LY[i].g>0&&LY[i].g<8))LY[i].g=1;if(LY[i].p[WAVE]>6)LY[i].p[WAVE]=0;if(LY[i].p[MODE]>2)LY[i].p[MODE]=0;}
 nlev=w[1];for(i=0;i<nlev;i++){GET(&lev[i].raw,2)GET(&lev[i].len,2)GET(&lev[i].n,1)GET(&lev[i].v,1)lev[i].n&=127;}
 looplen=w[0]<TPQ*4?TPQ*4:w[0];ltick=0;lfr=0;requant();loopi=0;lcur=slot<8?LNEW:slot;ldirty=0;play=was==1;}
EXPORT(sf_loop) i32 sf_loop(i32 w){if(w==3)return lcur;if(w==17)return ldirty;if(w==18)return ledit&&page==7;return w==0?nlev:w==1?looplen:w==2?ltick:w<8?LY[w-4].on*(1+EXT(LY[w-4].snd)):w<16?vown[w-8]*V[w-8].gate:0;}
EXPORT(sf_user) u8*sf_user(void){return &user[0][0];}
EXPORT(sf_scope) i16*sf_scope(void){return scope;}
EXPORT(sf_see) void sf_see(i32 n,i32 v,i32 lv){if(v)note_in(n,v);level=lv*0.001f;}

/* ---------------------------------------------------------------- audio */
static inline float blep(float t,float dt){if(t<dt){t/=dt;return t+t-t*t-1;}if(t>1-dt){t=(t-1)/dt;return t*t+t+t+1;}return 0;}
static inline float saw(float*ph,float inc){float p=*ph,o=2*p-1-blep(p,inc);p+=inc;if(p>=1)p-=1;*ph=p;return o;}
static inline float pul(float*ph,float inc,float w){float p=*ph,q=p+1-w,o;if(q>=1)q-=1;o=(p<w?1.0f:-1.0f)+blep(p,inc)-blep(q,inc);p+=inc;if(p>=1)p-=1;*ph=p;return o;}
static inline float trii(float*ph,float inc){float p=*ph;p+=inc;if(p>=1)p-=1;*ph=p;return 4*absf(p-0.5f)-1;}
static float tcoef(i32 v,float lo,float hi){return 1.0f-exp2_(-1.4427f/(SR*lo*exp2_(hi*v/127.0f)));}
#define CB 16
static i16 VC[NV+2][2][129];static struct{const i16*t,*m;float f;}vck[NV+2];
static float vgain=1;                       /* the boot songs' own mixer */
/* What makes a sound wide is kept apart from its middle: the detuned saws pull to alternate sides in sdp, which gets one filter of its
 * own on the second core. Fold it to mono and the middle is still all there. */
static float sdb[256] SF_POOL,*sdp=sdb,sdc,sdw;
static void voices(float*out,i32 n,const u8*Q,i32 lo,i32 hi){
 float wd=Q[WID]/127.0f,fat=Q[FAT]/127.0f;i32 wi=Q[WID]>0;
 i32 i,s;float A=tcoef(Q[ATK],0.0015f,10.5f),D=tcoef(Q[DEC],0.012f,8.5f),R=tcoef(Q[REL],0.01f,8.6f),S=Q[SUS]/127.0f,FD=tcoef(Q[FDEC],0.015f,8.2f);
 float det=Q[DET]/127.0f,m2=Q[MIX2]/127.0f,sub=Q[SUB]/127.0f,ns=Q[NOIS]/127.0f*0.5f,r2=exp2_((Q[SEMI2]-64)/12.0f)*(1.0f+det*0.012f);
 float gl=Q[GLI]?tcoef(Q[GLI],0.006f,6.0f):1.0f;gl=1.0f-exp2_(16.0f*-1.4427f*gl);
 float lf=sin1(lfo),reso=Q[RES]/127.0f,k=1.85f-1.7f*reso,vib=1.0f+lf*(Q[LPIT]/127.0f)*(Q[LPIT]/127.0f)*0.06f+lnv,tn=exp2_(tune/12.0f);
 float fmi=Q[FMI]/127.0f,comp=(1.0f+reso*0.7f)*vgain*lng;i32 w=Q[WAVE],uni=Q[MODE]==UNI;
 float sb;static const float DT[5]={0,0.0095f,-0.0101f,0.0193f,-0.0188f};
 for(i=lo;i<hi;i++){voice_t*v=&V[i];float f,oc,g,a1,a2,a3,inc,inc2;
  if(i>=vcap&&i<NV-1){v->amp=0;v->gate=0;}
  if(!v->gate&&v->amp<0.0002f){v->amp=0;continue;}
  if(v->fe<0.00001f)v->fe=0;if(absf(v->s1)+absf(v->s2)<1e-9f)v->s1=v->s2=0;if(absf(v->s3)+absf(v->s4)<1e-9f)v->s3=v->s4=0;
  v->inc+=(v->tgt-v->inc)*gl;f=v->inc*vib*tn;inc=clampf(f,0.0001f,0.45f);inc2=clampf(f*r2,0.0001f,0.45f);
  if(wi){float z=v->amp*wd+0.0001f;sdc+=z*((Q[CUT]/127.0f)*9.6f+(Q[FENV]/127.0f)*6.0f*v->fe*(0.45f+0.55f*v->vel)+(v->note-60)*0.035f+lnf);sdw+=z;}
  oc=(Q[CUT]/127.0f)*9.6f+(Q[FENV]/127.0f)*6.0f*v->fe*(0.45f+0.55f*v->vel)+lf*(Q[LCUT]/127.0f)*3.0f+(v->note-60)*0.035f+lnf;
  g=clampf(28.0f*exp2_(oc)/SR,0.0007f,0.32f);{float x=g*3.14159f,x2=x*x;g=x*(1+x2*(0.33333f+x2*(0.13333f+x2*0.0539f)));}
  {float a=v->g1;(void)a;}
  a1=1.0f/(1.0f+g*(g+k));a2=g*a1;a3=g*a2;{float b1=1.0f/(1.0f+g*(g+1.3f)),b2=g*b1,b3=g*b2;
  float pw=0.5f+0.35f*lf*det;const i16*T0=0,*T1=0,*M0=0,*M1=0;float vf=0,sg[3]={inc,inc,inc};
  if(w==VOX){float vp=fmi*2*(1-0.45f*v->fe);i32 a,z=((i32)v->note-35)/3,q;vp=clampf(vp,0,1.999f);a=(i32)vp;vf=vp-a;z=z<0?0:z>16?16:z;T0=VT_+(z*3+a)*129;T1=T0+129;q=z+((i32)Q[SEMI2]-64)/3;q=q<0?0:q>16?16:q;M0=VT_+(q*3+a)*129;M1=M0+129;if(vck[i].t!=T0||vck[i].m!=M0||absf(vck[i].f-vf)>0.012f){i32 k_=(i32)(vf*256),e_;vck[i].t=T0;vck[i].m=M0;vck[i].f=vf;for(e_=0;e_<129;e_++){VC[i][0][e_]=(i16)(T0[e_]+((T1[e_]-T0[e_])*k_>>8));VC[i][1][e_]=(i16)(M0[e_]+((M1[e_]-M0[e_])*k_>>8));}}T0=VC[i][0];M0=VC[i][1];   /* the mouth opens as the note starts */
   for(q=0;q<3;q++){float r=(float)(clockn&0xFFFFF)*(1.0f/44100.0f);sg[q]=inc*(1+det*(q==0?0.0f:q==1?0.0075f:-0.0068f)+(det>0?0.0032f:0.0015f)*sin1(r*(4.9f+q*0.43f)+i*0.29f+q*0.37f)*(1-v->fe)+0.0018f*sin1(r*(0.61f+q*0.17f)+i*0.41f));}}
  for(s=0;s<n;s++){float x=0,y=0,o2,e;
   switch(w){
   case SAW:x=saw(&v->ph[0],inc);break;
   case PUL:x=pul(&v->ph[0],inc,0.5f-0.3f*det+0.0f*pw);break;
   case TRI:x=trii(&v->ph[0],inc)*1.3f;break;
   case SUP:{i32 q;x=saw(&v->ph[0],inc);if(wi){float t;for(q=1;q<5;q++){t=0.8f*saw(&v->ph[2+q],inc*(1.0f+DT[q]*(0.15f+det*1.4f)));x+=t;if(q==1||q==4)y+=t;else y-=t;}y*=0.40f;}else for(q=1;q<5;q++)x+=0.8f*saw(&v->ph[2+q],inc*(1.0f+DT[q]*(0.15f+det*1.4f)));x*=0.42f;}break;
   case FMS:{float m=sin1(v->ph[3]);v->ph[3]+=inc2;if(v->ph[3]>=1)v->ph[3]-=1;x=sin1(v->ph[0]+m*fmi*(0.12f+0.9f*v->fe));v->ph[0]+=inc;if(v->ph[0]>=1)v->ph[0]-=1;x*=1.25f;}break;
   case VOX:{i32 q,nq=det>0?3:1;for(q=0;q<nq;q++){float*p=&v->ph[q?q+1:0],g_=*p*128,f_;i32 k_=(i32)g_;f_=g_-k_;k_&=127;{float t=T0[k_]+(T0[k_+1]-T0[k_])*f_;x+=t;if(q)y+=q==1?t:-t;}*p+=sg[q];if(*p>=1)*p-=1;}y*=1.2f/32768;x*=nq==3?(1.55f/32768):(2.6f/32768);}break;
   default:{float p=v->ph[0];x=0.55f*sin1(p)+0.35f*sin1(2*p)+0.22f*sin1(3*p)+0.14f*sin1(4*p)+0.10f*sin1(6*p);p+=inc;if(p>=1)p-=1;v->ph[0]=p;}}
   if(w==VOX){if(m2>0){float g_=v->ph[1]*128,f_;i32 k_=(i32)g_;f_=g_-k_;k_&=127;o2=(M0[k_]+(M0[k_+1]-M0[k_])*f_)*(3.0f/32768);v->ph[1]+=inc2;if(v->ph[1]>=1)v->ph[1]-=1;}else o2=0;}else if(m2<=0&&!uni)o2=0;else o2=w==FMS||w==ORG?trii(&v->ph[1],inc2)*0.6f:w==PUL?pul(&v->ph[1],inc2,0.5f):saw(&v->ph[1],inc2);
   if(uni){float t=saw(&v->ph[2],inc*0.9945f*(1-det*0.004f));y+=(o2-t)*m2*0.42f;o2+=t;}
   x+=o2*m2*0.7f+ns*rndf();
   sb=0;if(sub>0){float p=v->ph[6]+inc*0.5f;if(p>=1)p-=1;v->ph[6]=p;e=sin1(p)*1.1f;x+=sub*(1-fat*0.75f)*e;sb=sub*fat*0.46f*e;}
   e=v->gate?(v->stage==0?1.25f:S):0;
   if(v->gate){if(v->stage==0){v->amp+=(e-v->amp)*A;if(v->amp>=1){v->amp=1;v->stage=1;}}else v->amp+=(S-v->amp)*D;}else v->amp-=v->amp*R;
   v->fe-=v->fe*FD;
   x=sat(x*0.6f*(1+reso*0.5f));
   {float v3=x-v->s2,v1=a1*v->s1+a2*v3,v2=v->s2+a2*v->s1+a3*v3;v->s1=2*v1-v->s1;v->s2=2*v2-v->s2;x=v2;}
   {float v3=x-v->s4,v1=b1*v->s3+b2*v3,v2=v->s4+b2*v->s3+b3*v3;v->s3=2*v1-v->s3;v->s4=2*v2-v->s4;x=v2;}
   {float a=v->amp*(0.35f+0.65f*v->vel)*comp;out[s]+=(x+sb)*a;if(wi)sdp[s]+=y*a*wd*0.6f;}}}
 }}
/* ------------------------------------------------- the boot-up plays itself ---
 * Seven of the songs, a few bars each, played by the synth's own sounds. The first is First Flight @ First Light, four bars
 * at 120: its arpeggio over F#m, E, B, B, on LAUNCH ARP, RUSTED BASS and IMPACT. The others are step tables: for each 16th
 * a bass, a middle and a top note (1 = let the last one ring). The logo lands on each song's own big moment. */
typedef struct{const char*n;u32 step;u8 len,hit;u8 snd[3];u8 mix[3];u8 hn,kick;u8 fx[6];const u8*p[3],*d,*c;}song_t;
static const u8 TB_FIL[68]={0,1,40,1,0,1,33,1,0,1,33,1,0,1,33,1,0,1,33,1,0,1,33,1,0,1,33,1,0,1,33,1,0,1,33,1,0,1,38,1,0,1,38,1,0,1,38,1,0,1,38,1,0,1,41,1,0,1,41,1,0,1,41,1,0,1,41,1};
static const u8 TA_FIL[68]={0,0,0,0,69,71,72,57,76,57,72,74,71,57,72,57,69,57,69,71,72,1,72,74,57,71,72,74,57,71,72,69,1,69,69,55,72,1,69,1,65,1,72,1,69,1,69,1,65,1,69,1,74,1,69,1,65,1,74,1,72,1,69,1,65,1,72,1};
static const u8 TL_FIL[68]={1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,84,1,81,1,77,1,84,1,81,1,81,1,77,1,81,1,86,1,81,1,77,1,86,1,84,1,81,1,77,1,84,1};
static const u8 TD_FIL[68]={5,0,4,0,17,0,4,0,5,0,4,0,1,0,4,0,5,0,4,0,1,0,4,0,5,0,4,0,1,0,4,0,7,0,6,2,17,4,8,4,3,4,8,4,1,4,8,4,3,4,8,4,1,4,8,4,3,4,8,4,1,4,8,4,3,4,8,4};
static const u8 TC_FIL[31]={0,83,86,4,84,88,12,81,84,14,84,88,20,84,89,28,81,84,30,84,88,36,81,84,52,81,86,60,81,84,255};
static const u8 TB_ALN[64]={0,39,39,39,0,39,39,39,0,39,39,39,0,39,39,39,0,30,42,30,0,30,42,30,0,30,42,30,0,30,42,30,0,35,47,35,0,35,47,35,0,35,47,35,0,35,47,35,0,28,40,28,0,28,40,28,0,28,40,28,0,28,40,28};
static const u8 TA_ALN[64]={59,1,66,1,59,66,1,71,71,66,1,1,66,71,1,1,1,1,1,1,1,1,61,66,66,73,73,1,63,61,61,75,75,73,1,1,63,59,59,75,75,71,71,1,64,75,59,1,63,63,1,63,63,59,59,75,75,71,71,1,64,75,59,1};
static const u8 TL_ALN[64]={1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,87,85,1,1,75,71,71,87,87,83,83,1,76,87,71,1,75,75,1,75,75,71,71,87,87,83,83,1,76,87,71,1};
static const u8 TD_ALN[64]={1,0,0,0,1,0,0,0,1,0,0,0,1,0,0,0,1,0,4,0,1,0,4,0,1,0,4,0,3,0,6,2,17,0,8,0,3,0,8,4,1,0,8,4,3,0,8,0,1,0,8,0,3,0,8,4,1,0,8,4,3,0,8,0};
static const u8 TB_MON[64]={42,1,1,0,42,1,42,1,57,1,56,1,52,1,47,1,38,1,38,1,50,1,50,1,40,1,40,1,52,1,52,1,42,1,1,0,42,1,42,1,57,1,56,1,52,1,47,1,38,1,38,1,50,1,50,1,40,1,40,1,52,1,52,1};
static const u8 TA_MON[64]={54,1,1,0,54,1,54,1,69,1,68,1,64,1,59,1,50,1,50,1,62,1,62,1,52,1,52,1,64,1,64,1,66,73,66,69,66,66,69,69,73,66,69,73,66,69,1,73,76,69,73,76,69,73,73,76,64,68,71,64,76,68,71,68};
static const u8 TL_MON[64]={1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,54,1,1,0,54,1,54,1,69,1,68,1,64,1,59,1,50,1,50,1,62,1,62,1,52,1,52,1,64,1,64,1};
static const u8 TD_MON[64]={5,0,0,0,4,0,0,0,6,0,0,0,4,0,1,0,5,0,0,0,5,0,0,0,6,0,1,0,6,0,2,2,21,0,0,0,4,0,0,0,6,0,0,0,4,0,1,0,5,0,0,0,5,0,0,0,6,0,1,0,4,0,0,0};
static const u8 TB_HOM[64]={38,1,1,1,1,1,38,1,1,1,1,1,1,1,1,1,38,1,1,1,1,1,38,1,1,1,1,1,1,1,1,1,33,1,1,1,1,1,33,1,1,1,1,1,1,1,1,1,40,1,1,1,1,1,40,1,1,1,1,1,1,1,1,1};
static const u8 TA_HOM[64]={81,1,1,1,1,1,1,1,1,1,74,1,1,78,1,1,79,1,1,1,1,1,1,1,1,1,79,1,1,81,1,1,84,1,1,1,1,1,1,1,1,1,84,1,1,86,1,1,83,1,1,1,1,1,1,1,1,1,83,1,1,84,1,1};
static const u8 TL_HOM[64]={50,1,54,1,57,1,54,1,50,1,54,1,57,1,54,1,50,1,54,1,57,1,54,1,50,1,54,1,57,1,54,1,57,1,60,1,52,1,60,1,57,1,60,1,52,1,60,1,55,1,59,1,52,1,59,1,55,1,59,1,52,1,59,1};
static const u8 TD_HOM[64]={5,0,0,0,4,0,1,0,6,0,0,0,0,0,1,0,5,0,0,0,5,0,0,0,6,0,0,0,0,0,1,0,21,0,0,0,4,0,1,0,6,0,0,0,8,0,1,0,5,0,0,0,5,0,0,0,6,0,0,0,8,0,1,0};
static const u8 TC_HOM[13]={0,57,66,16,57,66,32,57,64,48,59,67,255};
static const u8 TB_REB[64]={39,1,1,1,39,1,1,1,41,1,39,1,1,1,1,1,39,1,1,1,39,1,1,1,41,1,39,1,37,1,39,1,32,1,1,1,44,1,1,1,46,1,44,1,1,1,1,1,32,1,1,1,44,1,1,1,46,1,44,1,42,1,44,1};
static const u8 TA_REB[64]={1,1,1,1,65,1,66,1,65,1,63,1,1,1,1,1,1,1,1,1,65,1,66,1,65,1,63,1,61,1,63,1,1,1,1,1,68,1,70,1,68,1,66,1,1,1,1,1,1,1,1,1,68,1,70,1,68,1,66,1,65,1,66,1};
static const u8 TL_REB[64]={1,1,1,1,1,1,1,1,1,1,1,1,1,78,75,78,75,78,75,78,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,82,78,82,78,82,78,82,1,1,1,1,1,1,1,1,1,1,1,1};
static const u8 TB_RMB[72]={1,1,1,1,1,1,1,1,0,38,38,38,0,38,38,38,0,38,38,38,0,38,38,38,0,41,41,41,0,41,41,41,0,41,41,41,0,41,41,41,0,43,43,43,0,36,36,36,0,36,36,36,0,43,43,43,0,43,43,43,0,43,41,41,0,41,41,41,0,40,40,40};
static const u8 TA_RMB[72]={65,1,65,1,65,1,65,72,72,1,72,1,1,1,72,1,1,1,72,1,1,74,76,77,79,1,79,1,79,1,77,1,1,77,1,1,76,1,76,1,74,1,74,1,1,1,74,1,1,1,74,1,1,1,74,1,77,1,77,1,77,1,76,1,1,76,1,1,74,1,71,1};
static const u8 TL_RMB[72]={1,1,1,1,1,1,1,1,84,1,84,1,1,1,84,1,1,1,84,1,1,86,88,89,91,1,91,1,91,1,89,1,1,89,1,1,88,1,88,1,86,1,86,1,1,1,86,1,1,1,86,1,1,1,86,1,89,1,89,1,89,1,88,1,1,88,1,1,86,1,83,1};
static const u8 TD_RMB[72]={2,0,0,1,0,0,2,3,17,0,4,0,3,0,4,0,1,0,4,0,3,0,8,0,1,0,4,0,3,0,4,0,1,0,4,0,3,0,8,0,1,0,4,0,3,0,4,0,1,0,4,0,3,0,8,0,1,0,4,0,3,0,4,0,1,0,4,0,3,0,9,0};
static const u8 TC_RMB[19]={8,57,60,24,53,60,40,55,62,56,59,62,62,57,60,68,52,59,255};
static const song_t SONGS[NT-1]={
 {"F.I.L.E.X.",5512,68,36,{46,44,41},{82,66,30},38,0,{120,3,36,40,34,30},{TB_FIL,TA_FIL,TL_FIL},TD_FIL,TC_FIL},
 {"ABOUT LAST NIGHT",5512,64,32,{7,8,14},{75,42,18},35,0,{120,3,34,40,40,22},{TB_ALN,TA_ALN,TL_ALN},TD_ALN,0},
 {"MONSTRO",4725,64,32,{89,88,88},{72,78,48},30,0,{70,2,24,30,40,16},{TB_MON,TA_MON,TL_MON},TD_MON,0},
 {"WE'RE (NOT) GOING HOME",5292,64,32,{2,55,52},{100,110,44},38,0,{125,3,40,44,64,6},{TB_HOM,TA_HOM,TL_HOM},TD_HOM,TC_HOM},
 {"REBOOT & RECREWT",5512,64,32,{44,38,36},{74,63,32},32,4,{120,3,40,44,46,20},{TB_REB,TA_REB,TL_REB},0,0},
 {"RmR",5512,72,8,{79,78,72},{73,52,48},33,0,{120,3,40,44,44,18},{TB_RMB,TA_RMB,TL_RMB},TD_RMB,TC_RMB}};
static u32 bootlen=352800u;static i32 boothit=120;static float bmix[3]={1,1,1};static u8 BL[NP];
static u32 boott;static i32 bootstep,bturn;static u8 BA[NP],BB[NP],BI[NP];
static void boot_note(i32 i,i32 n,i32 vel){if(!opt[1])return;voice_t*v=&V[i];if(v->amp<0.002f)v->s1=v->s2=v->s3=v->s4=0;v->note=n;v->tgt=v->inc=mtof((float)n);v->gate=1;v->stage=0;v->fe=1;v->vel=vel/127.0f;v->age=++ages;}
static u8 BS[NP];static i32 bsv[6];static float bstrim;    /* what was loaded before, put back afterwards */
static void boot_stop(void){if(!bootplay&&!bootarm)return;bootplay=bootarm=attract=0;all_off();memcpy(P,BS,NP);trimg=bstrim;cur=bsv[0];bank=bsv[1];arpon=bsv[2];play=bsv[3];rec=bsv[4];page=bsv[5];}
static void tune_go(i32 n);
static i32 tune_next(void){if(!opt[1])return 0;if(opt[1]>1)return opt[1]-2;i32 k;tseed=tseed*1664525u+1013904223u+rnd();k=(i32)((tseed>>12)%NT);if(k==tlast)k=(k+1+(i32)((tseed>>24)%(NT-1)))%NT;return k;}
static void boot_end(void){if(attract){boott=0;bootstep=0;tune_go(tune_next());}else boot_stop();}
static void boot_table(i32 m){const song_t*g=&SONGS[tn-1];i32 st=(i32)(boott/g->step),i;
 while(bootstep<=st&&bootstep<g->len){i32 k=bootstep++,b=g->p[0][k],a=g->p[1][k],l=g->p[2][k];
  if(!b)V[0].gate=0;else if(b!=1)boot_note(0,b,k&3?104:120);
  if(opt[1]&&g->d)drum(g->d[k]);if(opt[1]&&g->c)choir_at(g->c,k,k<g->hit?84:112);
  if(a>1){boot_note(2+(bturn&1),a,k&3?86:110);V[2+((bturn+1)&1)].gate=0;bturn++;}
  if(l>1){i32 q=4+((bturn>>4)&1);bturn^=16;boot_note(q,l,100);V[q^1].gate=0;}
  if(k==g->hit)boot_note(1,g->hn,127);else if(k>g->hit&&g->kick&&(k-g->hit)%g->kick==0)boot_note(1,g->hn,70);else V[1].gate=0;
  if(k>=g->len-2)for(i=0;i<NV+2;i++)V[i].gate=0;}
 {i32 c=SND[g->snd[1]].p[CUT],h=(i32)(g->step*g->hit);if((i32)boott<h)c=c*6/10+(i32)(c*4/10*(float)boott/h);BA[CUT]=(u8)c;c=(i32)boott*112/h;CP[FMI]=(u8)(c<8?8:c>112?112:c);}   /* the filter opens up to the big moment */
 boott+=m;if(boott>=bootlen)boot_end();}
static void boot_seq(i32 m){
 if(tn){boot_table(m);return;}
 static const u8 CH[4][3]={{54,57,61},{52,56,59},{59,63,66},{59,63,66}},RT_[4]={30,28,35,35};i32 st=(i32)((boott*2u)/11025u);
 while(bootstep<=st&&bootstep<64){i32 k=bootstep++,bar=k>>4,q=k&15,u=q<9?q:16-q;
  boot_note(2+(k&3),CH[bar][u%3]+12*(u/3),(k&3)?78:108);if(k>1)V[2+((k-2)&3)].gate=0;
  if(q==0||(bar>1&&(q==6||q==8||q==14)))boot_note(0,RT_[bar],q?96:120);
  if(k==32)boot_note(1,35,127);else if(bar>1&&!(q&3))boot_note(1,35,70);
  if(!q&&opt[1]){static const u8 FC[8]={69,73,68,71,66,71,75,78};choir_on(FC[bar*2],FC[bar*2+1],bar<2?80:112);}CP[FMI]=(u8)(k<32?6+k*3:112);
  if((q&3)==2)V[1].gate=0;if(q==15||(bar>1&&(q==5||q==13)))V[0].gate=0;}
 {i32 c=boott<176400u?(i32)(26+(boott>>12)):76;BA[CUT]=(u8)(c>76?76:c);}
 boott+=m;if(boott>=bootlen)boot_end();}
static void arp_step(void){i32 i,m=P[ARPM],n;u8 s[32];static const u8 GL[8]={0,4,1,5,2,4,1,7};
 arp_stop();if(!nh)return;for(i=0;i<nh;i++)s[i]=held[i];
 if(m!=4){i32 j;for(i=1;i<nh;i++)for(j=i;j&&s[j]<s[j-1];j--){u8 t=s[j];s[j]=s[j-1];s[j-1]=t;}}
 if(m==6){static const u8 G[16]={1,0,0,1,0,0,1,0,1,0,1,0,0,1,1,0};if(G[arpi&15])for(i=0;i<nh&&i<4;i++){v_on(s[i],hvel[0]);arpnote[arpn++]=s[i];}arpi++;return;}
 {i32 tot=nh*2,k;
  if(m==1||m==4)k=arpi%tot;else if(m==2)k=tot-1-arpi%tot;else if(m==3){i32 c=tot*2-2;k=arpi%c;if(k>=tot)k=c-k;}else if(m==5)k=(i32)(rnd()%(u32)(nh*3));
  else if(m==7)k=GL[arpi&7]%(nh*3);else k=(arpi&1)*nh+((arpi>>1)%nh);
  n=s[k%nh]+12*(k/nh);v_on(n,(arpi&3)?hvel[0]*3/4+8:hvel[0]);arpnote[arpn++]=n;arpi++;}}
static void sf_boot_(void);
static float dvs;static float outb[2][256];
EXPORT(sf_out) float*sf_out(i32 c){return outb[c];}
static inline i32 q16(float x){x*=20000.0f;return (i32)(x>32767?32767:x<-32768?-32768:x);}
/* The first core plays the voices into outb[0] and the drums into outb[1], 16 samples at a time; the effects follow on
 * the second core, one step behind, and turn the same two buffers into left and right. With one core they run in turn. */
static struct{float dv,pre,post,ch,dm,fb,rm,dt,step,pk,wd,ft;i32 n;}fx;static i32 cores2;
#define FXC (256/CB)
static float fxt[FXC],fxa[FXC],fxb[FXC],fxc[FXC];      /* for each step: the sound's own level, and how far the kick ducks it (from, to) */
static volatile i32 fxready;
#ifdef SF_CORE2
#define SYNC() plat_cpu2_sync()
#else
#define SYNC()
#endif
/* Ummph: three bands, each pulled towards the same fullness (quiet parts up, loud parts down), then pushed into a soft edge. The
 * lows also get overtones, so a small speaker has something to play. */
static float ulp,ub1,ub2,ue[3],ug[3]={1,1,1},yl1,yl2,yh,dph,wdm,uo,uo2;
static float lg2(float x){union{float f;u32 i;}u;u.f=x;return (float)u.i*1.1920929e-7f-126.94269f;}
static void fx_step(i32 c){i32 at=c*CB,s,i,m=fx.n-at<CB?fx.n-at:CB;float dv=fx.dv,pre=fx.pre,post=fx.post,ch=fx.ch,dm=fx.dm,fb=fx.fb,rm=fx.rm,dt=fx.dt,pk=fx.pk,tg=fxt[c],du=fxa[c],ddu=(fxb[c]-du)/m;
  float*o0=outb[0]+at,*o1=outb[1]+at,*oy=sdb+at,ft=fx.ft,wd=fx.wd,yc=fxc[c],ea[3]={0,0,0},dg[3]={0,0,0};i32 wi=wd>0.004f||wdm>0.004f;
  if(ft>0.004f){static const float TH[3]={0.115f,0.105f,0.042f};for(i=0;i<3;i++){float e=ue[i],t=1;if(e>0.0009f){float d=lg2(TH[i]/e);t=exp2_(d>0?d*0.46f:d*0.55f);t=t>3.2f?3.2f:t;if(e<0.006f)t=1+(t-1)*(e-0.0009f)*196.0f;}t=1+(t-1)*ft;dg[i]=((ug[i]+(t-ug[i])*0.10f)-ug[i])/m;}}
  if(absf(ulp)<1e-9f)ulp=0;if(absf(ub1)<1e-9f)ub1=0;if(absf(ub2)<1e-9f)ub2=0;if(absf(yl1)+absf(yl2)<1e-9f)yl1=yl2=0;if(absf(yh)<1e-9f)yh=0;if(absf(uo)+absf(uo2)<1e-9f)uo=uo2=0;
  if(absf(dlpL)<1e-9f)dlpL=0;if(absf(dlpR)<1e-9f)dlpR=0;if(absf(dcy)<1e-9f)dcy=0;for(i=0;i<8;i++)if(absf(rlp[i])<1e-9f)rlp[i]=0;
  {float c1=cph+0.55f/SR*m,sa=sin1(cph),sb=sin1(cph+0.31f),da=(sin1(c1)-sa)/m,db=(sin1(c1+0.31f)-sb)/m;if(dsm<0)dsm=0;
  float dy=0.31f/SR*m,sya=sin1(dph),syb=sin1(dph*2+0.4f),dya=(sin1(dph+dy)-sya)/m,dyb=(sin1((dph+dy)*2+0.4f)-syb)/m;dph+=dy;if(dph>=1)dph-=1;
  for(s=0;s<m;s++){float x=o0[s]*0.62f,l,r,wl,wr;
   {float lk=0;if(ft>0.004f){ulp+=(x-ulp)*0.021f;lk=ulp*ft*0.40f;x-=lk;}          /* the bottom stays out of the drive */
   if(dv>0.01f){float d=sat(x*pre+0.12f*dv);x=x*(1-dv)*0.8f+d*post*(0.25f+0.75f*dv);}
   if(ft>0.004f){float a,b,h;x+=lk*(1-0.2f*dv);ub1+=(x-ub1)*0.026f;a=ub1;h=x-a;ub2+=(h-ub2)*0.27f;b=ub2;h-=b;ea[0]+=absf(a);ea[1]+=absf(b);ea[2]+=absf(h);
    for(i=0;i<3;i++)ug[i]+=dg[i];a*=ug[0];{float o=sat(a*(11.0f+5.0f*dv)+0.45f);uo+=(o-uo)*0.034f;uo2+=(o-uo-uo2)*0.30f;x=a+b*ug[1]+h*ug[2]+ft*(0.10f+0.26f*dv)*uo2;}x=x*(1-ft*0.45f)+ft*0.45f*sat(x*1.9f)*0.72f;}}
   dcy=x-dcx+0.9985f*dcy;dcx=x;x=dcy;
   /* chorus */
   cb[cw&2047]=x;cph+=0.55f/SR;if(cph>=1)cph-=1;
   {float a=420+230*sa,b=520+260*sb;sa+=da;sb+=db;i32 ia=(i32)a,ib=(i32)b;float fa=a-ia,fc=b-ib;
    float ca=cb[(cw-ia)&2047]*(1-fa)+cb[(cw-ia-1)&2047]*fa,cc=cb[(cw-ib)&2047]*(1-fc)+cb[(cw-ib-1)&2047]*fc;l=x+ch*0.75f*ca;r=x+ch*0.75f*cc;}
   if(wi){float y=oy[s],q,a,b;i32 ia,ib;wdm+=(wd-wdm)*0.001f;yl1+=(y-yl1)*yc;yl2+=(yl1-yl2)*yc;y=yl2;if(dv>0.01f)y*=0.62f*(1+dv*1.1f);if(ft>0.004f)y*=0.5f*(ug[1]+ug[2]);
    a=205+70*sya;b=372+88*syb;sya+=dya;syb+=dyb;ia=(i32)a;ib=(i32)b;a-=ia;b-=ib;q=cb[(cw-ia)&2047]*(1-a)+cb[(cw-ia-1)&2047]*a-cb[(cw-ib)&2047]*(1-b)-cb[(cw-ib-1)&2047]*b;   /* two short, drifting echoes, one a side */
    y+=q*0.40f*wdm;yh+=(y-yh)*0.030f;y-=yh;l+=y;r-=y;}cw++;
   l*=1-ch*0.28f;r*=1-ch*0.28f;
   /* ping-pong echo */
   dsm+=(dt-dsm)*0.0004f;{i32 id=(i32)dsm;float f=dsm-id;float a=(dl[0][(dw-id)&(DL-1)]*(1-f)+dl[0][(dw-id-1)&(DL-1)]*f)/20000.0f,b=(dl[1][(dw-id)&(DL-1)]*(1-f)+dl[1][(dw-id-1)&(DL-1)]*f)/20000.0f;
    dlpL+=(a-dlpL)*0.38f;dlpR+=(b-dlpR)*0.38f;dl[0][dw&(DL-1)]=(i16)q16(sat((l+r)*0.5f*dm+dlpR*fb));dl[1][dw&(DL-1)]=(i16)q16(dlpL*(fb>0.05f?1.0f:0.6f)*0.92f);dw++;wl=l+a*0.9f;wr=r+b*0.9f;}
   /* the hull: an eight-line reverb */
   if(rm>0.01f){float y[8],sum=0,in=(wl+wr)*0.16f*rm;for(i=0;i<8;i++){float t=rv[i][(rw-RT[i])&(RL-1)]/20000.0f;rlp[i]+=(t-rlp[i])*0.42f;y[i]=rlp[i];sum+=y[i];}
    sum*=0.25f;{float g=0.80f+0.165f*rm;for(i=0;i<8;i++)rv[i][rw&(RL-1)]=(i16)q16((y[i]-sum)*g+(i&1?-in:in));}
    wl+=(y[0]+y[2]-y[4]+y[6])*1.5f*rm;wr+=(y[1]-y[3]+y[5]+y[7])*1.5f*rm;}
   rw++;
   volsm+=((vol/127.0f)*(vol/127.0f)*2.0f*tg-volsm)*0.002f;
   {float d=o1[s];l=sat(wl*volsm*du+d);r=sat(wr*volsm*du+d);du+=ddu;}o0[s]=l;o1[s]=r;{float a=absf(l);if(a>pk)pk=a;}
   if(++scdiv>=5){scdiv=0;if(scn<SCN)scope[scn++]=(i16)(l*30000);else if(l>=0&&trem<0)scn=0;trem=l;}
  }}
  if(ft>0.004f)for(i=0;i<3;i++){float e=ea[i]/m;ue[i]+=(e-ue[i])*(e>ue[i]?0.22f:0.012f);}else for(i=0;i<3;i++)ug[i]=1;
  fx.pk=pk;}
static void fx_job(u32 a){i32 c,nc=(fx.n+CB-1)/CB;(void)a;for(c=0;c<nc;c++){for(;;){i32 r;SYNC();r=fxready;if(r>c&&r<=nc)break;}SYNC();fx_step(c);}}
static void my_voices(float*mb,i32 m,i32 a,i32 b){i32 w=opt[6];if(ln>0.004f&&w){if(w&1){lnf=ln*2.6f;lng=1+0.35f*ln;}if(w&2)lnv=ln*ln*0.02f*sin1(lnph);}voices(mb,m,P,a,b);lnf=lnv=0;lng=1;}
EXPORT(sf_render) void sf_render(i32 n){LCHK
 if(!opt[0]||bootplay||bootarm||nh||play||rec)idle=0;else if((idle+=n)>(u32)opt[2]*60u*44100u){sf_boot_();attract=1;bootarm=0;bootplay=1;idle=0;}
 i32 at=0,s,i,two=0;float dv=P[DRV]/127.0f,pre=1.0f+dv*dv*22.0f,post=1.0f/(1.0f+dv*2.1f)*(1.0f+dv*0.25f),ch=P[CHO]/127.0f,dm=P[DMIX]/127.0f,fb=P[DFB]/127.0f*0.82f,rm=P[REV]/127.0f;
 static const float DV[5]={0.25f,0.3333f,0.5f,0.75f,1.0f};
 float dt=clampf(SR*60.0f/P[TEMPO]*DV[P[DTIM]>4?4:P[DTIM]],200,DL-4),step=P[TEMPO]*4.0f/(60.0f*SR);
 fx.dv=dv;fx.pre=pre;fx.post=post;fx.ch=ch;fx.dm=dm;fx.fb=fb;fx.rm=rm;fx.dt=dt;fx.wd=P[WID]/127.0f;fx.ft=P[FAT]/127.0f;fx.n=n;fx.pk=0;fxready=0;
#ifdef SF_CORE2
 SYNC();cores2=two=plat_cpu2_on()&&plat_cpu2_run(fx_job,0);
#endif
 while(at<n){i32 m=n-at<CB?n-at:CB;
  if(play==2){lphase+=step*m*LOOPS[lsong].mul;lbg=TRIM[LOOPS[lsong].bass]*(lsong==6?0.0052f:0.0075f)/(trimg>0.1f?trimg:0.1f);cgain=CHL*(lsong==4?FXL:lsong==5?0.45f:lsong==6?0.55f:1)/(trimg>0.1f?trimg:0.1f);if(lphase>=1){if(learn&&lstep==ltgt){lphase=1;if(lwt<22050&&(lwt+=m)>=22050)V[NV-1].gate=V[NV].gate=V[NV+1].gate=0;}   /* it waits for you; the bass lets go after a while */
   else{lphase-=1;lwt=0;song_step();}}}
  if(rec==1||(play==1&&looplen)){i32 k;lfr+=m*P[TEMPO]*(TPQ/(60.0f*SR));k=(i32)lfr;lfr-=k;
   for(i=1;i<NV+2;i++)if(vown[i]&&V[i].gate&&(vleft[i]-=k)<=0)V[i].gate=0;
   if(rec==1){if(!ltick||(ltick+k)/TPQ!=ltick/TPQ){dre=((ltick+k)/TPQ)%4?0.16f:0.32f;drp=0;kedge=1;dgain=1.7f;}      /* a quiet click to play the first take to */
    ltick+=k;if(!ltick)ltick=1;if(ltick-rstart>TPQ*4*40)rec_btn();}
   else{ltick+=k;if(ltick>=looplen){while(loopi<nlev)lev_fire();ltick-=looplen;loopi=0;}while(loopi<nlev&&(i32)lev[loopi].t<=ltick)lev_fire();}}
  if(arpon&&nh){arpt+=step*m;if(arpt>=1){arpt-=1;arp_step();arpgate=1;}else if(arpgate&&arpt>0.55f){arp_stop();arpgate=0;}}
  lfo+=0.05f*exp2_(P[LRATE]/127.0f*8.6f)*m/SR;if(lfo>=1)lfo-=1;
  ln+=(lnt-ln)*0.012f;lnph+=5.6f*m/SR;if(lnph>=1)lnph-=1;
  float*mb=outb[0]+at;
  sdp=sdb+at;sdc=sdw=0;for(s=0;s<m;s++)mb[s]=sdp[s]=0;if(bootplay){boot_seq(m);}if(bootplay){vgain=bmix[0];voices(mb,m,BB,0,1);vgain=1;voices(mb,m,BI,1,2);vgain=bmix[1];voices(mb,m,BA,2,tn?4:NV);if(tn){vgain=bmix[2];voices(mb,m,BL,4,NV);}vgain=cgain;voices(mb,m,CP,NV,NV+2);vgain=1;}else if(play==2){my_voices(mb,m,0,NV-1);vgain=lbg;voices(mb,m,LBP,NV-1,NV);if(LOOPS[lsong].c){vgain=cgain;voices(mb,m,CP,NV,NV+2);}vgain=1;}
  else if(play==1){float lk=lfo,tg=0.01f/(trimg>0.1f?trimg:0.1f);for(i=0;i<NV+2;i=s){i32 o=vown[i];for(s=i+1;s<NV+2&&vown[s]==o;s++);
   if(o){o--;vgain=LY[o].g*LY[o].vol*tg;lfo=LY[o].lf;voices(mb,m,LY[o].p,i,s);lfo=lk;}else my_voices(mb,m,i,s);vgain=1;}
   for(i=0;i<4;i++)if(LY[i].on){LY[i].lf+=0.05f*exp2_(LY[i].p[LRATE]/127.0f*8.6f)*m/SR;if(LY[i].lf>=1)LY[i].lf-=1;}}
  else my_voices(mb,m,0,NV);clockn+=m;
  {float du=1,q=(vol/127.0f)*(vol/127.0f)*2.0f,*o1=outb[1]+at;fxa[at/CB]=1;for(s=0;s<m;s++){float d=0;du=1;{d=drums();du=1-0.5f*(dke>1?1:dke)*(dgain>1.1f?1.1f:dgain);}if(!s)fxa[at/CB]=du;dvs+=(q-dvs)*0.002f;o1[s]=d*dvs*0.52f;}fxb[at/CB]=du;}
  {float h=sdw>0?28.0f*exp2_(sdc/sdw)/SR:0.01f;fxc[at/CB]=clampf(h*7.5f/(1+h*7.0f),0.01f,0.9f);}fxt[at/CB]=trimg;if(two){SYNC();fxready=at/CB+1;SYNC();}else fx_step(at/CB);
  at+=m;}
#ifdef SF_CORE2
 if(two&&plat_cpu2_wait()!=0){for(i=0;i<n;i++)outb[0][i]=outb[1][i]=0;fx.pk=0;}   /* the second core gave up: this block is quiet, the next is played by one */
#endif
 {float pk=fx.pk;level+=((pk>level?pk:0)-level)*(pk>level?0.7f:0.05f);}}

/* ---------------------------------------------------------------- screen */
#define W 240
#ifndef NBUF
#define NBUF 1
#endif
static u16 fbs[NBUF][W*W] SF_POOL __attribute__((aligned(4)));static u16*fb=fbs[0];EXPORT(sf_fb) u16*sf_fb(void){return fb;}
void sf_flip(void){fb=fbs[NBUF>1&&fb==fbs[0]?1:0];}
#define RGB(r,g,b) ((u16)((((r)>>3)<<11)|(((g)>>2)<<5)|((b)>>3)))
#define PINK RGB(235,3,148)
#define ORNG RGB(255,106,19)
#define SLIME RGB(201,245,49)
#define CYAN RGB(8,155,249)
#define SILV RGB(166,159,165)
#define VANI RGB(216,163,79)
#define VOIDB RGB(17,10,20)
#define PURP RGB(96,26,151)
#define WHITE RGB(240,232,222)
#define CX 0x07E0F81Fu
static inline u32 cx(u16 a){return (a|(u32)a<<16)&CX;}
static inline u16 cq(u32 r){r&=CX;return (u16)(r|r>>16);}
static inline u16 mixc(u16 a,u16 b,i32 t){u32 k=t<=0?0:t>=256?32:(u32)(t+4)>>3;return cq((cx(a)*(32-k)+cx(b)*k)>>5);}
static inline u32 scx(u32 b,i32 t){u32 k=t<=0?0:t>=256?32:(u32)(t+4)>>3;return (b*k>>5)&CX;}
static inline u16 sadd(u16 a,u32 y){u32 r=cx(a)+y,o=r&0x08010020u;if(o)r|=o-((o&((1u<<16)|(1u<<5)))>>5)-((o&0x08000000u)>>6);return cq(r);}
static inline u16 addc(u16 a,u16 b,i32 t){return sadd(a,scx(cx(b),t));}
static inline void glow(i32 x,i32 y,u16 c,i32 t){if((u32)x<W&&(u32)y<W)fb[y*W+x]=addc(fb[y*W+x],c,t);}
static inline void pset(i32 x,i32 y,u16 c){if((u32)x<W&&(u32)y<W)fb[y*W+x]=c;}
static void rect(i32 x,i32 y,i32 w,i32 h,u16 c){i32 i,j;if(x<0){w+=x;x=0;}if(y<0){h+=y;y=0;}if(x+w>W)w=W-x;if(y+h>W)h=W-y;if(w<=0)return;for(j=0;j<h;j++){u16*p=fb+(y+j)*W+x;for(i=0;i<w;i++)p[i]=c;}}
static void shade(i32 x,i32 y,i32 w,i32 h,u16 c,i32 t){i32 i,j;u32 k=(u32)(t+4)>>3,b=cx(c)*k;if(x<0){w+=x;x=0;}if(y<0){h+=y;y=0;}if(x+w>W)w=W-x;if(y+h>W)h=W-y;k=32-k;for(j=0;j<h;j++){u16*p=fb+(y+j)*W+x;for(i=0;i<w;i++)p[i]=cq((cx(p[i])*k+b)>>5);}}
static i32 isq(i32 v){i32 r=0,b=1<<16;while(b>v)b>>=2;while(b){if(v>=r+b){v-=r+b;r=(r>>1)+b;}else r>>=1;b>>=2;}return r;}
static void line(float x0,float y0,float x1,float y1,u16 c,i32 t){float dx=x1-x0,dy=y1-y0,m=absf(dx)>absf(dy)?absf(dx):absf(dy);i32 n=(i32)m+1,i,X,Y,DX,DY,st;u32 C=cx(c);if(n>600||absf(x0)>2000||absf(y0)>2000)return;if(t>256)t=256;
 X=(i32)(x0*65536.0f);Y=(i32)(y0*65536.0f);DX=(i32)(dx*65536.0f/n);DY=(i32)(dy*65536.0f/n);st=!(absf(dx)>absf(dy));
 for(i=0;i<=n;i++,X+=DX,Y+=DY){i32 x=X>>16,y=Y>>16,f=((st?X:Y)&0xffff)>>8,x2=x+st,y2=y+!st;
  if((u32)x<W&&(u32)y<W){u16*p=&fb[y*W+x];*p=sadd(*p,scx(C,t*(256-f)>>8));}if((u32)x2<W&&(u32)y2<W){u16*p=&fb[y2*W+x2];*p=sadd(*p,scx(C,t*f>>8));}}}
static void blob(i32 cx_,i32 cy,i32 r,u16 c,i32 t){i32 x,y,w=r,rr=r*r,sh=0,i;u32 C=cx(c),L[65];if(r<=0||t<=0)return;
 while((rr>>sh)>64)sh++;{i32 n=rr>>sh;for(i=0;i<=n;i++){i32 a=256-256*(i<<sh)/rr;L[i]=a<=0?0:scx(C,(a*a>>8)*t>>8);}}          /* the fall-off, worked out once a glow */
 for(y=0;y<r;y++){i32 yy=y*y,k;while(w>0&&w*w+yy>=rr)w--;for(k=0;k<(y?2:1);k++){i32 Y=cy+(k?-y:y),a=cx_-w,b=cx_+w;u16*p;if((u32)Y>=W)continue;if(a<0)a=0;if(b>W-1)b=W-1;x=a-cx_;p=fb+Y*W+a;
  {i32 d=x*x+yy,e=2*x+1;for(;a<=b;a++,p++){u32 v=L[d>>sh];d+=e;e+=2;if(v)*p=sadd(*p,v);}}}}}
static u32 uch(const char**s){u32 c=(u8)**s;(*s)++;if(c<128)return c<32?0:c-32;if(c==0xE2){u32 b=(u8)(*s)[0],d=(u8)(*s)[1];*s+=2;return b==0x82?95:b==0x80?96:97;}return 0;}
static i32 tw(const font_t*f,const char*s){i32 w=0;while(*s)w+=f->a[uch(&s)];return w;}
static void suns(i32 cx_,i32 cy,i32 n,const i32*rt,const u16*col){static u32 L[260];i32 R=0,i,k,y,w,rr,sh=0;for(i=0;i<n;i++)if(rt[i*2]>R)R=rt[i*2];if(R<=0)return;rr=R*R;while((rr>>sh)>256)sh++;
 for(k=0;k<=(rr>>sh);k++){u32 v=0;for(i=0;i<n;i++){i32 q=rt[i*2]*rt[i*2],a=q?256-256*(k<<sh)/q:0;if(a>0){u32 c=scx(cx(col[i]),(a*a>>8)*rt[i*2+1]>>8);v=cx(sadd(cq(v),c));}}L[k]=v;}
 w=R;for(y=0;y<R;y++){i32 yy=y*y,m;while(w>0&&w*w+yy>=rr)w--;for(m=0;m<(y?2:1);m++){i32 Y=cy+(m?-y:y),x,d=yy;u16*p;if((u32)Y>=178)continue;p=fb+Y*W+cx_;for(x=0;x<=w;d+=2*x+1,x++){u32 v=L[d>>sh];if(!v)break;if(cx_+x<W)p[x]=sadd(p[x],v);if(x&&cx_-x>=0)p[-x]=sadd(p[-x],v);}}}}
static i32 text(i32 x,i32 y,const font_t*f,const char*s,u16 c){u32 C=cx(c);while(*s){u32 g=uch(&s);i32 w=f->a[g]+2,i,j,k=0;const u8*d=f->d+f->o[g];for(j=0;j<f->h;j++){i32 Y=y+j;u16*p=fb+Y*W+x;if((u32)Y>=W){k+=w;continue;}
   for(i=0;i<w;k++,i++){i32 b=d[k>>1],a;if(!(k&1)){if(!b){if(i+1<w){k++;i++;}continue;}if(b==255&&(u32)(x+i)<W-1&&i+1<w){p[i]=p[i+1]=c;k++;i++;continue;}}a=k&1?b&15:b>>4;if(a&&(u32)(x+i)<W){if(a>13)p[i]=c;else{u32 q=(u32)a*2+1;p[i]=cq((cx(p[i])*(32-q)+C*q)>>5);}}}}x+=f->a[g];}return x;}
/* the chunky pink and cyan offset type */
static void title(i32 cx,i32 y,const char*s){i32 x=cx-tw(&F_BIG,s)/2;text(x+2,y+2,&F_BIG,s,PINK);text(x-1,y-1,&F_BIG,s,CYAN);text(x,y,&F_BIG,s,WHITE);}

/* a nebula: smooth noise, made once a bank on a coarse grid, then stretched over the window */
#define NG 32
static u8 nz[2][NG+1][NG+1];static i32 nzb=-1;
static float vn(i32 x,i32 y,u32 s){u32 h=(u32)x*374761393u+(u32)y*668265263u+s*1274126177u;h=(h^(h>>13))*1274126177u;return (float)((h^(h>>16))&1023)/1023.0f;}
static float sn(float x,float y,u32 s){i32 X=(i32)x,Y=(i32)y;float a=x-X,b=y-Y;a=a*a*(3-2*a);b=b*b*(3-2*b);float p=vn(X,Y,s),q=vn(X+1,Y,s),r=vn(X,Y+1,s),t=vn(X+1,Y+1,s);return p+(q-p)*a+(r-p)*b+(p-q-r+t)*a*b;}
static void nebula(i32 b){i32 x,y,l;for(l=0;l<2;l++)for(y=0;y<=NG;y++)for(x=0;x<=NG;x++){float u=x/6.0f+3,v=y/6.0f+3;float n=sn(u,v,(u32)(b*7+l))*0.55f+sn(u*2.1f,v*2.1f,(u32)(b*7+l+3))*0.3f+sn(u*4.3f,v*4.3f,(u32)(b+9))*0.15f;n=(n-0.46f)*(l?3.0f:2.6f);nz[l][y][x]=(u8)(clampf(n,0,1)*255);}nzb=b;}
typedef struct{u16 a,b,hot;u8 sa,sb;}mood_t;
static const mood_t MOOD[BANKS+1]={{RGB(96,26,151),RGB(34,19,140),PINK,150,150},{RGB(200,60,40),RGB(110,30,130),VANI,140,140},{RGB(110,6,10),RGB(30,4,20),RGB(255,40,20),150,120},{RGB(20,110,70),RGB(40,30,130),SLIME,120,130},{RGB(180,0,120),RGB(90,20,170),PINK,150,150},{RGB(20,60,150),RGB(60,30,120),CYAN,140,110},{RGB(70,64,84),RGB(40,34,80),SILV,120,120},{RGB(200,70,10),RGB(150,10,90),ORNG,140,130},{RGB(34,19,140),RGB(8,90,150),SLIME,140,110}};
/* stars in three depths */
#define NST 90
static i16 sx[NST],sy[NST];static u8 sz[NST];
#define NC 14
static struct{float x,y,vx,vy,l;u16 c0,c1;i16 hx[18],hy[18];u8 n;}cm[NC];static i32 cmi,seen;
static float shipx,shipy,boom;
static void ngon(float cx,float cy,float r,i32 n,float rot,i32 star,u16 c,i32 t){i32 i;float px=0,py=0;i32 m=star?n*2:n;for(i=0;i<=m;i++){float a=rot+(float)i/m,q=star&&(i&1)?r*0.42f:r;float x=cx+q*sin1(a),y=cy-q*sin1(a+0.25f);if(i)line(px,py,x,y,c,t);px=x;py=y;}}
static void disc(i32 cx,i32 cy,i32 r,u16 lit,u16 dark,i32 lx){i32 x,y;for(y=-r;y<=r;y++){i32 w=isq(r*r-y*y);for(x=-w;x<=w;x++){i32 s=(-x*lx-y*150)/r+110+((((x*3)^(y*5))&7)*4);s=s<0?0:s>256?256:s;pset(cx+x,cy+y,mixc(dark,lit,s));}}}
/* the Starflex: burnt orange and silver, from behind and above */
static void tri(float x0,float y0,float x1,float y1,float x2,float y2,u16 c){i32 y,a=(i32)(y0<y1?(y0<y2?y0:y2):(y1<y2?y1:y2)),b=(i32)(y0>y1?(y0>y2?y0:y2):(y1>y2?y1:y2))+1;float X[3]={x0,x1,x2},Y[3]={y0,y1,y2};
 for(y=a;y<=b;y++){float lo=1e9f,hi=-1e9f,yy=y+0.5f;i32 i;for(i=0;i<3;i++){i32 j=(i+1)%3;if((Y[i]<=yy&&Y[j]>yy)||(Y[j]<=yy&&Y[i]>yy)){float x=X[i]+(X[j]-X[i])*(yy-Y[i])/(Y[j]-Y[i]);if(x<lo)lo=x;if(x>hi)hi=x;}}{i32 x;for(x=(i32)(lo+0.5f);x<(i32)(hi+0.5f);x++)pset(x,y,c);}}}
static void ship(float x,float y,float s,float roll,float th){
 i32 f=(i32)(roll/0.105f+2.5f),i,j,X=(i32)x-SHW/2,Y=(i32)y-SHH/2;f=f<0?0:f>4?4:f;const u8*p=SHPX+(f*2+((fr>>2)&1))*(SHW*SHH/2);(void)s;
 for(i=0;i<2;i++){float m=i?1.0f:-1.0f;i32 ex=(i32)(x+m*8.5f),ey=(i32)(y+15+m*roll*8.4f);blob(ex,ey,(i32)(9+th*9),i&1?PINK:ORNG,200);for(j=0;j<(i32)(8+th*26);j++){i32 q=(i32)(220-j*220/(8+th*26)),w=1+(j<6);for(i32 u=-w;u<=w;u++)glow(ex+u,ey+j,j<5?WHITE:((fr+j)&2)?PINK:ORNG,q);}}
 for(j=0;j<SHH;j++){const u8*r=p+j*SHW/2;if((u32)(Y+j)>=W)continue;for(i=0;i<SHW;i+=2,r++)if(*r){if(*r>>4)pset(X+i,Y+j,SHPAL[*r>>4]);if(*r&15)pset(X+i+1,Y+j,SHPAL[*r&15]);}}
}
/* Monstro: every note is a tendril off the star, and it slaps the ship. Reboot & Recrewt: the ship lies there smoking; every
 * note is a try at the engines, and it only stays up while something is held. */
static struct{i32 on,age,side;float hx,hy,cx,cy;}ten[4];static i32 tni;static float kx,ky,kvx,kvy,lift,lvy,burn;static i32 cough,uheld,hurt;
static struct{float x,y,vx,vy,r,l;}puf[16];static i32 pufi;
static struct{float x,y,vx,vy;i32 l;u16 c;}spk[24];static i32 spki;
static i32 notes_on(void){i32 i,n=0;if(uionly)return uheld;for(i=0;i<NV;i++)n+=V[i].gate!=0;return n;}
static void puff(float x,float y,float r){i32 k=pufi++&15;puf[k].x=x;puf[k].y=y;puf[k].vx=rndf()*0.35f+0.25f;puf[k].vy=-0.7f-absf(rndf())*0.5f;puf[k].r=r;puf[k].l=1;}
static void sparks(float x,float y,i32 n,float vx,float vy){while(n--){i32 k=spki++%24;spk[k].x=x;spk[k].y=y;spk[k].vx=vx+rndf()*3.2f;spk[k].vy=vy+rndf()*2.6f;spk[k].l=8+(i32)(rnd()&7);spk[k].c=k&1?VANI:k&2?ORNG:PINK;}}
static void draw_puffs(void){i32 i,x,y;for(i=0;i<16;i++)if(puf[i].l>0){i32 r=(i32)puf[i].r,a=(i32)(235*puf[i].l),X=(i32)puf[i].x,Y=(i32)puf[i].y;u16 c=i%5==0?RGB(84,110,98):i&1?RGB(150,140,160):RGB(104,94,116);
  for(y=-r;y<=r;y++)for(x=-r;x<=r;x++){i32 d=x*x+y*y;if(d<r*r&&(u32)(X+x)<W&&(u32)(Y+y)<178)fb[(Y+y)*W+X+x]=mixc(fb[(Y+y)*W+X+x],c,a-a*d/(r*r+r));}
  puf[i].x+=puf[i].vx;puf[i].y+=puf[i].vy;puf[i].r+=0.24f;puf[i].l-=0.017f;}}
static void draw_sparks(void){i32 i;for(i=0;i<24;i++)if(spk[i].l>0){spk[i].l--;line(spk[i].x,spk[i].y,spk[i].x-spk[i].vx*1.6f,spk[i].y-spk[i].vy*1.6f,spk[i].c,256);spk[i].x+=spk[i].vx;spk[i].y+=spk[i].vy;spk[i].vy+=0.28f;}}
static void dot(i32 X,i32 Y,i32 r,u16 c){i32 x,y,w=r;for(y=0;y<=r;y++){while(w>0&&w*w+y*y>r*r+1)w--;for(x=0;x<(y?2:1);x++){i32 Q=Y+(x?-y:y),a=X-w,b=X+w;u16*p;if((u32)Q>=178)continue;if(a<0)a=0;if(b>W-1)b=W-1;p=fb+Q*W;for(;a<=b;a++)p[a]=c;}}}
static void tendrils(void){i32 i,q,k;for(i=0;i<4;i++)if(ten[i].on){i32 a=ten[i].age++;float r=a==0?0.6f:a==1?0.88f:a<6?1.0f:1.0f-(a-5)/13.0f,sw=a<6?0:(a-5)*2.2f;if(r<=0.05f){ten[i].on=0;continue;}
  float x0=120+ten[i].side*26.0f,y0=78,x1=ten[i].cx+ten[i].side*sw,y1=ten[i].cy-sw*2,x2=ten[i].hx+kx,y2=ten[i].hy+ky-sw*1.6f;
  for(k=0;k<3;k++)for(q=0;q<=34;q++){float t=q/34.0f*r,u=1-t,X=u*u*x0+2*u*t*x1+t*t*x2,Y=u*u*y0+2*u*t*y1+t*t*y2+3*sin1(q*0.05f-a*0.09f)*t;i32 w=(i32)(7.5f-q*0.16f);
   if(k==0)dot((i32)X,(i32)Y,w+1,RGB(214,26,20));else if(k==1)dot((i32)X,(i32)Y,w,RGB(14,5,14));else if(q%4==2)dot((i32)(X+(w>3?1:0)),(i32)(Y+w*0.4f),w>4?1:0,RGB(150,14,30));}
  if(a==2){kvx-=ten[i].side*8.0f;kvy+=3.6f;hurt=5;sparks(ten[i].hx,ten[i].hy,7,-ten[i].side*1.5f,-1.2f);}
  if(a>=2&&a<6){blob((i32)x2,(i32)y2,18-a*2,WHITE,300-a*40);blob((i32)x2,(i32)y2,24-a*2,PINK,180);}}}
static void ship_monstro(float t,float en){float rx=120+9*sin1(t*0.06f),ry=124+3*sin1(t*0.11f);kvx-=kx*0.16f;kvy-=ky*0.16f;kvx*=0.8f;kvy*=0.8f;kx=clampf(kx+kvx,-30,30);ky=clampf(ky+kvy,-12,16);shipx=rx+kx;shipy=ry+ky;
 ship(shipx+(hurt&1?2:0),shipy,1,0.05f*sin1(t*0.06f)-kx*0.016f,hurt?0.05f*(fr&3):0.3f+en*0.3f);if(hurt)hurt--;tendrils();draw_sparks();}
static void ship_reboot(float t){i32 h=notes_on(),q;float want=h?28.0f+6*(h>4?4:h):0;
 if(h)burn+=(1-burn)*0.12f;else burn*=0.72f;
 if(h){lvy+=(want-lift)*0.035f;lvy*=0.86f;}else lvy-=0.62f;
 lift+=lvy;if(lift<=0){if(lvy<-2.2f){for(q=0;q<4;q++)puff(shipx-30+q*20,162,5);sparks(shipx,160,5,0,-1.5f);hurt=4;}lift=0;lvy=lvy<-2.2f?-lvy*0.28f:0;}
 shipx=120+(lift>1?2.5f*sin1(t*0.9f)+5*sin1(t*0.13f)*(lift/50):0)+(cough&1?2:0);shipy=134-lift+(hurt?(hurt&1?2:-1):0);if(hurt)hurt--;if(cough)cough--;
 {float th=burn<0.04f?-1.0f:cough&&(rnd()&3)<2?-0.6f:-0.5f+burn*1.3f+0.12f*rndf();
  if(burn>0.04f)blob((i32)shipx,160,34,ORNG,(i32)(burn*150*(1-lift/80)));
  ship(shipx,shipy,1,lift<1?0.11f:0.07f*sin1(t*0.35f),th);
  if(th>-0.5f){blob((i32)shipx-9,(i32)shipy+17,(i32)(9+burn*9),ORNG,(i32)(burn*230));blob((i32)shipx+9,(i32)shipy+17,(i32)(9+burn*9),PINK,(i32)(burn*230));}}
 if(fr%(h?7:4)==0)puff(shipx+(fr&8?-20:15)+rndf()*4,shipy-8,5+absf(rndf())*3);draw_puffs();draw_sparks();}
static float rolla,rollv;static i32 rolldir=1,rolling;
static i32 shipdim;
static void ship_spin(float x,float y,float a,float th){     /* the level ship, turned to any angle */
 float c=sin1(a+0.25f),s=sin1(a);i32 i,j,X=(i32)x,Y=(i32)y;const u8*p=SHPX+(2*2+((fr>>2)&1))*(SHW*SHH/2);
 for(i=0;i<2;i++){float m=i?8.5f:-8.5f,ex=x+m*c-15*s,ey=y+m*s+15*c;i32 n=(i32)(8+th*26);blob((i32)ex,(i32)ey,(i32)(9+th*9),i?PINK:ORNG,200);
  for(j=0;j<n;j++){i32 q=220-j*220/n,w=1+(j<6),u;for(u=-w;u<=w;u++)glow((i32)(ex-j*s+u*c),(i32)(ey+j*c+u*s),j<5?WHITE:((fr+j)&2)?PINK:ORNG,q);}}
 {i32 C=(i32)(c*4096),S=(i32)(s*4096);for(j=-57;j<=57;j++){i32 U=-57*C+j*S+(SHW/2)*4096+2048,v=j*C+57*S+(SHH/2)*4096+2048;if((u32)(Y+j)>=178)continue;
  for(i=-57;i<=57;i++,U+=C,v-=S){i32 k,q;if((u32)U>=(u32)SHW*4096||(u32)v>=(u32)SHH*4096)continue;k=(v>>12)*SHW+(U>>12);q=k&1?p[k>>1]&15:p[k>>1]>>4;if(q)pset(X+i,Y+j,shipdim?mixc(SHPAL[q],VOIDB,shipdim):SHPAL[q]);}}}}
static void ship_roll(float x,float y,float a,float th){     /* a in turns */
 float c=sin1(a+0.25f),sn=sin1(a);i32 i,j,X=(i32)x-SHW/2,Y=(i32)y-SHH/2,f;a-=(i32)a;if(a<0)a+=1;f=(i32)(a*SHR+0.5f)%SHR;const u8*p=SHPX+(10+f)*(SHW*SHH/2);
 for(i=0;i<2;i++){float m=i?1.0f:-1.0f;i32 ex=(i32)(x+m*8.4f*c),ey=(i32)(y+15+m*4.2f*sn);blob(ex,ey,(i32)(9+th*9),i?PINK:ORNG,200);for(j=0;j<(i32)(8+th*26);j++){i32 q=(i32)(220-j*220/(8+th*26)),w=1+(j<6),u;for(u=-w;u<=w;u++)glow(ex+u,ey+j,j<5?WHITE:((fr+j)&2)?PINK:ORNG,q);}}
 for(j=0;j<SHH;j++){const u8*r=p+j*SHW/2;if((u32)(Y+j)>=W)continue;for(i=0;i<SHW;i+=2,r++)if(*r){if(*r>>4)pset(X+i,Y+j,SHPAL[*r>>4]);if(*r&15)pset(X+i+1,Y+j,SHPAL[*r&15]);}}}
#define RIB 30
static struct{float x,y;u16 c;u8 a;}rib[2][RIB];static u16 ribc[2];static i32 ribon;
static void streamers(float x,float y,float a){i32 e,q,w;float c=sin1(a+0.25f),s=sin1(a);
 for(e=0;e<2;e++){float m=e?8.4f:-8.4f;for(q=RIB-1;q>0;q--){rib[e][q]=rib[e][q-1];rib[e][q].x+=(rib[e][q].x-shipx)*0.045f-0.5f;rib[e][q].y+=1.7f+q*0.08f;}   /* they stream back past us */
  rib[e][0].x=x+m*c;rib[e][0].y=y+17+m*0.5f*s;rib[e][0].c=ribc[e];rib[e][0].a=(u8)(ribon*25);
  for(q=0;q<RIB-2;q+=2){i32 k=rib[e][q].a<rib[e][q+2].a?rib[e][q].a:rib[e][q+2].a,al=k*(RIB+6-q)/RIB,hw=2+q/6;if(k<8||rib[e][q].y>184)continue;
   for(w=-hw;w<=hw;w++)line(rib[e][q].x+w,rib[e][q].y,rib[e][q+2].x+w,rib[e][q+2].y,q<3?WHITE:rib[e][q].c,w==-hw||w==hw?al/2:al);}}}
static void ship_flight(float t,float en){i32 h=notes_on();float bx=120+30*sin1(t*0.045f),by=94+5*sin1(t*0.08f),w;
 if(h&&!rolling){rolling=1;rolldir=-rolldir;}
 if(rolling){float v=h?0.030f+0.005f*(h>4?4:h):0.034f;rollv+=(v-rollv)*0.25f;rolla+=rollv;if(rolla>=1){rolla-=1;if(!h){rolling=0;rolla=rollv=0;}}}
 w=rolling?sin1(rolla*0.5f):0;if(h&&rolling)w=w<0.7f?0.7f:w;{static float ww;ww+=(w-ww)*0.2f;w=ww;}
 shipx=bx+rolldir*w*20*sin1(rolla);shipy=by-w*12*sin1(rolla+0.25f)+w*4;
 if(h)ribon=10;else if(ribon)ribon--;streamers(shipx,shipy,rolling?rolldir*rolla:0);
 if(rolling)ship_roll(shipx,shipy,rolldir*rolla,0.4f+en*0.5f);else ship(shipx,shipy,1,0.26f*sin1(t*0.045f+0.25f),0.25f+en+(warp?1:0));}
static i32 zap;static u16 zapc=PINK;static float mhit,recoil;
#define MX 188.0f
#define MY 84.0f
static void bolt(float x0,float y0,float x1,float y1,float amp,i32 n,u16 c,i32 fat){float px=x0,py=y0,dx=x1-x0,dy=y1-y0,L=(float)isq((i32)(dx*dx+dy*dy))+1,nx=-dy/L,ny=dx/L,o=0;i32 i,w;
 for(i=1;i<=n;i++){float t=(float)i/n,e=4*t*(1-t);o=o*0.45f+rndf()*amp;{float X=x0+dx*t+nx*o*e,Y=y0+dy*t+ny*o*e;for(w=-fat;w<=fat;w++){line(px,py+w,X,Y+w,w?c:WHITE,w?170:256);}line(px+1,py,X+1,Y,c,200);
  if(fat&&(rnd()&7)==0)line(X,Y,X+rndf()*16+dx*0.06f,Y+rndf()*16,c,190);px=X;py=Y;}}}
static void far_monstro(float t){i32 i,q;float X=MX+(mhit>0.1f?rndf()*3*mhit:0),Y=MY+(mhit>0.1f?rndf()*3*mhit:0);blob((i32)X,(i32)Y,34,RGB(200,16,10),190);blob((i32)X,(i32)Y,15,RGB(255,80,30),256);
 {i32 k;for(k=0;k<2;k++)for(i=0;i<9;i++){float a=i/9.0f+0.02f*sin1(t*0.07f+i*0.3f);for(q=0;q<24;q++){float r=8+q*(1.0f+mhit*0.4f),b=a+0.045f*sin1(t*0.11f+q*0.035f+i*0.23f)*q*0.12f+q*0.004f;dot((i32)(X+r*sin1(b)),(i32)(Y-r*sin1(b+0.25f)),(q<9?3:q<17?2:1)-(k?1:0),k?RGB(14,5,14):RGB(150,14,24));}}}
 if(mhit>0.05f){blob((i32)X,(i32)Y,(i32)(12+mhit*16),WHITE,(i32)(mhit*256));blob((i32)X,(i32)Y,(i32)(18+mhit*22),SLIME,(i32)(mhit*170));}mhit*=0.8f;}
static void coil(i32 x,i32 y,i32 hot){i32 i,j;                /* a tesla coil, copper turns on a silver core, with a living root around it */
 rect(x-9,y+17,19,4,RGB(20,12,22));rect(x-8,y+17,17,2,SILV);
 for(i=0;i<8;i++){i32 w=4+i*4/8;rect(x-w-1,y+1+i*2,w*2+3,2,RGB(20,12,22));rect(x-w,y+1+i*2,w*2+1,1,i&1?RGB(150,70,20):RGB(236,140,50));pset(x-w+1,y+1+i*2,VANI);}
 for(i=0;i<16;i++){i32 k=(i32)(6.5f*sin1(i*0.09f));if(sin1(i*0.09f+0.25f)>-0.2f){pset(x+k,y+1+i,SLIME);pset(x+k+1,y+1+i,RGB(90,150,20));}}
 for(j=-4;j<=3;j++){i32 w=j==-4||j==3?6:j==-3||j==2?9:11;rect(x-w,y-4+j,w*2+1,1,j<-2?WHITE:j<0?SILV:j<2?RGB(110,104,116):RGB(58,50,66));}pset(x-12,y-5,RGB(20,12,22));
 blob(x,y-5,(i32)(10+hot),hot>4?WHITE:SLIME,(i32)(90+hot*16));}
static void ship_filex(float t,float en){i32 h=notes_on(),i;float cx,cy;if(h&&zap<4)zap=4;recoil*=0.8f;
 shipx=78+10*sin1(t*0.05f)-recoil*3;shipy=130+4*sin1(t*0.09f)+recoil*3;if(zap)mhit=mhit<0.35f?0.35f:mhit;far_monstro(t);
 {float r=0.06f*sin1(t*0.05f);cx=shipx;cy=shipy-37;coil((i32)cx,(i32)cy,zap);ship(shipx,shipy,1,r,0.25f+en*0.6f);}
 cy-=5;
 if(zap){i32 n=16;float ph=t*0.9f,px=cx,py=cy,dx=MX-cx,dy=MY-cy;zap--;
  blob((i32)cx,(i32)cy,24,zapc,200);
  for(i=1;i<=n;i++){float u=(float)i/n,e=4*u*(1-u),w=(5.0f*sin1(u*1.6f-ph)+2.5f*sin1(u*3.7f+ph*1.7f))*e;float X=cx+dx*u,Y=cy+dy*u+w;i32 k;for(k=-4;k<=4;k++){i32 a=k<0?-k:k;line(px,py+k,X,Y+k,a<2?WHITE:SLIME,a<2?256:250-a*46);}px=X;py=Y;}      /* the beam, and the lightning that wraps it */
  bolt(cx,cy,MX,MY,20,13,zapc,1);bolt(cx,cy,MX,MY,26,11,PINK,0);if(h>1)bolt(cx,cy,MX,MY,32,12,CYAN,0);if(h>2)bolt(cx,cy,MX,MY,38,10,VANI,1);
  if(fr&1)bolt(cx-10,cy,cx-26+rndf()*8,cy+22+rndf()*10,8,5,zapc,0);
  sparks(MX,MY,1,1.5f,0);}
 else if((rnd()&15)<3)bolt(cx+(rnd()&1?10:-10),cy,cx+rndf()*24,cy+8+rndf()*14,6,4,SLIME,0);
 draw_sparks();}
/* First Flight's light: every note feeds the sunrise. Going Home: the engine turns over and won't catch until it has had
 * enough, or until somebody plays the home chord. Birth of a Star: notes fall in, it brightens, it goes. RmR: next time on. */
static float flare,hph,hgrow,nova;static i32 hrest,hcrank,burst,rcut,rleft,rage=99,rtally;static u32 rseed=7;
static struct{float a,r;u16 c;}mote[12];static i32 motei;
static void tear(i32 a,i32 f);
static void sunrise(float en){i32 i;float f=flare;if(notes_on()&&f<0.55f)f=flare=0.55f;
 {i32 rt[6]={(i32)(34+en*20),230,(i32)(30+f*46),(i32)(110+f*110),(i32)(12+f*24),(i32)(f*256)};const u16 cl[3]={VANI,ORNG,WHITE};suns(120,126,3,rt,cl);}
 for(i=0;i<11;i++){float a=(i-5)*0.047f+0.004f*sin1(fr*0.011f+i*0.3f),L=(30+(i*37%23))+f*(78+(i*53%40));line(120+16*sin1(a),126-16*sin1(a+0.25f),120+L*sin1(a),126-L*sin1(a+0.25f),i&1?VANI:ORNG,(i32)(f*150));}
 flare*=0.955f;}
static void home_note(i32 v){hcrank=6;if(!hfire){hc+=0.07f+v*0.0005f;sparks(shipx,shipy+18,4,0,1.8f);}}
static void ship_home(float t,float en){i32 h=notes_on(),i;float a,th;
 if(!hfire&&h)hc+=0.0035f;
 if(!hfire&&hc>=1){hfire=1;hrest=0;warp=70;say("PUNCH IT?","FULL POWNER");}
 if(hfire){hc=1;if(h)hrest=0;else if(++hrest>80){hfire=0;hc=0.5f;}if(h&&warp<3)warp=3;hgrow+=(1-hgrow)*0.02f;}else{hc-=h?0:0.0035f;if(hc<0)hc=0;hgrow*=0.97f;}
 hph+=hfire?7.0f:hc*1.2f;
 if(hfire){shipdim=0;shipx=120+rndf()*1.2f+10*sin1(t*0.09f);shipy=108+rndf()*1.0f;for(i=0;i<2;i++)blob((i32)shipx+(i?9:-9),(i32)shipy+18,24,i?PINK:ORNG,200);ship(shipx,shipy,1,0.18f*sin1(t*0.09f+0.25f),1.3f+0.2f*rndf());}
 else{a=0.06f*sin1(t*0.035f)+0.02f*sin1(t*0.083f);if(a<0)a+=1;                           /* adrift */
  shipx=124+16*sin1(t*0.027f)+(hcrank&1?2:0);shipy=108+9*sin1(t*0.041f);
  shipdim=(i32)(150*(1-hc))-(hcrank?70:0);if(shipdim<0)shipdim=0;th=hcrank&&(rnd()&3)?-0.45f+hc*0.7f:-1.0f;
  ship_spin(shipx,shipy,a,th);if(hcrank)for(i=0;i<2;i++)blob((i32)shipx+(i?9:-9),(i32)shipy+18,(i32)(8+hc*10),i?PINK:ORNG,(i32)(120+hc*130));shipdim=0;}
 if(hcrank)hcrank--;
 {i32 g=(i32)(hc*220*(0.8f+0.2f*sin1(t*0.7f)));blob((i32)shipx,(i32)shipy-17,(i32)(5+hc*9),SLIME,g);if(hc>0.45f){blob((i32)shipx-20,(i32)shipy-4,5,SLIME,g/2);blob((i32)shipx+20,(i32)shipy-4,5,SLIME,g/2);}}   /* somebody small, helping */
 if(!hfire&&(fr&15)==0&&hc<0.4f)puff(shipx+6,shipy+14,3);draw_puffs();draw_sparks();(void)en;}
static void birth_note(i32 n,i32 v){i32 k=motei++%12;static const u16 BC[4]={VANI,SILV,PINK,CYAN};mote[k].a=(n%24)/24.0f+rndf()*0.02f;mote[k].r=132;mote[k].c=BC[n&3];if(!burst)nova+=0.010f+v*v*0.0000032f;}
static void star_birth(float t,float en){i32 i,h=notes_on();float q=nova,sh=q>0.6f?(q-0.6f)*7:0,cx=120+rndf()*sh,cy=92+rndf()*sh,in=1;
 if(burst){burst--;if(burst>84){for(i=0;i<W*178;i++)fb[i]=mixc(fb[i],WHITE,256-(burst<96?(96-burst)*10:0));return;}
  {float k=(84-burst)/84.0f,R=20+k*190;i32 al=(i32)(256*(1-k));if(k<0.8f){ngon(120,92,R,30,0,0,WHITE,al);ngon(120,92,R*0.93f,30,0,0,VANI,al);ngon(120,92,R*0.7f,24,0,0,PINK,al*2/3);}blob(120,92,(i32)(70*(1-k)+8),WHITE,al);in=clampf(k*1.5f-0.4f,0,1);}
  if(in<=0)return;}
 else{if(h)nova+=0.0009f*(h>4?4:h);else nova-=0.0022f;if(nova<0)nova=0;if(nova>=1){nova=0;burst=100;return;}}
 blob((i32)cx,(i32)cy,(i32)(30+q*62+en*8),q<0.5f?RGB(200,60,40):VANI,(i32)(60+q*196));if(q>0.12f)blob((i32)cx,(i32)cy,(i32)(10+q*56),WHITE,(i32)(q*256));
 if(q>0.15f)for(i=0;i<14;i++){float a=i/14.0f+t*0.006f*(i&1?1:-1),L=26+q*(70+(i*41%50))+rndf()*q*8;line(cx+18*sin1(a),cy-18*sin1(a+0.25f),cx+L*sin1(a),cy-L*sin1(a+0.25f),i%3?VANI:WHITE,(i32)(q*200));}
 for(i=0;i<6;i++){u16 g=i==0?WHITE:mixc(RGB(190,186,204),q>0.5f?WHITE:VANI,(i32)(q*256));ngon(cx,cy,((float)(12+i*12)+en*(3+i)+q*(4+i*2))*(2-in),5,sin1(t*0.02f+i*0.09f)*0.012f,1,g,(i32)((230-i*26)*in));}
 for(i=0;i<12;i++)if(mote[i].r>8){float r=mote[i].r,a=mote[i].a+(132-r)*0.0012f,b=mote[i].a+(132-r*1.22f)*0.0012f;line(120+r*sin1(a),92-r*sin1(a+0.25f),120+r*1.22f*sin1(b),92-r*1.22f*sin1(b+0.25f),mote[i].c,240);blob((i32)(120+r*sin1(a)),(i32)(92-r*sin1(a+0.25f)),6,mote[i].c,256);mote[i].r*=0.87f;}}
static void rmr_note(i32 n){if(rage<10){rleft=rleft<26?26:rleft;return;}{i32 k;rseed=rseed*1664525u+1013904223u+(u32)n;k=(i32)((rseed>>13)%7);if(k==rcut)k=(k+1+(n&1))%7;rcut=k;rage=0;rleft=40;rtally++;}}   /* a cut every third of a second at the most */
static void next_time(float t,float en){i32 i,x,y;u16 bg=RGB(12,8,16);rage++;if(rleft>0)rleft--;if(notes_on()&&rleft<14)rleft=14;
 if(rleft<=0){shipx=120+34*sin1(t*0.045f);shipy=106+6*sin1(t*0.08f)-en*8;ship(shipx,shipy,1,0.26f*sin1(t*0.045f+0.25f),0.25f+en+(warp?1:0));return;}
 switch(rcut){
 case 0:rect(0,0,W,178,bg);for(i=0;i<2;i++){i32 X=i?170:70;float k=clampf(rage/12.0f,0,1);blob(X,100,78,i?PINK:ORNG,(i32)(200*k));disc(X,100,44,SILV,RGB(50,44,58),110);disc(X,100,35,PINK,RGB(120,0,70),80);disc(X,100,27,mixc(RGB(40,20,40),RGB(255,200,120),(i32)(k*256)),mixc(bg,ORNG,(i32)(k*256)),60);blob(X,100,(i32)(20+k*20+en*10),WHITE,(i32)(k*230));}break;                 /* an engine catches */
 case 1:rect(0,0,W,178,RGB(8,10,12));{i32 o=rage<5?rage*2:(rage%46<3?2:11);blob(120,104,62,RGB(40,90,20),150);for(i=0;i<2;i++){i32 X=i?144:96;for(y=-o;y<=o;y++){i32 w=isq(121-y*y*121/(o*o+1));rect(X-w,100+y,w*2+1,1,SLIME);}if(o>5){dot(X+(i32)(3*sin1(t*0.12f)),100,4,RGB(10,20,8));dot(X+3,96,1,WHITE);}blob(X,100,24,SLIME,90);}for(i=-4;i<=4;i++)line(120+i*3,66,120+i*9,46-(i<0?-i:i)*-2,i&1?PINK:SLIME,200);}break;   /* two eyes */
 case 2:rect(0,0,W,178,RGB(14,4,18));for(i=0;i<7;i++)ngon(96+2*sin1(t*0.3f+i*0.2f),104,(float)(22+i*24)+en*10,6,0.02f+t*0.0016f+i*0.004f,0,mixc(PINK,PURP,i*36),256-i*18);for(i=0;i<3;i++)ngon(97,104,(float)(22+i*24)+en*10+1,6,0.02f+t*0.0016f+i*0.004f,0,PINK,170);break;
 case 3:rect(0,0,W,178,RGB(6,14,8));for(y=0;y<178;y+=18)rect(0,y,W,1,RGB(16,44,18));for(x=6;x<W;x+=18)rect(x,0,1,178,RGB(16,44,18));{float px=20,py=132;for(i=1;i<=rage*2&&i<=40;i++){float X=20+i*4.6f,Y=132-i*0.4f-10*sin1(i*0.03f);line(px,py,X,Y,SLIME,256);line(px,py+1,X,Y+1,SLIME,150);px=X;py=Y;}if(rage&4)blob((i32)px,(i32)py,9,WHITE,256);}
  text(120-tw(&F_MD,"ROUTE RESUMED")/2,82,&F_MD,"ROUTE RESUMED",SLIME);if(rage&8)rect(122+tw(&F_MD,"ROUTE RESUMED")/2,84,7,12,SLIME);break;
 case 4:rect(0,0,W,178,RGB(22,3,8));for(i=0;i<40;i++)glow((i*97+13)%W,(i*61+7)%178,WHITE,120);far_monstro(t);{float k=clampf(rage/40.0f,0,1);ship(60+k*46,106-k*12,1,0.12f,1.1f);}break;                     /* an approach run */
 case 5:rect(0,0,W,178,bg);for(i=0;i<46;i++)line((float)((i*97+13)%W),(float)((i*61+7)%178),(float)((i*97+13)%W-14),(float)((i*61+7)%178+9),SILV,110);ship_spin(168-rage*1.6f,62+rage*1.2f,1-(rage%34)/34.0f,-0.5f);if(!(fr&1))puff(168-rage*1.6f,58+rage*1.2f,6);if(!(fr&3))sparks(168-rage*1.6f,64+rage*1.2f,3,1,-1);draw_puffs();draw_sparks();break;   /* a failure */
 default:rect(0,0,W,178,RGB(150,58,16));for(y=0;y<178;y++)for(x=0;x<W;x++)if(((x*7)^(y*13))%11==0)fb[y*W+x]=RGB(132,48,12);rect(0,62,W,2,RGB(70,26,8));rect(0,64,W,1,RGB(196,92,36));rect(166,0,2,178,RGB(70,26,8));for(i=0;i<9;i++){dot(8+i*28,56,2,RGB(70,26,8));dot(8+i*28,71,2,SILV);}
  line(20,170,120,120,RGB(255,255,255),70);line(24,172,110,132,RGB(255,255,255),50);{i32 c=8+rtally%14;for(i=0;i<c;i++){i32 g=i/5,X=26+g*46+(i%5)*8;if(i%5<4)rect(X+(i*3&1),86,2,24,VANI);else for(x=0;x<34;x++)rect(X-34+x,106-x/2,1,2,VANI);}}   /* a tally */
 }
 if(rage<5)tear(20-rage*4,(i32)fr);
 rect(0,140,W,17,RGB(0,0,0));text(120-tw(&F_SM,"NEXT TIME ON ST@R•FL€X")/2,141,&F_SM,"NEXT TIME ON ST@R•FL€X",VANI);}
static void scene(void){
 i32 x,y,i,b=bank;const mood_t*m=&MOOD[b];float en=clampf(level*1.6f+(opt[6]?lnt*0.7f:0),0,1);float t=fr/30.0f;
 if(nzb!=b){nebula(b);for(i=0;i<NST;i++){sx[i]=(i16)(rnd()%(W*4));sy[i]=(i16)(18+rnd()%156);sz[i]=(u8)(1+(i%3));}}
 {static u8 bg[89*120] SF_POOL;static i32 bgb=-1;static u16 pal[256];i32 oa=m->sa+(i32)(en*70),ob=m->sb;
  if(bgb!=b){static const u8 BY[16]={0,8,2,10,12,4,14,6,3,11,1,9,15,7,13,5};bgb=b;
   for(y=0;y<89;y++){i32 gy=(y*2+1)*NG/178,fy=((y*2+1)*NG%178)*256/178;const u8*A=nz[0][gy],*B=nz[0][gy+1],*C=nz[1][gy],*D=nz[1][gy+1];
    for(x=0;x<120;x++){i32 g=x*2*NG,f=g%W*256/W,q=g/W,d=BY[(y&3)*4+(x&3)]*16+8,
      a=((A[q]*(256-fy)+B[q]*fy)*(256-f)+(A[q+1]*(256-fy)+B[q+1]*fy)*f)>>16,c=((C[q]*(256-fy)+D[q]*fy)*(256-f)+(C[q+1]*(256-fy)+D[q+1]*fy)*f)>>16;
     a=((a*a>>8)*15+d)>>8;c=(c*15+d)>>8;bg[y*120+x]=(u8)((a>15?15:a)|(c>15?15:c)<<4);}}}
  for(i=0;i<16;i++){u16 k=addc(VOIDB,m->a,i*17*oa>>8);for(x=0;x<16;x++)pal[x<<4|i]=addc(k,m->b,x*17*ob>>8);}
  for(y=0;y<89;y++){const u8*p=bg+y*120;u32*q=(u32*)(void*)(fb+y*2*W),*q2=q+W/2;for(x=0;x<120;x++){u32 v=pal[p[x]];v|=v<<16;q[x]=v;q2[x]=v;}}}
 if(warp>0)warp--;
 for(i=0;i<NST;i++){i32 sp=sz[i]*(warp?14:1)+(i32)(en*3*sz[i]);sx[i]=(i16)(sx[i]-sp);if(sx[i]<0){sx[i]=(i16)(W*4-1);sy[i]=(i16)(rnd()%176);}x=sx[i]>>2;y=sy[i];{u16 c=i%9==0?m->hot:WHITE;i32 k=70+sz[i]*55;glow(x,y,c,k);if(warp){i32 q;for(q=1;q<sz[i]*8;q++)glow(x+q,y,c,k-q*8<0?0:k-q*8);}else if(i%17==0){i32 q,tk=90+(i32)(70*sin1(t*0.3f+i*0.1f));for(q=1;q<4;q++){glow(x+q,y,c,tk/q);glow(x-q,y,c,tk/q);glow(x,y+q,c,tk/q);glow(x,y-q,c,tk/q);}}}}
 /* each chapter's view. The crew never shares a frame with the star: no ship in those two */
 i32 sh=1;
 switch(b){
 case 0:disc(188,66,26,RGB(216,163,79),RGB(30,14,50),110);for(i=-46;i<=46;i++){float a=i/46.0f;i32 yy=(i32)(66-i*0.28f+7*(1-a*a));if(absf(a)>0.45f||1){glow(188+i,yy,PINK,200);glow(188+i,yy+2,VANI,110);}}break;
 case 1:sh=4;{i32 gl=(i32)(flare*30);static u8 hz[W];if(!hz[0])for(x=0;x<W;x++){i32 dx=x-120;hz[x]=(u8)((160-isq(160*160-dx*dx))/3);}{u32 gc=cx(flare>0.7f?VANI:ORNG);for(x=0;x<W;x++){i32 h=hz[x],y0=111-gl+h,st=(12+gl/3)*18/(18+gl);u16*p=&fb[y0*W+x];
   for(y=y0;y<=125+h;y++,p+=W)*p=sadd(*p,scx(gc,(y-110+gl-h)*st));}sunrise(en);
  for(x=0;x<W;x++){i32 h=hz[x];for(y=126+h;y<=128+h&&y<178;y++)fb[y*W+x]=addc(fb[y*W+x],VANI,230);}for(y=129;y<178;y++){i32 k=0;u16 c=mixc(RGB(16,8,30),RGB(70,24,60),(y-128)*3),*p=fb+y*W;while(k<120&&129+hz[120+k]<=y)k++;for(x=120-k;x<120+k;x++)p[x]=c;}}}break;
 case 2:{sh=2;blob(120,68,(i32)(62+en*16),RGB(230,20,8),230);blob(120,68,26,RGB(255,90,30),150);for(i=0;i<13;i++){float a=i/13.0f+sin1(t*0.02f+i*0.37f)*0.05f,r0=20,px=120+r0*sin1(a),py=68-r0*sin1(a+0.25f);i32 q;for(q=2;q<58;q+=2){float qq=q*0.25f,r=r0+qq*5.2f,aa=a+0.035f*sin1(t*0.05f+qq*0.09f+i*0.21f)*qq*0.32f;float X=120+r*sin1(aa),Y=68-r*sin1(aa+0.25f);i32 w=(i32)((15-qq)*0.42f)+1,u,v;(void)px;for(v=-w;v<=w;v++)for(u=-w;u<=w;u++)if(u*u+v*v<=w*w+1){i32 X1=(i32)X+u,Y1=(i32)Y+v;if((u32)X1<W&&(u32)Y1<176)fb[Y1*W+X1]=mixc(fb[Y1*W+X1],RGB(12,5,12),184);}px=X;py=Y;}}}break;
 case 3:sh=3;for(x=0;x<W;x++){i32 h=(i32)(150+7*sin1(x*0.006f+0.1f)+4*sin1(x*0.017f));for(y=h;y<178;y++)fb[y*W+x]=mixc(RGB(20,60,44),RGB(8,14,22),(y-h)*9>256?256:(y-h)*9);glow(x,h,SLIME,90);}
  for(i=0;i<11;i++){i32 X=8+i*22+(i*7%9),H=18+(i*13%26);float sw=sin1(t*0.12f+i*0.13f)*(3+en*7);i32 base=(i32)(152+7*sin1(X*0.006f+0.1f));line((float)X,(float)base,X+sw,(float)(base-H),i%3?RGB(60,160,80):PURP,220);blob((i32)(X+sw),base-H,(i32)(4+en*6+(i%3)),i%2?SLIME:PINK,230);}break;
 case 4:{sh=5;float a;line(120,150,120,0,PINK,(i32)(40+60*en));for(i=-9;i<=9;i++){a=1-absf((float)i)/10;line(120+i*0.7f,150,120+i*(1.5f+en*2.2f),0,i&1?PINK:RGB(120,40,255),(i32)(a*(40+60*en)));}for(i=0;i<4;i++)ngon(MX,MY,(float)(14+i*11)+en*8,6,t*0.02f*(i&1?1:-1),0,i&1?SLIME:CYAN,70+(i32)(en*120));}break;
 case 5:sh=6;disc(46,54,(i32)(13+hgrow*9),RGB(80,150,230),RGB(10,16,50),120);blob(46,54,24,CYAN,60);for(i=0;i<26;i++){float a=i*0.137f,r=30+(((i32)hph+i*37)%120);float X=120+r*sin1(a)*1.3f,Y=88-r*sin1(a+0.25f)*0.8f;line(X,Y,X+r*0.12f*sin1(a)*(1+hc*2),Y-r*0.09f*sin1(a+0.25f)*(1+hc*2),i%4?CYAN:WHITE,(i32)(r*1.9f*(hfire?1.0f:hc*0.45f)));}break;
 case 6:sh=7;break;
 case 7:sh=8;for(i=0;i<16;i++){i32 X=(i32)((i*53+(fr*(1+i%3))/3)%270)-15,H=8+(i*29%30);i32 Y=178-H-(i*17%16);rect(X,Y,6+i%4*5,178-Y,mixc(RGB(16,8,16),RGB(60,26,30),(i%5)*40));rect(X,Y,6+i%4*5,1,i&1?ORNG:PINK);}break;
 default:for(i=0;i<5;i++)ngon(120,88,(float)(18+i*14)+en*8,24,0,0,i&1?CYAN:SLIME,60+(i32)(en*90));}
 /* notes leave as comets */
 while(seen!=evw){if(evw-seen>8)seen=evw-8;i32 n=ev[seen&31].n,v=ev[seen&31].v;seen++;
  if(sh==2){i32 j=tni++&3;ten[j].on=1;ten[j].age=0;ten[j].side=tni&1?1:-1;ten[j].hx=120+ten[j].side*(float)(12+(n*7)%22);ten[j].hy=(float)(112+(n*5)%22);ten[j].cx=120+ten[j].side*(float)(92+(n*11)%36);ten[j].cy=(float)(34+(n*13)%70);boom=1;continue;}
  if(sh==4){static const u16 SC[5]={PINK,SLIME,ORNG,CYAN,VANI};ribc[0]=SC[n%5];ribc[1]=SC[(n+2)%5];ribon=10;boom=1;flare+=0.14f+v*0.0028f;if(flare>1.5f)flare=1.5f;continue;}
  if(sh==5){static const u16 ZC[4]={PINK,CYAN,ORNG,VANI};zap=9;zapc=ZC[n&3];mhit=1;recoil=1;sparks(MX,MY,5,1.0f,0);boom=1;continue;}
  if(sh==6){home_note(v);boom=1;continue;}if(sh==7){birth_note(n,v);boom=1;continue;}if(sh==8){rmr_note(n);boom=1;continue;}
  if(sh==3){cough=6;lvy+=1.1f;if(burn<0.5f)burn=0.5f;sparks(shipx+(n&1?9:-9),shipy+20,5,0,2.2f);puff(shipx+(n&1?10:-10),shipy+24,5);boom=1;continue;}
  i32 k=cmi++%NC;static const u16 CC[5]={PINK,SLIME,ORNG,CYAN,VANI};cm[k].x=20+(float)((n-41)%36)*5.6f+(rnd()&7);cm[k].y=172;cm[k].vx=(rndf())*1.7f+0.7f;cm[k].vy=-3.2f-v*0.017f-(rnd()&127)/160.0f;cm[k].l=1;cm[k].c0=CC[n%5];cm[k].c1=CC[(n+2)%5];cm[k].n=0;boom=1;}
 for(i=0;i<NC;i++)if(cm[i].l>0){i32 q;for(q=17;q>0;q--){cm[i].hx[q]=cm[i].hx[q-1];cm[i].hy[q]=cm[i].hy[q-1];}cm[i].hx[0]=(i16)cm[i].x;cm[i].hy[0]=(i16)cm[i].y;if(cm[i].n<18)cm[i].n++;cm[i].x+=cm[i].vx;cm[i].y+=cm[i].vy;cm[i].vy*=0.985f;cm[i].l-=0.017f;if(cm[i].y<-90)cm[i].l=0;
  for(q=0;q<cm[i].n-1;q++){u16 c=mixc(cm[i].c0,cm[i].c1,q*15);i32 a=(i32)((230-q*12)*cm[i].l);if(a>0){line(cm[i].hx[q],cm[i].hy[q],cm[i].hx[q+1],cm[i].hy[q+1],c,a);if(q<12)line(cm[i].hx[q]+1,cm[i].hy[q],cm[i].hx[q+1]+1,cm[i].hy[q+1],c,a);if(q<6)line(cm[i].hx[q]-1,cm[i].hy[q],cm[i].hx[q+1]-1,cm[i].hy[q+1],c,a>>1);}}
  blob((i32)cm[i].x,(i32)cm[i].y,11,cm[i].c0,(i32)(256*cm[i].l));blob((i32)cm[i].x,(i32)cm[i].y,4,WHITE,(i32)(256*cm[i].l));}
 boom*=0.9f;
 if(sh==2)ship_monstro(t,en);else if(sh==3)ship_reboot(t);else if(sh==4)ship_flight(t,en);else if(sh==5)ship_filex(t,en);else if(sh==6)ship_home(t,en);else if(sh==7)star_birth(t,en);else if(sh==8)next_time(t,en);else if(sh){shipx=120+34*sin1(t*0.045f)+8*sin1(t*0.13f);shipy=106+6*sin1(t*0.08f)-en*8;ship(shipx,shipy,1,0.26f*sin1(t*0.045f+0.25f),0.25f+en+(warp?1:0));}
}
static void valtext(i32 p,char*o){static const char*const M[3]={"POLY","MONO","UNISON"};static const char*const WV[7]={"SAW","PULSE","TRI","SUPER","FM","ORGAN","CHOIR"};static const char*const DTX[5]={"1/16","1/8T","1/8","1/8.","1/4"};
 if(p>=KVOL){if(!LY[p-KVOL].on)cpy(o,"-");else if(!LY[p-KVOL].vol)cpy(o,"MUTE");else num(LY[p-KVOL].vol,o);return;}if(p>=KFAT){num(KP[p-KFAT]*100/127,o);return;}if(p==OVER){cpy(o,SFVER);return;}if(p==OWAIT){num(opt[2],o);i32 z=0;while(o[z])z++;cpy(o+z,"M");return;}if(p==OKEY){cpy(o,opt[4]?SKEY[song_of()].n:"OFF");if(opt[4]==2){i32 z=0;while(o[z])z++;cpy(o+z," 5");}return;}if(p==OLRN){cpy(o,learn?"ON":"OFF");return;}if(p==OLEAN){cpy(o,LEANN[opt[6]]);return;}if(p==OSEN){num(opt[7],o);return;}if(p>NP){cpy(o,p==OMUS?TS[opt[1]]:opt[0]?"ON":"OFF");return;}if(p==NP){num(tune,o);return;}if(p==MODE)cpy(o,M[P[p]]);else if(p==WAVE)cpy(o,WV[P[p]]);else if(p==DTIM)cpy(o,DTX[P[p]]);else num(P[p]*100/127,o);}
/* The boot-up: the name in fat pixels, a letter at a time. On the song's big moment it glitches into the real logo. */
static i32 big2(i32 x,i32 y,const char*s,u16 c){while(*s){u32 g=uch(&s);const font_t*f=&F_BIG;i32 w=f->a[g]+2,i,j,k=0;const u8*d=f->d+f->o[g];for(j=0;j<f->h;j++)for(i=0;i<w;i++,k++){i32 a=k&1?d[k>>1]&15:d[k>>1]>>4;if(a>6)rect(x+i*2,y+j*2,2,2,c);}x+=f->a[g]*2;}return x;}
static void centered(i32 y,const char*t,u16 c){text(120-tw(&F_SM,t)/2,y,&F_SM,t,c);}
static void sky(i32 f){i32 i;rect(0,0,W,W,VOIDB);      /* two pixels fat, three depths, drifting; the same stars every time */
 for(i=0;i<90;i++){u32 h=(u32)(i*2654435761u);i32 z=1+i%3,x=(i32)(h>>8&1023),y=(i32)(h>>20)%119*2;u16 c=i%7==0?SLIME:i%5==0?PINK:i%3?PURP:WHITE;x=((x*8-f*z)>>3)%240;if(x<0)x+=240;x&=~1;
  rect(x,y,2,2,((f>>3)+i)%19==0?mixc(VOIDB,c,110):c);if(i%15==0&&((f>>2)+i)%24<3){rect(x-2,y,6,2,c);rect(x,y-2,2,6,c);}}}
static void pixelname(i32 lit,i32 beat){                  /* lit: how many letters are on. beat: the one that hops */
 static const char*const LT[8]={"S","T","@","R","F","L","€","X"};const u16 LC[8]={SLIME,SILV,PINK,SILV,PINK,SILV,SLIME,ORNG};i32 i,k,p;
 for(k=0;k<2;k++){i32 w=0,y=k?108:52;for(i=0;i<4;i++)w+=tw(&F_BIG,LT[k*4+i])*2;for(p=0;p<3;p++){i32 x=120-w/2,o=p==0?4:p==1?-2:0;for(i=0;i<4;i++){i32 q=k*4+i;if(q<lit)big2(x+o,y+o-(q==beat?4:0),LT[q],p==0?RGB(0,0,0):p==1?(LC[q]==PINK?CYAN:PURP):LC[q]);x+=tw(&F_BIG,LT[q])*2;}}}}
static void tear(i32 a,i32 f){                            /* rows slip sideways, in blocks */
 i32 y,x,b;for(b=0;b<24;b++){u32 h=(u32)((b*7919+(f>>1)*104729)*2654435761u);i32 d=(h>>28)<5?(i32)(h>>20&31)*a/16-a:0;if(!d)continue;for(y=b*10;y<b*10+10;y++){static u16 r[W];for(x=0;x<W;x++)r[x]=fb[y*W+((x+d+W)%W)];for(x=0;x<W;x++)fb[y*W+x]=r[x];}}}
static void logo(i32 ox,i32 oy,i32 mode){i32 x,y,X=(W-LOGO_W)/2+ox;for(y=0;y<LOGO_H;y++)for(x=0;x<LOGO_W;x++){u16 c=LOGO[y*LOGO_W+x];if(c!=0x0821&&(u32)(x+X)<W&&(u32)(y+oy)<W)fb[(y+oy)*W+x+X]=mode==1?PINK:mode==2?CYAN:c;}}
static void boot(void){
 i32 f=(i32)fr,h=boothit,d=f-h,x,y,i;sky(f);
 if(d<0){i32 per=h/16;                                    /* the name is there from the start-up picture; the letters keep the beat */
  pixelname(8,(f/per)&1?-1:(f/per/2)%8);centered(176,"WHERE FREQUENCY MEETS CHAOS",VANI);centered(214,"v " SFVER,SLIME);
  if(d>-12)tear(3+(12+d)*2,f);else if(d>-34&&d<-31)tear(5,f);}
 else{i32 g=d<3?9:d<10?(i32)((u32)(f*7919)>>3&7)-3:(d>40&&d%52<3)?3:0,oy=34;
  if(g){logo(g,oy,1);logo(-g,oy,2);}logo(0,oy,0);if(d<10)tear(14-d,f);
  if(d>14)centered(194,"WHERE FREQUENCY MEETS CHAOS",VANI);if(d>14)centered(214,"v " SFVER,SLIME);
  if(d<5){i32 a=(5-d)*44;for(i=0;i<W*W;i++)fb[i]=addc(fb[i],WHITE,a);}}
 if(f>BOOT-14){i32 k=f-(BOOT-14),bs=2+k*2;for(y=0;y<W;y++)for(x=0;x<W;x++)fb[y*W+x]=addc(fb[(y/bs)*bs*W+(x/bs)*bs],WHITE,k*17);}
}
/* The loop's page: a lane for each layer, a block for each note, and the line that plays them. */
static void loop_view(void){static const u16 LC[4]={PINK,SILV,SLIME,ORNG};static const char*const LT[4]={"F","L","€","X"};i32 i,b,L=looplen,now=now_t();
 if(rec==1){L=TPQ*4;while(L<=now)L+=TPQ*4;}else if(!L)L=TPQ*4;
 sky((i32)(fr>>1));
 for(i=0;i<4;i++){i32 y=62+i*29,r=rec&&llay==i,on=LY[i].on;char t[24];const char*n=t;
  {i32 u=ledit&&lsel==i;rect(3,y,234,27,r?RGB(58,8,22):u?mixc(RGB(24,15,32),LC[i],70):RGB(24,15,32));if(u){rect(3,y,234,1,LC[i]);rect(3,y+26,234,1,LC[i]);rect(236,y,1,27,LC[i]);}}text(6,y-1,&F_BIG,LT[i],on||r?LC[i]:RGB(60,48,68));
  for(b=0;b<=L/TPQ;b++){i32 x=32+b*TPQ*200/L;if(L>TPQ*32&&b%4)continue;rect(x,y+13,1,13,b%4?RGB(44,32,54):RGB(86,68,100));}
  if(on){if(LY[i].kit)n="DRUM KIT";else if(LY[i].snd<NS)n=SND[LY[i].snd].n;else{cpy(t,"LOG ");num(LY[i].snd-NS+1,t+4);}}else n=r?(rec==1&&!nlev?"PLAY TO THE CLICK":"PLAY IT IN"):"EMPTY";
  text(32,y-1,&F_SM,n,on||r?(LY[i].vol||!on?VANI:RGB(90,76,60)):RGB(76,62,84));if(r&&((fr>>3)&1))blob(228,y+7,5,RGB(255,0,0),256);}
 for(i=0;i<nlev;i++){i32 l=LYR(lev[i]),x=32+lev[i].t*200/L,w=(lev[i].len&16383)*200/L,y,hit=0,d=now-lev[i].t;if(x>232)continue;
  if(LY[l].kit){w=3;y=11-(lev[i].n+7)%12;}else{y=11-(lev[i].n-36)/5;if(!(lev[i].len&16383))w=(now-lev[i].raw)*200/L;y=y<0?0:y>11?11:y;}
  if(w<2)w=2;if(x+w>233)w=233-x;if((play==1||rec)&&d>=0&&d<TPQ/4)hit=1;
  rect(x,62+l*29+13+y,w,2,hit?WHITE:LY[l].vol?LC[l]:RGB(70,58,78));}
 if(rec||play==1){i32 x=32+(now%L)*200/L;rect(x,60,1,118,WHITE);tri((float)x-4,56,(float)x+5,56,(float)x+0.5f,61,rec?RGB(255,40,60):SLIME);}}
/* the keys, while you learn a riff: the next one lit, the one after it waiting */
static void keys_view(void){i32 pass,k,w,o=53+12*oct,n[2],i;char t[40];
 n[0]=LOOPS[lsong].r[ltgt];n[1]=LOOPS[lsong].r[lnext(ltgt)];for(i=0;i<2;i++){while(n[i]<o)n[i]+=12;while(n[i]>o+26)n[i]-=12;n[i]-=o;}
 shade(0,16,W,44,VOIDB,190);
 for(pass=0;pass<2;pass++)for(k=w=0;k<27;k++){i32 pc=(k+5)%12,b=pc==1||pc==3||pc==6||pc==8||pc==10,x=8+w*14-(b?4:0),dn=(o+k<128)&&(rawd[(o+k)>>5]>>((o+k)&31)&1);if(!b)w++;if(b!=pass)continue;
  {u16 c=k==n[0]?((fr>>2)&1?SLIME:mixc(SLIME,WHITE,150)):dn?SILV:k==n[1]?RGB(120,30,96):b?RGB(24,16,30):RGB(74,62,84);rect(x,19,b?9:13,b?14:24,b?VOIDB:c);if(b)rect(x+1,19,7,13,c);}}
 num(lnum,t);i=0;while(t[i])i++;cpy(t+i," OF ");num(lcount(),t+i+4);while(t[i])i++;if(lrun>3){cpy(t+i,"   ");num(lrun,t+i+3);while(t[i])i++;cpy(t+i," IN A ROW");}
 text(120-tw(&F_SM,t)/2,45,&F_SM,t,VANI);}
EXPORT(sf_draw) void sf_draw(void){
 i32 i,x,y;char t[24];fr++;uit++;if(hush)hush--;LCHK
 if(learn&&lrun>15&&warp<7)warp=7;                          /* sixteen in a row and the ship picks up speed */
 if(bootarm&&!uionly){bootarm=0;boott=0;bootstep=0;bootplay=1;}
 if(bootplay&&!uionly){u32 want=boott/1470u;fr=want>(u32)BOOT-1?(u32)BOOT-1:want;}
 if((i32)fr<BOOT&&(uionly||bootplay)){boot();if((i32)fr>=BOOT-14)warp=46;return;}
 if((i32)fr<BOOT)fr=(u32)BOOT;
 if(page==7)loop_view();else scene();
 /* the console along the bottom */
 rect(0,178,W,62,RGB(14,8,17));rect(0,178,W,1,ORNG);
 /* the signal: what you hear, across the window's sill */
 if(page!=7){i32 py=0;u16 c=MOOD[bank].hot==SILV?WHITE:SLIME;for(x=0;x<W;x++){i32 v=178-(scope[x]*22>>15);v=v<150?150:v>205?205:v;if(x){i32 a=v<py?v:py,b=v<py?py:v;for(y=a;y<=b;y++)glow(x,y,c,220);glow(x,a-1,c,90);glow(x,b+1,c,90);}py=v;}}
 for(i=0;i<4;i++){static const char*const LT[4]={"F","L","€","X"};i32 X=i*60,p=PGP(i);static const u16 FLEX[4]={PINK,SILV,SLIME,ORNG};u16 hc=FLEX[i];i32 on=turned[i]>0;if(on)turned[i]--;
  rect(X+3,186,54,52,mixc(RGB(14,8,17),RGB(40,24,46),on?230:120));text(X+7,185,&F_BIG,LT[i],hc);{i32 lx=text(X+7,212,&F_SM,p>=KFAT&&p<KVOL?KN[i]:PL[page][i],on?WHITE:SILV);(void)lx;}if(!page&&p<KFAT){static const char*const HID[4]={"FI","L","E","X"};text(X+7,212,&F_SM,HID[i],hc);text(X+7,212,&F_SM,HID[i],hc);}
  valtext(p,t);{i32 w=tw(&F_SM,t);text(X+53-w,192,&F_SM,t,WHITE);}
  {i32 mx=p>=KFAT?127:p==OVER?1:p>NP?OMAX[p-OARC]:p==NP?24:pmax(p),v=p>=KVOL?(LY[p-KVOL].on?LY[p-KVOL].vol:0):p>=KFAT?KP[p-KFAT]:p==OVER?1:p==OLRN?learn:p>NP?opt[p-OARC]:p==NP?tune+12:P[p];rect(X+7,229,46,4,RGB(50,36,56));rect(X+7,229,46*v/mx,4,hc);}}
 /* the top: where we are */
 shade(0,0,W,15,VOIDB,170);{char c[24];const char*n=cur<NS?SND[cur].n:"DRUM KIT";text(5,1,&F_SM,cur==KIT?"ST@R•FL€X":BANKN[bank],MOOD[bank].hot==RGB(255,40,20)?RGB(255,110,80):MOOD[bank].hot);
  x=W-5;num(P[TEMPO],t);x-=tw(&F_SM,t);text(x,1,&F_SM,t,SILV);
  if(rec){x-=10;if((fr>>3)&1)blob(x+3,7,5,RGB(255,0,0),256);}else if(play){x-=11;tri((float)x,3,(float)x,11,(float)x+7,7,SLIME);}
  if(arpon){x-=28;text(x,1,&F_SM,"ARP",SLIME);}if(latch){x-=36;text(x,1,&F_SM,"HOLD",VANI);}
  if(msgt){msgt--;shade(0,18,W,38,VOIDB,150);title(120,16,msg[0]);text(120-tw(&F_MD,msg[1])/2,40,&F_MD,msg[1],SLIME);}
  else if(learn&&!page)keys_view();
  else{if(cur>=NS&&cur!=KIT){cpy(c,"LOG ");num(cur-NS+1,c+4);n=c;if(!userset[cur-NS])n="EMPTY LOG";}title(120,18,n);if(page==5&&cpu>=0){char q[24];if(cores2)cpy(q,"2 CPU ");else cpy(q,"CPU ");num(cpu,q+(cores2?6:4));{i32 z=0;while(q[z])z++;q[z++]=' ';q[z++]=' ';q[z++]='V';num(vcap,q+z);while(q[z])z++;q[z++]=' ';q[z++]=' ';num(sffps,q+z);while(q[z])z++;cpy(q+z," FPS");}{i32 w2=tw(&F_SM,q)/2+5;rect(120-w2,44,w2*2,17,RGB(10,4,20));}text(120-tw(&F_SM,q)/2,46,&F_SM,q,VANI);}
   else if(page==7){char q[48];i32 z=0;if(lcur<8)cpy(q,BANKN[lcur]);else if(lcur==LNEW)cpy(q,"NEW LOOP");else{cpy(q,"LOOP ");num(lcur-7,q+5);}while(q[z])z++;if(ldirty)q[z++]='*';q[z++]=' ';q[z++]=' ';num(looplen?looplen/(TPQ*4):1,q+z);while(q[z])z++;cpy(q+z,looplen==TPQ*4||!looplen?" BAR  ":" BARS  ");while(q[z])z++;cpy(q+z,qi?QN[qi]:"FREE");text(120-tw(&F_SM,q)/2,42,&F_SM,q,VANI);}
   else if(page){text(120-tw(&F_SM,PN[page])/2,46,&F_SM,PN[page],VANI);}}}
}
EXPORT(sf_skipboot) void sf_skipboot(i32 f){fr=(u32)f;}
static void tune_go(i32 n){                               /* sets the table: sounds, echo and space, and how long the picture runs */
 i32 i;all_off();tn=tlast=n;bturn=0;memcpy(BI,SND[25].p,NP);
 if(!n){memcpy(BA,SND[11].p,NP);memcpy(BB,SND[2].p,NP);memcpy(P,SND[11].p,NP);trimg=TRIM[11]*0.01f;for(i=0;i<3;i++)bmix[i]=1;P[TEMPO]=120;P[DTIM]=3;P[DMIX]=54;P[DFB]=58;P[REV]=58;P[DRV]=20;bootlen=352800u;boothit=120;}
 else{const song_t*g=&SONGS[n-1];memcpy(BB,SND[g->snd[0]].p,NP);memcpy(BA,SND[g->snd[1]].p,NP);memcpy(BL,SND[g->snd[2]].p,NP);memcpy(P,BA,NP);trimg=1.2f;for(i=0;i<3;i++)bmix[i]=g->mix[i]*0.01f;
  P[TEMPO]=g->fx[0];P[DTIM]=g->fx[1];P[DMIX]=g->fx[2];P[DFB]=g->fx[3];P[REV]=g->fx[4];P[DRV]=g->fx[5];P[CHO]=20;bootlen=g->step*g->len;boothit=(i32)(g->step*g->hit/1470u);}
 memcpy(CP,SND[n==1?42:n==4?84:80].p,NP);cgain=0.01f*CHB*(n==1?FXB:n==4?0.42f:1);dgain=n==0?0:DGB;if(!opt[1])P[DRV]=0;bootf=(i32)(bootlen/1470u);}
static void sf_boot_(void){
 if(!bootplay&&!bootarm){memcpy(BS,P,NP);bstrim=trimg;bsv[0]=cur;bsv[1]=bank;bsv[2]=arpon;bsv[3]=play;bsv[4]=rec;bsv[5]=page;}
 rec=play=0;release_all();page=0;arpon=0;fr=0;boott=0;bootstep=0;bootplay=0;bootarm=1;tune_go(tune_next());}
EXPORT(sf_nheld) void sf_nheld(i32 n){uheld=n;}
EXPORT(sf_seed) void sf_seed(u32 v){tseed^=v*2654435761u;}
EXPORT(sf_song) i32 sf_song(void){return tn;}
EXPORT(sf_setsong) void sf_setsong(i32 n){if(uionly&&n!=tn&&n>=0&&n<NT){tn=n;bootlen=n?SONGS[n-1].step*SONGS[n-1].len:352800u;boothit=n?(i32)(SONGS[n-1].step*SONGS[n-1].hit/1470u):120;i32 done=(i32)fr>=bootf;bootf=(i32)(bootlen/1470u);if(done&&(i32)fr<bootf)fr=(u32)bootf;}}
EXPORT(sf_boot) void sf_boot(void){boots=(boots+1)&0xfff;tseed^=boots*2654435761u;sf_boot_();}
EXPORT(sf_bootnow) void sf_bootnow(void){bootarm=0;bootplay=1;}
EXPORT(sf_bootpos) i32 sf_bootpos(void){return bootplay?(i32)(boott/1470u):-1;}
EXPORT(sf_bootsync) void sf_bootsync(i32 f){if(hush||f<0)return;if((i32)fr>=BOOT){if(f<BOOT-40)fr=(u32)f;}else{i32 d=(i32)fr-f;if(d>2||d<-1)fr=(u32)f;}}
EXPORT(sf_opts) i32 sf_opts(void){return opt[0]|(opt[1]?2:0)|opt[2]<<2|(opt[1]>1?opt[1]-1:0)<<6|(tlast+1)<<9|(i32)((boots&0xfff)<<12)|opt[4]<<24|(opt[6]^1)<<26|(i32)((u32)(opt[7]^5)<<28);}
EXPORT(sf_setopts) void sf_setopts(i32 v){opt[0]=v&1;opt[1]=v>>1&1;if(opt[1]&&(v>>6&7)<=NT)opt[1]+=v>>6&7;tlast=(v>>9&7)-1;if(tlast>=NT)tlast=-1;boots=(u32)v>>12&0xfff;opt[4]=v>>24&3;if(opt[4]>2)opt[4]=0;opt[6]=(v>>26&3)^1;opt[7]=(i32)((u32)v>>28)^5;if(opt[7]>10)opt[7]=5;opt[2]=v>>2&15;if(opt[2]<1||opt[2]>10)opt[2]=2;}
/* the first thing on the screen, while the synth wakes: the picture the boot-up starts from */
EXPORT(sf_splash) void sf_splash(void){sky(0);pixelname(8,-1);centered(176,"WHERE FREQUENCY MEETS CHAOS",VANI);centered(214,"v " SFVER,SLIME);}
EXPORT(sf_init) void sf_init(void){play=rec=page=lsave=ldirty=lused=0;lcur=LNEW;lwant=lerase=-1;lay_wipe();load(0);dsm=10000;arpt=1;}
