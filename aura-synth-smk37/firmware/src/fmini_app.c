/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments
 * FMini-1: the whole user interface of the FMINI-only firmware (FELUCCA_FMINI_ONLY=1). Felucca's menu, layers, sequencer
 * pages and the rest of its screens are not reachable: main.c calls fa_input / fa_leds / fa_draw instead of
 * ui_input / ui_leds / ui_draw, and fa_splash instead of draw_splash. The sound engine, the FX, MIDI, USB and the
 * storage are Felucca's.
 *
 * The screen is the approved panel (a 240 x 240 version of the 320 x 240 prototype): wood sides, the tabs
 * CTRL OSC MIX FILT F.ENV A.ENV FX, four fluted knobs with a silver cap and a 0..10 scale, the sliding-box switches
 * (CTRL red, MIX blue, FX orange), the waveform boxes, the filter and contour graphs, the patch number and name
 * bottom left and "n/7" small bottom right.
 *
 * Controls: KNOB 1..4 the page's four knobs. SELECT moves a highlight over every control of every page (the knobs, the
 * switches, the waveforms; past the last control of a page it goes on to the next); ALGORITHM changes the highlighted
 * control (a switch: right = on, left = off). PRESETS: the factory patch F1..F8. Buttons: FX, ENV (F.ENV, again
 * A.ENV), LFO (CTRL), EDIT (FILT), SCL (OSC, again MIX) open a page, HOME the first one (FILT), GLO the global pop-up;
 * OCT- / OCT+ the keys' octave. The keys, MIDI
 * and the MASTER pot play and sound as in Felucca. Track 1 is the instrument; the other tracks are muted.
 * Included by felucca.c before main.c. */
#if FELUCCA_FMINI_ONLY
#define FA_RGB(r, g, b) ((uint16_t)((((r) & 0xF8) << 8) | (((g) & 0xFC) << 3) | ((b) >> 3)))
/* Murilo's build: two themes, GLOBE > TEMA (cg_theme): MUM (ink, terracotta, cream) and PALCO (pure black, light
 * terracotta, white: more contrast under stage lights). The colours are read from fa_pal[] (RAM, 18 entries) */
enum { FAC_OR, FAC_WH, FAC_BGF, FAC_PAN, FAC_POP, FAC_EDGE, FAC_TRK, FAC_TRKP, FAC_FILL, FAC_INK, FAC_MU, FAC_DIM, FAC_SEP,
       FAC_RED, FAC_BLUE, FAC_BOX, FAC_LINE, FAC_RULE, FAC_N };
static const uint16_t FA_THEMES[2][FAC_N] = {
    {FA_RGB(0xC2, 0x60, 0x4C), FA_RGB(0xF0, 0xE8, 0xD8), FA_RGB(0x14, 0x10, 0x0D), FA_RGB(0x2A, 0x22, 0x1C),
     FA_RGB(0x20, 0x1A, 0x15), FA_RGB(0x3E, 0x33, 0x2A), FA_RGB(0x38, 0x2E, 0x26), FA_RGB(0x4A, 0x3E, 0x34),
     FA_RGB(0x5E, 0x34, 0x2A), FA_RGB(0xF0, 0xE8, 0xD8), FA_RGB(0xA8, 0x98, 0x84), FA_RGB(0x7A, 0x6B, 0x59),
     FA_RGB(0x26, 0x1E, 0x19), FA_RGB(0xD4, 0x84, 0x8C), FA_RGB(0x98, 0x88, 0xA8), FA_RGB(0x10, 0x0C, 0x0A),
     FA_RGB(0x3E, 0x33, 0x2A), FA_RGB(0x52, 0x45, 0x3A)},          /* MUM */
    {FA_RGB(0xFF, 0x8A, 0x6B), FA_RGB(0xFF, 0xFF, 0xFF), FA_RGB(0x00, 0x00, 0x00), FA_RGB(0x1C, 0x18, 0x15),
     FA_RGB(0x0E, 0x0B, 0x09), FA_RGB(0x4A, 0x40, 0x38), FA_RGB(0x38, 0x30, 0x2A), FA_RGB(0x4A, 0x40, 0x38),
     FA_RGB(0x6E, 0x34, 0x26), FA_RGB(0x00, 0x00, 0x00), FA_RGB(0xD8, 0xD0, 0xC4), FA_RGB(0xA0, 0x94, 0x86),
     FA_RGB(0x30, 0x2A, 0x26), FA_RGB(0xFF, 0x9A, 0xA4), FA_RGB(0xC0, 0xB0, 0xD8), FA_RGB(0x00, 0x00, 0x00),
     FA_RGB(0x4A, 0x40, 0x38), FA_RGB(0x66, 0x5A, 0x50)},          /* PALCO */
};
static uint16_t fa_pal[FAC_N] = {                       /* (MUM until the settings are read) */
    FA_RGB(0xC2, 0x60, 0x4C), FA_RGB(0xF0, 0xE8, 0xD8), FA_RGB(0x14, 0x10, 0x0D), FA_RGB(0x2A, 0x22, 0x1C),
    FA_RGB(0x20, 0x1A, 0x15), FA_RGB(0x3E, 0x33, 0x2A), FA_RGB(0x38, 0x2E, 0x26), FA_RGB(0x4A, 0x3E, 0x34),
    FA_RGB(0x5E, 0x34, 0x2A), FA_RGB(0xF0, 0xE8, 0xD8), FA_RGB(0xA8, 0x98, 0x84), FA_RGB(0x7A, 0x6B, 0x59),
    FA_RGB(0x26, 0x1E, 0x19), FA_RGB(0xD4, 0x84, 0x8C), FA_RGB(0x98, 0x88, 0xA8), FA_RGB(0x10, 0x0C, 0x0A),
    FA_RGB(0x3E, 0x33, 0x2A), FA_RGB(0x52, 0x45, 0x3A)};
static uint8_t fa_pal_theme;                             /* the theme fa_pal holds: 0 MUM, 1 PALCO */
static void fa_pal_set(uint32_t th)
{
    uint32_t i;
    th &= 1u;
    if (fa_pal_theme == th)
        return;
    for (i = 0; i < FAC_N; i++)
        fa_pal[i] = FA_THEMES[th][i];
    fa_pal_theme = (uint8_t)th;
}
#define FA_OR (fa_pal[FAC_OR])                            /* the accent: what is selected or on (tab, ring, switch, segment) */
#define FA_WH (fa_pal[FAC_WH])                            /* values, names */
#define FA_CY FA_WH                                      /* (the knobs' values: white now) */
#define FA_BGF (fa_pal[FAC_BGF])                          /* the screen's background */
#define FA_PAN (fa_pal[FAC_PAN])                          /* a panel: the tab bar, a group of switches, a graph */
#define FA_POP (fa_pal[FAC_POP])                          /* a pop-up's background */
#define FA_CARD FA_PAN                                   /* a control's card (the pop-ups' knobs) */
#define FA_EDGE (fa_pal[FAC_EDGE])                        /* a card's edge */
#define FA_TRK (fa_pal[FAC_TRK])                          /* a ring's track, a switch when off */
#define FA_TRKP (fa_pal[FAC_TRKP])                        /* the same on a panel */
#define FA_FILL (fa_pal[FAC_FILL])                        /* under a curve */
#define FA_INK (fa_pal[FAC_INK])                          /* text on the accent */
#define FA_CR FA_WH                                      /* labels in the pop-ups */
#define FA_MU (fa_pal[FAC_MU])                            /* grey text: labels not selected, hints */
#define FA_DIM (fa_pal[FAC_DIM])                          /* a ring not selected, a dotted line */
#define FA_SEP (fa_pal[FAC_SEP])                          /* the foot's rule */
#define FA_RED (fa_pal[FAC_RED])
#define FA_BLUE (fa_pal[FAC_BLUE])
#define FA_BOX (fa_pal[FAC_BOX])
#define FA_LINE (fa_pal[FAC_LINE])
#define FA_RULE (fa_pal[FAC_RULE])
#define FA_NPAGE 7u

static uint8_t fa_page;                                  /* 0..6 */
#if BOARD_SMK37                                          /* the knobs by their SMK-37 names: K2 PRESETS, K3 SELECT, K4 ALGORITHM, the
                                                          * page's four K5..K8; its SCL button SCALE */
#define FA_K14 "K2-K5"
#define FA_K13 "K2-K4"
#define FA_SCL "SCALE"
#define FA_SEL "K6"
#define FA_ALG "K7"
#define FA_PRS "K8"
#define FA_GLO "GLOBE"                                    /* the buttons by their SMK-37 names in the hints */
#define FA_EDT "PARA"
#define FA_SAV "BT"
#else
#define FA_K14 "K1-K4"
#define FA_K13 "K1-K3"
#define FA_SCL "SCL"
#define FA_SEL "SELECT"
#define FA_ALG "ALGO"
#define FA_PRS "PRESETS"
#define FA_GLO "GLO"
#define FA_EDT "EDIT"
#define FA_SAV "SAVE"
#endif
static uint8_t fa_env_last;                              /* ENV: the page it opened last (F.ENV or A.ENV) */
static uint32_t fa_sig_prev = 0xFFFFFFFFu;

static const char *const FA_TAB[FA_NPAGE] = {"CTRL", "OSC", "MIX", "FILT", "F.ENV", "A.ENV", "FX"};
/* Murilo's build (coringao.c, included before fa_buttons): what the screen and the frame need of it */
static int cg_pop(void);
static void cg_draw(void);
static void cg_draw_over(void);
static uint32_t cg_sig(void);
static uint8_t cg_dirty;
static int cg_preset_hook(int32_t s);
static uint8_t fa_track_preset_changed;                   /* fa_track_preset: a new preset came (coringao.c takes it) */

/* ---------------------------------------------------------- colours --- */
static uint16_t fa_mix(uint16_t a, uint16_t b, uint32_t t)   /* a + (b - a) * t / 256 per channel */
{
    uint32_t r = ((a >> 11) * (256u - t) + (b >> 11) * t) >> 8, g = (((a >> 5) & 63u) * (256u - t) + ((b >> 5) & 63u) * t) >> 8,
             bl = ((a & 31u) * (256u - t) + (b & 31u) * t) >> 8;
    return (uint16_t)(r << 11 | g << 5 | bl);
}
static uint16_t fa_bg(int32_t y)                         /* the panel: flat graphite (AURA) */
{
    (void)y;
    return FA_BGF;
}
/* the angle of (dx, dy): 0..1023 for a turn, 0 up, clockwise (about 4 degrees at worst) */
static uint32_t fa_ang(int32_t dx, int32_t dy)
{
    int32_t ax = dx < 0 ? -dx : dx, ay = dy < 0 ? -dy : dy, t, a;
    if (!ax && !ay)
        return 0;
    if (ay >= ax) {                                       /* up / down sectors: 0 .. 128 from the vertical */
        t = ax * 128 / ay;
        a = t;
        if (dy > 0)
            a = 512 - a;                                  /* down: 512 - */
    } else {
        t = ay * 128 / ax;
        a = 256 - t;                                      /* right: 256 - ; */
        if (dy > 0)
            a = 256 + t;
    }
    if (dx < 0)
        a = 1024 - a;
    return (uint32_t)a & 1023u;
}

/* a control's card: a rounded graphite box, its edge amber (2 px) when the cursor is on it */
static void fa_card(int32_t x, int32_t y, int32_t w, int32_t h, int hot)
{
    uint16_t e = hot ? FA_OR : FA_EDGE;
    int32_t b = hot ? 2 : 1;
    cv_rrect(x, y, w, h, -6, e, FA_BGF);
    cv_rrect(x + b, y + b, w - 2 * b, h - 2 * b, -(6 - b), FA_CARD, e);
}
/* a switch (x, y its top left, 30 x 18): amber with the thumb right when on, grey with the thumb left when off; the
 * cursor on it: an amber outline. bg: what lies behind it */
static void fa_pill(int32_t x, int32_t y, int on, int hot, uint16_t bg)
{
    uint16_t tk = bg == FA_PAN ? FA_TRKP : FA_TRK;
    if (hot) {
        cv_rrect(x - 3, y - 3, 36, 24, -8, FA_OR, bg);
        cv_rrect(x - 1, y - 1, 32, 20, -8, bg, FA_OR);
    }
    cv_rrect(x, y, 30, 18, -8, on ? FA_OR : tk, bg);
    cv_rrect(on ? x + 14 : x + 2, y + 2, 14, 14, -7, on ? FA_WH : FA_MU, on ? FA_OR : tk);
}
/* two choices side by side in a grey track, the chosen one an amber pill (MONO | POLY, LP | HP, WHITE | PINK) */
static void fa_seg(int32_t x, int32_t y, int32_t w, int32_t h, const char *a, const char *b, int right, int hot, uint16_t bg)
{
    int32_t hw = (w - 4) / 2, ty = y + (h - AF_X_CAP_H) / 2;
    if (hot) {
        cv_rrect(x - 3, y - 3, w + 6, h + 6, -8, FA_OR, bg);
        cv_rrect(x - 1, y - 1, w + 2, h + 2, -8, bg, FA_OR);
    }
    cv_rrect(x, y, w, h, -8, FA_TRK, bg);
    cv_rrect(right ? x + 2 + hw : x + 2, y + 2, hw, h - 4, -8, FA_OR, FA_TRK);
    cv_text_on(x + 2 + hw / 2 - text_w(&AF_X, a) / 2, ty - AF_X_CAP_Y, &AF_X, a, right ? FA_MU : FA_INK, right ? FA_TRK : FA_OR);
    cv_text_on(x + 2 + hw + hw / 2 - text_w(&AF_X, b) / 2, ty - AF_X_CAP_Y, &AF_X, b, right ? FA_INK : FA_MU, right ? FA_OR : FA_TRK);
}
/* the ring of a knob: a 270 degree arc (bottom left, over the top, to bottom right), w px thick, `on` up to the value and
 * the grey track after it, anti-aliased against bg (2 x 2 samples a pixel). Only the pixels the ring can touch are
 * visited, row by row */
static void fa_ring(int32_t cx, int32_t cy, int32_t r, int32_t w, int32_t ratio, uint16_t on, uint16_t bg)
{
    int32_t x, y, sx, sy, ri = r - w, lit = clamp(ratio, 0, 1000) * 768 / 1000;
    uint16_t tk = bg == FA_PAN ? FA_TRKP : FA_TRK;
    if (cy + r + 1 + cv_oy < 0 || cy - r - 1 + cv_oy >= (int32_t)cv_h)
        return;                                           /* not in this band of the screen */
    for (y = -r; y <= r; y++) {
        int32_t ay = y < 0 ? -y : y, xa = 0;
        while ((xa + 2) * (xa + 2) + (ay + 2) * (ay + 2) < ri * ri)
            xa++;                                         /* |x| < xa: the pixel is inside the hole */
        for (x = -r; x <= r; x++) {
            uint32_t n = 0, a;
            if (x > -xa && x < xa)
                x = xa;
            for (sy = 0; sy < 2; sy++)
                for (sx = 0; sx < 2; sx++) {              /* coverage: 2 x 2 samples, in quarter pixels from the centre */
                    int32_t dx = 4 * x - 1 + 2 * sx, dy = 4 * y - 1 + 2 * sy, d2 = dx * dx + dy * dy;
                    n += d2 <= 16 * r * r && d2 >= 16 * ri * ri;
                }
            if (!n)
                continue;
            a = (fa_ang(x, y) + 1024u - 640u) & 1023u;    /* the pixel's angle from the start (225 degrees) clockwise */
            if (a > 768u)
                continue;
            cv_pset(cx + x, cy + y, fa_mix(bg, (int32_t)a <= lit && lit > 0 ? on : tk, n * 64u));
        }
    }
}

/* ------------------------------------------------------------- text --- */
static int32_t fa_cap_y(const aafont_t *f) { return f == &AF_L ? AF_L_CAP_Y : f == &AF_N ? AF_N_CAP_Y : f == &AF_X ? AF_X_CAP_Y : f == &AF_S ? AF_S_CAP_Y : AF_M_CAP_Y; }
static int32_t fa_cap_h(const aafont_t *f) { return f == &AF_L ? AF_L_CAP_H : f == &AF_N ? AF_N_CAP_H : f == &AF_X ? AF_X_CAP_H : f == &AF_S ? AF_S_CAP_H : AF_M_CAP_H; }
/* text with its capitals starting at row ytop, centred on cx */
static void fa_ctext(int32_t cx, int32_t ytop, const aafont_t *f, const char *s, uint16_t fg)
{
    cv_text_on(cx - text_w(f, s) / 2, ytop - fa_cap_y(f), f, s, fg, fa_bg(ytop));
}
/* text on a pop-up's own background (fa_ctext's antialiasing is against the panel's gradient) */
static void fa_pc_text(int32_t cx, int32_t ytop, const aafont_t *f, const char *s, uint16_t fg, uint16_t bg)
{
    cv_text_on(cx - text_w(f, s) / 2, ytop - fa_cap_y(f), f, s, fg, bg);
}
static void fa_pl_text(int32_t x, int32_t ytop, const aafont_t *f, const char *s, uint16_t fg, uint16_t bg)
{
    cv_text_on(x, ytop - fa_cap_y(f), f, s, fg, bg);
}
static void fa_ltext(int32_t x, int32_t ytop, const aafont_t *f, const char *s, uint16_t fg)
{
    cv_text_on(x, ytop - fa_cap_y(f), f, s, fg, fa_bg(ytop));
}
static void fa_rtext(int32_t xr, int32_t ytop, const aafont_t *f, const char *s, uint16_t fg)
{
    cv_text_r(xr, ytop - fa_cap_y(f), f, s, fg, fa_bg(ytop));
}

/* a polyline of points (x, y in 1/100 of w, h; y up) in the box x, y, w, h */
static void fa_poly(const int16_t *pt, uint32_t n, int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c)
{
    uint32_t i;
    for (i = 0; i + 1u < n; i++)
        cv_line_t(x + pt[2 * i] * w / 100, y + h / 2 - pt[2 * i + 1] * h / 200, x + pt[2 * i + 2] * w / 100,
                  y + h / 2 - pt[2 * i + 3] * h / 200, c, 2);
}
/* the area under fa_poly's line, down to its box's bottom */
static void fa_poly_fill(const int16_t *pt, uint32_t n, int32_t x, int32_t y, int32_t w, int32_t h)
{
    uint32_t i;
    int32_t c;
    for (i = 0; i + 1u < n; i++) {
        int32_t x0 = x + pt[2 * i] * w / 100, y0 = y + h / 2 - pt[2 * i + 1] * h / 200;
        int32_t x1 = x + pt[2 * i + 2] * w / 100, y1 = y + h / 2 - pt[2 * i + 3] * h / 200;
        for (c = x0; c < x1; c++) {
            int32_t yy = y0 + (y1 - y0) * (c - x0) / (x1 - x0);
            if (yy + 2 < y + h + 1)
                cv_rect(c, yy + 2, 1, y + h + 1 - yy - 2, FA_FILL);
        }
    }
}
static const int16_t FA_WAVE[7][26] = {                 /* TRI SHARK SAW SQR PULSE W PULSE N SIN: x 0..100, y -100..100 */
    {0, 0, 25, 100, 75, -100, 100, 0, -1, -1, -1, -1},
    {0, -100, 40, 100, 60, -20, 100, -100, -1, -1, -1, -1},
    {0, 0, 50, 100, 50, -100, 100, 0, -1, -1, -1, -1},
    {0, -100, 0, 100, 50, 100, 50, -100, 100, -100, -1, -1},
    {0, -100, 0, 100, 33, 100, 33, -100, 100, -100, -1, -1},
    {0, -100, 0, 100, 12, 100, 12, -100, 100, -100, -1, -1},
    {0, 0, 8, 50, 17, 87, 25, 100, 33, 87, 42, 50, 50, 0, 58, -50, 67, -87, 75, -100, 83, -87, 92, -50, 100, 0}};  /* SIN: one period, 13 points */
static const uint8_t FA_WAVE_N[7] = {4, 4, 4, 5, 5, 5, 13};

/* ------------------------------------------------------------ scene --- */
static void fa_num(char *s, int32_t ratio)               /* 0..1000 -> "0.0" .. "10.0" */
{
    ratio = clamp(ratio, 0, 1000);
    fmt_int(s, ratio / 100);
    s += str_len(s);
    *s++ = '.';
    *s++ = (char)('0' + ratio % 100 / 10);
    *s = 0;
}

/* a knob's number. AURA Keys (the owner's): a control that holds 0..127 shows that value itself, one more a detent or a
 * fader step, from 0 to 127 (the cutoff and the emphasis too); the others keep what they showed (TUNE's 0.0 .. 10.0, DET's
 * semitones) */
static int fa_is_raw(const fmgf_t *f)
{
    const param_desc_t *d;
    switch (f->kind) {
    case FK_VOL:
    case FK_WHEEL:
        return 1;
    case FK_FREL:
        d = track_desc(TSEL, P_E4);
        return d->fmt != F_ENUM && d->max - d->min == 127;
    case FK_BYTE:
    case FK_GLIDE:
        return f->a != FG_TUNE && f->a != FG_F2 && f->a != FG_F3;
    case FK_PAR:
        d = track_desc(TSEL, f->a);
        return d->fmt != F_ENUM && d->min == 0 && d->max == 127;
    case FK_GLB:
        d = &GP[f->a];
        return d->fmt == F_PCT && d->min == 0 && d->max == 127;
    default:
        return 0;
    }
}
static void fa_val(char *s, int32_t ratio, const fmgf_t *f)
{
    if (f->kind == FK_BYTE && (f->a == FG_F2 || f->a == FG_F3))    /* DET 2 / 3: the signed semitones (fmg_card_at) */
        return;
    if (ratio >= 0 && fa_is_raw(f)) {
        fmt_int(s, (ratio * 127 + 999) / 1000);               /* (the ratio is v * 1000 / 127, rounded down: this gives v back) */
        return;
    }
    if (f->kind == FK_PAR && (f->a == P_E0 || f->a == P_E1))
        return;
    fa_num(s, ratio);
}

/* ------------------------------------------------------------ pages --- */
/* the page's title (its name in FMG_PAGE stays as it was) */
static const char *const FA_TITLE[FA_NPAGE] = {"Controllers", "Oscillators", "Mixer", "Filter", "Filter Contour", "Loudness Contour", "Effects"};
#define FA_KX(i) (30 + (int32_t)(i) * 60)                 /* the four knobs' columns */
#define FA_KY 81                                          /* the knobs' centre row */

/* the tab bar: the seven pages' names always in sight, the page's on an amber pill */
static void fa_tabs(uint32_t pg)
{
    int32_t w[FA_NPAGE], tot = 0, x = 12, ww;
    uint32_t i;
    for (i = 0; i < FA_NPAGE; i++) {
        w[i] = text_w(&AF_X, FA_TAB[i]) + 10;
        tot += w[i];
    }
    cv_rrect(8, 5, 224, 22, -8, FA_PAN, FA_BGF);
    for (i = 0; i < FA_NPAGE; i++) {
        ww = w[i] * 216 / tot;
        if (i == pg)
            cv_rrect(x, 7, ww, 18, -8, FA_OR, FA_PAN);
        cv_text_on(x + ww / 2 - (w[i] - 10) / 2, 13 - AF_X_CAP_Y, &AF_X, FA_TAB[i], i == pg ? FA_INK : FA_MU, i == pg ? FA_OR : FA_PAN);
        x += ww;
    }
}

/* one of the page's four knobs: the ring (amber and thicker when selected), the value inside it, the name under it */
static void fa_knob_ring(uint32_t pg, uint32_t i, int hot)
{
    const char *lb, *un;
    char val[16];
    int32_t ratio, cx = FA_KX(i);
    uint32_t ic;
    const fmgf_t *f = fmg_field(pg, i);
    int32_t n = f->kind == FK_NAME && f->b == FN_RANGE ? 6 : 11, k;
    fmg_card_at(pg, i, -1, &lb, val, &un, &ratio, &ic);
    for (k = 0; k < n; k++)                                /* the dial's scale as it was: 0 5 10 (the cutoff -5 0 +5, the ranges' ends) */
        if (n == 6 ? (k == 0 || k == 5) : (k == 0 || k == 5 || k == 10)) {
            char t[8];
            int32_t ai = (-135 + 270 * k / (n - 1) + 360) % 360 * 1024 / 360, sn = SINE[ai & 1023], cs = SINE[(ai + 256) & 1023];
            if (n == 6)
                str_cpy(t, FMG_RANGE[k], 8);
            else if (fa_is_raw(f))                         /* AURA Keys: the numbers are 0..127 now: the ends and the middle */
                fmt_int(t, k == 0 ? 0 : k == 5 ? 64 : 127);
            else if (f->kind == FK_PAR && f->a == P_E0) {
                t[0] = k == 10 ? '+' : 0;
                fmt_int(t + (k == 10), k - 5);
            } else
                fmt_int(t, k);
            fa_pc_text(cx + sn * 29 / 32768, FA_KY - cs * 29 / 32768 - 3, &AF_X, t, FA_DIM, FA_BGF);
        }
    fa_ring(cx, FA_KY, 21, hot ? 4 : 3, ratio < 0 ? 0 : ratio, hot ? FA_OR : FA_DIM, FA_BGF);
    if (f->kind == FK_NAME && f->b == FN_RANGE)
        str_cpy(val, FMG_RANGE[clamp((int32_t)fmg_byte(f->a), 0, 5)], 16);
    else
        fa_val(val, ratio, f);
    fa_pc_text(cx, FA_KY - AF_S_CAP_H / 2, &AF_S, val, hot ? FA_OR : FA_WH, FA_BGF);
    fa_pc_text(cx, 110, &AF_X, f->lb, hot ? FA_WH : FA_MU, FA_BGF);
    if (pg == 6u)                                          /* FX: the parameter each knob sets (the effect is the name above) */
        fa_pc_text(cx, 122, &AF_X, i == 3u ? "GAIN" : "MIX", FA_DIM, FA_BGF);
}

/* CTRL: the four switches in a panel, two by two, their names at the left; VOICES (MONO | POLY) under it */
static void fa_ctrl_switches(uint32_t cur)
{
    uint32_t i;
    cv_rrect(12, 126, 216, 50, -8, FA_PAN, FA_BGF);
    cv_rect(120, 131, 1, 40, FA_EDGE);
    for (i = 0; i < 4u; i++) {
        const fmgf_t *f = fmg_field(0u, 4u + i);
        int32_t x = (i & 1u) ? 126 : 20, y = (i & 2u) ? 153 : 131;
        int hot = cur == 4u + i;
        fa_pl_text(x, y + 6, &AF_X, f->lb, hot ? FA_WH : FA_MU, FA_PAN);
        fa_pill(x + 64, y, fmg_sw_on(f), hot, FA_PAN);
    }
    fa_seg(12, 182, 216, 21, "MONO", "POLY", TSEL->p[P_VOICE] == V_POLY, cur == 8u, FA_BGF);
}

/* MIXER: each source's switch under its knob, ON / OFF under it; the noise colour (WHITE | PINK) under them */
static void fa_mix_switches(uint32_t cur)
{
    uint32_t i;
    const fmgf_t *nz = fmg_field(2u, 8u);
    cv_rrect(12, 126, 216, 48, -8, FA_PAN, FA_BGF);
    for (i = 0; i < 4u; i++) {
        const fmgf_t *f = fmg_field(2u, 4u + i);
        int on = fmg_sw_on(f);
        fa_pill(FA_KX(i) - 15, 132, on, cur == 4u + i, FA_PAN);
        fa_pc_text(FA_KX(i), 159, &AF_X, on ? "ON" : "OFF", on ? FA_WH : FA_MU, FA_PAN);
    }
    fa_pl_text(14, 189, &AF_X, "NOISE COLOR", cur == 8u ? FA_WH : FA_MU, FA_BGF);
    fa_seg(110, 182, 118, 21, "WHITE", "PINK", fmg_sw_on(nz), cur == 8u, FA_BGF);
}

/* OSC: the three waveforms under their oscillators, DET 3 at the right: each in a panel, amber edged when selected */
static void fa_osc_boxes(uint32_t cur)
{
    static const char *const WV[7] = {"TRI", "SHARK", "SAW", "SQR", "PULSE W", "PULSE N", "SIN"};
    const char *lb, *un;
    char val[16];
    int32_t ratio;
    uint32_t j, ic;
    for (j = 0; j < 4u; j++) {
        int32_t cx = FA_KX(j), x = cx - 26;
        int hot = cur == 4u + j;
        if (hot) {
            cv_rrect(x, 126, 52, 70, -8, FA_OR, FA_BGF);
            cv_rrect(x + 2, 128, 48, 66, -7, FA_PAN, FA_OR);
        } else
            cv_rrect(x, 126, 52, 70, -8, FA_PAN, FA_BGF);
        if (j < 3u) {
            int32_t w = clamp((int32_t)fmg_byte(FG_W1 + j), 0, 6);
            fa_poly(FA_WAVE[w], FA_WAVE_N[w], x + 7, 136, 38, 30, hot ? FA_OR : FA_WH);
            fa_pc_text(cx, 179, &AF_X, WV[w], hot ? FA_WH : FA_MU, FA_PAN);
        } else {                                           /* DET 3: a small ring, its value under it */
            const fmgf_t *f = fmg_field(1u, 7u);
            fmg_card_at(1u, 7u, -1, &lb, val, &un, &ratio, &ic);
            fa_pc_text(cx, 133, &AF_X, f->lb, hot ? FA_WH : FA_MU, FA_PAN);
            fa_ring(cx, 158, 13, hot ? 4 : 3, ratio < 0 ? 0 : ratio, hot ? FA_OR : FA_DIM, FA_PAN);
            fa_val(val, ratio, f);
            fa_pc_text(cx, 179, &AF_S, val, hot ? FA_OR : FA_WH, FA_PAN);
        }
    }
}

/* FILT: LP | HP and FILT. MOD on a row, the ladder's response in a panel under them */
static void fa_filt_row(uint32_t cur)
{
    const fmgf_t *f = fmg_field(3u, 5u);
    fa_seg(12, 122, 86, 21, "LP", "HP", (fmg_byte(FG_SW2) & FT_HP) != 0u, cur == 4u, FA_BGF);
    fa_pl_text(116, 129, &AF_X, f->lb, cur == 5u ? FA_WH : FA_MU, FA_BGF);
    fa_pill(196, 123, fmg_sw_on(f), cur == 5u, FA_BGF);
}

static void fa_graph(uint32_t pg)
{
    int32_t k[4], x, i;
    uint32_t j;
    int16_t pt[12];
    const char *lb, *un;
    char val[16];
    uint32_t ic;
    int32_t ratio;
    for (j = 0; j < 4u; j++) {
        fmg_card_at(pg, j, -1, &lb, val, &un, &ratio, &ic);
        k[j] = ratio < 0 ? 0 : ratio;                       /* 0..1000 */
    }
    if (pg == 3u) {                                         /* the ladder's response: FMINI_GRAPH (LP) or FMINI_GRAPH_HP, the cutoff's singing pitch moving across it */
        const int16_t (*T)[73] = (fmg_byte(FG_SW2) & FT_HP) ? FMINI_GRAPH_HP : FMINI_GRAPH;
        const int32_t gx = 24, gw = 192;                    /* the drawing's left edge and width */
        int32_t fo = FMINI_CUT[clamp((int32_t)TSEL->p[P_E0], 0, 127)], e = clamp((int32_t)TSEL->p[P_E1], 0, 127), er, ef, px = 0, py = 0, xs;
        cv_rrect(12, 144, 216, 61, -8, FA_PAN, FA_BGF);
        er = e >= 120 ? 15 : e >> 3;                        /* between two of the table's 17 emphasis rows (0, 8 .. 120, 127) */
        ef = e >= 120 ? (e - 120) * 256 / 7 : (e & 7) * 32;
        xs = gx + (fo - 24 * 16) * gw / (112 * 16);         /* the singing pitch: a dotted line (the screen: MIDI 24 .. 136) */
        if (xs >= gx && xs <= gx + gw)
            for (i = 0; i < 52; i += 4)
                cv_pset(xs, 151 + i, FA_DIM);
        for (i = 0; i <= gw; i += 2) {
            int32_t c = (((24 * 16 + i * (112 * 16) / gw) - fo) * 256 / 24) + 48 * 256, ix, fr, a, b, db, y;
            c = clamp(c, 0, 71 * 256);
            ix = c >> 8;
            fr = c & 255;
            a = T[er][ix] + (((T[er][ix + 1] - T[er][ix]) * fr) >> 8);
            b = T[er + 1][ix] + (((T[er + 1][ix + 1] - T[er + 1][ix]) * fr) >> 8);
            db = (a + (((b - a) * ef) >> 8)) / 8;
            y = 202 - (clamp(db, -50, 30) + 50) * 5 / 8;    /* -50 .. +30 dB over 50 rows (152 .. 202), as the original */
            x = gx + i;
            if (y + 2 < 203)
                cv_rect(x, y + 2, 2, 203 - y - 2, FA_FILL); /* the area under the response */
            if (i)
                cv_line_t(px, py, x, y, FA_OR, 2);
            px = x;
            py = y;
        }
        fa_pl_text(22, 148, &AF_X, (fmg_byte(FG_SW2) & FT_HP) ? "24 DB/OCT LADDER HIGH PASS" : "24 DB/OCT LADDER LOW PASS", FA_MU, FA_PAN);
    } else {                                                /* a contour: attack, decay, sustain, release */
        /* the RELEASE (k[3]) is the release's length: 5..27 of the 100 units (the same scale as the DECAY's 5..35) */
        int32_t a = 5 + k[0] * 25 / 1000, dd = 5 + k[1] * 30 / 1000, su = k[2] * 2 / 10 - 100, rl = 5 + k[3] * 22 / 1000;
        cv_rrect(12, 126, 216, 78, -8, FA_PAN, FA_BGF);
        pt[0] = 0; pt[1] = -100;
        pt[2] = (int16_t)a; pt[3] = 100;
        pt[4] = (int16_t)(a + dd); pt[5] = (int16_t)su;
        pt[6] = (int16_t)(a + dd + 16); pt[7] = (int16_t)su;
        pt[8] = (int16_t)(a + dd + 16 + rl); pt[9] = -100;
        {   int32_t tot = pt[8] > 100 ? pt[8] : 100;    /* over 100 units (a long release): the whole curve narrows to fit */
            fa_poly_fill(pt, 5, 22, 134, 196 * 100 / tot, 46);
            fa_poly(pt, 5, 22, 134, 196 * 100 / tot, 46, FA_OR);
        }
        fa_pl_text(22, 191, &AF_X, "ATTACK DECAY SUSTAIN RELEASE", FA_MU, FA_PAN);
    }
}

/* a 3 x 5 pixel font for the faders' small labels (A..Z): three bits a row, the top row first */
static const uint16_t FA_TINY[26] = {
    0x2BED, 0x6BAE, 0x3923, 0x6B6E, 0x79A7, 0x79A4, 0x396B, 0x5BED, 0x7497, 0x126A, 0x5BAD, 0x4927, 0x5FED,
    0x6B6D, 0x2B6A, 0x6BA4, 0x2B73, 0x6BAD, 0x388E, 0x7492, 0x5B6F, 0x5B6A, 0x5BFD, 0x5AAD, 0x5A92, 0x72A7,
};
/* the 4..5 x 6 glyphs of the letters the faders use (a '#' is ink), top row first; other letters: the 3 x 5 font above */
static const char *const FA_TINY6[][7] = {
    {"A", ".##.", "#..#", "#..#", "####", "#..#", "#..#"},
    {"C", ".###", "#...", "#...", "#...", "#...", ".###"},
    {"D", "###.", "#..#", "#..#", "#..#", "#..#", "###."},
    {"E", "####", "#...", "###.", "#...", "#...", "####"},
    {"I", "###", ".#.", ".#.", ".#.", ".#.", "###"},
    {"M", "#...#", "##.##", "#.#.#", "#...#", "#...#", "#...#"},
    {"N", "#..#", "##.#", "##.#", "#.##", "#.##", "#..#"},
    {"O", ".##.", "#..#", "#..#", "#..#", "#..#", ".##."},
    {"R", "###.", "#..#", "###.", "#.#.", "#..#", "#..#"},
    {"T", "#####", "..#..", "..#..", "..#..", "..#..", "..#.."},
    {"Y", "#...#", "#...#", ".#.#.", "..#..", "..#..", "..#.."},
};
static int32_t fa_tiny_w(char ch)
{
    uint32_t k;
    for (k = 0; k < NELEM(FA_TINY6); k++)
        if (FA_TINY6[k][0][0] == ch)
            return (int32_t)str_len(FA_TINY6[k][1]);
    return 3;
}
static void fa_tiny_text(int32_t cx, int32_t y, const char *s, uint16_t fg)
{
    int32_t w = -1, x, r, c;
    const char *p;
    for (p = s; *p; p++)
        w += fa_tiny_w(*p) + 1;
    x = cx - w / 2;
    for (p = s; *p; p++) {
        uint32_t k;
        int32_t gw = fa_tiny_w(*p);
        for (k = 0; k < NELEM(FA_TINY6); k++)
            if (FA_TINY6[k][0][0] == *p) {
                for (r = 0; r < 6; r++)
                    for (c = 0; c < gw; c++)
                        if (FA_TINY6[k][1 + r][c] == '#')
                            cv_pset(x + c, y + r, fg);
                break;
            }
        if (k == NELEM(FA_TINY6) && *p >= 'A' && *p <= 'Z') {
            uint32_t g = FA_TINY[*p - 'A'];
            for (r = 0; r < 5; r++)
                for (c = 0; c < 3; c++)
                    if ((g >> (14 - (r * 3 + c))) & 1u)
                        cv_pset(x + c, y + r, fg);
        }
        x += gw + 1;
    }
}

/* the minimal horizontal fader of the FX page (DECAY / TIME / RATE / TONE): a small label, a thin track filled up to
 * the value, the value below */
static void fa_fader(uint32_t pg, uint32_t i, int32_t cx, int hot)
{
    const char *lb, *un;
    char val[16];
    int32_t ratio, x = cx - 22, y = 168, fw;
    uint32_t ic;
    const fmgf_t *f = fmg_field(pg, i);
    fmg_card_at(pg, i, -1, &lb, val, &un, &ratio, &ic);
    fw = (ratio < 0 ? 0 : ratio) * 42 / 1000;
    if (hot)
        cv_frame(x - 3, y - 4, 50, 15, FA_OR);
    cv_rect(x, y, 44, 7, FA_LINE);
    cv_rect(x + 1, y + 1, 42, 5, FA_BOX);
    cv_rect(x + 1, y + 1, fw, 5, FA_OR);
    cv_rect(x + 1 + fw - (fw > 1 ? 1 : 0), y - 1, 2, 9, FA_WH);     /* the cap */
    fa_tiny_text(cx, 152, lb, hot ? FA_OR : FA_MU);
    if (f->kind != FK_NAME && (f->kind != FK_GLB || GP[f->a].fmt == F_PCT))
        fa_val(val, ratio, f);
    else if (f->a == G_CRATE)                              /* RATE in Hz */
        str_cpy(val + str_len(val), "Hz", 4);
    fa_ctext(cx, 186, &AF_S, val, FA_OR);
}

/* one knob of an FX pop-up: a scale of ticks, the dial and its pointer, the label above and the value below */
static void fa_pop_knob(uint32_t pg, uint32_t i, int32_t cx, int32_t cy, int hot)
{
    const char *lb, *un;
    char val[16];
    int32_t ratio;
    uint32_t ic;
    const fmgf_t *f = fmg_field(pg, i);
    fmg_card_at(pg, i, -1, &lb, val, &un, &ratio, &ic);
    fa_card(cx - 25, cy - 42, 50, 86, hot);
    fa_pc_text(cx, cy - 35, &AF_X, f->lb, hot ? FA_WH : FA_MU, FA_CARD);
    fa_ring(cx, cy - 4, 16, hot ? 4 : 3, ratio < 0 ? 0 : ratio, hot ? FA_OR : FA_DIM, FA_CARD);
    if (f->kind == FK_PAR || (f->kind == FK_GLB && GP[f->a].fmt == F_PCT))
        fa_val(val, ratio, f);
    fa_pc_text(cx, cy + 22, &AF_S, val, hot ? FA_OR : FA_WH, FA_CARD);
}
static void fa_fx_dialog(void)
{
    uint32_t pg = 7u + fmg_fx, i;
    cv_rrect(10, 42, 220, 164, -7, FA_OR, FA_BGF);
    cv_rrect(12, 44, 216, 160, -6, FA_BGF, FA_OR);
    fa_ctext(120, 51, &AF_S, FMG_PAGE[pg].name, FA_OR);
    for (i = 0; i < 4u; i++)
        fa_pop_knob(pg, i, 41 + (int32_t)i * 53, 112, fmg_cur[pg] == i);
    fa_ctext(120, 190, &AF_X, fmg_fx == 2u ? FA_K14 "  " FA_SCL "=TAP  FX=NEXT" : FA_K14 "  " FA_SEL "  " FA_ALG "  FX=NEXT", FA_MU);
}

/* ------------------------------------------------------- presets --- */
static uint8_t fa_base;                                   /* the factory patch last loaded (0..199): the one PRESETS goes on from, edited or not (an edit makes SLOT OWN) */
/* 1.14.1: no user bank. The 200 slots are the presets, all of them the same way (000..199, all factory patches, then
 * whatever was saved): PRESETS walks them, SAVE writes one (fmini_bank.c) */
static int fa_on_user(void) { return 0; }                 /* (kept for the callers: a track is never on a user preset now) */
/* the slot number on the screen: three digits, 000..199 */
static void fa_slot_num(char *l, uint32_t k)
{
    l[0] = (char)('0' + (k / 100u) % 10u);
    l[1] = (char)('0' + (k / 10u) % 10u);
    l[2] = (char)('0' + k % 10u);
    l[3] = 0;
}

/* SAVE: a small dialog. PRESETS picks the slot U01..U32, SELECT moves along the name and ALGORITHM changes the letter,
 * SAVE writes it, any page button cancels */
static uint8_t fa_sv;                                     /* 1: the dialog is open */
static uint8_t fa_sv_conf, fa_sv_yes;                     /* 1: the OVERWRITE question is up; yes: ALGORITHM put it on YES (NO by default) */
static uint8_t fa_sv_slot, fa_sv_pos;
static char fa_sv_name[13];
static uint32_t fa_msg_until;                             /* "SAVED U05" shown until fm1_ms passes this */
static char fa_msg[16];
static const char FA_CH[] = " ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-";

static uint32_t fa_sv_n(void)                             /* AURA Keys: the SAVE dialog's slots, the presets and one NEW */
{
    uint32_t n = fb_count();
    return n < FMINI_NSLOT ? n + 1u : n;
}
static uint32_t fa_cur_slot(void)                         /* the slot the track plays (OWN: the patch it came from) */
{
    const track_t *t = TSEL;
    return t->p[P_E7] >= 0 && t->p[P_E7] < (int32_t)FMINI_NSLOT ? (uint32_t)t->p[P_E7] : fa_base % FMINI_NSLOT;
}
static void fa_sv_fill(void)                              /* the playing slot's name, when the dialog opens (another slot
                                                           * picked keeps it: 2.5.1) */
{
    str_cpy(fa_sv_name, ENGINES[ENGI_FMINI]->presets[fa_sv_slot].name, 13);
}
static void fa_sv_open(void)
{
    fa_sv = 1;
    fa_sv_conf = 0;
    fa_sv_pos = 0;
    fa_sv_slot = (uint8_t)fa_cur_slot();                  /* the slot being played: SAVE overwrites it */
    fa_sv_fill();
}
static void fa_say(const char *a, uint32_t k)
{
    char l[4];
    fa_slot_num(l, k);
    str_cpy(fa_msg, a, 9);
    str_cpy(fa_msg + str_len(fa_msg), l, 4);
    fa_msg_until = fm1_ms + 1500u;
}
static uint8_t fa_last_user;
static int fa_save_slot(uint32_t k, const char *name);    /* (below: the track's sound into slot k) */
static void fa_sv_do(void)
{
    uint32_t k = fa_sv_slot, n = str_len(fa_sv_name);
    int rc;
    fa_sv_conf = 0;
    while (n && fa_sv_name[n - 1u] == ' ')                /* no trailing blanks */
        fa_sv_name[--n] = 0;
    rc = fa_save_slot(k, fa_sv_name);
    fa_sv = 0;
    if (rc == 0) {
        TSEL->p[P_E7] = (int16_t)k;                       /* the track now plays the slot it saved */
        fa_base = (uint8_t)k;
        fa_say("SAVED ", k);
    } else
        str_cpy(fa_msg, "SAVE ERROR", 16), fa_msg_until = fm1_ms + 1500u;
    ui.force = 1;
}
static void fa_sv_press(void)                             /* SAVE in the dialog: the question, then YES writes / NO goes back */
{
    if (!fa_sv_conf && fa_sv_slot >= fb_count()) {      /* AURA Keys: a NEW slot loses nothing, no question */
        fa_sv_do();
        return;
    }
    if (!fa_sv_conf) {
        fa_sv_conf = 1;
        fa_sv_yes = 0;
        ui.force = 1;
        return;
    }
    if (fa_sv_yes)
        fa_sv_do();
    else {
        fa_sv_conf = 0;
        ui.force = 1;
    }
}
static int fa_msg_on(void) { return fa_msg_until && (int32_t)(fm1_ms - fa_msg_until) < 0; }

static void fa_dialog(void)
{
    uint32_t k = fa_sv_slot, i;
    char l[4];
    const uint16_t bgd = FA_POP;
    cv_rect(10, 26, 220, 188, FA_OR);
    cv_rect(12, 28, 216, 184, bgd);
    fa_slot_num(l, k);
    fa_pc_text(120, 36, &AF_M, "SAVE PRESET", FA_CR, bgd);
    fa_pl_text(22, 62, &AF_L, l, FA_OR, bgd);                    /* a preset: SAVE replaces it; AURA Keys: past the list, NEW */
    if (k >= fb_count())
        fa_pl_text(22 + text_w(&AF_L, l) + 10, 70, &AF_M, "NEW", FA_CR, bgd);
    else
        fa_pl_text(22 + text_w(&AF_L, l) + 10, 70, &AF_M, "OVERWRITE", FA_RED, bgd);
    {   int32_t x = 20;                                   /* the name, letter by letter (each cell as wide as its letter), the cursor underlined */
        for (i = 0; i < 12u; i++) {
            char c[2] = {fa_sv_name[i] ? fa_sv_name[i] : ' ', 0};
            int32_t w = text_w(&AF_L, c), cw = c[0] == ' ' ? text_w(&AF_L, "M") : w;
            cv_rect(x, 118, cw, 1, i == fa_sv_pos ? FA_OR : FA_LINE);
            if (i == fa_sv_pos)
                cv_rect(x, 119, cw, 1, FA_OR);
            if (c[0] != ' ')
                fa_pl_text(x + (cw - w) / 2, 100, &AF_L, c, i == fa_sv_pos ? FA_OR : FA_CR, bgd);
            x += cw;
        }
    }
    fa_pc_text(120, 146, &AF_S, FA_PRS " SLOT   " FA_SEL "/" FA_ALG " NAME", FA_MU, bgd);
    fa_pc_text(120, 170, &AF_S, FA_SAV " = NEXT   ANY PAGE = CANCEL", FA_MU, bgd);
}

/* SAVE again: the question. NO is the default; ALGORITHM turns it to YES, SAVE on YES writes the slot, SAVE on NO
 * goes back to the name */
static void fa_confirm_dialog(void)
{
    const uint16_t bgd = FA_POP;
    char l[4], nm[24];
    const aafont_t *f = &AF_L;
    uint32_t i;
    static const int32_t BX[2] = {34, 126};              /* NO, YES: the boxes */
    static const char *const BL[2] = {"NO", "YES"};
    /* the preset that would be lost: the slot's number and its name as it is now, as large as OVERWRITE? (2.5.1, the
     * owner's); a name too wide for the line drops the number, then takes the next size */
    fa_slot_num(l, fa_sv_slot);
    str_cpy(nm, l, 24);
    str_cpy(nm + str_len(nm), " ", 24 - str_len(nm));
    str_cpy(nm + str_len(nm), ENGINES[ENGI_FMINI]->presets[fa_sv_slot].name, 24 - str_len(nm));
    if (text_w(f, nm) > 208)
        str_cpy(nm, ENGINES[ENGI_FMINI]->presets[fa_sv_slot].name, 24);
    if (text_w(f, nm) > 208)
        f = &AF_N;
    cv_rect(10, 46, 220, 148, FA_OR);
    cv_rect(12, 48, 216, 144, bgd);
    fa_pc_text(120, 56, &AF_L, "OVERWRITE?", FA_RED, bgd);
    fa_pc_text(120, f == &AF_L ? 90 : 94, f, nm, FA_CR, bgd);
    for (i = 0; i < 2u; i++) {
        uint8_t sel = (i == 1u) == (fa_sv_yes != 0);
        cv_rect(BX[i], 130, 80, 36, sel ? FA_OR : FA_LINE);
        if (!sel)
            cv_rect(BX[i] + 2, 132, 76, 32, bgd);
        fa_pc_text(BX[i] + 40, 139, &AF_L, BL[i], sel ? bgd : FA_CR, bgd);
    }
    fa_pc_text(120, 176, &AF_S, FA_ALG ": YES / NO   " FA_SAV ": OK", FA_MU, bgd);
}

/* RESTORE: the editor asks to write all the presets. NO is the default; ALGORITHM turns it to YES, SAVE on YES accepts
 * (then the progress), SAVE on NO or a page button refuses */
static void fa_restore_dialog(void)
{
    const uint16_t bgd = FA_POP;
    static const int32_t BX[2] = {34, 126};              /* NO, YES: the boxes */
    static const char *const BL[2] = {"NO", "YES"};
    uint32_t i;
    cv_rect(10, 40, 220, 160, FA_OR);
    cv_rect(12, 42, 216, 156, bgd);
    /* what it is about: a backup (all 200 presets), one preset's reset, or every factory preset's */
    {
        char q[24] = "ALL PRESETS";                   /* (AURA Keys: the 200 slots, empty ones too) */
        const char *top = fb_rs_k == FB_RS_ALL ? "RESET ALL" : fb_rs_k == FB_NSLOT ? "OVERWRITE" : "RESET";
        if (fb_rs_k < FB_NSLOT) {
            str_cpy(q, "PRESET ", 24);
            fa_slot_num(q + 7, fb_rs_k);
        } else if (fb_rs_k == FB_RS_ALL)
            str_cpy(q, "28 FACTORY", 24);               /* AURA Keys: 000..027 */
        if (fb_rs == FB_RS_OK) {                          /* accepted: the device is writing (a backup) or has reset */
            fa_pc_text(120, 84, &AF_L, fb_rs_k == FB_NSLOT ? "RESTORING" : "RESETTING", FA_OR, bgd);
            fa_pc_text(120, 124, &AF_M, q, FA_CR, bgd);
            fa_pc_text(120, 170, &AF_S, "DO NOT TURN OFF", FA_MU, bgd);
            return;
        }
        str_cpy(q + str_len(q), "?", 2);
        fa_pc_text(120, 52, &AF_L, top, FA_RED, bgd);
        fa_pc_text(120, 92, &AF_M, q, FA_CR, bgd);
    }
    for (i = 0; i < 2u; i++) {
        uint8_t sel = (i == 1u) == (fb_rs_yes != 0);
        cv_rect(BX[i], 118, 80, 36, sel ? FA_OR : FA_LINE);
        if (!sel)
            cv_rect(BX[i] + 2, 120, 76, 32, bgd);
        fa_pc_text(BX[i] + 40, 127, &AF_L, BL[i], sel ? bgd : FA_CR, bgd);
    }
    fa_pc_text(120, 176, &AF_S, FA_ALG ": YES / NO   " FA_SAV ": OK", FA_MU, bgd);
}

/* AURA KEYS: the tempo goes one BPM per click of ALGORITHM (the original's slowest turn was two, so 171 could not be
 * reached from 170). A faster turn keeps the original's acceleration. Only the tempo's step: nothing of the sound */
static int32_t fa_bpm_step(int32_t s)
{
    int32_t a = fmg_acc(EN_ALGO, s, 200), m = a < 0 ? -a : a, n = s < 0 ? -s : s;
    return m <= 2 * n ? s : a;
}
/* ARP: a pop-up like SAVE's. KNOB 1..4 are MODE, RATE, OCT, GATE; SELECT picks a line (the fifth is the tempo) and
 * ALGORITHM changes it; ARP again, HOME or a page button closes it. The arpeggio goes on after closing */
static uint8_t fa_ar;                                     /* 1: the pop-up is open */
static uint8_t fa_ar_row;                                 /* 0 MODE, 1 RATE, 2 OCT, 3 GATE, 4 HOLD, 5 BPM */
#define FA_AR_N 6u
static const uint8_t FA_AR_ID[5] = {P_AMODE, P_ARATE, P_AOCT, P_AGATE, P_AHOLD};
static const char *const FA_AR_LB[FA_AR_N] = {"MODE", "RATE", "OCTAVES", "GATE", "HOLD", "TEMPO"};

static void fa_ar_turn(uint32_t row, int32_t s)
{
    track_t *t = TSEL;
    if (row < 5u) {
        const param_desc_t *d = track_desc(t, FA_AR_ID[row]);
        int16_t *vp = &t->p[FA_AR_ID[row]];
        *vp = (int16_t)param_turn(d, *vp, s);
        motion_capture(t, FA_AR_ID[row], *vp);
        ml_knob(t, FA_AR_ID[row]);
    } else {
        song.g[G_BPM] = (int16_t)clamp(song.g[G_BPM] + fa_bpm_step(s), GP[G_BPM].min, GP[G_BPM].max);
        fmg_tempo_sync();
    }
}
/* a pop-up's frame: the orange border, the title (the same size for every pop-up) */
static void fa_frame(const char *title)
{
    cv_rect(10, 24, 220, 186, FA_OR);
    cv_rect(12, 26, 216, 182, FA_POP);
    fa_ctext(120, 36, &AF_M, title, FA_CR);
}
/* a line of a pop-up: the label on the left, the value on the right, the highlight under the chosen one */
static void fa_line(int32_t y, const char *lb, const char *val, int hot)
{
    if (hot)
        cv_rect(16, y - 5, 208, 21, FA_RGB(0x33, 0x29, 0x22));
    fa_ltext(22, y, &AF_M, lb, hot ? FA_OR : FA_CR);
    fa_rtext(218, y, &AF_M, val, hot ? FA_OR : FA_CR);
}
static void fa_ar_dialog(void)
{
    const track_t *t = TSEL;
    uint32_t i;
    fa_frame("ARPEGGIATOR");
    for (i = 0; i < FA_AR_N; i++) {
        char val[16];
        const char *un;
        if (i < 5u)
            param_format(track_desc(t, FA_AR_ID[i]), t->p[FA_AR_ID[i]], val, &un);
        else
            fmt_int(val, song.g[G_BPM]);
        fa_line(62 + (int32_t)i * 22, FA_AR_LB[i], val, i == fa_ar_row);
    }
    fa_ctext(120, 196, &AF_S, FA_SEL "  " FA_ALG "  " FA_K14 "  ARP=CLOSE", FA_MU);
}

/* the ARP button: a tap turns it on / off (on another screen, while it is on, a tap only opens the pop-up); held HOLD on / off.
 * The pop-up stays open until it is closed: no timeout */
static uint8_t fa_arp_down, fa_arp_done, fa_ar_last = 1;
/* SEQ held (as ARP's HOLD): the sequencer's settings pop-up, MODE RATE GATE TEMPO (the TEMPO row: TAP TEMPO). A tap on
 * the SEQ button is the sequence pop-up as before (the grid); the hold is decided on release (fa_seq_done: it was one) */
static uint8_t fa_sc;                                     /* 1: the settings pop-up is open */
static uint8_t fa_sc_row;                                 /* 0 MODE, 1 RATE, 2 GATE, 3 TEMPO */
#define FA_SC_N 4u
static const uint8_t FA_SC_ID[3] = {P_SMODE, P_SDIV, P_SGATE};
static const char *const FA_SC_LB[FA_SC_N] = {"MODE", "RATE", "GATE", "TEMPO"};
static uint8_t fa_seq_down, fa_seq_done;
static uint32_t fa_seq_t0;
static uint32_t fa_arp_t0;

/* ----------------------------------------------------------- SEQ --- */
/* SEQ: a pop-up with the 64 slots of a sequence of up to 64 notes. REC (it lights) records the notes you play into the
 * next slots (a take of 64 ends by itself; REC again ends it); while it records, SELECT right leaves a rest and SELECT left
 * goes back one slot and empties it (fa_seq_rest). PLAY / STOP plays the loop at the TEMPO (ALGORITHM changes it); the
 * slot playing is lit, and so are the keys of the notes that sound. The steps are the track's own */
static uint8_t fa_sq;                                     /* 1: the pop-up is open */
static uint8_t fa_sq_rec;                                 /* REC armed */
static uint8_t fa_sq_cur;                                 /* the slot the next note goes into */
static uint8_t fa_sq_fresh;                               /* armed, nothing played yet: the old take is still there */
static uint32_t fa_sq_blink(void) { return fa_sq_rec ? (fm1_ms >> 8) & 1u : 0u; }
static uint32_t fa_sq_title_until;                        /* SEQ opened: the word SEQUENCER shows over the grid for 0.5 s */
static int fa_sq_title_on(void) { return fa_sq_title_until && (int32_t)(fm1_ms - fa_sq_title_until) < 0; }
static uint8_t fa_rec_down, fa_rec_done;                  /* REC held: the tap is due on release; HOLD REC TO CLEAR done */
static uint32_t fa_rec_t0;

/* HOLD REC TO CLEAR: the 64 steps go empty; the REC lamp keeps its state */
static void fa_seq_clear(void)
{
    uint32_t i;
    for (i = 0; i < NSTEP; i++)
        memset(&trk[0].step[i], 0, sizeof trk[0].step[i]);
    fa_sq_cur = 0;
    fa_sq_fresh = 1;
}

/* TAP TEMPO (over the ARP or SEQ pop-up): the BPM in big type, EDIT taps it (the EDIT lamp blinks at the tempo);
 * ALGORITHM turns the tempo; SELECT, a knob or any other button closes it (and that press does nothing else) */
static uint8_t fa_tp;                                     /* 1: the TAP TEMPO pop-up is open */
#define FA_TP_N 5u                                        /* the taps averaged: the last five (four beats) */
static uint32_t fa_tp_ts[FA_TP_N];                        /* the times of the taps of this measurement, the last one last */
static uint32_t fa_tp_n;                                  /* their number (0 at the start: the first tap sets no tempo) */
static void fa_tp_begin(void)
{
    fa_tp = 1;
    fa_tp_n = 0;
}
static void fa_tp_turn(int32_t s)
{
    song.g[G_BPM] = (int16_t)clamp(song.g[G_BPM] + fa_bpm_step(s), GP[G_BPM].min, GP[G_BPM].max);
    fmg_tempo_sync();
}
/* the tempo is the mean beat of the taps of this measurement: from the first two taps on, the span of the last five
 * (or fewer) over its beats, so one early or late tap moves it little. A tap less than 250 ms after the last is a
 * bounce (no tap); one more than 1500 ms after it starts a new measurement (40..240 BPM is what counts) */
static void fa_tp_tap(void)
{
    uint32_t now = fm1_ms, span, beats, k;
    if (fa_tp_n) {
        uint32_t dt = now - fa_tp_ts[fa_tp_n - 1u];
        if (dt < 250u)
            return;
        if (dt > 1500u)
            fa_tp_n = 0;
    }
    if (fa_tp_n == FA_TP_N) {                             /* full: the oldest tap goes */
        for (k = 1; k < FA_TP_N; k++)
            fa_tp_ts[k - 1u] = fa_tp_ts[k];
        fa_tp_n--;
    }
    fa_tp_ts[fa_tp_n++] = now;
    if (fa_tp_n < 2u)
        return;
    span = now - fa_tp_ts[0];
    beats = fa_tp_n - 1u;                                 /* the intervals: each one a beat */
    song.g[G_BPM] = (int16_t)clamp((int32_t)((60000u * beats + span / 2u) / span), GP[G_BPM].min, GP[G_BPM].max);
    fmg_tempo_sync();
}
static void fa_tp_draw(void)
{
    char b[8];
    cv_rect(26, 60, 188, 112, FA_OR);
    cv_rect(28, 62, 184, 108, FA_POP);
    fmt_int(b, song.g[G_BPM]);
    fa_ctext(120, 70, &AF_L, b, FA_OR);
    fa_ctext(120, 108, &AF_S, "BPM", FA_MU);
    fa_ctext(120, 136, &AF_S, "TAP TEMPO: button " FA_EDT, FA_CR);
    fa_ctext(120, 153, &AF_X, FA_ALG "=TEMPO  OTHER KEY=CLOSE", FA_MU);
}
/* the SEQ settings pop-up: ALGORITHM turns the line SELECT picked; the TEMPO line opens TAP TEMPO (as the ARP's) */
static void fa_sc_turn(uint32_t row, int32_t s)
{
    track_t *t = TSEL;
    if (row < 3u) {
        const param_desc_t *d = track_desc(t, FA_SC_ID[row]);
        int16_t *vp = &t->p[FA_SC_ID[row]];
        *vp = (int16_t)param_turn(d, *vp, s);
        motion_capture(t, FA_SC_ID[row], *vp);
        ml_knob(t, FA_SC_ID[row]);
    } else {
        fa_tp_turn(s);
    }
}
static void fa_sc_dialog(void)
{
    const track_t *t = TSEL;
    uint32_t i;
    fa_frame("SEQUENCER");
    for (i = 0; i < FA_SC_N; i++) {
        char val[16];
        const char *un;
        if (i < 3u)
            param_format(track_desc(t, FA_SC_ID[i]), t->p[FA_SC_ID[i]], val, &un);
        else
            fmt_int(val, song.g[G_BPM]);
        fa_line(70 + (int32_t)i * 28, FA_SC_LB[i], val, i == fa_sc_row);
    }
    fa_ctext(120, 196, &AF_S, FA_SEL "  " FA_ALG "  " FA_K13 "  SEQ=CLOSE", FA_MU);
}

static void fa_seq_note(track_t *t, uint32_t note)
{
    step_t *s;
    uint32_t i;
    if (!fa_sq_rec || t != &trk[0] || note > 127u)
        return;
    if (fa_sq_fresh) {                                    /* the first note of a take: the old one goes */
        for (i = 0; i < NSTEP; i++)
            memset(&t->step[i], 0, sizeof t->step[i]);
        fa_sq_fresh = 0;
        fa_sq_cur = 0;
    }
    if (fa_sq_cur >= NSTEP)
        return;
    s = &t->step[fa_sq_cur];
    memset(s, 0, sizeof *s);
    s->note[0] = (uint8_t)note;
    s->n = 1;
    s->time = ST_NOTE;
    s->vel = 100;
    fa_sq_cur++;
    t->p[P_SLEN] = fa_sq_cur;
    if (fa_sq_cur >= NSTEP)
        fa_sq_rec = 0;                                    /* 64 notes: the take is done */
}

/* SELECT while REC is armed (1.22.0, the owner's): right, a rest (the slot left empty, the take goes on; it counts in the
 * length, so trailing rests are a pause before the loop comes round); left, back one slot, which goes empty (a note or a
 * rest taken back). A rest also starts a take (the old one goes, as a first note does); back before anything is played
 * does nothing (the old take stays). s detents, either way */
static void fa_seq_rest(int32_t s)
{
    track_t *t = &trk[0];
    if (!fa_sq_rec || !s)
        return;
    if (fa_sq_fresh) {
        uint32_t i;
        if (s < 0)
            return;
        for (i = 0; i < NSTEP; i++)
            memset(&t->step[i], 0, sizeof t->step[i]);
        fa_sq_fresh = 0;
        fa_sq_cur = 0;
    }
    for (; s > 0 && fa_sq_rec; s--) {
        memset(&t->step[fa_sq_cur], 0, sizeof t->step[fa_sq_cur]);
        fa_sq_cur++;
        t->p[P_SLEN] = fa_sq_cur;
        if (fa_sq_cur >= NSTEP)
            fa_sq_rec = 0;                                /* 64 slots: the take is done */
    }
    for (; s < 0 && fa_sq_cur; s++) {
        fa_sq_cur--;
        memset(&t->step[fa_sq_cur], 0, sizeof t->step[fa_sq_cur]);
        t->p[P_SLEN] = fa_sq_cur ? fa_sq_cur : 1u;
    }
}

/* 64 squares, 8 by 8: dark gray = empty, red = recorded, orange = the step that plays now; while REC is armed the
 * next square blinks cream */
/* the SEQUENCER pop-up: the full height of the screen, the width of the other pop-ups. 64 squares, 8 by 8, rounded:
 * dark gray = empty, red = recorded, orange = the step that plays now; while REC is armed the next square blinks cream */
#define SQ_PITCH 23
#define SQ_SIZE 18
static void fa_seq_dialog(void)
{
    const track_t *t = TSEL;
    uint32_t i, len = (uint32_t)clamp(t->p[P_SLEN], 1, NSTEP), now = song.playing ? t->seq_idx % len : 99u;
    const uint16_t bg = FA_POP;
    char b[16];
    uint32_t notes = 0;
    cv_rect(10, 0, 220, 240, FA_OR);
    cv_rect(12, 2, 216, 236, bg);
    for (i = 0; i < len; i++)
        notes |= t->step[i].n;
    for (i = 0; i < NSTEP; i++) {
        int32_t x = 31 + (int32_t)(i % 8u) * SQ_PITCH, y = 10 + (int32_t)(i / 8u) * SQ_PITCH;
        uint16_t c = FA_RGB(0x2A, 0x22, 0x1C);            /* empty */
        if (i == now)
            c = FA_OR;
        else if (i < len && t->step[i].n)
            c = FA_RED;                                   /* recorded */
        else if (fa_sq_rec && i == fa_sq_cur && fa_sq_blink())
            c = FA_CR;                                    /* the next slot of the take */
        else if (i < len && (notes || fa_sq_cur))
            c = FA_RGB(0x5E, 0x34, 0x2A);                 /* a rest of the take (SELECT, 1.22.0): a dark red */
        cv_rrect(x, y, SQ_SIZE, SQ_SIZE, 4, c, bg);
    }
    str_cpy(b, fa_sq_rec ? "REC" : song.playing ? "PLAY" : "STOP", 5);
    fa_ltext(20, 200, &AF_M, b, fa_sq_rec ? FA_RED : song.playing ? FA_OR : FA_MU);
    fmt_int(b, song.g[G_BPM]);
    fa_rtext(220, 200, &AF_M, b, FA_CR);
    fa_ctext(120, 214, &AF_X, fa_sq_rec ? FA_SEL ": REST / BACK" : "HOLD REC TO CLEAR", FA_MU);
    fa_ctext(120, 225, &AF_X, "REC  PLAY  " FA_ALG "=TEMPO  SEQ=CLOSE", FA_MU);
    if (fa_sq_title_on()) {                               /* SEQ just opened: the word, for 0.5 s */
        cv_rect(60, 96, 120, 26, FA_OR);
        cv_rect(62, 98, 116, 22, bg);
        fa_ctext(120, 102, &AF_M, "SEQUENCER", FA_OR);
    }
}

/* the keys of the notes that sound (the arpeggio, the sequence, MIDI): lit like the keys held */
static uint32_t fa_sound_keys(void)
{
    const track_t *t = &trk[0];
    uint32_t m = 0, i, k;
    for (i = 0; i < NVOICE; i++)
        if (t->v[i].active && t->v[i].gate)
            for (k = 0; k < 27u; k++)
                if (kb_map(t, k) == t->v[i].note)
                    m |= 1u << k;
    return m;
}

/* ----------------------------------------------------------- GLO --- */
/* GLO opens the global settings pop-up: MIDI IN (USB / MIDI / ALL), CHANNEL (ALL / 1..16), MIDI CC (every
 * knob, switch and wave box of every screen and the ARP's lines, each with its own CC, 0 = none; a CC sent from the
 * controller while the list is open is taken for the highlighted line), PITCH BEND (the range) and ABOUT (the splash
 * with the version).
 * SELECT picks a line, ALGORITHM changes it (or opens MIDI CC / ABOUT); GLO goes back, then closes. The settings are
 * kept in the flash settings record (favorites.factory rows 7 to 9: no engine of this firmware uses them).
 * MIDI CLOCK (OFF by default: the internal clock, or USB / TRS) makes the ARP and the SEQ follow that input's MIDI clock. */
#define FA_NPG 47u                                        /* the controls of the seven screens (FMG_PAGE: 8+8+9+6+4+4+8; CTRL's VOICES has no CC) */
#define FA_NCC (FA_NPG + FA_AR_N)                         /* .. and the ARP pop-up's six lines */
static uint8_t fa_gl;                                     /* 0 closed, 1 the list, 2 MIDI CC, 3 ABOUT */
#if BOARD_SMK37
#define FA_GL_N 9u                                        /* GLOBAL's rows: the SMK-37 has PEDAL POLARITY (4) before FACTORY RESET */
#define FA_GL_PED 4u
#define FA_GL_FR 5u
#define FA_GL_SUP 6u
#define FA_GL_ABT 7u
#else
#define FA_GL_N 8u
#define FA_GL_FR 4u
#define FA_GL_SUP 5u
#define FA_GL_ABT 6u
#endif
#define FA_GL_CG (FA_GL_N - 1u)                           /* Murilo's build: CORINGÃO (coringao.c's settings), the last row */
static uint8_t fa_gl_row;                                 /* GLOBAL (fa_gl 1): 0 MIDI SETTINGS, 1 TUNING, 2 TRANSPOSE, 3 NOTE PRIORITY,
                                                           * 4 FACTORY RESET (fa_gl 8: its question), 5 SUPPORT, 6 ABOUT;
                                                           * MIDI SETTINGS (fa_gl 4): 0 MIDI IN, 1 CHANNEL, 2 MIDI CC, 3 CLOCK;
                                                           * on the SMK-37 (FA_MS_*): 0 MIDI OUT, 1 MIDI OUT CH, 2 MIDI IN CH, 3 MIDI IN CC,
                                                           * 4 MIDI CLOCK, 5 MIDI IN MONITOR (MIDI IN is always USB: its TRS jack is an OUT) */
static uint16_t fa_tune_hz = 440;                         /* TUNING: the reference A, 410 .. 470 Hz (the global glo_tune_c) */
/* the TUNING in cents from A 440, for 410 .. 470 Hz: round(1200 * log2(hz / 440)) */
static const int16_t FA_TUNE_C[61] = {-122, -118, -114, -110, -105, -101, -97, -93, -89, -85, -81, -76, -72, -68, -64, -60, -56, -52, -48, -44, -40, -36, -32, -28, -24, -20, -16, -12, -8, -4, 0, 4, 8, 12, 16, 20, 23, 27, 31, 35, 39, 43, 47, 50, 54, 58, 62, 66, 69, 73, 77, 81, 84, 88, 92, 96, 99, 103, 107, 111, 114};
static uint8_t fa_clk;                                    /* MIDI CLOCK: 0 OFF (internal), 1 USB, 2 TRS: the global CLK */
static const char *const FA_CLK[3] = {"OFF", "USB", "TRS"};
#if BOARD_SMK37
#define FA_NCLK 2u                                        /* SMK-37: OFF, USB (no MIDI IN on its jack) */
#define FA_MS_N 7u                                        /* MIDI SETTINGS' lines */
#define FA_MS_CC 3u                                       /* MIDI IN CC */
#define FA_MS_CLK 4u
#define FA_MS_MON 5u                                      /* MIDI IN MONITOR */
#define FA_MS_MID 6u                                      /* AURA: MIDI ONLY (track 1's own MUTE: the keys play MIDI OUT alone;
                                                           * OFF again at every power-on, fa_init) */
static const char *const FA_OUT[3] = {"ALL", "USB", "TRS"};   /* MIDI OUT: smk_midi_out.c smk_out_mode */
#else
#define FA_NCLK 3u
#define FA_MS_N 6u
#define FA_MS_CC 2u
#define FA_MS_CLK 3u
#define FA_MS_MON 4u
#define FA_MS_MID 5u                                      /* AURA: MIDI ONLY (as on the SMK-37) */
#endif
static uint8_t fa_cc_i;                                   /* the control highlighted in MIDI CC */
static uint8_t fa_cc[FA_NCC];                             /* its CC, 0 = none */
static uint8_t fa_cfg_dirty;
static const char *const FA_SRC[3] = {"USB", "MIDI", "ALL"};       /* fm_midi_src 0, 1, 3 (2 was Bluetooth: gone) */
static const char *const FA_BEND[4] = {"+/-2", "+/-12", "+2/-12", "+2/-24"};
static const char *const FA_PG_TAG[8] = {"CTRL", "OSC", "MIX", "FILT", "F.ENV", "A.ENV", "FX", "ARP"};
/* the CC each control answers to out of the box: the usual ones where there is one (5 glide time, 7 volume, 71 emphasis,
 * 73 attack, 74 cutoff, 75 decay, 91 / 93 / 94 sends), the free ones in order for the rest */
static const uint8_t FA_CC0[FA_NCC] = {
    20, 5, 21, 22, 23, 24, 25, 26,                        /* CTRL: TUNE GLIDE MOD MIX LFO RATE, MOD OSC MOD FLT GLIDE LFO SQR */
    27, 28, 29, 30, 31, 33, 34, 62,                       /* OSC: ranges, DETUNE 2, waves, DETUNE 3 */
    35, 36, 37, 39, 40, 41, 42, 43, 63,                   /* MIX: levels, NOISE, switches, the noise colour (PINK / WHITE; 63 is free) */
    74, 71, 44, 45, 72, 76,                               /* FILT: CUTOFF EMPHASIS CONTOUR KBD CTRL, LP / HP (72), FILT. MOD (76): free */
    46, 47, 48, 49,                                       /* F.ENV */
    73, 75, 50, 7,                                        /* A.ENV: ATTACK DECAY SUSTAIN LEVEL */
    91, 94, 93, 51, 52, 53, 54, 55,                       /* FX: REVERB DELAY CHORUS DRIVE, switches */
    56, 57, 58, 59, 60, 61,                               /* ARP: MODE RATE OCTAVES GATE HOLD TEMPO */
};
static int fa_cc_valid(uint32_t cc) { return cc == 0u || ml_free_cc(cc); }

/* the FX pop-ups' other globals (the settings still keep their bytes; a factory patch, a saved one and the autosave set them) */
static const uint8_t FA_GID2[8] = {G_RTYPE, G_RDAMP, G_DTIME, G_DFDBK, G_ENGGO, G_CDEPTH, G_INFO, G_MIDI};
static uint8_t *fa_cfg_byte(uint32_t i) { return &favorites.factory[7u + i / 32u][i % 32u]; }
static void fa_cfg_defaults(void)                         /* GLOBAL's settings as they come (also FACTORY RESET) */
{
    fm_midi_src = 3;
    fm_midi_ch = 0;
#if BOARD_SMK37
    fm_midi_src = 0;                                        /* MIDI IN: USB, always; MIDI OUT ALL on channel 1 */
    smk_out_mode = 0;
    smk_out_ch = 0;
#endif
    fm_bend_mode = 0;
    fm_vel_sens = 0;
    fm_bt = 0;
    fa_clk = 0;
    glo_note_prio = 0;                      /* LAST: the default (2.6.3) */
    sus_rev = 0;                            /* PEDAL POLARITY: NORMAL */
    fa_tune_hz = 440;
    glo_tune_c = 0;
    glo_transpose = 0;
    memcpy(fa_cc, FA_CC0, sizeof fa_cc);
}
static void fa_cfg_load(void)
{
    uint32_t i;
    if (*fa_cfg_byte(0) == 0xA7u && *fa_cfg_byte(1) == 0x52u) {   /* 0x52: the controls' layout with FILT. MOD (0x51: LP / HP; 0x50: MIXER's ninth) */
        uint32_t src = *fa_cfg_byte(2), ch = *fa_cfg_byte(3);
        fm_midi_src = (uint8_t)(src == 0u || src == 1u ? src : 3u);   /* (2 was Bluetooth) */
        fm_midi_ch = (uint8_t)(ch > 16u ? 0u : ch);
        fm_bend_mode = (uint8_t)(*fa_cfg_byte(4u + FA_NCC) & 3u);
        {   uint32_t vb = *fa_cfg_byte(23u + FA_NCC);   /* VELOCITY SENS. as the last sound had it: 0xD0 | v; else OFF */
            fm_vel_sens = (uint8_t)((vb & 0xFEu) == 0xD0u ? vb & 1u : 0u);
        }
        {   uint32_t np = *fa_cfg_byte(20u + FA_NCC);   /* NOTE PRIORITY 0 LAST, 1 LOW, 2 HIGH; erased (0xFF): LAST, the default */
            glo_note_prio = (uint8_t)(np <= 2u ? np : 0u);
        }
        {   uint32_t b = *fa_cfg_byte(17u + FA_NCC);   /* 0xC0 | clock; an erased byte (0xFF) reads OFF */
            fa_clk = (b & 0xFCu) == 0xC0u && (b & 3u) < FA_NCLK ? (uint8_t)(b & 3u) : 0u;
        }
#if BOARD_SMK37
        {   uint32_t mo = *fa_cfg_byte(21u + FA_NCC), oc = *fa_cfg_byte(22u + FA_NCC);   /* 0x80 | MIDI OUT, MIDI OUT CH 0..15;
                                                                                         * anything else (erased): ALL, 1 */
            smk_out_mode = (uint8_t)((mo & 0xFCu) == 0x80u && (mo & 3u) <= 2u ? mo & 3u : 0u);
            smk_out_ch = (uint8_t)(oc <= 15u ? oc : 0u);
        }
        fm_midi_src = 0;                                    /* MIDI IN: USB, always */
#endif
#if BOARD_SMK37
        {   uint32_t pb = *fa_cfg_byte(24u + FA_NCC);   /* PEDAL POLARITY: 0xE0 | 0 NORMAL, 1 REVERSE; erased (0xFF): NORMAL */
            sus_rev = (pb & 0xFEu) == 0xE0u ? (uint8_t)(pb & 1u) : 0u;
        }
#endif
        {   uint32_t tb = *fa_cfg_byte(18u + FA_NCC), tr = *fa_cfg_byte(19u + FA_NCC);   /* TUNING 410 + v Hz, TRANSPOSE v - 12; erased (0xFF): 440, 0 */
            fa_tune_hz = (uint16_t)(tb <= 60u ? 410u + tb : 440u);
            glo_transpose = tr <= 24u ? (int32_t)tr - 12 : 0;
            glo_tune_c = FA_TUNE_C[fa_tune_hz - 410u];
        }
        /* (the FX settings are not read back: each factory patch carries its own, a saved one and the autosave theirs) */
        fm_bt = 0;
        for (i = 0; i < FA_NCC; i++) {
            uint32_t c = *fa_cfg_byte(4u + i);
            fa_cc[i] = (uint8_t)(fa_cc_valid(c) ? c : FA_CC0[i]);
        }
    } else
        fa_cfg_defaults();
}
static void fa_cfg_save(void)
{
    uint32_t i;
    if (!fa_cfg_dirty && !fmg_gdirty)
        return;
    fa_cfg_dirty = 0;
    fmg_gdirty = 0;
    *fa_cfg_byte(0) = 0xA7;
    *fa_cfg_byte(1) = 0x52;
    *fa_cfg_byte(2) = fm_midi_src;
    *fa_cfg_byte(3) = fm_midi_ch;
    for (i = 0; i < FA_NCC; i++)
        *fa_cfg_byte(4u + i) = fa_cc[i];
    *fa_cfg_byte(4u + FA_NCC) = fm_bend_mode;
    *fa_cfg_byte(23u + FA_NCC) = (uint8_t)(0xD0u | (fm_vel_sens & 1u));
    *fa_cfg_byte(18u + FA_NCC) = (uint8_t)(fa_tune_hz - 410u);
    *fa_cfg_byte(19u + FA_NCC) = (uint8_t)(glo_transpose + 12);
    *fa_cfg_byte(20u + FA_NCC) = glo_note_prio;
    *fa_cfg_byte(17u + FA_NCC) = (uint8_t)(0xC0u | fa_clk);
#if BOARD_SMK37
    *fa_cfg_byte(21u + FA_NCC) = (uint8_t)(0x80u | smk_out_mode);
    *fa_cfg_byte(22u + FA_NCC) = smk_out_ch;
    *fa_cfg_byte(24u + FA_NCC) = (uint8_t)(0xE0u | sus_rev);
#endif
    {
        static const uint8_t GID[4] = {G_RSIZE, G_DRREV, G_CRATE, G_DRLVL};
        for (i = 0; i < 4u; i++)
            *fa_cfg_byte(5u + FA_NCC + i) = (uint8_t)song.g[GID[i]];
        for (i = 0; i < 8u; i++)
            *fa_cfg_byte(9u + FA_NCC + i) = (uint8_t)song.g[FA_GID2[i]];
    }
    settings_save();                                      /* (deferred while anything plays) */
}
static void fa_gl_close(void)
{
    fa_gl = 0;
    fa_cfg_save();
}
static void fa_arp_show(void)
{
    fa_sv = 0;
    fa_sq = 0;
    fa_sq_rec = 0;
    fa_gl_close();
    fa_sc = 0;
    fa_ar = 1;
}

/* control n of the list -> its page and place, its tag and name */
static void fa_ctl_loc(uint32_t n, uint32_t *pg, uint32_t *i)
{
    uint32_t p = 0;
    while (p < 7u && n >= fmg_count(p) - (p == 0u)) {   /* (CTRL's VOICES has no CC: the list keeps its numbers) */
        n -= fmg_count(p) - (p == 0u);
        p++;
    }
    *pg = p;
    *i = n;
}
static void fa_ctl_name(uint32_t n, const char **tag, char *name)
{
    uint32_t pg, i;
    const char *lb;
    if (n >= FA_NPG) {
        *tag = FA_PG_TAG[7];
        str_cpy(name, FA_AR_LB[n - FA_NPG], 16);
        return;
    }
    fa_ctl_loc(n, &pg, &i);
    lb = fmg_field(pg, i)->lb;
    *tag = FA_PG_TAG[pg];
    str_cpy(name, lb, 16);
    if (pg == 1u)
        if (i < 3u)
            str_cpy(name + str_len(name), " RANGE", 7);
        else if (i >= 4u && i < 7u)
            str_cpy(name + str_len(name), " WAVE", 7);
    else if (pg == 2u)
        str_cpy(name + str_len(name), i < 4u ? " LEVEL" : " ON", 7);
    else if (pg == 0u && i == 1u)
        str_cpy(name, "GLIDE TIME", 16);
    else if (pg == 0u && i == 6u)
        str_cpy(name, "GLIDE ON", 16);
    else if (pg == 6u && i >= 4u)
        str_cpy(name, i == 4u ? "REVERB DECAY" : i == 5u ? "DELAY TIME" : i == 6u ? "CHORUS RATE" : "DRIVE TONE", 16);
}

/* a CC value v (0..127) for control n */
static void fa_ctl_apply(uint32_t n, uint32_t v)
{
    uint32_t pg, i;
    const fmgf_t *f;
    track_t *t = TSEL;
    if (n >= FA_NPG) {
        n -= FA_NPG;
        if (n < 5u)
            midi_cc_set(t, FA_AR_ID[n], v);
        else
            song.g[G_BPM] = (int16_t)(40 + (int32_t)v * 200 / 127);
            fmg_tempo_sync();
        return;
    }
    fa_ctl_loc(n, &pg, &i);
    if (pg == 6u && i >= 4u) {                            /* the FX page's slots 4..7 kept their CCs: DECAY TIME RATE TONE, now in the pop-ups */
        static const uint8_t POPI[4] = {2, 2, 3, 2};
        pg = 7u + (i - 3u);                               /* (the FX pop-ups are FMG pages 8..11, after PRESET SETTINGS) */
        i = POPI[i - 4u];
    }
    f = fmg_field(pg, i);
    switch (f->kind) {
    case FK_PAR:
        midi_cc_set(t, f->a, v);
        break;
    case FK_NONE:
        break;
    case FK_FREL:                                         /* the filter contour's RELEASE: a CC is its value, from now on explicit */
        t->frel = (uint8_t)(0x80u | (v & 127u));
        break;
    case FK_NAME:
        fmg_write(f->a, v * 6u / 128u);
        break;
    case FK_GLIDE:
        fmg_write(f->a, v);
        {
            uint32_t sw2 = fmg_byte(FG_SW2), want = v ? (sw2 | FT_GLIDE) : (sw2 & ~(uint32_t)FT_GLIDE);
            if (want != sw2)
                fmg_write(FG_SW2, want);
        }
        fmg_glide_sync();
        break;
    case FK_BYTE:
        if (f->a == FG_F2 || f->a == FG_F3)
            fmg_det_cc(f->a, v);
        else
            fmg_write(f->a, v);
        break;
    case FK_GLB: {
        const param_desc_t *d = &GP[f->a];
        int32_t n = d->max - d->min + 1;
        song.g[f->a] = (int16_t)(d->min + (d->fmt == F_ENUM ? (int32_t)v * n / 128 : ((int32_t)v * (n - 1) + 63) / 127));
        fmg_gdirty = 1;
        break;
    }
    default:                                              /* a switch: on from 64 */
        fmg_turn(pg, i, v >= 64u ? 1 : -1, EN_ALGO);
        break;
    }
}
/* the CCs the ISR has noted: applied here (the main loop), or, in the MIDI CC list, taken for the highlighted line */
static void fa_cc_poll(void)
{
    uint32_t w, b, pend[4];
    fm1_irq_off();
    for (w = 0; w < 4u; w++) {
        pend[w] = fm_cc_pend[w];
        fm_cc_pend[w] = 0;
    }
    fm1_irq_on();
    for (w = 0; w < 4u; w++)
        for (b = 0; b < 32u && pend[w] >> b; b++)          /* (b < 32: a shift by 32 is undefined, and on a target that masks the count it
                                                            * never ended for CC 31, 63, 95 and 127: fm_cc_rx was read past its 128 bytes) */
            if ((pend[w] >> b) & 1u) {
                uint32_t cc = w * 32u + b, n, v = fm_cc_rx[cc];
                if (fa_gl == 2u) {                         /* the list: no control moves; MIDI LEARN: the CC is the highlighted line's */
                    if (ml_free_cc(cc)) {
                        for (n = 0; n < FA_NCC; n++)       /* (a CC has one control: the line that had it is OFF) */
                            if (fa_cc[n] == cc)
                                fa_cc[n] = 0;
                        fa_cc[fa_cc_i] = (uint8_t)cc;
                        fa_cfg_dirty = 1;
                    }
                    continue;
                }
                for (n = 0; n < FA_NCC; n++)
                    if (fa_cc[n] == cc) {
                        fmg_force_page = (int8_t)fa_page;
                        fa_ctl_apply(n, v);
                    }
            }
}

/* MIDI CLOCK: the ARP and the SEQ follow the clock of the chosen input (USB or TRS; OFF: the internal clock). It is the
 * global CLK of Felucca (0 INT, 1 USB, 2 TRS): the engine takes Start, Stop and Continue from that input only */
static void fa_clk_apply(void)
{
    song.g[G_CLOCK] = (int16_t)fa_clk;
}
/* MIDI MONITOR (MIDI SETTINGS, row 4): the last messages that arrive, the newest at the bottom; any key or ALGORITHM goes back */
#define MON_SHOW 8u                                   /* the lines on the screen; the monitor keeps 25 (usb.c MON_N) */
static uint32_t fa_mon_off;                           /* the scroll: 0 = the newest at the bottom, n = n messages older */
static uint32_t fa_mon_max(void)
{
    uint32_t t = midi_mon_total();
    return t > MON_SHOW ? t - MON_SHOW : 0u;
}
static void fa_mon_close(void)                         /* back to MIDI SETTINGS, the messages gone */
{
    midi_mon_clear();
    fa_mon_off = 0;
    fa_gl = 4u;
}
static void fa_hex(char *d, uint32_t v)
{
    static const char HX[] = "0123456789ABCDEF";
    d[0] = HX[(v >> 4) & 15u];
    d[1] = HX[v & 15u];
    d[2] = 0;
}
static void fa_mon_line(uint32_t pkt, uint32_t src, char *l, char *r)
{
    uint32_t st = (pkt >> 8) & 0xFFu, d1 = (pkt >> 16) & 0xFFu, d2 = (pkt >> 24) & 0xFFu, kind = st & 0xF0u;
    uint32_t nb = st >= 0xF8u ? 0u : (kind == 0xC0u || kind == 0xD0u) ? 1u : 2u, ch = (st & 15u) + 1u;
    char h[4];
    l[0] = src == 2u ? 'T' : 'U';
    l[1] = ' ';
    l[2] = 0;
    fa_hex(h, st);
    str_cpy(l + str_len(l), h, 4);
    if (nb >= 1u) {
        str_cpy(l + str_len(l), " ", 2);
        fa_hex(h, d1);
        str_cpy(l + str_len(l), h, 4);
    }
    if (nb == 2u) {
        str_cpy(l + str_len(l), " ", 2);
        fa_hex(h, d2);
        str_cpy(l + str_len(l), h, 4);
    }
    r[0] = 0;
    if (st >= 0xF8u) {
        str_cpy(r, st == 0xF8u ? "CLOCK" : st == 0xFAu ? "START" : st == 0xFBu ? "CONT" : st == 0xFCu ? "STOP" : "SYSTEM", 24);
        return;
    }
    switch (kind) {
    case 0x80u: case 0x90u:
        str_cpy(r, kind == 0x80u || d2 == 0u ? "NOTE OFF " : "NOTE ON ", 24);
        fmt_int(r + str_len(r), (int32_t)d1);
        if (kind == 0x90u && d2) {
            str_cpy(r + str_len(r), " V", 4);
            fmt_int(r + str_len(r), (int32_t)d2);
        }
        break;
    case 0xA0u:
        str_cpy(r, "POLY ", 8);
        fmt_int(r + str_len(r), (int32_t)d1);
        break;
    case 0xB0u:
        str_cpy(r, "CC ", 8);
        fmt_int(r + str_len(r), (int32_t)d1);
        str_cpy(r + str_len(r), " = ", 6);
        fmt_int(r + str_len(r), (int32_t)d2);
        break;
    case 0xC0u:
        str_cpy(r, "PC ", 8);
        fmt_int(r + str_len(r), (int32_t)d1);
        break;
    case 0xD0u:
        str_cpy(r, "AFTER ", 8);
        fmt_int(r + str_len(r), (int32_t)d1);
        break;
    default:                                          /* 0xE0: the bend, 14 bits */
        str_cpy(r, "BEND ", 8);
        fmt_int(r + str_len(r), (int32_t)(d1 | d2 << 7));
        break;
    }
    str_cpy(r + str_len(r), " C", 4);
    fmt_int(r + str_len(r), (int32_t)ch);
}
uint32_t midi_mon_total(void);
uint32_t midi_mon_get(uint32_t age, uint32_t *src);
uint32_t midi_mon_rx(void);
uint32_t midi_mon_seq(void);
uint32_t midi_mon_trs(void);
void midi_mon_clear(void);
static void fa_mon_dialog(void)
{
    char l[16], r[24];
    uint32_t total = midi_mon_total(), k;
    char hd[32] = "USB ", nb[12];
#if BOARD_SMK37
    fa_frame("MIDI IN MONITOR");
    fmt_int(nb, (int32_t)midi_mon_rx());                  /* the diagnosis: USB packets taken (no MIDI IN on the jack) */
    str_cpy(hd + str_len(hd), nb, 12);
#else
    fa_frame("MIDI MONITOR");
    fmt_int(nb, (int32_t)midi_mon_rx());                  /* the diagnosis: USB packets taken, MIDI messages queued */
    str_cpy(hd + str_len(hd), nb, 12);
    str_cpy(hd + str_len(hd), "  TRS ", 10);
    fmt_int(nb, (int32_t)midi_mon_trs());
    str_cpy(hd + str_len(hd), nb, 12);
#endif
    fa_ctext(120, 48, &AF_S, hd, FA_MU);
    if (!total)
        fa_ctext(120, 110, &AF_S, "WAITING FOR MIDI", FA_MU);
    if (fa_mon_off > fa_mon_max())
        fa_mon_off = fa_mon_max();
    for (k = 0; k < MON_SHOW && fa_mon_off + k < total; k++) {   /* row k = the message fa_mon_off + k back; the newest at the bottom */
        uint32_t src, age = fa_mon_off + k, pkt = midi_mon_get(age, &src);
        int32_t y = 171 - 15 * (int32_t)k;
        fa_mon_line(pkt, src, l, r);
        fa_ltext(20, y, &AF_S, l, age == 0u ? FA_OR : FA_CR);
        fa_rtext(210, y, &AF_S, r, age == 0u ? FA_OR : FA_CR);
    }
    if (total > MON_SHOW) {                               /* the scroll bar: the track, and the thumb where the window is */
        int32_t th = (int32_t)(124u * MON_SHOW / total), tp;
        if (th < 8)
            th = 8;
        tp = 56 + (int32_t)((124 - th) * (fa_mon_max() - fa_mon_off) / (fa_mon_max() ? fa_mon_max() : 1u));
        cv_rect(220, 56, 3, 124, FA_MU);
        cv_rect(220, tp, 3, th, FA_OR);
    }
    fa_ctext(120, 190, &AF_S, FA_SEL ": SCROLL   " FA_ALG "/KEY: BACK", FA_MU);
}

/* the largest font whose text fits in 228 px (the screen is 240 wide) */
static const aafont_t *fa_fit(const char *s)
{
    if (text_w(&AF_L, s) <= 228)
        return &AF_L;
    if (text_w(&AF_M, s) <= 228)
        return &AF_M;
    if (text_w(&AF_N, s) <= 228)
        return &AF_N;
    if (text_w(&AF_X, s) <= 228)
        return &AF_X;
    return &AF_S;
}
/* GLOBAL > FACTORY RESET (2.5.3, the owner's): the question, as SAVE's OVERWRITE one. NO is the default; ALGORITHM
 * turns it to YES, SAVE on YES resets every preset to its factory one and GLOBAL's settings to theirs (fa_factory_reset);
 * SAVE on NO, or any other key, goes back to GLOBAL */
static uint8_t fa_fr_yes;
static void fa_fr_dialog(void)
{
    const uint16_t bgd = FA_POP;
    uint32_t i;
    static const int32_t BX[2] = {34, 126};              /* NO, YES: the boxes */
    static const char *const BL[2] = {"NO", "YES"};
    cv_rect(10, 46, 220, 148, FA_OR);
    cv_rect(12, 48, 216, 144, bgd);
    fa_pc_text(120, 56, &AF_L, "FACTORY RESET", FA_RED, bgd);
    fa_pc_text(120, 98, &AF_S, "ALL PRESETS AND GLOBAL SETTINGS", FA_CR, bgd);
    for (i = 0; i < 2u; i++) {
        uint8_t sel = (i == 1u) == (fa_fr_yes != 0);
        cv_rect(BX[i], 130, 80, 36, sel ? FA_OR : FA_LINE);
        if (!sel)
            cv_rect(BX[i] + 2, 132, 76, 32, bgd);
        fa_pc_text(BX[i] + 40, 139, &AF_L, BL[i], sel ? bgd : FA_CR, bgd);
    }
    fa_pc_text(120, 176, &AF_S, FA_ALG ": YES / NO   " FA_SAV ": OK", FA_MU, bgd);
}

/* GLOBAL > CREDITS: the product's own screen. The QR code opens the site: "HTTPS://LEDIXPLUGINS.COM.BR" (alphanumeric
 * mode, version 2, error correction Q: 25 x 25 modules, bit 24 = column 0; in decimal, as hex rows read as register
 * addresses to the build's checks), drawn as FMini-1's support QR was */
static const uint32_t FA_SITE_QR[25] = {33330303u, 17148225u, 24443997u, 24483933u, 24448349u, 17061185u, 33379711u, 122368u, 12422106u, 30494668u, 8268193u, 29535086u, 23955470u, 28374296u, 31792344u, 21133959u, 19702263u, 68888u, 33315670u, 17120031u, 24505334u, 24501525u, 24384439u, 17148978u, 33307523u};
static void fa_support_dialog(void)
{
    const int32_t qx = 77, qy = 34;                       /* the white square: 25 modules of 3 px + a 2-module margin */
    int32_t r, c;
    cv_rect(0, 0, 240, 240, FA_RGB(0, 0, 0));
    fa_ctext(120, 6, &AF_N, "CORING\xC3O", FA_OR);         /* (Murilo's build: was AURA KEYS) */
    fa_ctext(120, 25, &AF_X, "vers\xE3o do Murilo, modificada em 12/2026", FA_RGB(255, 255, 255));   /* GPL-3.0 5 a */
    cv_rect(qx, qy, 87, 87, FA_RGB(255, 255, 255));
    for (r = 0; r < 25; r++) {
        c = 0;
        while (c < 25) {                                  /* one rectangle per run of dark modules */
            int32_t st = c;
            if (!((FA_SITE_QR[r] >> (24 - c)) & 1u)) {
                c++;
                continue;
            }
            while (c < 25 && ((FA_SITE_QR[r] >> (24 - c)) & 1u))
                c++;
            cv_rect(qx + 6 + st * 3, qy + 6 + r * 3, (c - st) * 3, 3, FA_RGB(0, 0, 0));
        }
    }
    fa_ctext(120, 127, &AF_S, "ledixplugins.com.br", FA_RGB(255, 255, 255));
    /* the GPL-3.0's Appropriate Legal Notices (section 0, 5 d): the copyright, no warranty, the licence */
    fa_ctext(120, 146, &AF_X, "\xA9 2026 Leo Kuroshita, H\xFCgelton Instruments", FA_CR);
    fa_ctext(120, 158, &AF_X, "\xA9 2026 Thiago R. Galv\xE3o, Ledix Plugins", FA_CR);
    fa_ctext(120, 174, &AF_X, "Free software under the GNU GPL-3.0,", FA_MU);
    fa_ctext(120, 186, &AF_X, "WITHOUT ANY WARRANTY. Source and licence:", FA_MU);
    fa_ctext(120, 198, &AF_X, "github.com/ledixplugins/Synth", FA_MU);
    fa_ctext(120, 220, &AF_S, FMINI_VERSION, FA_CR);
}

static void fa_pset_rows(void)                           /* PRESET SETTINGS: its four options as a list, GLOBAL's style */
{
    static const int32_t Y[5] = {62, 79, 96, 113, 130};
    uint32_t i;
    for (i = 0; i < 5u; i++) {
        const char *lb = "", *un = "";
        char val[16];
        int32_t ratio = 0;
        uint32_t ic = 0;
        val[0] = '\0';
        fmg_card_at(7u, i, -1, &lb, val, &un, &ratio, &ic);
        fa_line(Y[i], lb, val, fmg_cur[7] == i);
    }
}

static void fa_gl_dialog(void)
{
    char b[24];
    if (fa_gl == 7u) {                                    /* PRESET SETTINGS (over FILT) */
        fa_frame("PRESET SETTINGS");
        fa_pset_rows();
        fa_ctext(120, 199, &AF_S, FA_SEL "  " FA_ALG "  " FA_EDT "=BACK", FA_MU);
        return;
    }
    if (fa_gl == 1u) {
        fa_frame("GLOBAL");
#if BOARD_SMK37
#define GLY(r) (57 + 15 * (int32_t)(r))                   /* (Murilo's build: nine rows) */
#else
#define GLY(r) (62 + 17 * (int32_t)(r))
#endif
        fa_line(GLY(0), "MIDI SETTINGS", ">", fa_gl_row == 0u);
        {   char tn[12], tr[8];
            fmt_int(tn, fa_tune_hz);
            str_cpy(tn + str_len(tn), " HZ", 4);
            if (glo_transpose > 0) {
                tr[0] = '+';
                fmt_int(tr + 1, glo_transpose);
            } else if (glo_transpose < 0) {
                tr[0] = '-';
                fmt_int(tr + 1, -glo_transpose);
            } else
                str_cpy(tr, "0", 8);
            fa_line(GLY(1), "TUNING", tn, fa_gl_row == 1u);
            fa_line(GLY(2), "TRANSPOSE", tr, fa_gl_row == 2u);
        }
        fa_line(GLY(3), "NOTE PRIORITY", glo_note_prio == 2u ? "HIGH" : glo_note_prio == 0u ? "LAST" : "LOW", fa_gl_row == 3u);
#if BOARD_SMK37
        fa_line(GLY(FA_GL_PED), "PEDAL POLARITY", sus_rev ? "REVERSE" : "NORMAL", fa_gl_row == FA_GL_PED);
#endif
        fa_line(GLY(FA_GL_FR), "FACTORY RESET", ">", fa_gl_row == FA_GL_FR);
        fa_line(GLY(FA_GL_SUP), "CREDITS", ">", fa_gl_row == FA_GL_SUP);
        fa_line(GLY(FA_GL_ABT), "ABOUT", ">", fa_gl_row == FA_GL_ABT);
        fa_line(GLY(FA_GL_CG), "CORING\xC3O", ">", fa_gl_row == FA_GL_CG);
        fa_ctext(120, 199, &AF_S, FA_SEL "  " FA_ALG "  " FA_GLO "=BACK", FA_MU);
    } else if (fa_gl == 4u) {                             /* MIDI SETTINGS: the MIDI options, one folder down */
        fa_frame("MIDI SETTINGS");
#if BOARD_SMK37
        fa_line(62, "MIDI OUT", FA_OUT[smk_out_mode % 3u], fa_gl_row == 0u);
        fmt_int(b, (int32_t)(smk_out_ch & 15u) + 1);
        fa_line(79, "MIDI OUT CH", b, fa_gl_row == 1u);
        if (fm_midi_ch)
            fmt_int(b, fm_midi_ch);
        else
            str_cpy(b, "ANY", 4);
        fa_line(96, "MIDI IN CH", b, fa_gl_row == 2u);
        fa_line(113, "MIDI IN CC", ">", fa_gl_row == 3u);
        fa_line(130, "MIDI CLOCK", FA_CLK[fa_clk], fa_gl_row == 4u);
        fa_line(147, "MIDI IN MONITOR", ">", fa_gl_row == 5u);
        fa_line(164, "MIDI ONLY", trk[0].p[P_MUTE] ? "ON" : "OFF", fa_gl_row == FA_MS_MID);
#else
        fa_line(62, "MIDI IN", FA_SRC[fm_midi_src == 3u ? 2u : fm_midi_src & 1u], fa_gl_row == 0u);
        if (fm_midi_ch)
            fmt_int(b, fm_midi_ch);
        else
            str_cpy(b, "ALL", 4);
        fa_line(79, "MIDI CHANNEL", b, fa_gl_row == 1u);
        fa_line(96, "MIDI CC", ">", fa_gl_row == 2u);
        fa_line(113, "MIDI CLOCK", FA_CLK[fa_clk], fa_gl_row == 3u);
        fa_line(130, "MIDI MONITOR", ">", fa_gl_row == 4u);
        fa_line(147, "MIDI ONLY", trk[0].p[P_MUTE] ? "ON" : "OFF", fa_gl_row == FA_MS_MID);
#endif
        fa_ctext(120, 199, &AF_S, FA_SEL "  " FA_ALG "  " FA_GLO "=BACK", FA_MU);
    } else {                                              /* MIDI CC: a window of six lines on the list, a scroll bar */
        uint32_t top = fa_cc_i < 3u ? 0u : fa_cc_i - 3u, k;
        if (top + 6u > FA_NCC)
            top = FA_NCC - 6u;
#if BOARD_SMK37
        fa_frame("MIDI IN CC");
#else
        fa_frame("MIDI CC");
#endif
        for (k = 0; k < 6u; k++) {
            uint32_t n = top + k;
            const char *tag;
            char nm[16], cc[8];
            int32_t y = 58 + (int32_t)k * 21;
            int hot = n == fa_cc_i;
            fa_ctl_name(n, &tag, nm);
            if (fa_cc[n])
                fmt_int(cc, fa_cc[n]);
            else
                str_cpy(cc, "OFF", 4);
            if (hot)
                cv_rect(16, y - 4, 204, 20, FA_RGB(0x33, 0x29, 0x22));
            fa_ltext(20, y + 3, &AF_X, tag, FA_MU);
            fa_ltext(54, y, &AF_M, nm, hot ? FA_OR : FA_CR);
            fa_rtext(214, y, &AF_M, cc, hot ? FA_OR : FA_CR);
        }
        {   /* the scroll bar: the track of the list, the thumb the six lines in view */
            const int32_t ty = 54, th = 130;
            int32_t thumb = (int32_t)(6u * (uint32_t)th / FA_NCC), at;
            if (thumb < 12)
                thumb = 12;
            at = (FA_NCC > 6u) ? (int32_t)top * (th - thumb) / (int32_t)(FA_NCC - 6u) : 0;
            cv_rect(223, ty, 3, th, FA_RGB(0x2A, 0x22, 0x1C));
            cv_rect(223, ty + at, 3, thumb, FA_CR);
        }
        fa_ctext(120, 190, &AF_S, "MIDI LEARN: SEND A CC   " FA_ALG " = CC", FA_OR);
    }
}

/* the patch shown: a factory one by its number 000..199 and name, or a saved one (U01..) ; the last factory patch loaded
 * stays shown while its sound is edited (SLOT OWN), so there is always a number */
static int16_t fa_last_sl = -2;                           /* SLOT as last seen: -1 = not a factory patch (edited / saved one) */
static uint8_t fa_primed;                                 /* the first frame has been seen: no pop-up at power-on */
static uint32_t fa_pp_until;                              /* the preset pop-up shows until fm1_ms passes this */
#if BOARD_SMK37
static int16_t fa_pp_pend = -1;                           /* < / > held: the slot they have run to, loaded on release (-1 none) */
#endif
/* < / > held (AURA, the owner's): the longer the hold, the faster. held = ms since the press; *step = the slots one
 * repeat moves (always 1: no preset is skipped); returns the ms until the next repeat. Held 0.66 s .. 2 s: 10 a second;
 * from 2 s: 20 a second (the 28 factory presets in ~1.4 s). (unused: the FM-1 build, no < / >) */
static __attribute__((unused)) uint32_t fa_lr_rate(uint32_t held, int32_t *step)
{
    *step = 1;
    return held >= 2000u ? 50u : 100u;
}
static void fa_preset_label(char *num, char *name)
{
    uint32_t k = fa_cur_slot();
    fa_slot_num(num, k);
    str_cpy(name, ENGINES[ENGI_FMINI]->presets[k].name, 16);
}
static int fa_pp_on(void) { return fa_pp_until && (int32_t)(fm1_ms - fa_pp_until) < 0; }
/* the pop-up of a preset change: number and name large, 1 s */
static void fa_pp_draw(void)
{
    char num[8], nm[16];
    const aafont_t *f = &AF_L;
#if BOARD_SMK37
    if (fa_pp_pend >= 0) {                                /* < / > held: the slot they would load */
        fa_slot_num(num, (uint32_t)fa_pp_pend);
        str_cpy(nm, ENGINES[ENGI_FMINI]->presets[fa_pp_pend].name, 16);
    } else
#endif
    fa_preset_label(num, nm);
    if (text_w(&AF_L, nm) > 204)
        f = &AF_M;
    cv_rect(12, 70, 216, 100, FA_OR);
    cv_rect(14, 72, 212, 96, FA_POP);
    fa_ctext(120, 84, &AF_L, num, FA_OR);
    fa_ctext(120, 126, f, nm, FA_CR);
}
/* the CPU warning: over the critical level the audio cuts voices (audio.c shed_check) and this pop-up shows 0.3 s; one per episode
 * (a new one only after 0.3 s without an overload) */
static uint32_t fa_cpu_until, fa_cpu_last, fa_cpu_seen;
extern volatile uint32_t cpu_crit;
static int fa_cpu_on(void) { return fa_cpu_until && (int32_t)(fm1_ms - fa_cpu_until) < 0; }
static void fa_cpu_watch(void)
{
    if (cpu_crit == fa_cpu_seen)
        return;
    fa_cpu_seen = cpu_crit;
    if ((int32_t)(fm1_ms - fa_cpu_last) >= 300)
        fa_cpu_until = fm1_ms + 300u;
    fa_cpu_last = fm1_ms;
}
static void fa_cpu_draw(void)
{
    cv_rect(20, 96, 200, 26, FA_OR);
    cv_rect(22, 98, 196, 22, FA_POP);
    fa_ctext(120, 102, &AF_M, "Warning: CPU High", FA_OR);
}
/* every frame: a new preset (PRESETS, a Program Change, a saved one loaded) is shown in the pop-up; 1 = it changed now
 * (the screen stays where it is) */
static uint32_t fa_track_preset(void)
{
    const track_t *t = TSEL;
    int32_t sl = t->p[P_E7];
    uint32_t u = fa_on_user() ? t->user : 0u, ch = 0;
    if (sl >= 0 && sl < (int32_t)FMINI_NSLOT) {
        if (sl != fa_last_sl) {
            fa_base = (uint8_t)sl;
            fa_last_sl = (int16_t)sl;
            fa_track_preset_changed = 1;
            if (fa_primed) {
                fa_pp_until = fm1_ms + 1000u;
                ch = 1;
            }
        }
    } else
        fa_last_sl = -1;
    if (u != fa_last_user) {
        fa_last_user = (uint8_t)u;
        if (u && fa_primed) {
            fa_pp_until = fm1_ms + 1000u;
            ch = 1;
        }
    }
    return ch;
}

/* The battery, bottom right (1.8.0): a horizontal icon of four bars. The level comes from the ADC thresholds the firmware always had
 * (531 / 561 / 591: ui_draw.c batt_level), so 4 bars from 591, 3 from 561, 2 from 531 and 1 below; that last one is red (FA_BATT_LOW,
 * the stock "empty": calibrate it against song.batt_raw, which the console prints as batt_raw). USB power has no charger line to
 * read (ui_draw.c batt_shown): a host that has configured us and is not suspended counts as charging, and a bolt crosses the icon.
 * Not yet read (raw 0: the emulator, the first blocks): full. Bits 0..2 the bars, bit 3 low, bit 4 charging. */
#define FA_BATT_LOW 531
static uint32_t fa_batt(void)
{
    int32_t r = song.batt_raw;
    uint32_t bars = r == 0 || r >= 591 ? 4u : r >= 561 ? 3u : r >= FA_BATT_LOW ? 2u : 1u;
    return bars | (uint32_t)(bars == 1u) << 3 | (uint32_t)(usb.config && !usb.suspended) << 4;
}
/* xr: the right edge of the nub, y: the top of the 10 px body */
static void fa_battery(int32_t xr, int32_t y)
{
    uint32_t st = fa_batt(), bars = st & 7u, i;
    uint16_t bg = fa_bg(y + 4), ink = st & 8u ? FA_RED : FA_MU, lit = st & 8u ? FA_RED : FA_CR;
    int32_t x = xr - 25;
    cv_rect(x, y, 23, 10, ink);                              /* the outline: a 23 x 10 body and a 2 x 4 nub */
    cv_rect(x + 1, y + 1, 21, 8, bg);
    cv_rect(x + 23, y + 3, 2, 4, ink);
    for (i = 0; i < bars; i++)
        cv_rect(x + 2 + (int32_t)i * 5, y + 2, 4, 6, lit);
    if (st & 16u) {                                          /* the bolt over the bars: rows of {y, x0, x1} in the body, a dark edge, then an orange core */
        static const uint8_t R[7][3] = {{1, 12, 13}, {2, 11, 12}, {3, 10, 11}, {4, 9, 12}, {5, 10, 11}, {6, 9, 10}, {7, 8, 9}};
        for (i = 0; i < 7u; i++)
            cv_rect(x + (int32_t)R[i][1] - 1, y + (int32_t)R[i][0], (int32_t)(R[i][2] - R[i][1]) + 3, 1, FA_BGF);
        for (i = 0; i < 7u; i++)
            cv_rect(x + (int32_t)R[i][1], y + (int32_t)R[i][0], (int32_t)(R[i][2] - R[i][1]) + 1, 1, FA_OR);
    }
}

static void fa_scene(void)
{
    uint32_t pg = fa_page, i, cur = fmg_curi(pg);
    int pop = fb_rs_state() == FB_RS_ASK || fb_rs == FB_RS_OK || (fa_gl && fa_gl != 3u) || fa_sc || fa_sq || fa_ar || fa_sv || fmg_fx ||
              cg_pop();
    char b[24];
    cv_rect(0, 0, 240, 240, FA_BGF);
    fa_tabs(pg);                                         /* the tab bar, the page's title, n / 7 (MIDI ONLY: amber beside it) */
    if (pop)                                             /* a pop-up open: it covers the title row, the knobs and the page's controls */
        ;
    else {
        fa_pl_text(14, 33, &AF_M, FA_TITLE[pg], FA_WH, FA_BGF);
        b[0] = (char)('1' + pg);
        b[1] = ' ';
        b[2] = '/';
        b[3] = ' ';
        b[4] = '7';
        b[5] = 0;
        fa_rtext(226, 37, &AF_X, b, FA_MU);
        if (trk[0].p[P_MUTE])
            fa_rtext(226 - text_w(&AF_X, b) - 10, 37, &AF_X, "MIDI ONLY", FA_OR);
    }
    for (i = 0; i < 4u && !pop; i++)
        fa_knob_ring(pg, i, cur == i);
    if (pop)
        ;
    else if (pg == 1u)
        fa_osc_boxes(cur);
    else if (pg == 3u || pg == 4u || pg == 5u) {
        fa_graph(pg);
        if (pg == 3u)
            fa_filt_row(cur);                            /* FILT: LP / HP and FILT. MOD over the response */
    } else if (pg == 6u)
        fa_ctext(120, 158, &AF_S, "Press FX to edit effects.", FA_MU);
    else if (pg == 0u)
        fa_ctrl_switches(cur);
    else if (pg == 2u)
        fa_mix_switches(cur);
    {   /* the foot: the patch's number (000..199) amber and its name in capitals, the battery at the right */
        int32_t w, nx;
        char nm[16];
        const aafont_t *nf = &AF_N;
        cv_rect(14, 207, 212, 1, FA_SEP);
        fa_preset_label(b, nm);
        w = text_w(&AF_M, b);
        fa_pl_text(14, 219, &AF_M, b, FA_OR, FA_BGF);
        nx = 14 + w + 8;
        if (text_w(&AF_N, nm) > 196 - nx)
            nf = &AF_M;
        fa_pl_text(nx, nf == &AF_N ? 215 : 219, nf, nm, FA_WH, FA_BGF);
        if (cg_dirty)                                    /* (Murilo's build) the sound moved from the preset: a dot */
            cv_rect(nx + text_w(nf, nm) + 5, 225, 5, 5, FA_OR);
        fa_battery(226, 219);
    }
    if (fb_rs_state() == FB_RS_ASK || fb_rs == FB_RS_OK)
        fa_restore_dialog();                              /* the restore question / its progress: over everything */
    else if (fa_gl == 6u)
        fa_support_dialog();
    else if (fa_gl == 8u)
        fa_fr_dialog();
    else if (fa_gl == 5u)
        fa_mon_dialog();
    else if (fa_gl == 1u || fa_gl == 2u || fa_gl == 4u || fa_gl == 7u)
        fa_gl_dialog();
    else if (fa_sc)
        fa_sc_dialog();
    else if (fa_sq)
        fa_seq_dialog();
    else if (fa_ar)
        fa_ar_dialog();
    else if (fa_sv)
        fa_sv_conf ? fa_confirm_dialog() : fa_dialog();
    else if (fmg_fx)
        fa_fx_dialog();
    else if (cg_pop()) {
        cg_draw();                                       /* (Murilo's build: its screens) */
        if (fa_msg_on()) {
            int32_t mw = text_w(&AF_M, fa_msg) + 20;
            cv_rect(120 - mw / 2, 96, mw, 26, FA_OR);
            cv_rect(120 - mw / 2 + 2, 98, mw - 4, 22, FA_POP);
            fa_ctext(120, 102, &AF_M, fa_msg, FA_OR);
        }
    } else if (fa_msg_on()) {
        int32_t mw = text_w(&AF_M, fa_msg) + 20;
        cv_rect(120 - mw / 2, 96, mw, 26, FA_OR);
        cv_rect(120 - mw / 2 + 2, 98, mw - 4, 22, FA_POP);
        fa_ctext(120, 102, &AF_M, fa_msg, FA_OR);
    }
    if (fb_rs_state() == FB_RS_ASK || fb_rs == FB_RS_OK)
        return;                                          /* the restore question is up: no other pop-up over it */
    if (fa_tp)
        fa_tp_draw();
    if (fa_pp_on() && !cg_pop())                          /* (Murilo's build: not over its screens) */
        fa_pp_draw();
    cg_draw_over();
    if (fa_cpu_on())
        fa_cpu_draw();
}

static uint32_t fa_signature(void)
{
    const track_t *t = TSEL;
    uint32_t h = 2166136261u, i;
#ifdef FMINI_DIAG                                    /* the diagnostic pop-up redraws when its numbers move */
    h = (h ^ dg_bend_n ^ dg_on_n << 8 ^ (uint32_t)dg_bend_raw << 12 ^ (uint32_t)dg_run_q8 << 20) * 16777619u;
#endif
    h = (h ^ fa_page ^ (uint32_t)fb_rs_state() << 8 ^ (uint32_t)fb_rs_yes << 12) * 16777619u;
    for (i = 0; i < FMG_NPG; i++)
        h = (h ^ fmg_cur[i]) * 16777619u;
    for (i = 0; i < FG_SIZE; i++)
        h = (h ^ fmini_patch[0][i]) * 16777619u;
    for (i = 0; i < P_COUNT; i++)
        h = (h ^ (uint32_t)t->p[i]) * 16777619u;
    h = (h ^ (uint32_t)t->frel ^ (uint32_t)t->mw << 8) * 16777619u;   /* the RELEASE of the filter, the MOD WHEEL: redraw as they move */
    h = (h ^ fa_base ^ (uint32_t)fa_pp_on() << 8 ^ (uint32_t)fa_cpu_on() << 9) * 16777619u;
    if (fa_gl == 5u)                                      /* the monitor redraws with each message and each scroll step */
        h = (h ^ midi_mon_seq() ^ fa_mon_off << 16) * 16777619u;
    h = (h ^ fa_gl ^ (uint32_t)fa_gl_row << 3 ^ (uint32_t)fa_cc_i << 6 ^ (uint32_t)fm_midi_src << 12 ^ (uint32_t)fm_bt << 17 ^ (uint32_t)fm_midi_ch << 14 ^ (uint32_t)fm_bend_mode << 19 ^ (uint32_t)fa_fr_yes << 24 ^ (uint32_t)fm_vel_sens << 25) * 16777619u;
    h = (h ^ (uint32_t)fa_tune_hz << 7 ^ (uint32_t)(glo_transpose + 16) << 24 ^ (uint32_t)glo_note_prio << 29) * 16777619u;   /* TUNING, TRANSPOSE: the list redraws as they change */
    for (i = 0; i < FA_NCC; i++)
        h = (h ^ fa_cc[i]) * 16777619u;
    h = (h ^ fa_tp ^ (uint32_t)fa_clk << 1) * 16777619u;
#if BOARD_SMK37
    h = (h ^ smk_out_mode ^ (uint32_t)smk_out_ch << 2) * 16777619u;   /* MIDI OUT, MIDI OUT CH */
#endif
    h = (h ^ fa_sv ^ (uint32_t)fa_ar << 4 ^ (uint32_t)fa_ar_row << 5 ^ (uint32_t)song.g[G_BPM] << 8) * 16777619u;
    h = (h ^ (uint32_t)song.g[G_RSIZE] ^ (uint32_t)song.g[G_DRREV] << 7 ^ (uint32_t)song.g[G_CRATE] << 14 ^ (uint32_t)song.g[G_DRLVL] << 21) * 16777619u;   /* FX: DECAY TIME RATE TONE */
    for (i = 0; i < 8u; i++)                                 /* the pop-ups' others, and which pop-up is open */
        h = (h ^ (uint32_t)song.g[FA_GID2[i]]) * 16777619u;
    h = (h ^ fmg_fx) * 16777619u;
    h = (h ^ fa_sv_slot ^ (uint32_t)fa_sv_pos << 8 ^ (uint32_t)(fa_sv_conf | fa_sv_yes << 1) << 12 ^ (uint32_t)t->user << 16 ^ (uint32_t)fa_msg_on() << 24) * 16777619u;
    for (i = 0; i < 12u; i++)
        h = (h ^ (uint8_t)fa_sv_name[i]) * 16777619u;
    h = (h ^ fa_sq ^ (uint32_t)fa_sq_rec << 1 ^ (uint32_t)fa_sq_cur << 2 ^ (uint32_t)song.playing << 8 ^ (uint32_t)fa_sq_title_on() << 7 ^
         (uint32_t)(song.playing ? t->seq_idx : 0u) << 9 ^ (uint32_t)fa_sq_blink() << 16 ^ (uint32_t)fa_sc << 20 ^ (uint32_t)fa_sc_row << 21) * 16777619u;
    for (i = 0; i < NSTEP; i++)
        h = (h ^ (uint32_t)(t->step[i].n ? t->step[i].note[0] : 0u)) * 16777619u;
    h = (h ^ fa_batt()) * 16777619u;                         /* the battery icon */
    h = (h ^ cg_sig()) * 16777619u;                          /* (Murilo's build: its screens) */
    return (h ^ t->preset) * 16777619u;
}

static void fa_splash(void);
#ifdef FMINI_DIAG
/* diagnostic build: the bend's path at the last note-on (the wheel's message count and value, the note's bend, its target, the voice's bend) */
static void fa_cat(char *d, const char *s)
{
    uint32_t n = str_len(d), i = 0;
    while (s[i] && n < 39u)
        d[n++] = s[i++];
    d[n] = 0;
}
/* the diagnostic pop-up (drawn over the whole screen, like SAVE's): the bend's path at the last note-on */
static void fa_diag(void)
{
    char b[40], t[16];
    const uint16_t bgd = FA_POP;
    cv_rect(6, 14, 228, 212, FA_OR);
    cv_rect(8, 16, 224, 208, bgd);
    fa_pc_text(120, 24, &AF_M, "BEND - DIAGNOSTICO", FA_CR, bgd);
    b[0] = 0; fa_cat(b, "MENSAGENS DA RODA: "); fmt_int(t, (int32_t)dg_bend_n); fa_cat(b, t);
    fa_pc_text(120, 64, &AF_S, b, FA_CR, bgd);
    b[0] = 0; fa_cat(b, "ULTIMO VALOR (RAW): "); fmt_int(t, dg_bend_raw); fa_cat(b, t);
    fa_pc_text(120, 84, &AF_S, b, FA_CR, bgd);
    b[0] = 0; fa_cat(b, "NOTA: "); fmt_int(t, dg_on_note); fa_cat(b, t);
    fa_cat(b, "   NOTAS: "); fmt_int(t, (int32_t)dg_on_n); fa_cat(b, t);
    fa_pc_text(120, 104, &AF_S, b, FA_CR, bgd);
    b[0] = 0; fa_cat(b, "BEND NO NOTE-ON: "); fmt_int(t, dg_on_bend); fa_cat(b, t);
    fa_pc_text(120, 124, &AF_S, b, FA_CR, bgd);
    b[0] = 0; fa_cat(b, "ALVO: "); fmt_int(t, dg_on_tgt); fa_cat(b, t);
    fa_cat(b, "   Q8 NO ON: "); fmt_int(t, dg_on_q8); fa_cat(b, t);
    fa_pc_text(120, 144, &AF_S, b, FA_CR, bgd);
    b[0] = 0; fa_cat(b, "BEND DA VOZ AGORA: "); fmt_int(t, dg_run_q8); fa_cat(b, t);
    fa_pc_text(120, 164, &AF_S, b, FA_CR, bgd);
    b[0] = 0; fa_cat(b, "CANAL DA RODA: "); fmt_int(t, dg_bend_ch); fa_cat(b, t);
    fa_cat(b, "   CANAL DA NOTA: "); fmt_int(t, dg_on_ch); fa_cat(b, t);
    fa_pc_text(120, 184, &AF_S, b, FA_CR, bgd);
    fa_pc_text(120, 206, &AF_S, "(atualiza ao tocar e mexer a roda)", FA_MU, bgd);
}
#endif

#if BOARD_SMK37
/* K1 (the virtual MASTER pot, smk_input.h smk_master) turned: the MASTER VOLUME pop-up, 0..100 with its bar, 1.2 s */
/* a fader or K5..K8 moved shows its bank's page for 1 s (after the last move), then the page before comes back (the
 * owner's). Meanwhile "the screen" of the Screen Knobs banks is still that page before (fa_base_page); any button but
 * the four SMK extras brings it back at once, before the button acts */
static uint8_t fa_tmp_back = 0xFF, fa_tmp_pg;            /* the page to come back to (0xFF none), the page shown meanwhile */
static uint32_t fa_tmp_until;
static int fa_tmp_on(void) { return fa_tmp_back != 0xFFu && fa_page == fa_tmp_pg; }
static uint32_t fa_base_page(void) { return fa_tmp_on() ? fa_tmp_back : fa_page; }
static void fa_tmp_end(void)                              /* back to the page before (unless another page was chosen) */
{
    if (fa_tmp_on())
        fa_page = fa_tmp_back;
    fa_tmp_back = 0xFF;
}
static void fa_tmp_show(uint32_t pg)                      /* the bank's page for 1 s; the base page itself: back at once */
{
    uint32_t base = fa_base_page();
    if (pg == base) {
        fa_tmp_end();
        return;
    }
    fa_tmp_back = (uint8_t)base;
    fa_tmp_pg = (uint8_t)pg;
    fa_page = (uint8_t)pg;
    fa_tmp_until = fm1_ms + 1000u;
}
static void fa_tmp_poll(void)
{
    if (fa_tmp_back != 0xFFu && (!fa_tmp_on() || (int32_t)(fm1_ms - fa_tmp_until) >= 0))
        fa_tmp_end();
}
static uint32_t fa_mv_until;
static uint32_t fa_bp_until;                              /* (the bank pop-up's end: below) */
static int32_t fa_mv_last = -1;
static uint32_t fa_mv_val(void) { return (uint32_t)smk_master * 100u / 1023u; }
static int fa_mv_on(void) { return fa_mv_until && (int32_t)(fm1_ms - fa_mv_until) < 0; }
static void fa_mv_poll(void)
{
    int32_t v = (int32_t)fa_mv_val();
    static int32_t cc_last = -1;
    int32_t c = (int32_t)(smk_master >> 3);                /* K1 (MASTER) on MIDI OUT: its CC, 0..127 */
    if (c > 127)
        c = 127;
    if (c != cc_last) {
        if (cc_last >= 0)
            smk_out_cc(SMK_CC_KNOB0, (uint32_t)c);
        cc_last = c;
    }
    if (fa_mv_last >= 0 && v != fa_mv_last) {
        fa_mv_until = fm1_ms + 1200u;
        fa_bp_until = 0;                                  /* (one pop-up at a time: the newest) */
    }
    fa_mv_last = v;
}
/* FADER BANK / KNOB BANK pressed: a pop-up naming what the faders / K5..K8 now set, two lines, 1.2 s (the owner's) */
static const char *fa_bp_l1, *fa_bp_l2;
static uint8_t fa_bp_def;                                 /* the bank shown is the default one */
static int fa_bp_on(void) { return fa_bp_until && (int32_t)(fm1_ms - fa_bp_until) < 0; }
static void fa_bp_show(const char *l1, const char *l2, int dflt)
{
    fa_bp_def = (uint8_t)(dflt != 0);
    fa_bp_l1 = l1;
    fa_bp_l2 = l2;
    fa_bp_until = fm1_ms + 1200u;
    fa_mv_until = 0;                                      /* (one pop-up at a time: the newest) */
    ui.force = 1;
}
static void fa_bp_draw(void)
{
    const uint16_t bg = FA_POP;
    int32_t w1, w2, w;
    if (!fa_bp_on())
        return;
    int dflt = fa_bp_def;                                 /* the default bank: "(default)" on a third line (the owner's) */
    int32_t y = dflt ? 60 : 70, h = dflt ? 120 : 100;
    w1 = text_w(&AF_N, fa_bp_l1);                         /* AF_N: a step under the preset pop-up's AF_L (the owner's) */
    w2 = text_w(&AF_N, fa_bp_l2);
    w = (w1 > w2 ? w1 : w2) + 40;
    if (w < 216)
        w = 216;
    if (w > 236)
        w = 236;
    cv_rect(120 - w / 2, y, w, h, FA_OR);
    cv_rect(122 - w / 2, y + 2, w - 4, h - 4, bg);
    fa_ctext(120, y + 16, &AF_N, fa_bp_l1, FA_CR);
    fa_ctext(120, y + 52, &AF_N, fa_bp_l2, FA_OR);
    if (dflt)
        fa_ctext(120, y + 84, &AF_N, "(default)", FA_MU);
}
static void fa_mv_draw(void)
{
    const uint16_t bg = FA_POP;
    uint32_t v = fa_mv_val();
    char b[8];
    if (!fa_mv_on())
        return;
    /* the preset pop-up's size (the owner's): AF_L, "MASTER VOLUME" on two lines (one is wider than the screen), the bar
     * as much larger */
    cv_rect(12, 36, 216, 168, FA_OR);
    cv_rect(14, 38, 212, 164, bg);
    fa_ctext(120, 46, &AF_L, "MASTER", FA_CR);
    fa_ctext(120, 78, &AF_L, "VOLUME", FA_CR);
    cv_rect(28, 118, 184, 26, FA_LINE);
    cv_rect(31, 121, (int32_t)(178u * v / 100u), 20, FA_OR);
    fmt_int(b, (int32_t)v);
    fa_ctext(120, 154, &AF_L, b, FA_OR);
}
#endif

static void fa_draw(void)
{
    uint32_t sig;
    uint32_t band;
    fa_cpu_watch();
    sig = fa_signature();
#if BOARD_SMK37
    sig = (sig ^ (fa_mv_on() ? 0x80000000u | fa_mv_val() : 0u)) * 16777619u;   /* (the MASTER VOLUME pop-up) */
    sig = (sig ^ (fa_bp_on() ? 0x40000000u ^ (uint32_t)(uintptr_t)fa_bp_l2 : 0u)) * 16777619u;   /* (the bank pop-up) */
#endif
    if (sig == fa_sig_prev && !ui.force)
        return;
    fa_sig_prev = sig;
    ui.force = 0;
    fmg_force_page = (int8_t)fa_page;
    if (fa_gl == 3u) {                                    /* ABOUT: the splash, the version bottom right */
        fa_splash();
        return;
    }
    for (band = 0; band < 2u; band++) {
        cv_begin(240, 120, FA_BGF);
        cv_oy = -(int32_t)band * 120;
        cv_cy0 = 0;
        fa_scene();
#if BOARD_SMK37
        fa_mv_draw();
        fa_bp_draw();
#endif
#ifdef FMINI_DIAG
        fa_diag();
#endif
        cv_oy = 0;
        cv_blit(0, band * 120u);
    }
}

#include "fmini_splash.h"
static void fa_splash(void)                              /* the picture (assets/fmini-splash.png), the version bottom right: power-on (3 s, main.c) and ABOUT */
{
    uint32_t band, x, y;
    for (band = 0; band < 2u; band++) {
        cv_begin(240, 120, 0);
        cv_oy = -(int32_t)band * 120;
        for (y = band * 120u; y < band * 120u + 120u; y++)
            for (x = 0; x < 240u; x++)
                cv_pset((int32_t)x, (int32_t)y, FMINI_SPLASH_PAL[FMINI_SPLASH[y * 240u + x]]);
        cv_text_on(232 - text_w(&AF_S, FMINI_VERSION), 220, &AF_S, FMINI_VERSION, FA_CR, 0);
        cv_oy = 0;
        cv_blit(0, band * 120u);
    }
}

/* ---------------------------------------------------------- control --- */
static void fa_goto(uint32_t pg)
{
    fa_page = (uint8_t)(pg % FA_NPAGE);
    fa_cfg_save();                                        /* (the FX page's globals) */
}
/* HOME: the first screen, FILT (1.21.0, the owner's; it was CTRL, which LFO still opens); the pop-ups close. Power-on
 * starts there too (fa_init). A preset change keeps the page (1.18.0, fa_input) */
#define FA_HOME_PAGE 3u
static void fa_home(void)
{
    fa_sv = 0;
    fa_ar = 0;
    fa_sc = 0;
    fa_sq = 0;
    fa_sq_rec = 0;
    fa_gl_close();
    fa_goto(FA_HOME_PAGE);
}

/* SELECT: one control on; past a page's last control the next page's first (the other way: the last) */
static void fa_select(int32_t s)
{
    uint32_t pg = fa_page, n = pg == 6u ? 4u : fmg_count(pg);   /* FX: the four knobs; the EDIT slots 4..7 are not on the face */
    int32_t c = (int32_t)fmg_curi(pg) + (s > 0 ? 1 : -1);
    if (c < 0) {
        fa_page = (uint8_t)((pg + FA_NPAGE - 1u) % FA_NPAGE);
        fmg_cur[fa_page] = (uint8_t)((fa_page == 6u ? 4u : fmg_count(fa_page)) - 1u);
    } else if (c >= (int32_t)n) {
        fa_page = (uint8_t)((pg + 1u) % FA_NPAGE);
        fmg_cur[fa_page] = 0;
    } else {
        fmg_cur[pg] = (uint8_t)c;
    }
}

/* a factory patch n was just loaded into track t: what its preset_t does not carry (eng_fmini.c fmini_x_t): the arpeggiator
 * (on or off, with the MODE the ARP button turns on), the LFO and the common modulation, the FX settings of the pop-ups and the keys' octave.
 * The tempo stays the player's. Also the Program Change's way in (ui.c midi_pc_load) */
static const uint8_t FA_XG[12] = {G_RTYPE, G_RSIZE, G_RDAMP, G_DTIME, G_DRREV, G_DFDBK, G_ENGGO, G_CDEPTH, G_CRATE, G_INFO, G_DRLVL, G_MIDI};
static void fa_factory_extras(track_t *t, uint32_t n)
{
    fmini_x_t xs, *x = &xs;
    uint32_t i;
    if (n >= FMINI_NSLOT)
        return;
    fb_extra(n, x);                             /* the slot's record (saved or factory) */
    {   uint8_t bnd, wh, frl, arl, vs;          /* the preset's PITCH BEND range, MOD WHEEL position, RELEASEs, VELOCITY SENS. */
        uint32_t l = fb_pset(n, &bnd, &wh, &frl, &arl, &vs);
        t->mw = wh;
        if (t == &trk[0]) {
            fm_bend_mode = bnd;
            fm_vel_sens = vs;
        }
        if (l >= 4u) {                          /* the saved releases */
            t->frel = (uint8_t)(0x80u | frl);
            t->p[P_REL] = (int16_t)arl;
        } else {                                /* an older preset: the RELEASEs are its DECAY, as they always sounded */
            t->frel = 0;
            t->p[P_REL] = t->p[P_DEC];
        }
    }
    t->p[P_AMODE] = x->arp[0] ? x->arp[1] : 0;
    t->p[P_ARATE] = x->arp[2];
    t->p[P_AOCT] = x->arp[3];
    t->p[P_AGATE] = x->arp[4];
    t->p[P_ASWING] = x->arp[5];
    t->p[P_APROB] = x->arp[6];
    t->p[P_AHOLD] = 0;
    t->p[P_AORDER] = 0;
    t->p[P_LEVEL] = x->level;
    t->p[P_LRATE] = x->lfo[0];
    t->p[P_LWAVE] = x->lfo[1];
    t->p[P_LFADE] = x->lfo[2];
    t->p[P_LSYNC] = x->lfo[3];
    t->p[P_LD_PIT] = x->mod[0];
    t->p[P_LD_AMP] = x->mod[1];
    t->p[P_ED_PIT] = x->mod[2];
    if (t != &trk[0])
        return;
    for (i = 0; i < 12u; i++)
        song.g[FA_XG[i]] = (int16_t)clamp(x->fx[i], GP[FA_XG[i]].min, GP[FA_XG[i]].max);
    song.octave = x->oct;
    fa_ar_last = x->arp[1] ? x->arp[1] : 1u;
}

/* SAVE: the track's sound (its patch, the knobs, the sends, the arpeggiator, LFO, FX, octave) as slot k's record, with
 * the name; the steps are not in a preset. 0 = saved (the RAM list shows it at once) */
static int fa_save_slot(uint32_t k, const char *name)
{
    static const uint8_t ENV[4] = {P_ATK, P_DEC, P_SUS, P_REL};
    track_t *t = TSEL;
    uint32_t tr = (uint32_t)(t - trk), n = 0, i, nl = 0;
    uint8_t rec[FB_SLOT], patch[FG_SIZE], par[18], nb[12];
    fmini_x_t x;
    if (k >= FMINI_NSLOT)
        return -1;
    memset(&x, 0, sizeof x);
    x.arp[0] = t->p[P_AMODE] != 0;
    x.arp[1] = (uint8_t)t->p[P_AMODE];
    x.arp[2] = (uint8_t)t->p[P_ARATE];
    x.arp[3] = (uint8_t)t->p[P_AOCT];
    x.arp[4] = (uint8_t)t->p[P_AGATE];
    x.arp[5] = (uint8_t)t->p[P_ASWING];
    x.arp[6] = (uint8_t)t->p[P_APROB];
    x.lfo[0] = (uint8_t)t->p[P_LRATE];
    x.lfo[1] = (uint8_t)t->p[P_LWAVE];
    x.lfo[2] = (uint8_t)t->p[P_LFADE];
    x.lfo[3] = (uint8_t)t->p[P_LSYNC];
    x.level = (uint8_t)t->p[P_LEVEL];
    x.mod[0] = (int8_t)t->p[P_LD_PIT];
    x.mod[1] = (int8_t)t->p[P_LD_AMP];
    x.mod[2] = (int8_t)t->p[P_ED_PIT];
    for (i = 0; i < 12u; i++)
        x.fx[i] = (uint8_t)clamp(song.g[FA_XG[i]], 0, 255);
    x.oct = (int8_t)song.octave;
    for (i = 0; i < 8u; i++)
        par[i] = (uint8_t)(int8_t)t->p[P_E0 + i];
    for (i = 0; i < 4u; i++)
        par[8 + i] = (uint8_t)t->p[ENV[i]];
    par[12] = (uint8_t)(int8_t)t->p[P_ED_FLT];
    par[13] = t->p[P_VOICE] == V_POLY ? 0u : 1u;   /* the factory's meaning: 1 = MONO (legato too), 0 = POLY (2.6.2: MONO was saved as POLY) */
    for (i = 0; i < 4u; i++)
        par[14 + i] = (uint8_t)(clamp(t->p[P_DIST + i], 0, 127) + 1);
    memcpy(patch, fmini_patch[tr], FG_SIZE);
    while (nl < 12u && name[nl]) {
        nb[nl] = (uint8_t)name[nl];
        nl++;
    }
    n = fr_put(rec, FB_SLOT, n, FR_NAME, nb, nl);
    n = fr_put(rec, FB_SLOT, n, FR_PATCH, patch, FG_SIZE);
    n = fr_put(rec, FB_SLOT, n, FR_EXTRA, (const uint8_t *)&x, sizeof x);
    n = fr_put(rec, FB_SLOT, n, FR_PARAM, par, sizeof par);
    {   const uint8_t ps[5] = {(uint8_t)(fm_bend_mode & 3u), (uint8_t)(t->mw & 127u), (uint8_t)FMINI_FREL(t),
                               (uint8_t)(t->p[P_REL] & 127), (uint8_t)(fm_vel_sens & 1u)};   /* as they are now */
        n = fr_put(rec, FB_SLOT, n, FR_PSET, ps, sizeof ps);
    }
    if (!n)
        return -1;
    return fb_write(k, rec, n);                       /* flash (fmini_bank.c), or the host's RAM copy */
}

/* PRESETS: the previous / next patch of the list (factory F1..F8, then the saved ones), round; in the SAVE dialog the slot */
static void fa_preset(int32_t s)
{
    track_t *t = TSEL;
    uint32_t cur, nx;
    if (fa_sv) {
        uint32_t m = fa_sv_n();                           /* AURA Keys: the presets and the NEW slot after them */
        fa_sv_slot = (uint8_t)((fa_sv_slot % m + m + (s > 0 ? 1u : m - 1u)) % m);
        return;                                           /* (2.5.1, the owner's: the name stays, only the slot moves) */
    }
    if (cg_preset_hook(s))                                /* (Murilo's build: the sound was edited: SALVAR / CÓPIA / DESCARTAR first) */
        return;
    /* the presets in the list (AURA Keys: 0..fb_count()-1): the one shown, or the patch the track came from (OWN) */
    cur = t->p[P_E7] >= 0 && t->p[P_E7] < (int32_t)FMINI_NSLOT ? (uint32_t)t->p[P_E7] : fa_base % FMINI_NSLOT;
    {   /* one preset per detent, however fast they came (s: the detents since the last frame, signed); round */
        int32_t m = (int32_t)fb_count(), i = ((int32_t)cur % m + s) % m;
        nx = (uint32_t)(i < 0 ? i + m : i);
    }
    t->user = 0;
    apply_preset_to(t, nx);
    t->p[P_E7] = (int16_t)nx;
    fa_factory_extras(t, nx);                         /* its arpeggiator, LFO, FX settings and octave */
    fmini_poll();
}

/* a page button: the tap opens it */
/* the delay pop-up's TAP TEMPO (the SCL button): the time between two taps is the delay TIME (taps further apart than 1.4 s start again) */
static uint32_t fa_tap_t;
static void fa_tap(void)
{
    uint32_t now = fm1_ms, dt = now - fa_tap_t;
    fa_tap_t = now;
    if (dt >= 100u && dt <= 1400u) {
        int32_t v, best = 0, bd = 1 << 30;
        for (v = 0; v < 128; v++) {                       /* the TIME knob value whose milliseconds are the nearest */
            int32_t d = dly_ms(v) - (int32_t)dt;
            d = d < 0 ? -d : d;
            if (d < bd) {
                bd = d;
                best = v;
            }
        }
        song.g[G_DRREV] = (int16_t)best;
        fmg_gdirty = 1;
    }
}

/* FACTORY RESET's YES: every saved preset forgotten (fmini_bank.c fb_reset_all), GLOBAL's settings as they come, saved;
 * the sound playing is its slot's factory preset again */
static void fa_factory_reset(void)
{
    track_t *t = TSEL;
    uint32_t cur = fa_cur_slot();
    int rc = fb_reset_all();
    fa_cfg_defaults();
    fa_clk_apply();
    fa_cfg_dirty = 1;
    fa_cfg_save();
    panic_req |= 1u;                                      /* (the notes held: none may hang) */
    t->user = 0;
    apply_preset_to(t, cur);
    t->p[P_E7] = (int16_t)cur;
    fa_factory_extras(t, cur);
    fmini_poll();
    str_cpy(fa_msg, rc == 0 ? "RESET DONE" : "RESET ERROR", 16);
    fa_msg_until = fm1_ms + 1500u;
    ui.force = 1;
}

#include "coringao.c"                                    /* Murilo's build */

static void fa_buttons(uint32_t pressed)
{
    static const uint8_t PG_BTN[5] = {B_LFO, B_EDIT, B_SCL, B_FX, B_ENV};   /* (GLO: global, ARP, SEQ, REC, PLAY: their own) */
    uint32_t i;
    if (fa_gl == 6u && pressed) {                         /* SUPPORT: any key goes back to GLOBAL */
        fa_gl = 1u;
        fa_gl_row = FA_GL_SUP;
        return;
    }
    if (fa_gl == 8u && pressed) {                         /* FACTORY RESET's question: SAVE on YES resets, on NO goes back;
                                                           * any other key goes back to GLOBAL */
        if (((pressed >> panel.btn[B_SAVE]) & 1u) && fa_fr_yes) {
            fa_factory_reset();
            fa_gl_close();                                 /* (the RESET DONE message shows over the page) */
            return;
        }
        fa_gl = 1u;
        fa_gl_row = FA_GL_FR;
        return;
    }
    if (fa_gl == 5u && pressed) {                         /* MIDI MONITOR: any key goes back to MIDI SETTINGS, and does nothing else */
        fa_mon_close();
        return;
    }
    if (fa_tp && pressed) {                               /* TAP TEMPO: EDIT taps; any other button closes it, and does nothing else */
        if (pressed == 1u << panel.btn[B_EDIT])
            fa_tp_tap();
        else
            fa_tp = 0;
        return;
    }
    if ((pressed >> panel.btn[B_HOME]) & 1u) {            /* HOME: the first screen, FILT; the pop-ups close */
        fa_home();
        return;
    }
    {   /* GLO held 0.5 s (1.23.0, the owner's): ABOUT, from anywhere (the press did its tap first; the list's
         * cursor on ABOUT, so GLO or an encoder goes back to it) */
        static uint8_t fa_glo_down;
        static uint32_t fa_glo_t0;
        if ((pressed >> panel.btn[B_GLO]) & 1u) {
            fa_glo_down = 1;
            fa_glo_t0 = fm1_ms;
        } else if (fa_glo_down) {
            if (!((fm1_in.buttons >> panel.btn[B_GLO]) & 1u))
                fa_glo_down = 0;
            else if ((uint32_t)(fm1_ms - fa_glo_t0) >= 500u) {
                fa_glo_down = 0;
                fa_sv = 0;
                fa_ar = 0;
                fa_sc = 0;
                fa_sq = 0;
                fa_sq_rec = 0;
                fa_gl_row = FA_GL_ABT;                     /* (ABOUT's row) */
                fa_gl = 3u;
            }
        }
    }
    if ((pressed >> panel.btn[B_GLO]) & 1u) {             /* GLO: the global pop-up; inside a list, one level back */
        fa_sv = 0;
        fa_ar = 0;
        fa_sc = 0;
        fa_sq = 0;
        fa_sq_rec = 0;
        if (!fa_gl) {
            fa_gl = 1;
            fa_gl_row = 0u;
        } else if (fa_gl == 2u)
            fa_gl = 4u;                                    /* MIDI CC -> MIDI SETTINGS (its row kept) */
        else if (fa_gl == 4u || fa_gl == 3u) {             /* MIDI SETTINGS / ABOUT -> GLOBAL */
            fa_gl_row = fa_gl == 3u ? FA_GL_ABT : 0u;
            fa_gl = 1;
        } else
            fa_gl_close();
        return;
    }
    {   /* ARP: a tap turns the arpeggiator on / off (the button lights); held, HOLD on / off. The pop-up shows it.
         * With the pop-up closed and the arpeggiator on, a tap only opens the pop-up: the arpeggio stays on */
        uint32_t down = (fm1_in.buttons >> panel.btn[B_ARP]) & 1u;
        if ((pressed >> panel.btn[B_ARP]) & 1u) {
            fa_arp_down = 1;
            fa_arp_done = 0;
            fa_arp_t0 = fm1_ms;
        }
        if (fa_arp_down) {
            if (!down) {
                fa_arp_down = 0;
                if (!fa_arp_done) {                           /* the tap */
                    track_t *t = TSEL;
                    if (!(t->p[P_AMODE] && !fa_ar)) {         /* (not: on, and off the pop-up: that tap only opens it) */
                        if (t->p[P_AMODE]) {
                            fa_ar_last = (uint8_t)t->p[P_AMODE];
                            t->p[P_AMODE] = 0;
                        } else {
                            t->p[P_AMODE] = fa_ar_last ? fa_ar_last : 1;
                        }
                    }
                    fa_arp_show();
                }
            } else if (!fa_arp_done && (uint32_t)(fm1_ms - fa_arp_t0) >= 450u) {   /* the hold */
                fa_arp_done = 1;
                TSEL->p[P_AHOLD] = (int16_t)!TSEL->p[P_AHOLD];
                fa_arp_show();
            }
        }
    }
    {   /* REC: a tap arms / disarms it (it lights; the next notes go into the SEQ slots). Held (HOLD REC TO CLEAR) empties
         * the sequence, and the release is then no tap */
        uint32_t down = (fm1_in.buttons >> panel.btn[B_REC]) & 1u;
        if ((pressed >> panel.btn[B_REC]) & 1u) {
            fa_rec_down = 1;
            fa_rec_done = 0;
            fa_rec_t0 = fm1_ms;
        }
        if (fa_rec_down) {
            if (!down) {
                fa_rec_down = 0;
                if (!fa_rec_done) {                           /* the tap */
                    fa_sq_rec = (uint8_t)!fa_sq_rec;
                    if (fa_sq_rec) {
                        fa_sq_cur = 0;
                        fa_sq_fresh = 1;
                        fa_sv = 0;
                        fa_ar = 0;
                        fa_sc = 0;
                        fa_gl_close();
                        fa_sq = 1;
                    }
                }
            } else if (!fa_rec_done && (uint32_t)(fm1_ms - fa_rec_t0) >= 700u) {   /* HOLD REC TO CLEAR */
                fa_rec_done = 1;
                fa_seq_clear();
            }
        }
    }
    if ((pressed >> panel.btn[B_PLAY]) & 1u)              /* PLAY / STOP the sequence */
        transport_req = (song.playing || transport_req == 1u) ? 2u : 1u;
    {   /* SEQ. Outside the sequencer, a press (not the release) opens its grid, with the word SEQUENCER for 0.5 s, and
         * holding does nothing more. Inside the grid: a tap (decided on release) closes it, and a hold (450 ms) opens the
         * settings pop-up (MODE, RATE, GATE, TEMPO). On the settings pop-up, a press goes back to the grid */
        uint32_t down = (fm1_in.buttons >> panel.btn[B_SEQ]) & 1u;
        if ((pressed >> panel.btn[B_SEQ]) & 1u) {
            fa_seq_down = 1;
            fa_seq_done = 1;                              /* (set below when a hold or a tap is still to come) */
            fa_seq_t0 = fm1_ms;
            if (fa_sc) {                                  /* the settings pop-up: back to the grid */
                fa_sc = 0;
                fa_sq = 1;
                fa_sq_title_until = 0;
            } else if (!fa_sq) {                          /* outside the sequencer: its grid opens now */
                fa_sv = 0;
                fa_ar = 0;
                fa_gl_close();
                fa_sq = 1;
                fa_sq_title_until = fm1_ms + 500u;
            } else {                                      /* inside the grid: a tap closes it, a hold opens the settings */
                fa_seq_done = 0;
            }
        }
        if (fa_seq_down) {
            if (!down) {
                fa_seq_down = 0;
                if (!fa_seq_done) {                       /* the tap inside the grid: it closes */
                    fa_sq = 0;
                    fa_sq_rec = 0;
                }
            } else if (!fa_seq_done && (uint32_t)(fm1_ms - fa_seq_t0) >= 450u) {   /* the hold inside the grid */
                fa_seq_done = 1;
                fa_sq = 0;
                fa_sq_rec = 0;
                fa_sc = 1;
                fa_sc_row = 0;
            }
        }
    }
    if ((pressed >> panel.btn[B_SAVE]) & 1u) {            /* SAVE: open the dialog; again: write */
        fa_ar = 0;
        fa_sc = 0;
        fa_sq = 0;
        fa_sq_rec = 0;
        fa_gl_close();
        if (fa_sv)
            fa_sv_press();
        else
            fa_sv_open();
        return;
    }
    if (fmg_fx == 2u && ((pressed >> panel.btn[B_SCL]) & 1u)) {   /* the delay pop-up: SCL taps the tempo, it does not leave */
        fa_tap();
        pressed &= ~(1u << panel.btn[B_SCL]);
    }
    for (i = 0; i < 5u; i++)
        if ((pressed >> panel.btn[PG_BTN[i]]) & 1u) {
            if (PG_BTN[i] == B_EDIT && fa_page == 3u) {   /* EDIT on FILT: PRESET SETTINGS, the list; EDIT again closes it */
                fa_gl = fa_gl == 7u ? 0u : 7u;
                fmg_cur[7] = 0u;
                fa_sv = 0;
                fa_ar = 0;
                fa_sc = 0;
                fa_sq = 0;
                fa_sq_rec = 0;
                continue;
            }
            if (PG_BTN[i] == B_FX && fa_page == 6u) {     /* FX again: round the four pop-ups, then back to the page */
                fa_sv = 0;
                fa_ar = 0;
                fa_sc = 0;
                fa_sq = 0;
                fa_sq_rec = 0;
                fa_gl_close();
                fmg_fx = (uint8_t)((fmg_fx + 1u) % 5u);
                if (!fmg_fx)
                    fa_cfg_save();
                continue;
            }
            fmg_fx = 0;
            fa_sv = 0;                                    /* a page button cancels the dialog */
            fa_ar = 0;
            fa_sc = 0;
            fa_sq = 0;
            fa_sq_rec = 0;
            fa_gl_close();
            if (PG_BTN[i] == B_ENV) {
                fa_env_last = (uint8_t)(fa_page == 4u ? 5u : 4u);
                fa_goto(fa_env_last);
            } else {
                static const uint8_t TO[5] = {0, 3, 1, 6, 4};      /* LFO CTRL, EDIT FILT, SCL OSC (again: MIX), FX, ENV */
                fa_goto(PG_BTN[i] == B_SCL && fa_page == 1u ? 2u : TO[i]);
            }
        }
    if ((pressed >> panel.btn[B_OCTDN]) & 1u)
        song.octave = song.octave > -3 ? song.octave - 1 : song.octave;
    if ((pressed >> panel.btn[B_OCTUP]) & 1u)
        song.octave = song.octave < 3 ? song.octave + 1 : song.octave;
}

/* the instrument is MONO, like the one it follows (one voice: a new key retriggers the contours and glides when GLIDE
 * is on, the lowest key wins), or POLY (CTRL's VOICES: 12 voices); it is part of the preset (P_VOICE is in its record).
 * Whatever else a patch or a record says (LEGATO, UNISON, a factory patch's own) plays MONO */
static void fa_mono(void)
{
    uint32_t i;
    for (i = 0; i < NTRK; i++) {
        if (trk[i].p[P_VOICE] != V_POLY)
            trk[i].p[P_VOICE] = V_MONO;
        trk[i].p[P_PRIO] = 1;
    }
}

/* a reset (fb_rs_apply) changes the preset's record in flash; the track that shows it keeps the old values in RAM,
 * so it is loaded again here (only the FMINI track on its own preset, or every reset of all of them) */
static void fa_reload_reset(void)
{
    track_t *t = TSEL;
    uint32_t cur;
    if (t->eng_req != ENGI_FMINI)
        return;
    cur = t->p[P_E7] >= 0 && t->p[P_E7] < (int32_t)FMINI_NSLOT ? (uint32_t)t->p[P_E7] : FMINI_NSLOT;
    if (cur >= FMINI_NSLOT || (fb_rs_k != FB_RS_ALL && cur != fb_rs_k))
        return;
    apply_preset_to(t, cur);
    t->p[P_E7] = (int16_t)cur;
    fa_factory_extras(t, cur);
}

#if BOARD_SMK37
/* ------------------------------------------------ the SMK-37's extras --- *
 * (smk37-port.yaml, the owner's choices) The 16 pads are the UI's (smk_input.h smk_pad_ui): a preset picker, the 16
 * presets of the page that holds the loaded one, dim blue (the loaded one bright white), a pad
 * loads its preset; in the SEQ pop-up they show 16 of its 64 slots (the page of the step that plays, or of the slot a
 * take writes next) in the pop-up's colours. FADER BANK: the faders set the four knobs of A.ENV (the default), F.ENV,
 * MIX, or the page on the screen (its four knobs, the FM-1's K1..K4); KNOB BANK: K5..K8 set the four knobs of FILT (the
 * default), CTRL (LFO), FX, or the page on the screen. Each press shows a pop-up naming the bank for 1.2 s; the button
 * is lit off its default. < / >: the previous / next preset; held 1 s, ten a second. K1 (MASTER) turned: the MASTER
 * VOLUME pop-up. */
#define FA_BANK_SCREEN 3u                                 /* the fourth bank of both: the page on the screen */
static uint8_t fa_fbank, fa_fbank_new = 1;                /* 0 A.ENV, 1 F.ENV, 2 MIX, 3 the screen */
static const uint8_t FA_FB_PAGE[3] = {5u, 4u, 2u};
static const char *const FA_FB_NAME[4] = {"AMP ENV", "FILTER ENV", "MIXER", "Screen Knobs"};
static uint8_t fa_kbank = FA_BANK_SCREEN;                                 /* 0 FILT, 1 CTRL (LFO), 2 FX, 3 the screen */
static const uint8_t FA_KB_PAGE[3] = {3u, 0u, 6u};
static const char *const FA_KB_NAME[4] = {"FILTER", "LFO", "FX", "Screen Knobs"};
static uint32_t fa_kbank_page(void)                       /* the page K5..K8 set */
{
    return fa_kbank >= FA_BANK_SCREEN ? fa_base_page() : FA_KB_PAGE[fa_kbank];
}

static uint32_t fa_ctl_of(uint32_t pg, uint32_t i)       /* page pg's control i -> the control number (fa_ctl_apply) */
{
    uint32_t p, n = 0;
    for (p = 0; p < pg; p++)
        n += fmg_count(p) - (p == 0u);                   /* (as fa_ctl_loc) */
    return n + i;
}

/* the four faders on the bank's page (main.c calls it each frame); a fader takes over only once it moves (also after a
 * bank change), so nothing jumps; one moved shows its page (when no pop-up is up) */
static void fa_smk_faders(void)
{
    static uint8_t last[4] = {0xFF, 0xFF, 0xFF, 0xFF};
    uint32_t i, scr = fa_fbank >= FA_BANK_SCREEN, pg = scr ? fa_base_page() : FA_FB_PAGE[fa_fbank % 3u];
    if (fa_fbank_new) {
        fa_fbank_new = 0;
        for (i = 0; i < 4u; i++)
            last[i] = 0xFF;
    }
    for (i = 0; i < 4u; i++) {
        uint32_t v = fm1_in.fader[i];
        if (last[i] == 0xFF || fm1_in.frames < 200u) {   /* (the first readings settle) */
            last[i] = (uint8_t)v;
            continue;
        }
        if (v == last[i])
            continue;
        last[i] = (uint8_t)v;
        smk_out_cc(SMK_CC_FADER0 + i, v);                 /* the fader's own CC on MIDI OUT (smk_midi_out.c) */
        if (!fa_gl && !fa_sq && !fa_ar && !fa_sv && !fa_sc && !fmg_fx)
            fa_tmp_show(pg);                              /* its page for 1 s (Screen Knobs: the page before, at once) */
        fmg_force_page = (int8_t)pg;
        fa_ctl_apply(fa_ctl_of(pg, i), v);
        fmg_force_page = (int8_t)fa_page;
        ui.force = 1;
    }
}

static void fa_smk_input(uint32_t pressed)
{
    static uint32_t lr_t0, lr_next;
    static int32_t lr_dir;
    uint32_t hits, p, cur;
    int32_t d = ((pressed >> SMK_BTN_RIGHT) & 1u) ? 1 : ((pressed >> SMK_BTN_LEFT) & 1u) ? -1 : 0;
    smk_pad_ui = 1;
    if (d && cg_lr(d))                                      /* (Murilo's build: in the setlist, the songs) */
        d = 0;
    fa_mv_poll();
    fa_tmp_poll();
    if ((pressed >> SMK_BTN_FADER_BANK) & 1u) {            /* FADER BANK: A.ENV -> F.ENV -> MIX -> the screen, its pop-up */
        fa_fbank = (uint8_t)((fa_fbank + 1u) % 4u);
        fa_fbank_new = 1;
        fa_bp_show("Faders:", FA_FB_NAME[fa_fbank], fa_fbank == 0u);
    }
    if ((pressed >> SMK_BTN_KNOB_BANK) & 1u) {             /* KNOB BANK: FILT -> CTRL (LFO) -> FX -> the screen, its pop-up */
        fa_kbank = (uint8_t)((fa_kbank + 1u) % 4u);
        fa_bp_show("Knobs K2-K5:", FA_KB_NAME[fa_kbank], fa_kbank == FA_BANK_SCREEN);
    }
    /* < / >: the previous / next preset; held 0.66 s, they run on and speed up (fa_lr_rate: 10, then 20 a second). They only choose: the
     * pop-up shows the slot they have reached and it is loaded when the button is let go (in the SAVE dialog they move
     * its slot at once, as PRESETS does) */
    if (fa_gl || fa_sq || fa_ar || fa_sc) {               /* (a pop-up opened meanwhile: the run is dropped) */
        if (fa_pp_pend >= 0)
            fa_pp_until = 0;
        fa_pp_pend = -1;
    }
    if (d) {
        lr_dir = d;
        lr_t0 = fm1_ms;
        lr_next = fm1_ms + 660u;
    } else if (lr_dir && !((fm1_in.buttons >> (lr_dir > 0 ? SMK_BTN_RIGHT : SMK_BTN_LEFT)) & 1u)) {
        lr_dir = 0;
        if (fa_pp_pend >= 0) {                            /* let go: the slot reached is loaded */
            int32_t k = fa_pp_pend, c = (int32_t)fa_cur_slot();
            fa_pp_pend = -1;
            if (k != c && !fa_sv)
                fa_preset(k - c);
            ui.force = 1;
        }
    } else if (lr_dir && (int32_t)(fm1_ms - lr_next) >= 0) {
        int32_t st;
        lr_next += fa_lr_rate(fm1_ms - lr_t0, &st);
        d = lr_dir * st;
    }
    if (d && !fa_gl) {
        if (fa_sv)
            fa_preset(d);
        else if (!fa_sq && !fa_ar && !fa_sc) {
            int32_t m = (int32_t)fb_count(), k = (fa_pp_pend >= 0 ? fa_pp_pend : (int32_t)fa_cur_slot()) % m + d;
            fa_pp_pend = (int16_t)(((k % m) + m) % m);
            ui.force = 1;
        }
    }
    if (fa_pp_pend >= 0)
        fa_pp_until = fm1_ms + 1000u;                     /* the pop-up stays while they run */
    fm1_irq_off();
    hits = smk_pad_hits;
    smk_pad_hits = 0;
    fm1_irq_on();
    if (cg_pad_hits(hits))                                  /* (Murilo's build: the pads' modes) */
        return;
    if (!hits || fa_gl || fa_sq || fa_sc)                 /* (the SEQ's pads show its steps: no action) */
        return;
    cur = fa_sv ? fa_sv_slot : fa_cur_slot();
    for (p = 0; p < SMK_NPAD; p++)
        if ((hits >> p) & 1u) {
            uint32_t k = cur / 16u * 16u + p;             /* pads 1-8 the top row: hardware pads 0..7 */
            if (k >= (fa_sv ? fa_sv_n() : fb_count()))  /* AURA Keys: only the presets in the list (SAVE: and NEW) */
                continue;
            if (fa_sv) {                                  /* the SAVE dialog: the slot it writes */
                fa_sv_slot = (uint8_t)k;                  /* (the name stays: 2.5.1) */
            } else if (k != cur) {
                fa_preset((int32_t)k - (int32_t)cur);
            }
            cur = k;
        }
}

/* the pads' colours, over smk_leds' picture (fa_leds) */
static void fa_pad(uint32_t p, uint32_t rgb, uint32_t lv)   /* lv 0..256 */
{
    padled_set(p, (uint8_t)(((rgb >> 16) & 255u) * lv >> 8), (uint8_t)(((rgb >> 8) & 255u) * lv >> 8),
               (uint8_t)((rgb & 255u) * lv >> 8));
}
static void fa_smk_pads(void)
{
    uint32_t p;
    if ((int32_t)(fm1_ms - padled_hold_until) < 0)        /* (console padtest has them) */
        return;
    if (fa_sq) {                                          /* the SEQ pop-up: 16 of its 64 slots, as on its grid */
        const track_t *t = TSEL;
        uint32_t len = (uint32_t)clamp(t->p[P_SLEN], 1, NSTEP), now = song.playing ? t->seq_idx % len : 99u, base;
        base = (now < NSTEP ? now : fa_sq_rec ? fa_sq_cur : 0u) / 16u * 16u;   /* the bank of 16 follows the step that
                                                                                 * plays (stopped: the slot a take writes) */
        for (p = 0; p < SMK_NPAD; p++) {
            uint32_t i = base + p;
            /* (the owner's) each window of 16 its colour: 1..16 blue, 17..32 red, 33..48 yellow, 49..64 green; a step
             * with a note lit in it, the one that plays white, the others (rests, empty) dark */
            static const uint32_t WIN[4] = {0xC2604Cu, 0xC47880u, 0x9888A8u, 0xE2D4BCu};   /* mum: terra rose lilac beige */
            if (i >= NSTEP)
                fa_pad(p, 0, 0);
            else if (i == now)
                fa_pad(p, 0xF0E8D8u, 256u);               /* the step that plays: cream */
            else if (i < len && t->step[i].n)
                fa_pad(p, WIN[i / 16u], 128u);            /* a note: its window's colour */
            else if (fa_sq_rec && i == fa_sq_cur && fa_sq_blink())
                fa_pad(p, 0xECE4D0u, 160u);               /* the next slot of the take: cream */
            else
                fa_pad(p, 0, 0);                          /* no note: dark */
        }
        return;
    }
    if (cg_pads()) {                                      /* (Murilo's build: the pads' modes) */
        cg_pads_vis();
        return;
    }
    {
        uint32_t cur = fa_sv ? fa_sv_slot : fa_pp_pend >= 0 ? (uint32_t)fa_pp_pend : fa_cur_slot(), base = cur / 16u * 16u;
        for (p = 0; p < SMK_NPAD; p++) {
            uint32_t k = base + p;
            if (k >= (fa_sv ? fa_sv_n() : fb_count()))  /* AURA Keys: a pad past the list is dark */
                fa_pad(p, 0, 0);
            else
                fa_pad(p, k == cur ? 0xF0E8D8u : 0xC2604Cu, k == cur ? 256u : 28u);   /* mum: dim terra, the chosen one cream */   /* (the owner's, 2.5.10) dim blue, the
                                                                                     * chosen one bright white */
        }
    }
    cg_pads_vis();
}
#endif

static void fa_input(void)
{
    uint32_t pressed = fm1_input_edges(0), k;
    int32_t s;
    (void)fm1_input_note_edges();
    /* any input keeps the screen awake (ui.c scrn.idle, which the idle light show waits 60 s for): a key, a button, a knob.
     * ui_input.c's scr_input does this in Felucca's UI; the FMini-1 screen has its own input, so it does it here */
    if (panel_took_moved() | pressed | fm1_in.notes | fm1_in.buttons)
        scrn.idle = fm1_ms;
    if (fb_rs_state() == FB_RS_ASK || fb_rs == FB_RS_OK) {  /* the restore question (or its progress): nothing else */
        if (fb_rs == FB_RS_ASK) {
            if ((s = panel_enc(EN_ALGO)) != 0)
                fb_rs_yes = s > 0;
            {   static const uint8_t RS_BTN[5] = {B_LFO, B_EDIT, B_SCL, B_FX, B_ENV};   /* the page buttons: NO */
                for (k = 0; k < 5u; k++)
                    if ((pressed >> panel.btn[RS_BTN[k]]) & 1u)
                        fb_rs = FB_RS_NO;
            }
            if ((pressed >> panel.btn[B_SAVE]) & 1u) {
                fb_rs = fb_rs_yes ? FB_RS_OK : FB_RS_NO;
                if (fb_rs == FB_RS_OK && fb_rs_k != FB_NSLOT) {                        /* a reset: done here, at YES */
                    if (fb_rs_apply() != 0)
                        fb_rs = FB_RS_NO;
                    else
                        fa_reload_reset();
                }
            }
            fb_rs_touch();
            ui.force = 1;
        }
        (void)panel_enc(EN_SELECT);
        (void)panel_enc(EN_PRESET);
        for (k = 0; k < 4u; k++)
            (void)panel_enc(EN_K1 + k);
        return;
    }
    midi_take();                                            /* MIDI IN notes */
    midi_pc_poll();                                         /* Program Change: a patch */
    fmini_poll();                                            /* SLOT turned: its patch */
    settings_later_poll();
    if (TSEL->eng_req != ENGI_FMINI) {                       /* an old autosave: the instrument is FMINI */
        set_engine_of(TSEL, ENGI_FMINI);
        apply_preset_to(TSEL, 0);
        fmini_poll();
    }
    song.sel = 0;
    fa_mono();
    fmg_glide_sync();                                       /* the patch's GLIDE switch and time -> the track's */
    fa_clk_apply();                                         /* MIDI CLOCK: the setting is the global CLK */
    fmg_force_page = (int8_t)fa_page;
    if (!fa_ar && !fa_sq && !fa_sc)
        fa_tp = 0;                                          /* the TAP TEMPO pop-up lives over the ARP or SEQ pop-up alone */
#if BOARD_SMK37
    if (pressed & ~((1u << SMK_BTN_KNOB_BANK) | (1u << SMK_BTN_FADER_BANK) | (1u << SMK_BTN_LEFT) | (1u << SMK_BTN_RIGHT)))
        fa_tmp_end();                                       /* a button: the page a fader or K5..K8 showed goes first */
#endif
    cg_frame();                                             /* (Murilo's build: its modes, the dot, the beats) */
    pressed = cg_buttons(pressed);                          /* .. and the buttons that are its own now */
    fa_buttons(pressed);
#if BOARD_SMK37
    fa_smk_input(pressed);
#endif
#if BOARD_SMK37
    if ((s = panel_enc(EN_PRESET)) != 0 && !fa_gl && !cg_k8(s)) {   /* (2.7: on SONS's screen, the sound's reverb) */
        /* AURA (the owner's): K8 is fixed to the FILTER's CUTOFF (page FILT, control 0); turned, it shows FILT for 1 s like
         * a fader and the page before comes back; the cursor stays where it is. In the SAVE dialog it still
         * moves the slot (< / > do as well) */
        if (fa_sv)
            fa_preset(s);
        else {
            if (!fa_sq && !fa_ar && !fa_sc && !fmg_fx)
                fa_tmp_show(FA_HOME_PAGE);                 /* as a fader: the FILT page for 1 s, then the page before */
            fmg_force_page = (int8_t)FA_HOME_PAGE;
            fmg_turn(FA_HOME_PAGE, 0u, s, EN_PRESET);
            fmg_force_page = (int8_t)fa_page;
        }
    }
#else
    if ((s = panel_enc(EN_PRESET)) != 0 && !fa_gl)
        fa_preset(s);
#endif
    fa_track_preset();                                      /* a new preset (the knob, a Program Change, a saved one): the screen stays */
    fa_cc_poll();                                         /* the CCs the MIDI inputs brought */
    if (cg_input())                                       /* (Murilo's build: its screens have the encoders) */
        return;
    if (fa_gl || fa_sq || fa_ar || fa_sv || fa_page != 6u)
        fmg_fx = 0;
    if (fa_page != 3u && fa_gl == 7u)
        fa_gl = 0u;                                       /* PRESET SETTINGS lives on FILT alone */
    if (fmg_fx) {                                         /* an FX pop-up: K1..K4 its four knobs, SELECT / ALGO as on a page */
        uint32_t pg = 7u + fmg_fx;
        fmg_force_page = (int8_t)pg;
        if ((s = panel_enc(EN_SELECT)) != 0)
            fmg_cur[pg] = (uint8_t)((fmg_cur[pg] + 4u + (s > 0 ? 1u : 3u)) % 4u);
        if ((s = panel_enc(EN_ALGO)) != 0)
            fmg_turn(pg, fmg_cur[pg] % 4u, s, EN_ALGO);
        for (k = 0; k < 4u; k++)
            if ((s = panel_enc(EN_K1 + k)) != 0) {
                fmg_turn(pg, k, s, EN_K1 + k);
                fmg_cur[pg] = (uint8_t)k;
            }
        return;
    }
    if (fa_gl == 6u) {                                    /* SUPPORT: ALGORITHM goes back to GLOBAL */
        for (k = 0; k < 4u; k++)
            (void)panel_enc(EN_K1 + k);
        (void)panel_enc(EN_PRESET);
        (void)panel_enc(EN_SELECT);
        if (panel_enc(EN_ALGO) != 0) {
            fa_gl = 1u;
            fa_gl_row = FA_GL_SUP;
        }
        return;
    }
    if (fa_gl == 8u) {                                    /* FACTORY RESET's question: ALGORITHM YES / NO */
        for (k = 0; k < 4u; k++)
            (void)panel_enc(EN_K1 + k);
        (void)panel_enc(EN_PRESET);
        (void)panel_enc(EN_SELECT);
        if ((s = panel_enc(EN_ALGO)) != 0)
            fa_fr_yes = s > 0;
        return;
    }
    if (fa_gl == 5u) {                                    /* MIDI MONITOR: SELECT scrolls, ALGORITHM goes back to MIDI SETTINGS */
        for (k = 0; k < 4u; k++)
            (void)panel_enc(EN_K1 + k);
        (void)panel_enc(EN_PRESET);
        if ((s = panel_enc(EN_SELECT)) != 0) {
            if (s > 0 && fa_mon_off < fa_mon_max())
                fa_mon_off++;                             /* clockwise: older */
            else if (s < 0 && fa_mon_off > 0)
                fa_mon_off--;
        }
        if (panel_enc(EN_ALGO) != 0)
            fa_mon_close();
        return;
    }
    if (fa_gl) {                                          /* the GLO pop-up (the page's knobs wait) */
        for (k = 0; k < 4u; k++)
            (void)panel_enc(EN_K1 + k);
        (void)panel_enc(EN_PRESET);
        if (fa_gl == 1u) {                                /* GLOBAL: MIDI SETTINGS, TUNING, TRANSPOSE, NOTE PRIORITY, FACTORY RESET,
                                                           * SUPPORT, ABOUT */
            if ((s = panel_enc(EN_SELECT)) != 0)
                fa_gl_row = (uint8_t)((fa_gl_row + FA_GL_N + (s > 0 ? 1u : FA_GL_N - 1u)) % FA_GL_N);
            if ((s = panel_enc(EN_ALGO)) != 0) {
                if (fa_gl_row == 0u) {
                    fa_gl = 4u;                            /* MIDI SETTINGS: its first line */
                    fa_gl_row = 0u;
                } else if (fa_gl_row == 1u) {               /* TUNING: 410 .. 470 Hz, 1 Hz a click */
                    fa_tune_hz = (uint16_t)clamp((int32_t)fa_tune_hz + (s > 0 ? 1 : -1), 410, 470);
                    glo_tune_c = FA_TUNE_C[fa_tune_hz - 410u];
                    fa_cfg_dirty = 1;
                } else if (fa_gl_row == 2u) {               /* TRANSPOSE: -12 .. +12 semitones */
                    glo_transpose = clamp(glo_transpose + (s > 0 ? 1 : -1), -12, 12);
                    panic_req |= 1u;                       /* the notes held now sound elsewhere: none may hang */
                    fa_cfg_dirty = 1;
                } else if (fa_gl_row == 3u) {               /* NOTE PRIORITY: LOW, HIGH, LAST (the order of the list) */
                    static const uint8_t NP[3] = {1, 2, 0};
                    uint32_t k2 = glo_note_prio == 2u ? 1u : glo_note_prio == 0u ? 2u : 0u;
                    k2 = (uint32_t)((k2 + 3u + (s > 0 ? 1u : 2u)) % 3u);
                    glo_note_prio = NP[k2];
                    panic_req |= 1u;                       /* the note sounding may change: none may hang */
                    fa_cfg_dirty = 1;
#if BOARD_SMK37
                } else if (fa_gl_row == FA_GL_PED) {         /* PEDAL POLARITY: NORMAL, REVERSE */
                    sus_rev ^= 1u;
                    fa_cfg_dirty = 1;
#endif
                } else if (fa_gl_row == FA_GL_FR) {
                    fa_gl = 8u;                            /* FACTORY RESET: its question, NO first */
                    fa_fr_yes = 0;
                } else if (fa_gl_row == FA_GL_SUP)
                    fa_gl = 6u;                            /* CREDITS (with the site's QR code) */
                else if (fa_gl_row == FA_GL_CG)
                    cg_open(CG_SET, 0);                    /* (Murilo's build: TEMA, KIT NAS TECLAS, PEDAL, ...) */
                else
                    fa_gl = 3u;                            /* ABOUT */
            }
        } else if (fa_gl == 4u) {                         /* MIDI SETTINGS */
            if ((s = panel_enc(EN_SELECT)) != 0)
                fa_gl_row = (uint8_t)((fa_gl_row + FA_MS_N + (s > 0 ? 1u : FA_MS_N - 1u)) % FA_MS_N);
            if ((s = panel_enc(EN_ALGO)) != 0) {
#if BOARD_SMK37
                if (fa_gl_row == 0u) {                      /* MIDI OUT: ALL, USB, TRS */
                    smk_out_mode = (uint8_t)clamp((int32_t)smk_out_mode + (s > 0 ? 1 : -1), 0, 2);
                    smk_trs_reset();                       /* (a jack given up tries again) */
                    panic_req |= 1u;
                    fa_cfg_dirty = 1;
                } else if (fa_gl_row == 1u) {               /* MIDI OUT CH: 1..16 */
                    smk_out_ch = (uint8_t)clamp((int32_t)smk_out_ch + (s > 0 ? 1 : -1), 0, 15);
                    panic_req |= 1u;                       /* (the notes held end on the channel they started on) */
                    fa_cfg_dirty = 1;
                } else if (fa_gl_row == 2u) {               /* MIDI IN CH: ANY, 1..16 */
                    fm_midi_ch = (uint8_t)clamp((int32_t)fm_midi_ch + (s > 0 ? 1 : -1), 0, 16);
                    panic_req |= 1u;
                    fa_cfg_dirty = 1;
                } else
#else
                if (fa_gl_row == 0u) {
                    static const uint8_t SRC[3] = {0, 1, 3};
                    int32_t d = (fm_midi_src == 3u ? 2 : (int32_t)(fm_midi_src & 1u)) + (s > 0 ? 1 : -1);
                    fm_midi_src = SRC[clamp(d, 0, 2)];
                    panic_req |= 1u;                       /* a note of the source left must not hang */
                    fa_cfg_dirty = 1;
                } else if (fa_gl_row == 1u) {
                    fm_midi_ch = (uint8_t)clamp((int32_t)fm_midi_ch + (s > 0 ? 1 : -1), 0, 16);
                    panic_req |= 1u;
                    fa_cfg_dirty = 1;
                } else
#endif
                if (fa_gl_row == FA_MS_CC) {
                    fa_gl = 2u;                            /* MIDI CC: its list (fa_gl_row stays on it) */
                } else if (fa_gl_row == FA_MS_CLK) {        /* MIDI CLOCK: OFF, USB, TRS (the SMK-37: OFF, USB) */
                    fa_clk = (uint8_t)((fa_clk + FA_NCLK + (s > 0 ? 1u : FA_NCLK - 1u)) % FA_NCLK);
                    fa_clk_apply();
                    panic_req |= 1u;                       /* the clock changes: no note may hang */
                    fa_cfg_dirty = 1;
                } else if (fa_gl_row == FA_MS_MON) {
                    fa_gl = 5u;                            /* MIDI MONITOR: its window at the newest */
                    fa_mon_off = 0;
                }
                else if (fa_gl_row == FA_MS_MID) {          /* MIDI ONLY: OFF, ON (track 1's MUTE, voice.c trk_note_on) */
                    trk[0].p[P_MUTE] = (int16_t)(s > 0 ? 1 : 0);
                    panic_req |= 1u;                       /* the notes sounding end */
                }
            }
        } else if (fa_gl == 2u) {
            if ((s = panel_enc(EN_SELECT)) != 0)
                fa_cc_i = (uint8_t)((fa_cc_i + FA_NCC + (s > 0 ? 1u : FA_NCC - 1u)) % FA_NCC);
            if ((s = panel_enc(EN_ALGO)) != 0) {
                int32_t c = fa_cc[fa_cc_i], n;
                for (n = 0; n < 121; n++) {                /* the next valid CC, round through 0 = none */
                    c = (c + 121 + (s > 0 ? 1 : 120)) % 121;
                    if (fa_cc_valid((uint32_t)c))
                        break;
                }
                fa_cc[fa_cc_i] = (uint8_t)c;
                fa_cfg_dirty = 1;
            }
        } else if (fa_gl == 7u) {                         /* PRESET SETTINGS: SELECT moves the option, ALGO changes it */
            if ((s = panel_enc(EN_SELECT)) != 0)
                fmg_cur[7] = (uint8_t)((fmg_cur[7] + 5u + (s > 0 ? 1u : 4u)) % 5u);
            if ((s = panel_enc(EN_ALGO)) != 0)
                fmg_turn(7u, fmg_cur[7], s, EN_ALGO);
        } else {                                            /* ABOUT: either encoder goes back */
            if (panel_enc(EN_SELECT) != 0 || panel_enc(EN_ALGO) != 0)
                fa_gl = 1;
        }
        return;
    }
    if (fa_tp) {                                          /* TAP TEMPO: ALGORITHM turns the tempo; SELECT or a knob closes it */
        int32_t close = 0;
        if ((s = panel_enc(EN_ALGO)) != 0)
            fa_tp_turn(s);
        if (panel_enc(EN_SELECT) != 0)
            close = 1;
        for (k = 0; k < 4u; k++)
            if (panel_enc(EN_K1 + k) != 0)
                close = 1;
        if (close)
            fa_tp = 0;
        return;
    }
    if (fa_sc) {                                          /* the SEQ settings pop-up (as the ARP's): SELECT picks a line, ALGORITHM turns it */
        if ((s = panel_enc(EN_SELECT)) != 0)
            fa_sc_row = (uint8_t)((fa_sc_row + FA_SC_N + (s > 0 ? 1u : FA_SC_N - 1u)) % FA_SC_N);
        if ((s = panel_enc(EN_ALGO)) != 0) {
            fa_sc_turn(fa_sc_row, s);
            if (fa_sc_row == 3u)                          /* TEMPO: the TAP TEMPO pop-up opens */
                fa_tp_begin();
        }
        for (k = 0; k < 3u; k++)
            if ((s = panel_enc(EN_K1 + k)) != 0) {
                fa_sc_turn(k, s);
                fa_sc_row = (uint8_t)k;
            }
        return;
    }
    if (fa_sq) {                                          /* the SEQ pop-up: ALGORITHM is the tempo (its own pop-up opens with it) */
        if ((s = panel_enc(EN_ALGO)) != 0) {
            fa_tp_turn(s);
            fa_tp_begin();
        }
        if ((s = panel_enc(EN_SELECT)) != 0)              /* REC armed: right a rest, left back one slot (fa_seq_rest) */
            fa_seq_rest(s);
        for (k = 0; k < 4u; k++)
            (void)panel_enc(EN_K1 + k);
        return;
    }
    if (fa_ar) {                                          /* the ARP pop-up (it stays open until closed) */
        if ((s = panel_enc(EN_SELECT)) != 0)
            fa_ar_row = (uint8_t)((fa_ar_row + FA_AR_N + (s > 0 ? 1u : FA_AR_N - 1u)) % FA_AR_N);
        if ((s = panel_enc(EN_ALGO)) != 0) {
            fa_ar_turn(fa_ar_row, s);
            if (fa_ar_row == 5u)                          /* TEMPO: the TAP TEMPO pop-up opens */
                fa_tp_begin();
        }
        for (k = 0; k < 4u; k++)
            if ((s = panel_enc(EN_K1 + k)) != 0) {
                fa_ar_turn(k, s);
                fa_ar_row = (uint8_t)k;
            }
        return;
    }
    if (fa_sv && fa_sv_conf) {                            /* the question: ALGORITHM is YES / NO, the rest waits */
        (void)panel_enc(EN_SELECT);
        if ((s = panel_enc(EN_ALGO)) != 0)
            fa_sv_yes = s > 0;
        for (k = 0; k < 4u; k++)
            (void)panel_enc(EN_K1 + k);
        return;
    }
    if (fa_sv) {                                          /* the SAVE dialog: name editing; the knobs wait */
        if ((s = panel_enc(EN_SELECT)) != 0)
            fa_sv_pos = (uint8_t)((fa_sv_pos + 12u + (s > 0 ? 1u : 11u)) % 12u);
        if ((s = panel_enc(EN_ALGO)) != 0) {
            char *c = &fa_sv_name[fa_sv_pos];
            uint32_t i, n = (uint32_t)sizeof FA_CH - 1u, at = 0;
            for (i = 0; i < fa_sv_pos; i++)               /* a short name: pad with blanks up to the cursor */
                if (!fa_sv_name[i])
                    fa_sv_name[i] = ' ';
            if (!*c)
                *c = ' ';
            for (i = 0; i < n; i++)
                if (FA_CH[i] == *c)
                    at = i;
            *c = FA_CH[(at + n + (s > 0 ? 1u : n - 1u)) % n];
            if (!fa_sv_name[fa_sv_pos + 1u] && fa_sv_pos < 11u)
                fa_sv_name[fa_sv_pos + 1u] = 0;
        }
        for (k = 0; k < 4u; k++)
            (void)panel_enc(EN_K1 + k);
        return;
    }
    if ((s = panel_enc(EN_SELECT)) != 0)
        fa_select(s);
    fmg_force_page = (int8_t)fa_page;
    if ((s = panel_enc(EN_ALGO)) != 0)
        fmg_algo(s);
    for (k = 0; k < 4u; k++)
        if ((s = panel_enc(EN_K1 + k)) != 0) {
#if BOARD_SMK37
            {   /* KNOB BANK: K5..K8 set its page's knobs, shown for 1 s (Screen Knobs: the page before stays theirs) */
                uint32_t pg = fa_kbank_page();
                fa_tmp_show(pg);
                fmg_force_page = (int8_t)pg;
                fmg_knob(k, s);
                fmg_cur[pg] = (uint8_t)k;
                fmg_force_page = (int8_t)fa_page;
                continue;
            }
#endif
            fmg_force_page = (int8_t)fa_page;
            fmg_knob(k, s);
            fmg_cur[fa_page] = (uint8_t)k;                  /* the highlight follows the knob last turned */
        }
}

static void fa_leds(void)
{
    uint8_t nl[LED_BUF] = {0}, nd[LED_BUF] = {0}, nb[LED_BUF] = {0}, nm[LED_BUF] = {0};   /* (LED_BUF: FM1_NCOL on the FM-1) */
    uint32_t k, c;
    static uint8_t ready;
    if (idle_leds() || fm1_led_anim_on())
        return;
    if (!ready) {
        led_pos_init();
        ready = 1;
    }
    for (k = 0; k < NB; k++)
        led_put(nd, panel.btn[k], 1);                       /* every button's glow */
    for (k = 0; k < 27u; k++)
        led_put(nd, LED_KEY0 + k, 1);                       /* every key's glow too: the keys lit when held or sounding stand over it */
    {
        static const uint8_t PG_LED[FA_NPAGE] = {B_LFO, B_SCL, B_SCL, B_EDIT, B_ENV, B_ENV, B_FX};
        led_put(nl, panel.btn[PG_LED[fa_page]], 1);          /* the page's button */
        led_put(nl, panel.btn[B_HOME], fa_page == FA_HOME_PAGE);   /* FILT is HOME's: HOME and EDIT both light */
    }
    led_put(nl, panel.btn[B_ARP], TSEL->p[P_AMODE] != 0);
    led_put(nl, panel.btn[B_SEQ], fa_sq != 0u || fa_sc != 0u);
    led_put(nl, panel.btn[B_REC], fa_sq_rec != 0u);
    if (fa_tp)                                              /* TAP TEMPO: EDIT blinks at the tempo */
        led_put(nl, panel.btn[B_EDIT], (fm1_ms % (60000u / (uint32_t)song.g[G_BPM])) < (60000u / (uint32_t)song.g[G_BPM]) / 3u);
    led_put(nl, panel.btn[B_PLAY], song.playing != 0u);
    led_put(nl, panel.btn[B_SAVE], fa_sv);
    led_put(nl, panel.btn[B_GLO], fa_gl != 0u);
    led_put(nl, panel.btn[B_OCTDN], song.octave < 0);
    led_put(nl, panel.btn[B_OCTUP], song.octave > 0);
    cg_leds(nl);                                            /* (Murilo's build: its buttons' lamps) */
    c = fm1_in.notes | fa_sound_keys();                     /* the keys held, and the notes sounding: arpeggio, sequence, MIDI */
    for (k = 0; k < 27u; k++)
        led_put(nl, LED_KEY0 + k, (int)((c >> k) & 1u));
#if BOARD_SMK37
    {
        static const uint8_t Z[LED_BUF];                    /* (no DRUM-grid lanes, no SCALE LEDS on FMini-1) */
        smk_leds(nl, nb, nm, Z, Z);                         /* the 19 button LEDs (ui_input.c) */
        fa_smk_pads();                                      /* the pads: the picker or the SEQ's steps */
        fm1_led[SMK_BTN_FADER_BANK] = fa_fbank != 0u;       /* FADER BANK / KNOB BANK lit off their default (the owner's) */
        fm1_led[SMK_BTN_KNOB_BANK] = fa_kbank != FA_BANK_SCREEN;
    }
#else
    for (k = 0; k < FM1_NCOL; k++) {
        fm1_led_dim[k] = nd[k];
        fm1_led_breath[k] = nb[k];
        fm1_led_mid[k] = nm[k];
        fm1_led[k] = nl[k];
    }
#endif
}

/* power-on: track 1 is the instrument (the first factory patch), the others are muted FMINI parts */
static void fa_init(void)
{
    uint32_t i;
    for (i = 0; i < NTRK; i++) {
        track_t *t = &trk[i];
        if (t->eng_req != ENGI_FMINI || i) {              /* track 1 keeps its autosaved sound; the rest start fresh and muted */
            set_engine_of(t, ENGI_FMINI);
            apply_preset_to(t, 0);
            t->eng_req = ENGI_FMINI;
            t->engine = t->eng_req;
            fmini_load_slot(i, 0);
            fmini_adopt(i);
            if (!i)
                fa_factory_extras(t, 0);                 /* the first patch's arpeggiator, LFO, FX settings and octave */
        }
        else if (t->p[P_E7] >= 0 && t->p[P_E7] < (int32_t)FMINI_NSLOT) {
            fmini_x_t x;                                   /* the autosaved slot (the octave is not autosaved): its own octave, as a PRESETS turn gives */
            fb_extra((uint32_t)t->p[P_E7], &x);
            song.octave = x.oct;
        }
        t->p[P_MUTE] = i ? 1 : 0;
    }
    song.sel = 0;
    fa_cfg_load();
    cg_cfg_load();                                           /* (Murilo's build: its settings, track 2 the kit) */
    cg_drum_init();
    cg_lib_boot_load();                                      /* (2.7: the library sound that was playing) */
    fa_pal_set(cg_theme);
    if (cg_padmode == 2u)
        cg_sl_read();
    cg_clean();
    ui_idle |= 1u;                                           /* the idle light show (ui_input.c idle_leds): on, after a minute with no input */
    fa_primed = 0;
    fa_last_sl = -2;
    fa_last_user = 0;
    fa_pp_until = 0;
    fa_cpu_until = 0;
    fa_cpu_seen = cpu_crit;
    fa_cpu_last = fm1_ms - 1000u;
    fa_mono();
    fa_page = FA_HOME_PAGE;                                 /* power-on: HOME's page, FILT (1.21.0) */
    fa_track_preset();                                      /* the patch loaded at power-on: shown, no pop-up */
    fa_primed = 1;
    ui.force = 1;
}
#endif /* FELUCCA_FMINI_ONLY */
