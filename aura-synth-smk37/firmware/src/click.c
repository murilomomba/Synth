/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
/* The metronome's click (1.1, Ideas Discussion #131): MENU > AUDIO CLICK (OFF / REC / ON), CLICK LEVEL (LOW / MID / HIGH)
 * and COUNT-IN (OFF / 1 BAR / 2 BARS). seq.c decides when a beat clicks (click_beat: the song tempo's quarter notes, 4/4,
 * the bar's first beat accented; the count-in's beats whatever CLICK is); this file makes the sound. A short sine blip
 * that decays away (no sample): 1760 Hz on the bar's first beat, 1320 Hz on the others, 6 dB quieter; ~6 ms
 * decay constant, silent after ~35 ms. It is added after the master (audio.c audio_block, after uac_tap and USB LEVEL):
 * never through the FX, the reverb or the limiter, never into a recording (the sequence or USB audio), only into the
 * DAC (headphones / line out, the speaker), scaled by MASTER as the rest of what the DAC gets.
 * The MENU's three settings are bits of a byte no engine uses (ui.c ui_rec_prefs), copied here every UI frame
 * (ui_input.c); 0 in every older setting = OFF / MID / OFF, today's behaviour. */
enum { CLICK_OFF, CLICK_REC, CLICK_ON };
static volatile uint8_t click_mode;         /* CLICK_*: when the beats click while the transport runs */
static volatile uint8_t click_lvl = 1;      /* 0 LOW 1 MID 2 HIGH */
static volatile uint8_t cin_bars;           /* COUNT-IN: 0 off, 1 or 2 bars */
static volatile uint8_t click_req;          /* seq.c: 1 a beat, 2 the bar's first; the next block starts it */
/* the magic circle (s, c: a sine and its quadrature) at k = 2 sin(pi f / FS), Q15; env Q15, decaying 1/256 a sample */
#define CLICK_K_DOWN 8195                    /* 1760 Hz */
#define CLICK_K_BEAT 6154                    /* 1320 Hz */
#define CLICK_AMP 16384                      /* the circle's amplitude */
static const uint16_t CLICK_GAIN[3] = {1024, 2048, 4096};   /* LOW MID HIGH, Q12: the downbeat's peak -18 / -12 / -6 dB
                                                             * of a full-scale mix (Q15) at MASTER's top */
static struct { int32_t s, c, k, env, g; } clk;
#if FELUCCA_FMINI_ONLY
/* Murilo's build: the metronome's four sounds (TEMPO > SOM: cg_click_snd) and its volume (cg_click_vol 0..100), for the
 * beats seq.c metro_tick asks for (click_req 1 a beat, 2 the bar's first, 3 a subdivision, quieter):
 *   0 ARO     a rim click: a 2.4 kHz sine (3 kHz on the first) and a noise burst, ~1.5 ms decay constant
 *   1 BIP     the sine blip above (1760 / 1320 Hz)
 *   2 COWBELL two square-ish tones 540 + 800 Hz (587 + 870 on the first), ~6 ms
 *   3 CHIMBAL noise, high-passed, ~3 ms (longer on the first) */
static volatile uint8_t cg_click_snd, cg_click_vol = 80;
static struct { int32_t s2, c2, k2; uint32_t nz; int32_t hp; uint8_t type, sh; } clk2 = {.nz = 22222u};
static __attribute__((noinline)) void click_render(int32_t *out, uint32_t n)
{
    uint32_t i;
    int32_t s, c, k, env, g, s2, c2, k2, hp, sh;
    uint32_t nz, ty;
    if (click_req) {
        uint32_t down = click_req == 2u, sub = click_req == 3u;
        static const int16_t K1[4][2] = {{11138, 13897}, {CLICK_K_BEAT, CLICK_K_DOWN}, {2521, 2740}, {0, 0}};
        static const int16_t K2[4][2] = {{0, 0}, {0, 0}, {3733, 4058}, {0, 0}};
        static const uint8_t SH[4][2] = {{6, 6}, {8, 8}, {10, 10}, {7, 8}};
        ty = cg_click_snd & 3u;
        clk.s = 0;
        clk.c = CLICK_AMP;
        clk.k = K1[ty][down];
        clk2.s2 = 0;
        clk2.c2 = CLICK_AMP;
        clk2.k2 = K2[ty][down];
        clk2.type = (uint8_t)ty;
        clk2.sh = SH[ty][down];
        clk.env = 32767;
        clk.g = (int32_t)(4096u * (uint32_t)cg_click_vol / 100u);   /* Q12: 100 = the old HIGH (-6 dB) */
        clk.g = down ? clk.g : sub ? clk.g * 3 / 10 : clk.g * 6 / 10;
        click_req = 0;
    }
    if (clk.env <= 0)
        return;
    s = clk.s; c = clk.c; k = clk.k; env = clk.env;
    s2 = clk2.s2; c2 = clk2.c2; k2 = clk2.k2; nz = clk2.nz; hp = clk2.hp; ty = clk2.type; sh = clk2.sh;
    g = (int32_t)(((uint32_t)clk.g * song.master_q12) >> 12);
    for (i = 0; i < n; i++) {
        int32_t v, l, r, x = 0, w;
        nz = nz * 1664525u + 1013904223u;
        w = (int32_t)(nz >> 17) - 16384;                  /* white noise, +-16384 */
        if (ty != 3u) {
            s += (k * c) >> 15;
            c -= (k * s) >> 15;
            x = s;
        }
        if (ty == 2u) {                                   /* COWBELL: both tones clipped towards squares */
            s2 += (k2 * c2) >> 15;
            c2 -= (k2 * s2) >> 15;
            x = clamp(s * 3, -CLICK_AMP, CLICK_AMP) / 2 + clamp(s2 * 3, -CLICK_AMP, CLICK_AMP) / 2;
        } else if (ty == 0u)                              /* ARO: the tone and a click of noise */
            x = (s >> 1) + ((w * (env >> 7)) >> 8);
        else if (ty == 3u) {                              /* CHIMBAL: the noise less its last sample (high-passed) */
            x = w - hp;
            hp = w;
        }
        v = (((x * env) >> 15) * g) >> 12;
        env -= (env >> sh) + 1;
        if (env < 0)
            env = 0;
        l = out[2u * i] + v;
        r = out[2u * i + 1u] + v;
        out[2u * i] = l > 32767 ? 32767 : l < -32767 ? -32767 : l;
        out[2u * i + 1u] = r > 32767 ? 32767 : r < -32767 ? -32767 : r;
    }
    clk.s = s; clk.c = c; clk.env = env;
    clk2.s2 = s2; clk2.c2 = c2; clk2.nz = nz; clk2.hp = hp;
}
#else
/* add the click to one block of DAC samples (stereo Q15, after the master): out of line, a loop only while it sounds */
static __attribute__((noinline)) void click_render(int32_t *out, uint32_t n)
{
    uint32_t i;
    int32_t s, c, k, env, g;
    if (click_req) {
        uint32_t down = click_req == 2u;
        clk.s = 0;                                  /* (from 0: no step at the start) */
        clk.c = CLICK_AMP;
        clk.k = down ? CLICK_K_DOWN : CLICK_K_BEAT;
        clk.env = 32767;
        clk.g = CLICK_GAIN[click_lvl % 3u] >> (down ? 0 : 1);   /* Q12: the downbeat x1, a beat x0.5 (-6 dB) */
        click_req = 0;
    }
    if (clk.env <= 0)
        return;
    s = clk.s; c = clk.c; k = clk.k; env = clk.env;
    g = (int32_t)(((uint32_t)clk.g * song.master_q12) >> 12);   /* (MASTER, as the rest of the DAC's signal) */
    for (i = 0; i < n; i++) {
        int32_t v, l, r;
        s += (k * c) >> 15;
        c -= (k * s) >> 15;
        v = (((s * env) >> 15) * g) >> 12;
        env -= (env >> 8) + 1;
        if (env < 0)
            env = 0;
        l = out[2u * i] + v;
        r = out[2u * i + 1u] + v;
        out[2u * i] = l > 32767 ? 32767 : l < -32767 ? -32767 : l;
        out[2u * i + 1u] = r > 32767 ? 32767 : r < -32767 ? -32767 : r;
    }
    clk.s = s; clk.c = c; clk.env = env;
}
#endif
