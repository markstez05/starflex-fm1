/* ST@R•FL€X for the FM-1, on fm1-base */
#pragma once
#include <stdint.h>
#include "plat.h"
#define APP_NAME "STARFLEX"
#define APP_SPLASH_RGB RGB(255, 106, 19)
#define APP_SPLASH
void app_splash(void);
#define APP_BLOCK 256u
#define APP_TOUCH
#define APP_CANVAS_PX (120u * 15u)      /* the synth keeps its own screen; this is for the platform's messages */
enum { OBJ_SETTINGS, OBJ_PANEL, OBJ_LOOP, OBJ_NOBJ = OBJ_LOOP + 8 };
#define APP_STORE_BOUNCE 1             /* 3.5 KB less memory for the store */
#define APP_STORE_MAP {0xFC000u, 0xDC000u, 0x97000u, 0x99000u, 0x9B000u, 0x9D000u, 0x9F000u, 0xA1000u, 0xA3000u, 0xA5000u}
void app_init(void);
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12);
void app_panic(void);
void app_ui_init(void);
void app_frame(void);
void app_input_only(void);
void app_say(const char *a, const char *b);
#define APP_OVERLOAD
void app_overload(void);
#define APP_REDRAW
void app_redraw(void);
#define APP_HOST_EXPECT
int app_expect(const char *what, int *got);
