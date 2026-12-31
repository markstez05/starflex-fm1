/* ST@R•FL€X for the FM-1: joins the synth (starflex.c) to the FM-1's keys, knobs, lights, screen and memory. */
#include "sf.h"
#define SET_MAGIC 0x32584653u           /* "SFX2" */
#define OLD_MAGIC 0x31584653u           /* "SFX1", up to 1.5: 28 settings a sound */
#define OLD_NPAR 28
#define NUSER 8
#define NPAR 30
typedef struct {
    uint32_t magic;
    uint8_t user[NUSER * NPAR], trim[NUSER];
    uint32_t opts;                      /* since 0.3 */
} settings_t;
static settings_t sfx_set;
/* logs from 1.5 and before: the same sounds, with the two new settings at nothing. In place, from the last byte back */
static int old_set(int n)
{
    uint8_t *b = (uint8_t *)&sfx_set, t[NUSER + 4];
    int i, k, o = 4 + NUSER * OLD_NPAR;
    if (sfx_set.magic != OLD_MAGIC || n < o + NUSER)
        return n;
    for (i = 0; i < NUSER + 4; i++)
        t[i] = b[o + i];
    for (i = NUSER - 1; i >= 0; i--)
        for (k = NPAR - 1; k >= 0; k--)
            sfx_set.user[i * NPAR + k] = k < OLD_NPAR ? b[4 + i * OLD_NPAR + k] : 0;
    for (i = 0; i < NUSER; i++)
        sfx_set.trim[i] = t[i];
    for (i = 0; i < 4; i++)
        ((uint8_t *)&sfx_set.opts)[i] = t[NUSER + i];
    sfx_set.magic = SET_MAGIC;
    return n >= o + NUSER + 4 ? (int)sizeof sfx_set : (int)sizeof sfx_set - 4;
}
static volatile uint8_t sfx_quiet;          /* the flash is being written, or an update runs */
static uint32_t sfx_keys, sfx_btn;
static uint8_t sfx_knote[NKEYS];
static uint8_t sfx_kout[NKEYS];
static float sfx_gain;
static uint32_t sfx_opts, sfx_opts_at;

static void ev(int e, int a, int b)     /* the audio interrupt plays the same voices: never both at once */
{
    uint32_t s = plat_lock();
    sf_event(e, a, b);
    plat_unlock(s);
}

void app_init(void)
{
    uint32_t i;
    int n;
    plat_cpu2_set(1);                   /* the effects get the second core; without it, everything runs on the first */
    sf_init();
    n = old_set(plat_store_load(OBJ_SETTINGS, &sfx_set, sizeof sfx_set));
    if (n >= (int)(sizeof sfx_set - 4u) && sfx_set.magic == SET_MAGIC) {
        for (i = 0; i < sizeof sfx_set.user; i++)
            sf_user()[i] = sfx_set.user[i] > 127u ? 127u : sfx_set.user[i];
        for (i = 0; i < NUSER; i++)
            sf_event(SF_USER, (int)i, sfx_set.trim[i]);
        if (n == (int)sizeof sfx_set)
            sf_setopts((int)sfx_set.opts);
    }
    for (i = 0; i < 8u; i++)
        sf_used((int)i, plat_store_size(OBJ_LOOP + i) > 0);
    sfx_opts = sfx_set.opts = (uint32_t)sf_opts();
    sf_seed(plat_ticks24());            /* a different song each time: the clock, a dial and the count of start-ups */
    sf_seed(plat_master() * 4099u + 1u);
    sf_boot();                          /* one of the songs, played by the synth itself */
}

static void sfx_save(void)
{
    uint32_t i;
    sfx_set.magic = SET_MAGIC;
    for (i = 0; i < sizeof sfx_set.user; i++)
        sfx_set.user[i] = sf_user()[i];
    for (i = 0; i < NUSER; i++)
        sfx_set.trim[i] = (uint8_t)sf_get(200 + (int)i);
    sfx_set.opts = (uint32_t)sf_opts();
    if (plat_store_save(OBJ_SETTINGS, &sfx_set, sizeof sfx_set) != 0)
        app_say("SAVE", "FAILED");
}

static void midi_in(void)
{
    uint32_t pkt;
    int port;
    while (plat_midi_in(&pkt, &port)) {
        uint32_t st = (pkt >> 8) & 0xF0u, d1 = (pkt >> 16) & 0x7Fu, d2 = (pkt >> 24) & 0x7Fu;
        if (st == 0x90u)
            sf_event(SF_KEY, (int)d1, (int)d2);
        else if (st == 0x80u)
            sf_event(SF_KEY, (int)d1, 0);
        else if (st == 0xC0u && d1 < 121u)
            sf_event(SF_LOAD, (int)d1, 0);
        else if (st == 0xD0u)           /* pressure from the computer */
            sf_event(SF_PRESS, (int)d1, 0);
    }
}

void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    const float *l = sf_out(0), *r = sf_out(1);
    float g = (float)master_q12 * (8300000.0f / 4096.0f);
    uint32_t i;
    midi_in();
    if (sfx_quiet) {
        for (i = 0; i < 2u * n; i++)
            lr[i] = 0;
        return;
    }
    sf_render((int)n);
    for (i = 0; i < n; i++) {
        sfx_gain += (g - sfx_gain) * 0.004f;
        lr[2 * i] = (int32_t)(l[i] * sfx_gain);
        lr[2 * i + 1] = (int32_t)(r[i] * sfx_gain);
    }
}

/* the render took over 90 % of its time: one voice fewer, at most twice a second */
void app_overload(void)
{
    static uint32_t last;
    uint32_t now = plat_ms();
    if (now - last > 500u) {
        last = now;
        sf_shed();
    }
}

void app_panic(void) { sfx_quiet = 1; }

static char say_a[24], say_b[24];
static uint32_t say_until;
void app_say(const char *a, const char *b)
{
    uint32_t i;
    for (i = 0; i < 23u && a && a[i]; i++)
        say_a[i] = a[i];
    say_a[i] = 0;
    for (i = 0; i < 23u && b && b[i]; i++)
        say_b[i] = b[i];
    say_b[i] = 0;
    say_until = plat_ms() + 1300u;
}

static void input(void)
{
    static const int8_t KN[NE] = {0, 2, 1, 3, 4, 5, 6};     /* SELECT = T, ALGORITHM = R, PRESETS = @, then F L E X */
    uint32_t btn = plat_buttons(), keys, k, lit = 0;
    int32_t e;
    touch_poll();
    keys = touch_keys();
    for (k = 0; k < NKEYS; k++) {
        uint32_t bit = 1u << k;
        if ((keys & bit) && !(sfx_keys & bit)) {
            uint32_t v = touch_vel(k);
            sfx_knote[k] = (uint8_t)(53 + (int32_t)k + 12 * sf_get(6));
            ev(SF_KEY, sfx_knote[k], (int)(v ? v : 1u));
            sfx_kout[k] = (uint8_t)sf_plays(sfx_knote[k]);      /* the computer gets the note you hear */
            plat_midi_send(0x09u | 0x90u << 8 | (uint32_t)sfx_kout[k] << 16 | (v ? v : 1u) << 24, TO_USB);
        } else if (!(keys & bit) && (sfx_keys & bit)) {
            ev(SF_KEY, sfx_knote[k], 0);
            plat_midi_send(0x08u | 0x80u << 8 | (uint32_t)sfx_kout[k] << 16, TO_USB);
        }
    }
    {   /* pressing harder: the key that is leaned on most speaks for all of them */
        static uint32_t was;
        static int sens = 5;
        uint32_t p = 0, q;
        if (sf_get(12) != sens) {
            sens = sf_get(12);
            touch_sens(sens - 5);
        }
        for (k = 0; k < NKEYS; k++)
            if ((keys >> k & 1u) && (q = touch_pressure(k)) > p)
                p = q;
        p = p < 8u ? 0u : p;
        if (p != was) {
            ev(SF_PRESS, (int)p, 0);
            if (!p || p > was + 2u || p + 2u < was) {
                plat_midi_send(0x0Du | 0xD0u << 8 | p << 16, TO_USB);
                was = p;
            }
        }
    }
    for (k = 0; k < NB; k++)            /* plat.h's button order is the synth's */
        if ((btn >> k & 1u) && !(sfx_btn >> k & 1u)) {
            ev(SF_BTN, (int)k, 0);
            if (k == B_SAVE && sf_get(1) != 7)  /* on the loop page SAVE keeps the loop */
                sfx_save();
        }
    for (k = 0; k < NE; k++) {
        e = clamp(plat_enc((int)k), -12, 12);
        for (; e > 0; e--)
            ev(SF_KNOB, KN[k], 1);
        for (; e < 0; e++)
            ev(SF_KNOB, KN[k], -1);
    }
    sfx_keys = keys;
    sfx_btn = btn;
    {   /* lights: the page, and what is running */
        static const uint8_t PG[9] = {B_HOME, B_FX, B_ENV, B_LFO, B_EDIT, B_GLO, B_GLO, B_HOME, B_GLO};
        uint32_t lk = keys;
        int o = 53 + 12 * sf_get(6);
        lit = btn | 1u << PG[sf_get(1) % 9];
        if (sf_loop(18)) lit |= 1u << B_EDIT;
        if (sf_get(2)) lit |= 1u << B_ARP;
        if (sf_get(3)) lit |= 1u << B_SEQ;
        if (sf_get(4)) lit |= 1u << B_PLAY;
        if (sf_get(5)) lit |= 1u << B_REC;
        lk |= sf_lights(o);             /* a note above or below the keys lights the same note on them */
        plat_glow(1);
        plat_leds(lit, lk);
    }
}
static void picture(void);
void app_input_only(void) { input(); picture(); }  /* the loop offers a frame every 16 ms only: 33 would round up to 48 */

void app_ui_init(void) { touch_on(1); }
void app_redraw(void) {}

static void sfx_show(void)
{
    uint16_t *p = sf_fb();
    uint32_t i, *q = (uint32_t *)(void *)p;
    for (i = 0; i < 240u * 120u; i++)   /* the panel takes the bytes the other way round: two pixels at a time */
        q[i] = (q[i] & 0x00FF00FFu) << 8 | (q[i] >> 8 & 0x00FF00FFu);
    lcd_blit(0, 0, 240, 240, p);         /* waits for the picture before it, then sends this one by itself */
    sf_flip();
}
void app_splash(void)                   /* before app_init: only the screen is up */
{
    sf_splash();
    sfx_show();
}

/* the loops: read and written here, between two pictures, with the picture that is drawn next as the room to do it in */
static void loops(void)
{
    uint8_t *b = (uint8_t *)(void *)sf_fb();
    uint32_t s;
    int job, slot, n;
    s = plat_lock();
    job = sf_job();
    n = (job & 15) == 1 ? sf_pack(b) : 0;
    plat_unlock(s);
    slot = job >> 4;
    if ((job & 15) == 1) {
        n = plat_store_save(OBJ_LOOP + (uint32_t)slot, b, (uint32_t)n);
        s = plat_lock();
        sf_kept(slot, n == 0);
        plat_unlock(s);
    } else if ((job & 15) == 2) {
        n = plat_store_load(OBJ_LOOP + (uint32_t)slot, b, PLAT_STORE_MAX);
        s = plat_lock();
        sf_unpack(b, n);
        plat_unlock(s);
    } else if ((job & 15) == 3) {
        plat_store_save(OBJ_LOOP + (uint32_t)slot, b, 0);
        s = plat_lock();
        sf_gone(slot);
        plat_unlock(s);
    }
}

static void picture(void)
{
    static uint32_t next;
    uint32_t now = plat_ms();
    if ((int32_t)(now - next) < 0)
        return;
    if ((uint32_t)sf_opts() != sfx_opts) {      /* the ship's settings keep themselves, once the knob rests */
        sfx_opts = (uint32_t)sf_opts();
        sfx_opts_at = now;
    } else if (sfx_opts != sfx_set.opts && now - sfx_opts_at > 1500u && sf_bootpos() < 0 && !sf_get(9))
        sfx_save();
    loops();
    next = now - next < 33u ? next + 33u : now + 33u;                   /* 30 pictures a second at most, as it was drawn for */
    {
        static uint32_t cpu_at;
        static int peak;
        int p = (int)plat_cpu_pct();
        peak = p > peak ? p : peak;
        static uint32_t pics;
        pics++;
        if (now - cpu_at > 700u) {
            sf_fps((int)((pics * 1000u + 350u) / (now - cpu_at)));
            pics = 0;
            cpu_at = now;
            sf_cpu(peak);
            peak = 0;
        }
    }
    sf_draw();
    sfx_show();
    if (say_until && now < say_until) {
        cv_begin(120, 15, C_BLACK);
        cv_text(cv_text(8, 1, &FONT_XS, say_a, C_WHITE) + 8, 1, &FONT_XS, say_b, C_HI);
        cv_blit(60, 60);
    }
}

void app_frame(void)
{
    input();
    picture();
}

#ifdef PLAT_HOST
int app_expect(const char *what, int *got)
{
    if (!strcmp(what, "sound")) *got = sf_get(0);
    else if (!strcmp(what, "page")) *got = sf_get(1);
    else if (!strcmp(what, "arp")) *got = sf_get(2);
    else if (!strcmp(what, "play")) *got = sf_get(4);
    else if (!strcmp(what, "held")) *got = sf_get(9);
    else if (!strcmp(what, "tempo")) *got = sf_get(10);
    else if (!strcmp(what, "boot")) *got = sf_bootpos() >= 0;
    else if (!strcmp(what, "opts")) *got = sf_opts() & 511;
    else if (!strcmp(what, "loop")) *got = sf_loop(3);
    else if (!strcmp(what, "rec")) *got = sf_get(5);
    else if (!strcmp(what, "layers")) *got = (sf_loop(4) != 0) + (sf_loop(5) != 0) + (sf_loop(6) != 0) + (sf_loop(7) != 0);
    else if (!strcmp(what, "song")) *got = sf_song();
    else if (!strcmp(what, "learn")) *got = sf_get(13);
    else if (!strcmp(what, "learned")) *got = sf_get(14);
    else if (!strcmp(what, "press")) *got = sf_get(16) > 60;
    else if (!strcmp(what, "plays")) *got = sf_plays(54);
    else if (!strcmp(what, "saved")) *got = sf_get(200) != 0;
    else return 0;
    return 1;
}
#endif
