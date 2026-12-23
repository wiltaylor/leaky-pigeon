#include <psxapi.h>
#include <psxpad.h>
#include "gpu.h"
#include "game.h"

static uint8_t padbuf[2][34];

static unsigned buttons(void) {
    const volatile PADTYPE *pad = (const volatile PADTYPE *)padbuf[0];
    if (pad->stat || (pad->type != PAD_ID_DIGITAL && pad->type != PAD_ID_ANALOG &&
                      pad->type != PAD_ID_ANALOG_STICK)) return 0;
    unsigned mask=(uint16_t)~pad->btn;
    if (pad->type == PAD_ID_ANALOG || pad->type == PAD_ID_ANALOG_STICK) {
        if (pad->ls_x<76)  mask|=PAD_LEFT;
        if (pad->ls_x>180) mask|=PAD_RIGHT;
        if (pad->ls_y<76)  mask|=PAD_UP;
        if (pad->ls_y>180) mask|=PAD_DOWN;
    }
    return mask;
}
int main(void) {
    video_init();
    InitPAD(padbuf[0],34,padbuf[1],34);
    StartPAD();
    ChangeClearPAD(0);
    audio_init();
    game_init();
    unsigned prev=0;
    for (;;) {
        unsigned pad=buttons();
        game_step(pad,pad & ~prev);
        prev=pad;
        audio_step();
        game_draw();
        present();
    }
}
