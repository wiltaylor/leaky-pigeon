#include "game.h"
#include "samples.h"
#include <psxspu.h>

/* The first twelve voices form a small tracker. Sound effects rotate through
 * the other twelve, so a bike bell can ring out during a chord or a drum fill. */
extern const uint32_t sounds_data[], sounds_data_size;
static int next_voice=12;
static int muted, paused;
static int step, phase;
static enum Song song;

static void key(int voice, int sample, int semitone, int gain, int pan) {
    int bit = 1 << voice;
    (void)SpuSetKey(0,bit);
    SPU_CH_FREQ(voice) = pitches[clamp(semitone+36,0,71)];
    SPU_CH_ADDR(voice) = addresses[sample];
    SPU_CH_VOL_L(voice) = gain - gain*pan/100;
    SPU_CH_VOL_R(voice) = gain + gain*pan/100;
    SPU_CH_ADSR1(voice) = 0x00ff;
    SPU_CH_ADSR2(voice) = 0;
    (void)SpuSetKey(1,bit);
}

void audio_init(void) {
    SpuInit();
    SpuSetCommonMasterVolume(0x3fff,0x3fff);
    SpuSetTransferMode(SPU_TRANSFER_BY_DMA);
    SpuSetTransferStartAddr(0x1100);
    SpuWrite(sounds_data,sounds_data_size);
    SpuIsTransferCompleted(SPU_TRANSFER_WAIT);
}

void sound(enum Sound effect) {
    static const int volume[]={
        5200,4100,2450,8100,3750,5900,5400,3450,2850,6200,
        4600,2500,5500,5400,5500
    };
    if (game.sound_off) return;
    int pitch=0;
    if (effect==PLOP) pitch=game.chain-2;
    if (effect==FLUSH) pitch=game.rush?7:(game.tick/23)%5-2;
    int pan=effect==ALARM?22:0;
    key(next_voice++,effect,pitch,volume[effect],pan);
    if (next_voice>23) next_voice=12;
}

void music(enum Song value) {
    (void)SpuSetKey(0,0xfff);
    song=value;
    step=0;
    phase=900;
}
void music_pause(int p) {
    paused=p;
    if (paused) (void)SpuSetKey(0,0xfff);
}

/* Relative chord voicings and syncopated lead phrases. A bar is sixteen
 * sixteenths. Long rests allow the previous sample's tail to decay. */
typedef struct {
    int root;
    int third, seventh, ninth;
} Chord;
enum { DM, G7, CM, A7, FM, EM, AM, BB, EB, BM, E7, FS, BM7, CS };
static const Chord chords[]={
    {2,3,10,14}, {7,4,10,14}, {0,4,11,14}, {-3,4,10,13},
    {5,4,11,14}, {4,3,10,14}, {-3,3,10,14}, {-2,4,11,14},
    {3,4,11,14}, {-1,3,10,14}, {4,4,10,13}, {6,3,10,14},
    {-1,3,10,13}, {1,4,10,13}
};
static const uint8_t changes[][16]={
    {DM,DM,G7,G7,DM,DM,BB,A7,FM,EM,DM,G7,CM,AM,BB,A7},
    {DM,G7,CM,AM,DM,G7,CM,A7,FM,EM,DM,AM,FM,EM,BB,A7},
    {FM,FM,EM,AM,DM,G7,CM,CM,FM,FM,EM,AM,BB,G7,CM,A7},
    {AM,AM,FM,E7,AM,CM,BM7,E7,DM,DM,AM,AM,FM,DM,BM7,E7},
    {FS,FS,BM,CS,FS,DM,BM,CS,FS,FS,BM,CS,DM,BM,CS,CS},
    {CM,AM,DM,G7,CM,EM,FM,G7,CM,CM,FM,G7,DM,G7,CM,CM}
};
static const int tempos[]={110,121,112,132,148,98};
static const int8_t phrases[][16]={
    {1,0,3,0,0,5,0,4,0,0,2,0,3,0,0,0},
    {0,0,0,2,3,0,0,0,0,4,0,3,2,0,0,0},
    {4,0,0,0,5,0,0,3,0,1,0,0,2,0,0,0},
    {0,0,1,3,0,4,0,0,0,0,0,0,0,0,0,0},
    {5,0,0,4,0,0,3,0,0,2,0,0,0,0,6,0},
    {1,0,0,0,0,0,2,0,3,0,0,0,0,0,0,0},
    {0,0,0,0,0,0,0,0,1,0,2,0,0,3,4,0},
    {0,0,5,0,0,0,0,5,0,4,0,0,3,0,1,0}
};
static void percussion(int bar,int beat) {
    int fill=(bar%4==3);
    int fast=song>=NIGHT && song<=PURSUIT;
    if (beat==0 || beat==10 || (fast && beat==6) ||
        (bar%2 ? beat==7 || beat==14:beat==3 || beat==8))
        key(0,S_KICK,fast?2:0,4860,0);
    if (beat==4 || beat==12)
        key(1,S_SNARE,song==DUSK?-2:1,5130,5);
    else if ((fill && beat>12) || (beat==7 && bar%2==0))
        key(1,S_SNARE,beat-11,beat>13?3370:1660,4);
    if (beat%2==0 || (fast && beat%4==3)) {
        int open=(beat==14 && !fill) || (beat==6 && bar%2);
        key(2,open?S_OPEN:S_HAT,beat%3,open?1790:(beat%4?1490:1170),-23);
    }
    if ((song==DUSK || song==THEME) && (beat==3 || beat==9 || beat==15))
        key(3,S_RIM,beat==9?0:-3,1090,37);
}
static void groove(int bar,int beat) {
    const Chord *c=&chords[changes[song][bar]];
    const int notes[]={0,0,c->third,7,c->seventh,12,c->ninth};
    int root=c->root;
    int next=chords[changes[song][(bar+1)%16]].root;
    int bass=-100;
    switch (beat) {
        case 0: case 10: bass=root; break;
        case 3: bass=root+12; break;
        case 6: bass=root+7; break;
        case 8: if (bar%2 || song==PURSUIT) bass=root+12; break;
        case 14: bass=bar%2 ? root+7 : next+1; break;
        case 15: if (bar%4==3) bass=next-1; break;
    }
    if (bass>-100) key(4,S_BASS,bass,3560,-3);
    if (beat==0 || beat==6 || beat==11 || (beat==14 && bar%4==2)) {
        int r=root-(root>=5 ? 12 : 0);
        int gain = beat==0?1480:1120;
        key(5,S_KEY,r+c->third,gain,-37);
        key(6,S_KEY,r+c->seventh,gain,19);
        key(7,S_KEY,r+c->ninth,gain,33);
    }
    int phrase=(bar+song*3)%8;
    int note=phrases[phrase][beat];
    int lead=(bar/4+song)%3;
    int pitch=root+notes[note];
    if (song==PURSUIT) lead=0;
    if (song==DUSK && bar<4) lead=1;
    if (note && (song==THEME || bar%8!=5)) {
        if (!lead) key(8,S_HORN,pitch+(pitch<7?12:0),1690,10);
        else if (lead==1) key(9,S_FLUTE,pitch-(pitch>14?12:0),1540,-9);
        else key(10,S_CHIME,pitch-(pitch>14?12:0),1760,9);
    }
    if ((beat==5 || beat==13) && bar%4==1)
        key(11,S_HORN,root+7,800,-38);
}
void audio_step(void) {
    if (muted!=game.music_off) {
        muted=game.music_off;
        (void)SpuSetKey(0,0xfff);
    }
    if (song==SILENCE || muted || paused) return;
    phase+=tempos[song];
    if (phase>=900) {
        phase-=900;
        int bar=(step/16)%16,beat=step%16;
        if (song!=BYLINE) percussion(bar,beat);
        groove(bar,beat);
        step=(step+1)%256;
    }
}
