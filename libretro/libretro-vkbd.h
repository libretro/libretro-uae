#ifndef LIBRETRO_VKBD_H
#define LIBRETRO_VKBD_H

#include "libretro-graph.h"

extern bool retro_vkbd;
extern bool retro_capslock;
extern uint8_t retro_vkbd_mode;

extern void print_vkbd(void);
extern void input_vkbd(void);
extern void toggle_vkbd(void);

extern uint8_t opt_vkbd_mode;
extern uint8_t opt_vkbd_theme;
extern libretro_graph_alpha_t opt_vkbd_alpha;
extern libretro_graph_alpha_t opt_vkbd_dim_alpha;

#define VKBD_MODE_FULL   0
#define VKBD_MODE_BOTTOM 1
#define VKBD_MODE_TOP    2

#define VKBD_THEME_AUTO    0x00
#define VKBD_THEME_BEIGE   0x01
#define VKBD_THEME_CD32    0x02
#define VKBD_THEME_LIGHT   0x04
#define VKBD_THEME_DARK    0x08
#define VKBD_THEME_OUTLINE 0x80

#define VKBD_NUMPAD             -2
#define VKBD_RESET              -3
#define VKBD_STATUSBAR_SAVEDISK -4
#define VKBD_JOYMOUSE           -5
#define VKBD_TURBOFIRE          -6
#define VKBD_ASPECT_CROP        -7
#define VKBD_CAPSLOCK           -10

#define VKBD_MOUSE_UP           -11
#define VKBD_MOUSE_DOWN         -12
#define VKBD_MOUSE_LEFT         -13
#define VKBD_MOUSE_RIGHT        -14
#define VKBD_MOUSE_LMB          -15
#define VKBD_MOUSE_RMB          -16
#define VKBD_MOUSE_MMB          -17

#endif /* LIBRETRO_VKBD_H */
