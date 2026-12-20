/* SPDX-License-Identifier: GPL-3.0-only
 * Murilo's build ("Coringão") 2.7: SONS, a library of ready sounds from Felucca's other engines (included by coringao.c).
 *
 * A library sound plays on track 3 (CG_LIB_TRK): set_engine_of + the engine's preset (+ our own values; FM6: a DX7 ROM1A
 * voice as the track's own patch, cg_dx7.h), the track unmuted and the keys routed there (cg_isr_modes). Track 1 keeps the
 * AURA preset it had: AURA's pages edit that one. So:
 *   - the AURA sounds of the library (FMINI: the factory basses and leads) load into track 1 as a preset does;
 *   - a tap of a sound page's button (PATCH PARA SCALE CHORD NOTE REPEAT FX), an AURA preset chosen (PRESETS pads, < / >
 *     outside SONS), turn the library off: the keys play track 1 again;
 *   - while it plays, the screen is SONS's (cg_draw_sons): K2..K5 four of the engine's values (CG_MAC), K6 the
 *     category, K7 the sound, K8 its reverb; < / > the sound; the chords and the arpeggiator follow track 1's settings.
 * Library sounds are not saved as presets (their edits last until another sound); a setlist song can hold one.
 * The pads in SONS (cg_padmode 3): the top row the 8 categories, the bottom row 8 sounds of the category (its page:
 * the category's pad again turns it). */
#include "cg_dx7.h"
#include "cg_lib_lvl.h"                                   /* (tools/gen_cg_levels.py: each sound's LEVEL) */

static uint32_t cg_wrap(uint32_t v, int32_t s, uint32_t n);   /* (coringao.c, below) */
static const aafont_t *cg_fit(const char *t, int32_t w);
static void cg_cards(int32_t y, const char *const lb[4], const char *const val[4], int32_t hot);
static void cg_frame_t(const char *title, const char *right, int right_on);
static void cg_hint2(const char *a, const char *b);
#if BOARD_SMK37
static void fa_pad(uint32_t p, uint32_t rgb, uint32_t lv);
#endif

#define CGE_ANALOG 0u
#define CGE_PHASE 2u
#define CGE_LOFI 3u
#define CGE_FORMANT 5u
#define CGE_TRIO 6u
#define CGE_WHEEL 7u
#define CGE_PHYS 9u
#define CGE_NOISE 11u
#define CGE_FM6 12u
_Static_assert(CGE_FM6 == ENGI_FM6 && CGE_PHYS == ENGI_PHYS, "engine numbers (engines.c ENGINES[])");

enum { CGK_PIANO, CGK_ORGAO, CGK_SYNTH, CGK_BAIXO, CGK_PADS, CGK_METAIS, CGK_SINOS, CGK_FX, CGK_N };
static const char *const CG_CAT[CGK_N] = {"PIANO", "\xD3RG\xC3O", "SYNTH", "BAIXO", "PADS", "METAIS", "SINOS", "FX"};
static const uint32_t CG_CAT_RGB[CGK_N] = {0xF0E8D8u, 0xC2604Cu, 0xD4848Cu, 0x9888A8u, 0x7FA7C9u, 0xE0A458u, 0x8FC1A9u,
                                           0xB8AC9Au};

/* our own values for a few sounds (the engine's preset first, these over it) */
static const preset_t CG_OWN[] = {
    /* WHEEL: {REG, SUB, BODY, TOP, PERC, CLICK, DRIVE, ROTR} */
    {"BLUES", {5, 0, 0, 0, 1, 50, 30, 1}, {0, 64, 127, 40}, 0, 0, FX(0, 0, 0, 30), PAT(0)},
    {"IGREJA", {12, 0, 0, 0, 0, 10, 0, 0}, {0, 64, 127, 70}, 0, 0, FX(0, 0, 0, 75), PAT(0)},
    {"ROCK 70", {7, 0, 0, 0, 2, 60, 80, 2}, {0, 64, 127, 35}, 0, 0, FX(20, 0, 0, 25), PAT(0)},
    {"3 BARRAS", {4, 0, 0, 0, 0, 40, 10, 1}, {0, 64, 127, 40}, 0, 0, FX(0, 0, 0, 30), PAT(0)},
    {"REED", {10, 0, 0, 0, 0, 30, 15, 1}, {0, 64, 127, 40}, 0, 0, FX(0, 0, 0, 35), PAT(0)},
    /* DX7: full sustain, the voice's own envelopes play (FM6 ownenv); the sends */
    {"DX", {0, 0, 0, 0, 0, 0, 0, 8}, {0, 0, 127, 0}, 0, 0, FX(0, 10, 0, 30), PAT(0)},
    {"DX MONO", {0, 0, 0, 0, 0, 0, 0, 8}, {0, 0, 127, 0}, 0, 1, FX(0, 0, 0, 12), PAT(0)},
};
enum { CGO_BLUES, CGO_IGREJA, CGO_ROCK70, CGO_3BAR, CGO_REED, CGO_DX, CGO_DXMONO };

typedef struct {
    const char *name;                                     /* 0: the engine's preset name */
    uint8_t cat, eng, pre;                                /* FMINI: pre is the AURA slot (track 1) */
    int8_t dx;                                            /* FM6: a ROM1A voice (cg_dx7.h), -1 none */
    int8_t own;                                           /* CG_OWN[own] over the preset, -1 none */
} cg_lib_t;
#define LDX(n, c, v, o) {n, c, CGE_FM6, 0, v, o}
#define LEN(c, e, p) {0, c, e, p, -1, -1}
#define LAU(c, s) {0, c, ENGI_FMINI, s, -1, -1}
static const cg_lib_t CG_LIB[] = {
    /* PIANO */
    LDX("PIANO 1", CGK_PIANO, 7, CGO_DX), LDX("PIANO 2", CGK_PIANO, 8, CGO_DX), LDX("PIANO 3", CGK_PIANO, 9, CGO_DX),
    LDX("E.PIANO DX", CGK_PIANO, 10, CGO_DX), LEN(CGK_PIANO, CGE_FM6, 0), LDX("CRAVO", CGK_PIANO, 18, CGO_DX),
    LDX("CLAV", CGK_PIANO, 19, CGO_DX), LEN(CGK_PIANO, CGE_ANALOG, 5),
    /* ÓRGÃO */
    LEN(CGK_ORGAO, CGE_WHEEL, 0), LEN(CGK_ORGAO, CGE_WHEEL, 1), LEN(CGK_ORGAO, CGE_WHEEL, 2),
    {"BLUES", CGK_ORGAO, CGE_WHEEL, 0, -1, CGO_BLUES}, {"ROCK 70", CGK_ORGAO, CGE_WHEEL, 0, -1, CGO_ROCK70},
    LEN(CGK_ORGAO, CGE_WHEEL, 4), {"3 BARRAS", CGK_ORGAO, CGE_WHEEL, 0, -1, CGO_3BAR},
    {"IGREJA", CGK_ORGAO, CGE_WHEEL, 0, -1, CGO_IGREJA}, {"PALHETA", CGK_ORGAO, CGE_WHEEL, 0, -1, CGO_REED},
    LEN(CGK_ORGAO, CGE_WHEEL, 3), LDX("\xD3RG\xC3O DX", CGK_ORGAO, 16, CGO_DX), LDX("TUBOS", CGK_ORGAO, 17, CGO_DX),
    LEN(CGK_ORGAO, CGE_FM6, 6), LEN(CGK_ORGAO, CGE_PHASE, 1),
    /* SYNTH */
    LEN(CGK_SYNTH, CGE_ANALOG, 0), LAU(CGK_SYNTH, 9), LAU(CGK_SYNTH, 10), LAU(CGK_SYNTH, 7),
    LDX("SYN LEAD DX", CGK_SYNTH, 13, CGO_DXMONO), LEN(CGK_SYNTH, CGE_TRIO, 2), LEN(CGK_SYNTH, CGE_TRIO, 1),
    LEN(CGK_SYNTH, CGE_ANALOG, 6), LEN(CGK_SYNTH, CGE_ANALOG, 4), LEN(CGK_SYNTH, CGE_ANALOG, 8),
    LEN(CGK_SYNTH, CGE_FM6, 7), LAU(CGK_SYNTH, 26), LEN(CGK_SYNTH, CGE_FORMANT, 1), LEN(CGK_SYNTH, CGE_LOFI, 0),
    LEN(CGK_SYNTH, CGE_LOFI, 3), LEN(CGK_SYNTH, CGE_LOFI, 4), LEN(CGK_SYNTH, CGE_LOFI, 2),
    /* BAIXO */
    LDX("BAIXO DX 1", CGK_BAIXO, 14, CGO_DXMONO), LDX("BAIXO DX 2", CGK_BAIXO, 15, CGO_DXMONO), LEN(CGK_BAIXO, CGE_FM6, 2),
    LAU(CGK_BAIXO, 4), LAU(CGK_BAIXO, 11), LAU(CGK_BAIXO, 12), LAU(CGK_BAIXO, 13), LAU(CGK_BAIXO, 8),
    LAU(CGK_BAIXO, 15), LAU(CGK_BAIXO, 19), LAU(CGK_BAIXO, 17), LAU(CGK_BAIXO, 0), LAU(CGK_BAIXO, 1),
    LAU(CGK_BAIXO, 3), LAU(CGK_BAIXO, 5), LAU(CGK_BAIXO, 24), LAU(CGK_BAIXO, 25), LAU(CGK_BAIXO, 23),
    LAU(CGK_BAIXO, 27), LEN(CGK_BAIXO, CGE_ANALOG, 2), LEN(CGK_BAIXO, CGE_ANALOG, 7), LEN(CGK_BAIXO, CGE_TRIO, 0),
    LEN(CGK_BAIXO, CGE_LOFI, 1), LEN(CGK_BAIXO, CGE_FORMANT, 2),
    /* PADS e CORDAS */
    LDX("CORDAS 1", CGK_PADS, 3, CGO_DX), LDX("CORDAS 2", CGK_PADS, 4, CGO_DX), LDX("CORDAS 3", CGK_PADS, 5, CGO_DX),
    LDX("ORQUESTRA", CGK_PADS, 6, CGO_DX), LEN(CGK_PADS, CGE_ANALOG, 11), LEN(CGK_PADS, CGE_ANALOG, 3),
    LEN(CGK_PADS, CGE_ANALOG, 1), LEN(CGK_PADS, CGE_FM6, 4), LEN(CGK_PADS, CGE_PHASE, 2), LAU(CGK_PADS, 22),
    LEN(CGK_PADS, CGE_FORMANT, 0), LDX("VOZES DX", CGK_PADS, 29, CGO_DX), LEN(CGK_PADS, CGE_PHYS, 7),
    LEN(CGK_PADS, CGE_PHYS, 3),
    /* METAIS e SOPROS */
    LDX("METAIS 1", CGK_METAIS, 0, CGO_DX), LDX("METAIS 2", CGK_METAIS, 1, CGO_DX), LDX("METAIS 3", CGK_METAIS, 2, CGO_DX),
    LEN(CGK_METAIS, CGE_FM6, 3), LEN(CGK_METAIS, CGE_ANALOG, 9), LEN(CGK_METAIS, CGE_PHASE, 0),
    LDX("FLAUTA", CGK_METAIS, 23, CGO_DXMONO), LEN(CGK_METAIS, CGE_ANALOG, 10),
    /* SINOS, MALLETS e DEDILHADOS */
    LDX("VIBRAFONE", CGK_SINOS, 20, CGO_DX), LDX("MARIMBA DX", CGK_SINOS, 21, CGO_DX), LEN(CGK_SINOS, CGE_FM6, 5),
    LEN(CGK_SINOS, CGE_PHYS, 1), LDX("SINOS TUBO", CGK_SINOS, 25, CGO_DX), LEN(CGK_SINOS, CGE_FM6, 1),
    LDX("CARRILH\xC3O", CGK_SINOS, 24, CGO_DX), LEN(CGK_SINOS, CGE_PHYS, 0), LEN(CGK_SINOS, CGE_PHASE, 4),
    LEN(CGK_SINOS, CGE_TRIO, 3), LDX("STEEL DRUM", CGK_SINOS, 26, CGO_DX), LEN(CGK_SINOS, CGE_PHYS, 4),
    LDX("GUITARRA 1", CGK_SINOS, 11, CGO_DX), LDX("GUITARRA 2", CGK_SINOS, 12, CGO_DX), LDX("KOTO", CGK_SINOS, 22, CGO_DX),
    LEN(CGK_SINOS, CGE_PHYS, 2), LEN(CGK_SINOS, CGE_PHYS, 8),
    /* FX e PERCUSSÃO */
    LDX("T\xCDMPANO", CGK_FX, 27, CGO_DXMONO), LEN(CGK_FX, CGE_PHYS, 5), LEN(CGK_FX, CGE_PHYS, 6),
    LEN(CGK_FX, CGE_NOISE, 0), LEN(CGK_FX, CGE_NOISE, 1), LEN(CGK_FX, CGE_NOISE, 2), LEN(CGK_FX, CGE_NOISE, 3),
    LEN(CGK_FX, CGE_PHASE, 3), LEN(CGK_FX, CGE_PHASE, 5), LEN(CGK_FX, CGE_TRIO, 4), LEN(CGK_FX, CGE_FORMANT, 3),
    LDX("APITO", CGK_FX, 28, CGO_DXMONO), LDX("TREM", CGK_FX, 30, CGO_DX), LDX("DECOLAGEM", CGK_FX, 31, CGO_DX),
};
#undef LDX
#undef LEN
#undef LAU
#define CG_LIB_N (sizeof CG_LIB / sizeof CG_LIB[0])
_Static_assert(CG_LIB_N <= 250u, "a library index fits a setlist song's byte");
_Static_assert(sizeof CG_LIB_LVL == CG_LIB_N, "a level per library sound: rerun tools/gen_cg_levels.py");

static const char *cg_lib_name(uint32_t i)
{
    const cg_lib_t *L = &CG_LIB[i % CG_LIB_N];
    const engine_t *e = ENGINES[L->eng];
    if (L->name)
        return L->name;
    return e->npresets ? e->presets[L->pre % e->npresets].name : "?";
}
static const char *cg_lib_engine(uint32_t i)               /* what makes it, in a word */
{
    const cg_lib_t *L = &CG_LIB[i % CG_LIB_N];
    switch (L->eng) {
    case CGE_FM6: return L->dx >= 0 ? "DX7" : "FM";
    case CGE_WHEEL: return "TONEWHEEL";
    case CGE_ANALOG: return "ANAL\xD3GICO";
    case CGE_PHASE: return "PHASE";
    case CGE_LOFI: return "8-BIT";
    case CGE_FORMANT: return "VOZ";
    case CGE_TRIO: return "TRIO";
    case CGE_PHYS: return "F\xCDSICO";
    case CGE_NOISE: return "RU\xCD" "DO";
    default: return "AURA";
    }
}
static uint32_t cg_cat_count(uint32_t c)                  /* sounds in category c */
{
    uint32_t i, n = 0;
    for (i = 0; i < CG_LIB_N; i++)
        n += CG_LIB[i].cat == c;
    return n;
}
static int32_t cg_cat_nth(uint32_t c, uint32_t k)          /* the k-th sound of category c, -1 none */
{
    uint32_t i;
    for (i = 0; i < CG_LIB_N; i++)
        if (CG_LIB[i].cat == c && !k--)
            return (int32_t)i;
    return -1;
}
static uint32_t cg_cat_pos(uint32_t i)                    /* sound i's place in its category */
{
    uint32_t k, n = 0;
    for (k = 0; k < i && k < CG_LIB_N; k++)
        n += CG_LIB[k].cat == CG_LIB[i].cat;
    return n;
}

/* the four values K2..K5 move, per engine: E indices and their names (and K8: the reverb) */
typedef struct {
    uint8_t e[4];
    const char *l[4];
} cg_mac_t;
static const cg_mac_t *cg_mac(uint32_t eng)
{
    static const cg_mac_t M_ANALOG = {{4, 5, 1, 6}, {"BRILHO", "RESSON.", "LARGURA", "DRIVE"}};
    static const cg_mac_t M_PHASE = {{2, 3, 4, 7}, {"BRILHO", "ENVELOPE", "LARGURA", "DOBRA"}};
    static const cg_mac_t M_LOFI = {{7, 2, 3, 5}, {"BRILHO", "PULSO", "CRUSH", "VIBRATO"}};
    static const cg_mac_t M_FORMANT = {{0, 1, 5, 4}, {"VOGAL", "VOGAL 2", "SOPRO", "ZUMBIDO"}};
    static const cg_mac_t M_TRIO = {{5, 6, 3, 7}, {"BRILHO", "RESSON.", "LARGURA", "PULSO"}};
    static const cg_mac_t M_WHEEL = {{0, 4, 6, 7}, {"REGISTRO", "PERCUSS.", "DRIVE", "LESLIE"}};
    static const cg_mac_t M_PHYS = {{2, 3, 1, 4}, {"BRILHO", "ABAFAR", "ESTRUT.", "POSI\xC7\xC3O"}};
    static const cg_mac_t M_NOISE = {{2, 3, 1, 6}, {"FREQ.", "RESSON.", "COR", "DERIVA"}};
    static const cg_mac_t M_FM6 = {{2, 4, 6, 1}, {"BRILHO", "MOVIM.", "LARGURA", "ASPEREZA"}};
    switch (eng) {
    case CGE_ANALOG: return &M_ANALOG;
    case CGE_PHASE: return &M_PHASE;
    case CGE_LOFI: return &M_LOFI;
    case CGE_FORMANT: return &M_FORMANT;
    case CGE_TRIO: return &M_TRIO;
    case CGE_WHEEL: return &M_WHEEL;
    case CGE_PHYS: return &M_PHYS;
    case CGE_NOISE: return &M_NOISE;
    default: return &M_FM6;
    }
}
static void cg_mac_val(char *d, uint32_t k)               /* K(2+k)'s value as shown */
{
    const track_t *t = &trk[CG_LIB_TRK];
    const engine_t *e = ENGINES[t->eng_req % NENGINES];
    uint32_t ix = cg_mac(t->eng_req)->e[k & 3u];
    const param_desc_t *pd = &e->edit[ix];
    int32_t v = t->p[P_E0 + ix];
    if (pd->fmt == F_ENUM && pd->names && v >= pd->min && v <= pd->max) {
        str_cpy(d, pd->names[v - pd->min], 8);
        return;
    }
    if (v > 0 && pd->min < 0) {
        d[0] = '+';
        fmt_int(d + 1, v);
    } else
        fmt_int(d, v);
}
static void cg_mac_turn(uint32_t k, int32_t s)
{
    track_t *t = &trk[CG_LIB_TRK];
    const engine_t *e = ENGINES[t->eng_req % NENGINES];
    uint32_t ix = cg_mac(t->eng_req)->e[k & 3u];
    const param_desc_t *pd = &e->edit[ix];
    int32_t st = pd->max - pd->min > 40 ? s * 2 : s;
    t->p[P_E0 + ix] = (int16_t)clamp(t->p[P_E0 + ix] + st, pd->min, pd->max);
}

/* ------------------------------------------------------------ loading --- */
static void cg_dx_put(uint32_t tr, const uint8_t *pk)     /* a DX7 voice as track tr's own FM6 patch */
{
    uint8_t v[FP_SIZE + 1u];
    tr %= NTRK;
    fm6_unpack(pk, v);
    fm6_set_patch(tr, v);
    trk[tr].p[P_E7] = (int16_t)FM6_OWN;
    fm6_slot[tr] = (uint8_t)FM6_OWN;
    fm6_own_ok &= (uint8_t)~(1u << tr);
}
static void cg_own_put(track_t *t, const preset_t *pr)    /* our values over the preset (apply_preset_to's way) */
{
    uint32_t i;
    for (i = 0; i < 8u; i++)
        if (!(t->eng_req == CGE_FM6 && i == 7u))          /* (FM6's SLOT: the patch, cg_dx_put) */
            t->p[P_E0 + i] = pr->e[i];
    t->p[P_ATK] = pr->env[0];
    t->p[P_DEC] = pr->env[1];
    t->p[P_SUS] = pr->env[2];
    t->p[P_REL] = pr->env[3];
    t->p[P_ED_FLT] = pr->fenv;
    t->p[P_VOICE] = pr->mono ? V_LEGATO : V_POLY;
    for (i = 0; i < 4u; i++)
        if (pr->fx[i])
            t->p[P_DIST + i] = (int16_t)(pr->fx[i] - 1);
}
static void cg_lib_off(void)                              /* the keys back to track 1 (AURA) */
{
    if (cg_lib < 0)
        return;
    cg_lib = -1;
    trk[CG_LIB_TRK].p[P_MUTE] = 1;
    panic_req |= (uint8_t)(1u << CG_LIB_TRK);
    cg_cfg_dirty = 1;
    ui.force = 1;
}
static void cg_lib_load(uint32_t i)                       /* library sound i: on track 3, or an AURA preset on track 1 */
{
    const cg_lib_t *L;
    track_t *t = &trk[CG_LIB_TRK];
    i %= CG_LIB_N;
    L = &CG_LIB[i];
    cg_lib_pick = (int16_t)i;
    cg_lib_cat = L->cat;
    cg_lib_page = (uint8_t)(cg_cat_pos(i) / 8u);
    cg_cfg_dirty = 1;
    if (L->eng == ENGI_FMINI) {                           /* an AURA sound: the preset, as PRESETS loads it */
        cg_lib_off();
        if (cg_dirty)
            cg_draft_keep();
        cg_load_slot(L->pre);
        fa_last_sl = (int16_t)L->pre;                     /* (no preset pop-up: the pads' choice) */
        ui.force = 1;
        return;
    }
    panic_req |= (uint8_t)(1u << CG_LIB_TRK);
    set_engine_of(t, L->eng);
    apply_preset_to(t, L->pre);
    if (L->own >= 0)
        cg_own_put(t, &CG_OWN[L->own]);
    if (L->dx >= 0 && L->eng == CGE_FM6)
        cg_dx_put(CG_LIB_TRK, CG_DX[(uint32_t)L->dx % CG_DX_N]);
    t->p[P_MUTE] = 0;
    t->p[P_LEVEL] = (int16_t)(CG_LIB_LVL[i] ? CG_LIB_LVL[i] : 104u);   /* (the mix's LEVEL: a load keeps it; ours, measured) */
    t->p[P_PAN] = 64;
    cg_lib_voice = (uint8_t)t->p[P_VOICE];
    cg_lib = (int16_t)i;
    ui.force = 1;
}
static void cg_lib_step(int32_t d)                        /* < / >, K7: the next / previous sound of the library */
{
    int32_t i = cg_lib_pick >= 0 ? cg_lib_pick : 0;
    i = (i + d) % (int32_t)CG_LIB_N;
    cg_lib_load((uint32_t)(i < 0 ? i + (int32_t)CG_LIB_N : i));
}
static void cg_lib_cat_step(int32_t d)                    /* K6: the first sound of the next / previous category */
{
    uint32_t c = cg_wrap(cg_lib_cat, d, CGK_N);
    int32_t i = cg_cat_nth(c, 0);
    if (i >= 0)
        cg_lib_load((uint32_t)i);
}
/* every frame (cg_chord_apply): the chords and the arpeggiator of track 1 on the library's track too */
static void cg_lib_track(void)
{
    track_t *l = &trk[CG_LIB_TRK];
    const track_t *t = &trk[0];
    uint32_t i;
    if (cg_lib < 0)
        return;
    l->p[P_CHRD] = t->p[P_CHRD];
    l->p[P_VOIC] = t->p[P_VOIC];
    l->p[P_ROOT] = t->p[P_ROOT];
    l->p[P_SCALE] = t->p[P_SCALE];
    for (i = P_AMODE; i <= P_AORDER; i++)
        l->p[i] = t->p[i];
    l->p[P_VOICE] = (int16_t)(cg_ch_on ? V_POLY : cg_lib_voice);
}
static void cg_lib_boot_load(void)                        /* power-on: the library sound that was playing */
{
    if (cg_lib_boot && cg_lib_boot <= CG_LIB_N && CG_LIB[cg_lib_boot - 1u].eng != ENGI_FMINI)
        cg_lib_load(cg_lib_boot - 1u);
}

/* ------------------------------------------------------------- the pads --- */
static int cg_lib_pads(uint32_t hits)                     /* SONS: top row the categories, the bottom row the sounds */
{
    uint32_t p;
    for (p = 0; p < 16u; p++) {
        if (!((hits >> p) & 1u))
            continue;
        if (p < 8u) {
            uint32_t n = cg_cat_count(p);
            if (cg_lib_cat == p)
                cg_lib_page = (uint8_t)(n > 8u ? (cg_lib_page + 1u) % ((n + 7u) / 8u) : 0u);
            else {
                cg_lib_cat = (uint8_t)p;
                cg_lib_page = 0;
            }
            {
                char b[24];
                str_cpy(b, CG_CAT[p], 24);
                if (n > 8u) {
                    str_cpy(b + str_len(b), " ", 2);
                    fmt_int(b + str_len(b), (int32_t)cg_lib_page + 1);
                    str_cpy(b + str_len(b), "/", 2);
                    fmt_int(b + str_len(b), (int32_t)((n + 7u) / 8u));
                }
                cg_say(b);
            }
        } else {
            int32_t i = cg_cat_nth(cg_lib_cat, cg_lib_page * 8u + (p - 8u));
            if (i >= 0)
                cg_lib_load((uint32_t)i);
        }
    }
    return 1;
}
#if BOARD_SMK37
static void cg_lib_leds(void)
{
    uint32_t p, n = cg_cat_count(cg_lib_cat);
    for (p = 0; p < 8u; p++)
        fa_pad(p, CG_CAT_RGB[p], p == cg_lib_cat ? 256u : 40u);
    for (p = 0; p < 8u; p++) {
        uint32_t k = cg_lib_page * 8u + p;
        int32_t i = k < n ? cg_cat_nth(cg_lib_cat, k) : -1;
        if (i < 0)
            fa_pad(8u + p, 0, 0);
        else
            fa_pad(8u + p, i == cg_lib_pick ? 0xF0E8D8u : CG_CAT_RGB[cg_lib_cat], i == cg_lib_pick ? 256u : 48u);
    }
}
#endif

/* ------------------------------------------------------------ the screen --- */
static void cg_draw_sons(void)
{
    char v4[4][10], b[40];
    const char *v[4];
    const cg_mac_t *m = cg_mac(trk[CG_LIB_TRK].eng_req);
    uint32_t i = (uint32_t)cg_lib % CG_LIB_N, k, n = cg_cat_count(CG_LIB[i].cat);
    const char *nm = cg_lib_name(i);
    cg_frame_t(CG_CAT[CG_LIB[i].cat], cg_lib_engine(i), 1);
    fa_pc_text(120, 50, cg_fit(nm, 220) == &AF_N ? &AF_L : cg_fit(nm, 220), nm, FA_OR, FA_POP);
    if (text_w(&AF_L, nm) > 220)
        ;
    fmt_int(b, (int32_t)cg_cat_pos(i) + 1);
    str_cpy(b + str_len(b), " de ", 5);
    fmt_int(b + str_len(b), (int32_t)n);
    fa_pc_text(120, 88, &AF_S, b, FA_MU, FA_POP);
    for (k = 0; k < 4u; k++) {
        cg_mac_val(v4[k], k);
        v[k] = v4[k];
    }
    cg_cards(110, m->l, v, -1);
    str_cpy(b, "K8 AMBIENTE ", 40);
    fmt_int(b + 12, trk[CG_LIB_TRK].p[P_REV]);
    str_cpy(b + str_len(b), " \xB7 K6 CATEGORIA", 40 - str_len(b));
    fa_pc_text(120, 178, &AF_X, b, FA_DIM, FA_POP);
    cg_hint2("K7 SOM", "< > SOM");
    cv_rect(0, 212, 240, 28, FA_BGF);                     /* the foot: the library's sound, not track 1's preset */
    cv_rect(14, 207, 212, 1, FA_SEP);
    fa_pl_text(14, 219, &AF_M, "SONS", FA_OR, FA_BGF);
    fa_pl_text(14 + text_w(&AF_M, "SONS") + 8, 219, &AF_M, nm, FA_WH, FA_BGF);
}
static int cg_sons_on(void) { return cg_on && cg_lib >= 0; }
static uint32_t cg_sons_sig(void)
{
    uint32_t h = 2166136261u, k;
    if (!cg_sons_on())
        return 0;
    h = (h ^ (uint32_t)cg_lib ^ (uint32_t)trk[CG_LIB_TRK].p[P_REV] << 8) * 16777619u;
    for (k = 0; k < 8u; k++)
        h = (h ^ (uint16_t)trk[CG_LIB_TRK].p[P_E0 + k]) * 16777619u;
    return h;
}
/* the encoders on SONS's screen: 1 = taken */
static int cg_sons_input(void)
{
    int32_t s;
    uint32_t k;
    for (k = 0; k < 4u; k++)
        if ((s = panel_enc(EN_K1 + k)) != 0)
            cg_mac_turn(k, s);
    if ((s = panel_enc(EN_SELECT)) != 0)
        cg_lib_cat_step(s);
    if ((s = panel_enc(EN_ALGO)) != 0)
        cg_lib_step(s);
    return 1;
}
static int cg_k8(int32_t s)                               /* K8 (fa_input): on SONS's screen the sound's reverb; 1 = taken */
{
    if (!cg_sons_on() || cg_scr || fa_sv || fa_sq || fa_ar || fa_sc || fmg_fx)
        return 0;
    trk[CG_LIB_TRK].p[P_REV] = (int16_t)clamp(trk[CG_LIB_TRK].p[P_REV] + s * 2, 0, 127);
    return 1;
}
