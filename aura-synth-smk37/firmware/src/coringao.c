/* SPDX-License-Identifier: GPL-3.0-only
 * Murilo's build ("Coringão"), 12/2026: a modified AURA Keys (fmini_app.c, Ledix Plugins; Felucca, Leo Kuroshita,
 * Hügelton Instruments). Included by fmini_app.c before fa_buttons. What it adds:
 *   - the buttons do what is printed on them (cg_buttons): PATCH a tap the next sound page (CTRL .. A.ENV, then PRESET),
 *     held the pads' mode; PARA a tap the TEMPO screen (taps on it: tap tempo), held the metronome on / off; CHORD a
 *     tap the chords on / off, held their screen; SCALE the key (the chords' screen); NOTE REPEAT held the effects on
 *     the pads (a tap locks them there); BT the save options (held in the setlist: edit the song);
 *   - the pads' modes: PRESETS, BATERIA (the kit on track 2, seq.c cg_pad_event), SETLIST; KIT NAS TECLAS;
 *   - the TEMPO screen (seq.c metro_tick, click.c), the ACORDES screen (chord.c), the BATERIA screen, the effects' map;
 *   - the save flow: the dirty dot, SALVAR / CÓPIA / DESCARTAR before a preset change, factory presets copy only;
 *   - the setlist: 4 lists of 16 songs (name, preset, tempo, note) in their own storage object (storage.c OBJ_SETLIST);
 *   - GLOBE > CORINGÃO: the theme (MUM / PALCO), the kit on the keys, the pedal, PALCO in the setlist, MIDI clock out.
 * Settings in favorites.factory rows 10..13 (no engine of this firmware has favourites), saved with the settings. */

/* ------------------------------------------------------------ state --- */
enum { CG_NONE, CG_TEMPO, CG_CHORD, CG_DRUM, CG_FXMAP, CG_PADS, CG_SAVE, CG_FULL, CG_SET, CG_SLIST, CG_SLEDIT };
static uint8_t cg_on = 1;                                 /* 0: the buttons as AURA Keys had them (the host test's first half) */
static uint8_t cg_scr, cg_row;                            /* the screen up (CG_*), its cursor */
static uint8_t cg_theme, cg_padmode, cg_kit_keys, cg_pedal, cg_sl_palco = 1;   /* settings (cg_cfg_*) */
static uint8_t cg_ch_on, cg_ch_type, cg_ch_pos, cg_ch_bass, cg_root = 7, cg_scale = 1, cg_kit;
static int8_t cg_ch_oct;
static uint8_t cg_cin;                                    /* the count-in, bars */
static uint8_t cg_fx_lock;                                /* NOTE REPEAT tapped: the pads stay the effects */
static uint8_t cg_cfg_dirty;
static uint32_t cg_toast_until;
static char cg_toast[24];
/* the save flow */
static uint32_t cg_hash0;                                 /* the sound as loaded or saved */
static uint8_t cg_dirty, cg_base_wait = 4;
static uint8_t cg_pick;                                   /* SAVE / ASK: the option chosen */
static uint8_t cg_full_slot;
static uint8_t cg_page;                                   /* TEMPO: its page (0, 1) */
/* the chords: a POLY the chords forced on a MONO sound (given back when they go off or the sound changes) */
static uint8_t cg_voice_forced, cg_voice_real;
/* the drum screen: shown a while after a hit or a turn */
static uint32_t cg_drum_until;
static uint16_t cg_drum_seen;
static uint32_t cg_drum_flash;                            /* the pad struck lights until then */
/* buttons */
static uint32_t cg_t0[8];
static uint8_t cg_down, cg_done;                          /* bit i: button i of CG_BTN held / its hold acted */
static uint8_t cg_nr_used;                                /* NOTE REPEAT held: a pad was struck */
static uint16_t cg_mt_seen;
static uint32_t cg_beat_ms;                               /* the last beat the UI saw (the blinks) */
static uint8_t cg_beat_kind;
static uint8_t cg_pedal_seen;
/* the setlist */
#define CG_SL_N 4u
#define CG_SL_SONGS 16u
typedef struct {
    char name[16];                                        /* the song (16 letters, 0-padded) */
    char note[16];                                        /* a short note */
    uint16_t bpm;                                         /* 0: the tempo is left alone */
    uint8_t slot;                                         /* its preset */
    uint8_t used;                                         /* 1: a song */
} cg_song_t;
_Static_assert(sizeof(cg_song_t) == 36u, "setlist song layout");
#define CG_SL_MAGIC 0x434C5331u                           /* "CLS1" */
typedef struct {
    uint32_t magic;
    cg_song_t s[CG_SL_N][CG_SL_SONGS];
} cg_setlist_t;
static cg_setlist_t cg_sl __attribute__((aligned(4), section(".pool")));
static uint8_t cg_sl_n, cg_sl_cur = 0xFF, cg_sl_view = 1, cg_sl_loaded;
static uint8_t cg_sl_edit, cg_sl_pos;                     /* SLEDIT: the song edited, the letter */
static cg_song_t cg_sl_tmp;
static uint8_t cg_theme_keep = 0xFF;                      /* the theme before the setlist's PALCO */

static const char *const CG_NOTE[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};

/* ---------------------------------------------------------- settings --- */
static uint8_t *cg_cfg(uint32_t i) { return &favorites.factory[10u + i / 32u][i % 32u]; }
#define CG_CFG_MAGIC0 0xC6u
#define CG_CFG_MAGIC1 0x01u
enum { CGC_THEME = 2, CGC_PADS, CGC_KITKEYS, CGC_PEDAL, CGC_SLPALCO, CGC_CLKOUT, CGC_SND, CGC_METER, CGC_SUB, CGC_CIN, CGC_ACC,
       CGC_VOL, CGC_VIS, CGC_CHON, CGC_CHTYPE, CGC_CHPOS, CGC_CHOCT, CGC_CHBASS, CGC_ROOT, CGC_SCALE, CGC_KIT, CGC_SLN,
       CGC_DRUM = 32, CGC_LANE = CGC_DRUM + 24, CGC_END = CGC_LANE + 8 };
_Static_assert(CGC_END <= 128u, "Coringão settings: rows 10..13");
static uint32_t cg_b(uint32_t i, uint32_t max, uint32_t def) { uint32_t v = *cg_cfg(i); return v <= max ? v : def; }
static void cg_cfg_load(void)
{
    uint32_t i, k;
    if (*cg_cfg(0) != CG_CFG_MAGIC0 || *cg_cfg(1) != CG_CFG_MAGIC1) {   /* none yet: as they come */
        for (i = 0; i < 8u; i++) {
            for (k = 0; k < 3u; k++)
                cg_drum_ofs[i][k] = 0;
            trk[CG_DRUM_TRK].p[P_LN0 + i] = 127;
        }
        return;
    }
    cg_theme = (uint8_t)cg_b(CGC_THEME, 1, 0);
    cg_padmode = (uint8_t)cg_b(CGC_PADS, 2, 0);
    cg_kit_keys = (uint8_t)cg_b(CGC_KITKEYS, 1, 0);
    cg_pedal = (uint8_t)cg_b(CGC_PEDAL, 1, 0);
    cg_sl_palco = (uint8_t)cg_b(CGC_SLPALCO, 1, 1);
    cg_clk_out = (uint8_t)cg_b(CGC_CLKOUT, 1, 0);
    cg_click_snd = (uint8_t)cg_b(CGC_SND, 3, 0);
    cg_meter = (uint8_t)cg_b(CGC_METER, 3, 2);
    cg_sub = (uint8_t)cg_b(CGC_SUB, 3, 0);
    cg_cin = (uint8_t)cg_b(CGC_CIN, 2, 0);
    cg_acc = (uint8_t)cg_b(CGC_ACC, 1, 1);
    cg_click_vol = (uint8_t)cg_b(CGC_VOL, 100, 80);
    cg_vis = (uint8_t)cg_b(CGC_VIS, 1, 0);
    cg_ch_on = (uint8_t)cg_b(CGC_CHON, 1, 0);
    cg_ch_type = (uint8_t)cg_b(CGC_CHTYPE, 8, 0);
    cg_ch_pos = (uint8_t)cg_b(CGC_CHPOS, 3, 0);
    cg_ch_oct = (int8_t)((int32_t)cg_b(CGC_CHOCT, 4, 2) - 2);
    cg_ch_bass = (uint8_t)cg_b(CGC_CHBASS, 1, 0);
    cg_root = (uint8_t)cg_b(CGC_ROOT, 11, 7);
    cg_scale = (uint8_t)cg_b(CGC_SCALE, 15, 1);
    cg_kit = (uint8_t)cg_b(CGC_KIT, 3, 0);
    cg_sl_n = (uint8_t)cg_b(CGC_SLN, 3, 0);
    for (i = 0; i < 8u; i++) {
        for (k = 0; k < 3u; k++)
            cg_drum_ofs[i][k] = (int8_t)*cg_cfg(CGC_DRUM + i * 3u + k);
        trk[CG_DRUM_TRK].p[P_LN0 + i] = (int16_t)cg_b(CGC_LANE + i, 127, 127);
    }
}
static void cg_cfg_save(void)
{
    uint32_t i, k;
    if (!cg_cfg_dirty)
        return;
    cg_cfg_dirty = 0;
    *cg_cfg(0) = CG_CFG_MAGIC0;
    *cg_cfg(1) = CG_CFG_MAGIC1;
    *cg_cfg(CGC_THEME) = cg_theme;
    *cg_cfg(CGC_PADS) = cg_padmode;
    *cg_cfg(CGC_KITKEYS) = cg_kit_keys;
    *cg_cfg(CGC_PEDAL) = cg_pedal;
    *cg_cfg(CGC_SLPALCO) = cg_sl_palco;
    *cg_cfg(CGC_CLKOUT) = cg_clk_out;
    *cg_cfg(CGC_SND) = cg_click_snd;
    *cg_cfg(CGC_METER) = cg_meter;
    *cg_cfg(CGC_SUB) = cg_sub;
    *cg_cfg(CGC_CIN) = cg_cin;
    *cg_cfg(CGC_ACC) = cg_acc;
    *cg_cfg(CGC_VOL) = cg_click_vol;
    *cg_cfg(CGC_VIS) = cg_vis;
    *cg_cfg(CGC_CHON) = cg_ch_on;
    *cg_cfg(CGC_CHTYPE) = cg_ch_type;
    *cg_cfg(CGC_CHPOS) = cg_ch_pos;
    *cg_cfg(CGC_CHOCT) = (uint8_t)(cg_ch_oct + 2);
    *cg_cfg(CGC_CHBASS) = cg_ch_bass;
    *cg_cfg(CGC_ROOT) = cg_root;
    *cg_cfg(CGC_SCALE) = cg_scale;
    *cg_cfg(CGC_KIT) = cg_kit;
    *cg_cfg(CGC_SLN) = cg_sl_n;
    for (i = 0; i < 8u; i++) {
        for (k = 0; k < 3u; k++)
            *cg_cfg(CGC_DRUM + i * 3u + k) = (uint8_t)cg_drum_ofs[i][k];
        *cg_cfg(CGC_LANE + i) = (uint8_t)trk[CG_DRUM_TRK].p[P_LN0 + i];
    }
    settings_save();                                      /* (deferred while anything plays) */
}

/* ---------------------------------------------------------- setlist --- */
static void cg_sl_read(void)
{
    if (cg_sl_loaded)
        return;
    cg_sl_loaded = 1;
#if FELUCCA_FLASH
    if (st_load(OBJ_SETLIST, &cg_sl, sizeof cg_sl) == (int)sizeof cg_sl && cg_sl.magic == CG_SL_MAGIC)
        return;
#endif
    memset(&cg_sl, 0, sizeof cg_sl);
    cg_sl.magic = CG_SL_MAGIC;
}
static int cg_sl_write(void)
{
    cg_sl.magic = CG_SL_MAGIC;
#if FELUCCA_FLASH
    return st_save(OBJ_SETLIST, &cg_sl, sizeof cg_sl);
#else
    return 0;
#endif
}
static cg_song_t *cg_song(uint32_t i) { return &cg_sl.s[cg_sl_n % CG_SL_N][i % CG_SL_SONGS]; }
static uint32_t cg_sl_count(void)
{
    uint32_t i, n = 0;
    for (i = 0; i < CG_SL_SONGS; i++)
        n += cg_song(i)->used != 0u;
    return n;
}

/* ------------------------------------------------------------ sound --- */
static uint32_t cg_snd_hash(void)                         /* what a preset keeps (fa_save_slot), the voice and slot aside */
{
    static const uint8_t P[] = {P_E0, P_E1, P_E2, P_E3, P_E4, P_E5, P_E6, P_ATK, P_DEC, P_SUS, P_REL, P_ED_FLT, P_DIST,
                                P_DIST + 1, P_DIST + 2, P_DIST + 3, P_AMODE, P_ARATE, P_AOCT, P_AGATE, P_ASWING, P_APROB,
                                P_LRATE, P_LWAVE, P_LFADE, P_LSYNC, P_LEVEL, P_LD_PIT, P_LD_AMP, P_ED_PIT};
    const track_t *t = &trk[0];
    uint32_t h = 2166136261u, i;
    for (i = 0; i < FG_SIZE; i++)                         /* (the tempo is in the patch: not an edit of the sound) */
        if (i != FG_BPML && i != FG_BPMH)
            h = (h ^ fmini_patch[0][i]) * 16777619u;
    for (i = 0; i < sizeof P; i++)
        h = (h ^ (uint16_t)t->p[P[i]]) * 16777619u;
    for (i = 0; i < 12u; i++)
        h = (h ^ (uint16_t)song.g[FA_XG[i]]) * 16777619u;
    h = (h ^ t->frel ^ (uint32_t)t->mw << 8 ^ (uint32_t)fm_bend_mode << 16 ^ (uint32_t)fm_vel_sens << 20) * 16777619u;
    return h;
}
static void cg_clean(void) { cg_base_wait = 3; cg_dirty = 0; }   /* the sound as it is now is the preset (a few frames on) */
static void cg_load_slot(uint32_t k)                      /* a preset, no question */
{
    track_t *t = TSEL;
    if (k >= fb_count())
        return;
    t->user = 0;
    apply_preset_to(t, k);
    t->p[P_E7] = (int16_t)k;
    fa_base = (uint8_t)k;                                 /* (the slot shown, also once an edit makes the sound OWN) */
    fa_factory_extras(t, k);
    fmini_poll();
    cg_voice_forced = 0;
    cg_clean();
}
static void cg_say(const char *s)
{
    str_cpy(cg_toast, s, sizeof cg_toast);
    cg_toast_until = fm1_ms + 1300u;
    ui.force = 1;
}
static int cg_in_setlist(void) { return cg_padmode == 2u; }

/* the copy's name: the name and "2" (a last digit 1..8 counts up instead) */
static void cg_copy_name(char *d, const char *s)
{
    uint32_t n;
    str_cpy(d, s, 13);
    n = str_len(d);
    while (n && d[n - 1u] == ' ')
        d[--n] = 0;
    if (n && d[n - 1u] >= '1' && d[n - 1u] <= '8')
        d[n - 1u]++;
    else if (n < 12u) {
        d[n] = '2';
        d[n + 1u] = 0;
    } else
        d[11] = '2';
}
static int cg_write(uint32_t k, const char *name)          /* the sound into slot k; the track plays it after */
{
    int rc = fa_save_slot(k, name);
    if (rc == 0) {
        TSEL->p[P_E7] = (int16_t)k;
        fa_base = (uint8_t)k;
        fa_last_sl = (int16_t)k;                          /* (no preset pop-up for it) */
        cg_clean();
        fa_say("SALVO ", k);
    } else
        cg_say("ERRO AO SALVAR");
    return rc;
}
static void cg_do_copy(void)
{
    char nm[13];
    uint32_t n = fb_count();
    cg_copy_name(nm, ENGINES[ENGI_FMINI]->presets[fa_cur_slot()].name);
    if (n >= FMINI_NSLOT) {                               /* MEMÓRIA CHEIA: a user preset to write over */
        cg_full_slot = FMINI_NFACTORY;
        cg_scr = CG_FULL;
        return;
    }
    cg_write(n, nm);
    cg_scr = CG_NONE;
}

/* -------------------------------------------------------- the chords --- */
static const uint8_t CG_CH_MODE[9] = {CH_DIA3, CH_DIA7, CH_MAJ, CH_MIN, CH_DOM7, CH_MAJ7, CH_MIN7, CH_SUS4, CH_POW};
static const char *const CG_CH_NAME[9] = {"CAMPO", "CAMPO 7", "MAIOR", "MENOR", "7", "7M", "m7", "SUS4", "POWER"};
static const char *const CG_POS_NAME[4] = {"FECHADA", "ABERTA", "1\xAA INV.", "2\xAA INV."};
static const uint8_t CG_SCALES[5] = {1, 2, 3, 4, 7};      /* MAJ MIN DOR MIX HARM (seq.c SCALE_MASK) */
static const char *const CG_SCALE_NAME[5] = {"MAIOR", "MENOR", "D\xD3RICO", "MIXOL\xCD" "DIO", "MENOR HARM."};
static uint32_t cg_scale_i(void)
{
    uint32_t i;
    for (i = 0; i < 5u; i++)
        if (CG_SCALES[i] == cg_scale)
            return i;
    return 0;
}
/* the chord's name from its root and its tones (bit i: i semitones above it) */
static void cg_chord_name(char *d, uint32_t root, uint32_t mask)
{
    static const struct { uint16_t m; const char *s; } Q[] = {
        {0x091, ""}, {0x089, "m"}, {0x049, "\xB0"}, {0x491, "7"}, {0x891, "7M"}, {0x489, "m7"}, {0x449, "m7(b5)"},
        {0x0A1, "sus4"}, {0x081, "5"}, {0x111, "aum"}, {0x889, "m7M"}};
    uint32_t i;
    str_cpy(d, CG_NOTE[root % 12u], 8);
    for (i = 0; i < sizeof Q / sizeof Q[0]; i++)
        if ((mask | 1u) == Q[i].m) {
            str_cpy(d + str_len(d), Q[i].s, 8);
            return;
        }
}
/* the triad (or seventh) on degree i of the key: its root and tones */
static uint32_t cg_degree(uint32_t i, uint32_t sev, uint32_t *root)
{
    uint32_t mask = SCALE_MASK[cg_scale % (sizeof SCALE_MASK / sizeof SCALE_MASK[0])], deg[12], c = 0, k, m = 0;
    for (k = 0; k < 12u; k++)
        if ((mask >> k) & 1u)
            deg[c++] = k;
    if (!c)
        return 0;
    *root = (cg_root + deg[i % c]) % 12u;
    for (k = 0; k < (sev ? 4u : 3u); k++) {
        uint32_t j = i + 2u * k;
        m |= 1u << ((deg[j % c] + 12u * (j / c) - deg[i % c]) % 12u);
    }
    return m;
}
/* every frame: the chord settings into track 1 (a preset load sets them its way); a MONO sound plays POLY while the
 * chords are on (its own voice given back after) */
static void cg_chord_apply(void)
{
    track_t *t = &trk[0];
    t->p[P_CHRD] = (int16_t)(cg_ch_on ? CG_CH_MODE[cg_ch_type % 9u] : CH_OFF);
    t->p[P_VOIC] = (int16_t)(cg_ch_pos & 3u);
    t->p[P_ROOT] = (int16_t)cg_root;
    t->p[P_SCALE] = (int16_t)cg_scale;
    cg_chord_bass = cg_ch_bass;
    cg_chord_oct = cg_ch_oct;
    if (cg_ch_on && t->p[P_VOICE] != V_POLY) {
        if (!cg_voice_forced)
            cg_voice_real = (uint8_t)t->p[P_VOICE];
        cg_voice_forced = 1;
        t->p[P_VOICE] = V_POLY;
    } else if (!cg_ch_on && cg_voice_forced) {
        t->p[P_VOICE] = (int16_t)cg_voice_real;
        cg_voice_forced = 0;
    }
}

/* -------------------------------------------------------- the kit --- */
static const char *const CG_PIECE[16] = {"TOM 1", "TOM 2", "TOM 3", "SINO", "PALMA", "ARO", "GHOST", "CHIMBAL ABERTO",
                                         "BUMBO", "CAIXA", "CHIMBAL FECHADO", "CHIMBAL ABERTO", "BUMBO", "CAIXA",
                                         "CHIMBAL FECHADO", "ARO"};
static const char *const CG_KIT_NAME[4] = {"KIT 1", "KIT 2", "KIT 3", "KIT 4"};   /* DRUM's STD DEEP TIGHT PERC */
static uint32_t cg_lane_of_pad(uint32_t p) { return drum_lane(CG_PAD_GM[p & 15u]); }
static void cg_kit_apply(void)                            /* the kit chosen into track 2 */
{
    track_t *t = &trk[CG_DRUM_TRK];
    uint32_t i;
    int16_t ln[8];
    for (i = 0; i < 8u; i++)
        ln[i] = t->p[P_LN0 + i];
    apply_preset_to(t, cg_kit & 3u);
    for (i = 0; i < 8u; i++)
        t->p[P_LN0 + i] = ln[i];
    t->p[P_AMODE] = 0;
    t->p[P_VOICE] = V_POLY;
    t->p[P_MUTE] = 0;
}
static void cg_drum_init(void)                             /* power-on: track 2 is the kit */
{
    track_t *t = &trk[CG_DRUM_TRK];
    int16_t ln[8];
    uint32_t i;
    for (i = 0; i < 8u; i++)
        ln[i] = t->p[P_LN0 + i];
    set_engine_of(t, ENGI_DRUM);
    t->eng_req = ENGI_DRUM;
    for (i = 0; i < NSTEP; i++)                           /* (no steps: PLAY plays the synth's sequence alone) */
        memset(&t->step[i], 0, sizeof t->step[i]);
    t->engine = t->eng_req;
    cg_kit_apply();
    for (i = 0; i < 8u; i++)
        t->p[P_LN0 + i] = ln[i];
}

/* --------------------------------------------------------- the modes --- */
static void cg_isr_modes(void)                            /* every frame: what the audio ISR does with the pads and keys */
{
    uint32_t fx = cg_fx_lock || (cg_down & 0x10u);        /* (NOTE REPEAT held: CG_BTN bit 4) */
    uint8_t want = fx ? 2u : cg_padmode == 1u ? 1u : 0u;
    if (cg_pad_isr == 2u && want != 2u)
        cg_fx_clear = 1;                                  /* the effects held end (the audio ISR) */
    cg_pad_isr = want;
    cg_kb_route = cg_kit_keys ? (uint8_t)(CG_DRUM_TRK + 1u) : 0u;
    cg_pedal_next = cg_pedal;
    click_mode = CLICK_OFF;                               /* (Felucca's own click: the metronome is metro_tick's) */
    cin_bars = 0;
}
static void cg_theme_apply(void)
{
    uint32_t th = cg_theme;
    if (cg_in_setlist() && cg_sl_palco)
        th = 1u;
    fa_pal_set(th);
}

/* ----------------------------------------------------------- closing --- */
static void cg_close_old(void)                            /* AURA's pop-ups close (a screen of ours opens) */
{
    fa_sv = 0;
    fa_ar = 0;
    fa_sc = 0;
    fa_sq = 0;
    fa_sq_rec = 0;
    fa_tp = 0;
    fmg_fx = 0;
    fa_gl_close();
}
static void cg_open(uint32_t s, uint32_t row)
{
    cg_close_old();
    cg_page = 0;
    cg_scr = (uint8_t)s;
    cg_row = (uint8_t)row;
    ui.force = 1;
}
static void cg_close(void)
{
    cg_scr = CG_NONE;
    cg_cfg_save();
    ui.force = 1;
}

/* ----------------------------------------------------------- setlist --- */
static void cg_draft_keep(void);
static void cg_sl_play(uint32_t i)                        /* song i of the list: its sound and tempo, no question */
{
    cg_song_t *s;
    if (cg_dirty)
        cg_draft_keep();                                  /* (an edited sound left: the draft) */
    cg_sl_read();
    s = cg_song(i);
    cg_sl_cur = (uint8_t)(i % CG_SL_SONGS);
    cg_sl_view = 1;
    if (!s->used)
        return;
    if (s->slot < fb_count())
        cg_load_slot(s->slot);
    if (s->bpm) {
        song.g[G_BPM] = (int16_t)clamp(s->bpm, GP[G_BPM].min, GP[G_BPM].max);
        fmg_tempo_sync();
    }
    fa_pp_until = 0;                                      /* (the setlist screen shows it, large) */
    ui.force = 1;
}
static void cg_sl_step(int32_t d)                         /* the next / previous song of the list (empty ones skipped) */
{
    uint32_t i, k = cg_sl_cur < CG_SL_SONGS ? cg_sl_cur : (d > 0 ? CG_SL_SONGS - 1u : 0u);
    cg_sl_read();
    for (i = 0; i < CG_SL_SONGS; i++) {
        k = (k + CG_SL_SONGS + (d > 0 ? 1u : CG_SL_SONGS - 1u)) % CG_SL_SONGS;
        if (cg_song(k)->used) {
            cg_sl_play(k);
            return;
        }
    }
    cg_say("SETLIST VAZIO");
}
static void cg_sl_edit_open(uint32_t i)
{
    cg_song_t *s;
    cg_sl_read();
    s = cg_song(i);
    cg_sl_edit = (uint8_t)(i % CG_SL_SONGS);
    cg_sl_tmp = *s;
    if (!s->used) {                                       /* a new song: the sound and tempo playing now */
        memset(&cg_sl_tmp, 0, sizeof cg_sl_tmp);
        str_cpy(cg_sl_tmp.name, "MUSICA ", 16);
        fmt_int(cg_sl_tmp.name + 7, (int32_t)i + 1);
        cg_sl_tmp.slot = (uint8_t)fa_cur_slot();
        cg_sl_tmp.bpm = (uint16_t)song.g[G_BPM];
    }
    cg_sl_pos = 0;
    cg_open(CG_SLEDIT, 0);
}
static void cg_sl_edit_save(void)
{
    cg_sl_tmp.used = 1;
    *cg_song(cg_sl_edit) = cg_sl_tmp;
    cg_say(cg_sl_write() == 0 ? "M\xDASICA SALVA" : "ERRO AO SALVAR");
    cg_sl_cur = cg_sl_edit;
    cg_scr = CG_NONE;
}

/* ------------------------------------------------------------ the draft --- */
/* 2.6.10: no question before a preset change. A sound edited and left (a preset change) is kept as the draft (RASCUNHO):
 * BT > RECUPERAR brings it back (then SALVAR / CÓPIA). One draft, the last; RAM only (power-off forgets it) */
typedef struct {
    uint8_t ok, base;                                     /* a draft is kept; the preset it was edited from */
    int16_t p[P_COUNT];
    uint8_t patch[FG_SIZE];
    int16_t g[12];
    uint16_t frel;
    uint8_t mw, bend, vel;
} cg_draft_t;
static cg_draft_t cg_draft __attribute__((aligned(4), section(".pool")));
static void cg_draft_keep(void)                           /* the sound as it is, before it changes */
{
    const track_t *t = &trk[0];
    uint32_t i;
    memcpy(cg_draft.p, t->p, sizeof cg_draft.p);
    if (cg_voice_forced)
        cg_draft.p[P_VOICE] = cg_voice_real;
    memcpy(cg_draft.patch, fmini_patch[0], FG_SIZE);
    for (i = 0; i < 12u; i++)
        cg_draft.g[i] = song.g[FA_XG[i]];
    cg_draft.frel = (uint16_t)t->frel;
    cg_draft.mw = (uint8_t)t->mw;
    cg_draft.bend = (uint8_t)fm_bend_mode;
    cg_draft.vel = (uint8_t)fm_vel_sens;
    cg_draft.base = (uint8_t)fa_cur_slot();
    cg_draft.ok = 1;
}
static void cg_draft_back(void)                           /* RECUPERAR: the draft plays again, edited (the dot) */
{
    track_t *t = &trk[0];
    uint32_t i;
    int16_t keep[4] = {t->p[P_MUTE], t->p[P_CHRD], t->p[P_VOIC], t->p[P_SLCR]};
    if (!cg_draft.ok)
        return;
    memcpy(t->p, cg_draft.p, sizeof cg_draft.p);
    t->p[P_MUTE] = keep[0];
    t->p[P_CHRD] = keep[1];
    t->p[P_VOIC] = keep[2];
    t->p[P_SLCR] = keep[3];
    t->p[P_E7] = (int16_t)FMINI_OWN;                      /* (its own patch: nothing reloads over it) */
    fmini_set_patch(0, cg_draft.patch);
    fmini_slot[0] = FMINI_OWN;
    for (i = 0; i < 12u; i++)
        song.g[FA_XG[i]] = cg_draft.g[i];
    t->frel = cg_draft.frel;
    t->mw = cg_draft.mw;
    fm_bend_mode = cg_draft.bend;
    fm_vel_sens = cg_draft.vel;
    fa_base = cg_draft.base;
    fa_last_sl = (int16_t)FMINI_OWN;
    cg_voice_forced = 0;
    cg_base_wait = 0;
    cg_hash0 = 0;                                         /* (shown edited: the dot) */
    cg_dirty = 1;
}

/* ------------------------------------------------------------ buttons --- */
/* CG_BTN: PATCH PARA CHORD SCALE NOTE REPEAT BT (bits 0..5). 2.6.10 (the owner's choice "A"): a tap is AURA Keys' own
 * (PATCH FILT, PARA FILT / PRESET SETTINGS, SCALE OSC / MIX, CHORD F.ENV / A.ENV, NOTE REPEAT CTRL: the press handed to
 * fa_buttons when let go), a hold is ours: PATCH the pads' mode, PARA the TEMPO screen (on it: a tap taps the tempo, a
 * hold the click), SCALE the chords' screen, CHORD the chords on / off, NOTE REPEAT the effects on the pads (let go
 * with no pad struck: locked, a tap unlocks). BT: the save options (held in the setlist: the song) */
static const uint8_t CG_BTN[6] = {B_HOME, B_EDIT, B_ENV, B_SCL, B_LFO, B_SAVE};
static uint8_t cg_para_tapped;                            /* PARA's press was a tap of the TEMPO screen */
static void cg_ok(void);
static void cg_metro_toggle(void)
{
    cg_metro_on = (uint8_t)!cg_metro_on;
    cg_say(cg_metro_on ? (cg_vis ? "CLICK VISUAL" : "CLICK ON") : "CLICK OFF");
}
static int cg_question(void) { return cg_scr == CG_SAVE || cg_scr == CG_FULL || cg_scr == CG_SLEDIT; }

static uint32_t cg_buttons(uint32_t pressed)
{
    uint32_t i, mine = 0, held, give = 0;
    if (!cg_on)
        return pressed;
    for (i = 0; i < 6u; i++)
        mine |= 1u << panel.btn[CG_BTN[i]];
    if (fa_sv && ((pressed >> panel.btn[B_SAVE]) & 1u))
        mine &= ~(1u << panel.btn[B_SAVE]);               /* AURA's name dialog (NOME): BT is its own */
    if (fa_tp && ((pressed >> panel.btn[B_EDIT]) & 1u)) { /* the ARP / SEQ pop-ups' TAP TEMPO: PARA taps it */
        fa_tp_tap();
        return pressed & ~mine;
    }
    /* another button (GLOBE, ARP, SEQ, PLAY, REC, FX, OCT): a screen of ours closes first */
    if (pressed & ~mine) {
        uint32_t play = (pressed >> panel.btn[B_PLAY]) & 1u;
        if (cg_scr && cg_scr != CG_FXMAP && !(play && cg_scr == CG_TEMPO))
            cg_close();
        if (play && !song.playing && cg_cin && !cg_cin_left && transport_req != 1u) {   /* PLAY with a count-in */
            cg_cin_req = cg_cin;
            pressed &= ~(1u << panel.btn[B_PLAY]);
        } else if (play && cg_cin_left) {                 /* PLAY while counting: no count-in, no start */
            cg_cin_left = 0;
            pressed &= ~(1u << panel.btn[B_PLAY]);
        }
    }
    for (i = 0; i < 6u; i++) {
        uint32_t b = panel.btn[CG_BTN[i]], bit = 1u << i;
        if (!((mine >> b) & 1u))
            continue;
        if ((pressed >> b) & 1u) {                        /* a press */
            cg_down |= (uint8_t)bit;
            cg_done &= (uint8_t)~bit;
            cg_t0[i] = fm1_ms;
            if (i == 1u) {
                cg_para_tapped = 0;
                if (cg_scr == CG_TEMPO) {                 /* PARA on the TEMPO screen: a tap of the tempo, at the press */
                    fa_tp_tap();
                    cg_para_tapped = 1;
                }
            } else if (i == 4u)
                cg_nr_used = 0;
            else if (i == 5u && cg_question()) {          /* BT in a question: its OK */
                cg_done |= (uint8_t)bit;
                cg_down &= (uint8_t)~bit;
                cg_ok();
            }
        }
        held = (fm1_in.buttons >> b) & 1u;
        if (!(cg_down & bit))
            continue;
        if (!held) {                                      /* let go */
            cg_down &= (uint8_t)~bit;
            if (cg_done & bit) {                          /* .. after a hold */
                if (i == 0u && cg_scr == CG_PADS)
                    cg_close();                           /* PATCH let go: the pads' mode chosen */
                if (i == 4u) {                            /* NOTE REPEAT let go: no pad struck = locked */
                    if (!cg_nr_used && !cg_fx_lock) {
                        cg_fx_lock = 1;
                        cg_open(CG_FXMAP, 0);
                        cg_say("EFEITOS TRAVADOS");
                    } else if (!cg_fx_lock && cg_scr == CG_FXMAP)
                        cg_close();
                }
                continue;
            }
            switch (i) {                                  /* a tap */
            case 1:
                if (cg_para_tapped)
                    break;
                /* fall through */
            case 0:
            case 2:
            case 3:
                if (cg_scr && cg_scr != CG_FXMAP)
                    cg_close();
                if (i == 0u)
                    cg_sl_view = 0;                       /* (in the setlist: the sound's pages) */
                give |= 1u << b;                          /* AURA Keys' own */
                break;
            case 4:
                if (cg_fx_lock) {                         /* locked: a tap unlocks */
                    cg_fx_lock = 0;
                    cg_close();
                    cg_say("EFEITOS SOLTOS");
                } else if (!cg_nr_used) {
                    if (cg_scr == CG_FXMAP)
                        cg_close();
                    give |= 1u << b;                      /* CTRL */
                } else if (cg_scr == CG_FXMAP)
                    cg_close();
                break;
            case 5:                                       /* BT: the save options */
                cg_open(CG_SAVE, 0);
                cg_pick = fa_cur_slot() < FMINI_NFACTORY ? 1u : 0u;
                break;
            default:
                break;
            }
            continue;
        }
        if (cg_done & bit)
            continue;
        if ((uint32_t)(fm1_ms - cg_t0[i]) < 450u)
            continue;
        cg_done |= (uint8_t)bit;                          /* held long enough: the hold */
        switch (i) {
        case 0:                                           /* PATCH: the pads' mode, while held */
            cg_open(CG_PADS, 0);
            break;
        case 1:                                           /* PARA: the TEMPO screen; on it, the click */
            if (cg_scr == CG_TEMPO)
                cg_metro_toggle();
            else
                cg_open(CG_TEMPO, 0);
            break;
        case 2:                                           /* CHORD: the chords on / off */
            cg_ch_on = (uint8_t)!cg_ch_on;
            cg_cfg_dirty = 1;
            cg_cfg_save();
            panic_req |= 1u;
            cg_say(cg_ch_on ? "ACORDES ON" : "ACORDES OFF");
            break;
        case 3:                                           /* SCALE: the chords' screen */
            cg_open(CG_CHORD, 0);
            break;
        case 4:                                           /* NOTE REPEAT: the effects' map while held */
            if (cg_scr != CG_FXMAP)
                cg_open(CG_FXMAP, 0);
            break;
        case 5:                                           /* BT held in the setlist: edit the song */
            if (cg_in_setlist())
                cg_sl_edit_open(cg_sl_cur < CG_SL_SONGS ? cg_sl_cur : 0u);
            break;
        default:
            break;
        }
    }
    return (pressed & ~mine) | give;
}

/* BT in a question: its OK */
static void cg_ok(void)
{
    uint32_t cur = fa_cur_slot();
    if (cg_scr == CG_SAVE) {                              /* SALVAR / CÓPIA / RECUPERAR / NOME */
        if (cg_pick == 0u) {
            if (cur < FMINI_NFACTORY) {
                cg_say("F\xC1" "BRICA: S\xD3 C\xD3PIA");
                return;
            }
            cg_write(cur, ENGINES[ENGI_FMINI]->presets[cur].name);
            cg_scr = CG_NONE;
        } else if (cg_pick == 1u)
            cg_do_copy();
        else if (cg_pick == 2u) {
            if (!cg_draft.ok) {
                cg_say("SEM RASCUNHO");
                return;
            }
            cg_draft_back();
            cg_scr = CG_NONE;
            cg_say("RASCUNHO DE VOLTA");
        } else {
            cg_scr = CG_NONE;                             /* NOME: AURA's dialog (the slot and the name) */
            fa_sv_open();
        }
    } else if (cg_scr == CG_FULL) {                       /* MEMÓRIA CHEIA: write over the slot chosen */
        char nm[13];
        cg_copy_name(nm, ENGINES[ENGI_FMINI]->presets[cur].name);
        cg_write(cg_full_slot, nm);
        cg_scr = CG_NONE;
    } else if (cg_scr == CG_SLEDIT)
        cg_sl_edit_save();
    ui.force = 1;
}

/* fa_preset's way in (PRESETS, < / >, a pad): an edited sound left is kept as the draft; the change goes on */
static int cg_preset_hook(int32_t s)
{
    (void)s;
    if (cg_on && cg_dirty && !fa_sv)
        cg_draft_keep();
    return 0;
}

/* the pads (fa_smk_input): 1 = taken here */
static int cg_pad_hits(uint32_t hits)
{
    uint32_t p;
    if (!cg_on)
        return 0;
    if (cg_scr == CG_PADS) {                              /* PATCH held: pads 1..4 the modes */
        for (p = 0; p < 4u; p++)
            if ((hits >> p) & 1u) {
                if (p == 3u) {
                    cg_kit_keys = (uint8_t)!cg_kit_keys;
                    panic_req |= 1u;
                } else {
                    cg_padmode = (uint8_t)p;
                    cg_sl_view = 1;
                    if (p == 2u)
                        cg_sl_read();
                }
                cg_cfg_dirty = 1;
                ui.force = 1;
            }
        return 1;
    }
    if (cg_pad_isr == 2u) {                               /* the effects (seq.c) */
        if (hits) {
            cg_nr_used = 1;
            if (cg_scr != CG_FXMAP)
                cg_open(CG_FXMAP, 0);
        }
        return 1;
    }
    if (cg_padmode == 1u)                                 /* the kit (seq.c) */
        return 1;
    if (cg_padmode == 2u) {                               /* the setlist: a pad is a song */
        if (cg_scr == CG_SLEDIT)
            return 1;
        for (p = 0; p < 16u; p++)
            if ((hits >> p) & 1u) {
                if (cg_scr == CG_NONE)                    /* (pads 1..8 the top row: songs 1..8, the bottom 9..16) */
                    cg_sl_play(p);
            }
        return 1;
    }
    return 0;
}
static void cg_arrow(int32_t d);                          /* (below: < / > in a screen of ours) */
/* < / > (fa_smk_input): in a screen of ours its pages or options; in the setlist the songs; 1 = taken */
static int cg_lr(int32_t d)
{
    if (!cg_on || !d || fa_sv)
        return 0;
    if (cg_scr && cg_scr != CG_FXMAP && cg_scr != CG_PADS) {
        cg_arrow(d);
        return 1;
    }
    if (!cg_in_setlist())
        return 0;
    cg_sl_step(d);
    return 1;
}

/* ------------------------------------------------------------- input --- */
static int32_t cg_step(int32_t v, int32_t s, int32_t lo, int32_t hi) { return clamp(v + s, lo, hi); }   /* s detents */
static uint32_t cg_wrap(uint32_t v, int32_t s, uint32_t n)
{
    int32_t r = ((int32_t)(v % n) + s) % (int32_t)n;
    return (uint32_t)(r < 0 ? r + (int32_t)n : r);
}
/* TEMPO's cards (K2..K5): page 0 SOM COMPASSO SUBDIVISÃO CONTAGEM, page 1 ACENTO VOLUME VISUAL CLOCK; K7 the BPM */
static void cg_tempo_turn(uint32_t card, int32_t s)
{
    switch (card) {
    case 0: cg_click_snd = (uint8_t)cg_wrap(cg_click_snd, s, 4); break;
    case 1: cg_meter = (uint8_t)cg_wrap(cg_meter, s, 4); break;
    case 2: cg_sub = (uint8_t)cg_wrap(cg_sub, s, 4); break;
    case 3: cg_cin = (uint8_t)cg_step(cg_cin, s, 0, 2); break;
    case 4: cg_acc ^= 1u; break;
    case 5: cg_click_vol = (uint8_t)clamp((int32_t)cg_click_vol + s * 5, 0, 100); break;
    case 6: cg_vis ^= 1u; break;
    default: cg_clk_out ^= 1u; break;
    }
    cg_cfg_dirty = 1;
}
/* ACORDES' cards (K2..K5): TIPO POSIÇÃO OITAVA BAIXO; K7 the key, < > (or K6) the scale */
static void cg_chord_turn(uint32_t card, int32_t s)
{
    switch (card) {
    case 0: cg_ch_type = (uint8_t)cg_wrap(cg_ch_type, s, 9); break;
    case 1: cg_ch_pos = (uint8_t)cg_wrap(cg_ch_pos, s, 4); break;
    case 2: cg_ch_oct = (int8_t)cg_step(cg_ch_oct, s, -2, 2); break;
    case 3: cg_ch_bass ^= 1u; break;
    case 4: cg_root = (uint8_t)cg_wrap(cg_root, s, 12); break;
    default: cg_scale = CG_SCALES[cg_wrap(cg_scale_i(), s, 5)]; break;
    }
    panic_req |= 1u;                                      /* (the chords held end where they started) */
    cg_cfg_dirty = 1;
}
static void cg_set_turn(uint32_t row, int32_t s)
{
    (void)s;
    switch (row) {
    case 0: cg_theme ^= 1u; break;
    case 1: cg_kit_keys ^= 1u; panic_req |= 1u; break;
    case 2: cg_pedal ^= 1u; break;
    case 3: cg_sl_palco ^= 1u; break;
    default: cg_clk_out ^= 1u; break;
    }
    cg_cfg_dirty = 1;
}
#define CG_SET_N 5u
static void cg_text_turn(char *t, uint32_t pos, int32_t s)  /* a letter of a 16-letter text */
{
    uint32_t i, n = (uint32_t)sizeof FA_CH - 1u, at = 0;
    for (i = 0; i < pos; i++)
        if (!t[i])
            t[i] = ' ';
    if (!t[pos])
        t[pos] = ' ';
    for (i = 0; i < n; i++)
        if (FA_CH[i] == t[pos])
            at = i;
    t[pos] = FA_CH[(at + n + (s > 0 ? 1u : n - 1u)) % n];
}

/* the encoders while a screen of ours is up: 1 = taken (fa_input returns) */
static int cg_input(void)
{
    int32_t s;
    uint32_t k;
    if (!cg_on)
        return 0;
    if (fa_pp_until && cg_scr == CG_NONE && cg_in_setlist() && cg_sl_view)
        fa_pp_until = 0;
    if (cg_scr == CG_NONE && cg_padmode == 1u && cg_drum_seq != cg_drum_seen) {   /* a pad of the kit: its screen */
        cg_drum_seen = cg_drum_seq;
        cg_drum_until = fm1_ms + 3000u;
        cg_drum_flash = fm1_ms + 120u;
    }
    if (cg_scr == CG_NONE && cg_padmode == 1u && cg_drum_until && (int32_t)(fm1_ms - cg_drum_until) < 0 && !fa_gl &&
        !fa_sv && !fa_ar && !fa_sq && !fa_sc && !fmg_fx && cg_drum_last < 16u) {   /* K2..K5 the piece; K7 the kit */
        uint32_t ln = cg_lane_of_pad(cg_drum_last);
        track_t *t = &trk[CG_DRUM_TRK];
        for (k = 0; k < 4u; k++)
            if ((s = panel_enc(EN_K1 + k)) != 0) {
                if (k < 3u) {
                    static const int8_t LO[3] = {-12, -64, -64}, HI[3] = {12, 63, 63};
                    cg_drum_ofs[ln][k] = (int8_t)clamp(cg_drum_ofs[ln][k] + (k ? s * 2 : s), LO[k], HI[k]);
                } else
                    t->p[P_LN0 + ln] = (int16_t)clamp(t->p[P_LN0 + ln] + s * 2, 0, 127);
                cg_drum_until = fm1_ms + 3000u;
                cg_cfg_dirty = 1;
            }
        if ((s = panel_enc(EN_ALGO)) != 0) {
            cg_kit = (uint8_t)cg_wrap(cg_kit, s, 4);
            cg_kit_apply();
            cg_drum_until = fm1_ms + 3000u;
            cg_cfg_dirty = 1;
        }
        (void)panel_enc(EN_SELECT);
        return 1;
    }
    if (cg_drum_until && (int32_t)(fm1_ms - cg_drum_until) >= 0) {
        cg_drum_until = 0;
        cg_cfg_save();
    }
    if (cg_scr == CG_NONE && cg_in_setlist() && cg_sl_view && !fa_gl && !fa_sv && !fa_ar && !fa_sq && !fa_sc && !fmg_fx) {
        if ((s = panel_enc(EN_ALGO)) != 0)                /* the setlist: K7 the song, K6 the list */
            cg_sl_step(s);
        if ((s = panel_enc(EN_SELECT)) != 0) {
            cg_sl_n = (uint8_t)cg_wrap(cg_sl_n, s, CG_SL_N);
            cg_sl_cur = 0xFF;
            cg_cfg_dirty = 1;
            cg_cfg_save();
        }
        return 0;                                         /* (K2..K5 still the page's knobs) */
    }
    if (cg_scr == CG_NONE || cg_scr == CG_FXMAP || cg_scr == CG_PADS)
        return 0;
    for (k = 0; k < 4u; k++)                              /* K2..K5: the screen's four cards */
        if ((s = panel_enc(EN_K1 + k)) != 0) {
            if (cg_scr == CG_TEMPO)
                cg_tempo_turn(k + 4u * cg_page, s);
            else if (cg_scr == CG_CHORD)
                cg_chord_turn(k, s);
            else if (cg_scr == CG_SLEDIT && k == 0u)      /* (K2: the letter) */
                cg_sl_pos = (uint8_t)cg_wrap(cg_sl_pos, s, 16);
        }
    if ((s = panel_enc(EN_SELECT)) != 0)                  /* K6: as < / > */
        cg_arrow(s);
    if ((s = panel_enc(EN_ALGO)) != 0) {                  /* K7: the big value, or the line's */
        switch (cg_scr) {
        case CG_TEMPO: fa_tp_turn(s); break;
        case CG_CHORD: cg_chord_turn(4, s); break;
        case CG_SET: cg_set_turn(cg_row, s); break;
        case CG_SAVE: cg_pick = (uint8_t)cg_wrap(cg_pick, s, 4); break;
        case CG_FULL:
            cg_full_slot = (uint8_t)(FMINI_NFACTORY + cg_wrap(cg_full_slot - FMINI_NFACTORY, s, FMINI_NSLOT - FMINI_NFACTORY));
            break;
        case CG_SLEDIT:
            if (cg_row == 0u)
                cg_text_turn(cg_sl_tmp.name, cg_sl_pos, s);
            else if (cg_row == 1u)
                cg_sl_tmp.slot = (uint8_t)cg_wrap(cg_sl_tmp.slot, s, fb_count());
            else if (cg_row == 2u)
                cg_sl_tmp.bpm = (uint16_t)clamp((int32_t)(cg_sl_tmp.bpm ? cg_sl_tmp.bpm : song.g[G_BPM]) + s,
                                               GP[G_BPM].min, GP[G_BPM].max);
            else
                cg_text_turn(cg_sl_tmp.note, cg_sl_pos, s);
            break;
        default: break;
        }
    }
    (void)panel_enc(EN_PRESET);
    return 1;
}
/* < / > (and K6) in a screen of ours: TEMPO its page, ACORDES the scale, the options, the lines */
static void cg_arrow(int32_t d)
{
    switch (cg_scr) {
    case CG_TEMPO: cg_page ^= 1u; break;
    case CG_CHORD: cg_chord_turn(5, d); break;
    case CG_SAVE: cg_pick = (uint8_t)cg_wrap(cg_pick, d, 4); break;
    case CG_FULL:
        cg_full_slot = (uint8_t)(FMINI_NFACTORY + cg_wrap(cg_full_slot - FMINI_NFACTORY, d, FMINI_NSLOT - FMINI_NFACTORY));
        break;
    case CG_SET: cg_row = (uint8_t)cg_wrap(cg_row, d, CG_SET_N); break;
    case CG_SLEDIT: cg_row = (uint8_t)cg_wrap(cg_row, d, 4); cg_sl_pos = 0; break;
    default: break;
    }
    ui.force = 1;
}

/* ------------------------------------------------------------ frames --- */
static void cg_frame(void)                                /* every frame (fa_input), before the buttons */
{
    uint32_t h;
    if (!cg_on)
        return;
    cg_isr_modes();
    cg_chord_apply();
    cg_theme_apply();
    if (cg_mt_seq != cg_mt_seen) {                        /* a beat: the blinks */
        cg_mt_seen = cg_mt_seq;
        cg_beat_ms = fm1_ms;
        cg_beat_kind = cg_mt_kind;
    }
    if (cg_pedal_hits != cg_pedal_seen) {                 /* the pedal as NEXT SONG */
        cg_pedal_seen = cg_pedal_hits;
        if (cg_in_setlist())
            cg_sl_step(1);
    }
    h = cg_snd_hash();                                    /* the dot: the sound moved from the preset */
    if (fa_track_preset_changed) {
        fa_track_preset_changed = 0;
        cg_clean();
        cg_voice_forced = 0;
    }
    if (cg_base_wait) {
        cg_base_wait--;
        cg_hash0 = h;
        cg_dirty = 0;
    } else
        cg_dirty = h != cg_hash0;
}

/* ------------------------------------------------------------ drawing --- */
static int cg_pop(void)                                   /* a screen of ours covers the page */
{
    if (!cg_on)
        return 0;
    if (cg_scr)
        return 1;
    if (cg_padmode == 1u && cg_drum_until && (int32_t)(fm1_ms - cg_drum_until) < 0)
        return 1;
    return cg_in_setlist() && cg_sl_view;
}
/* 2.6.10's pattern: a title, the big value (K7), four cards in the knobs' order (K2..K5), a line of keys */
static const aafont_t *cg_fit(const char *t, int32_t w)   /* the largest face the text fits in */
{
    if (text_w(&AF_N, t) <= w)
        return &AF_N;
    if (text_w(&AF_M, t) <= w)
        return &AF_M;
    return text_w(&AF_S, t) <= w ? &AF_S : &AF_X;
}
static void cg_cards(int32_t y, const char *const lb[4], const char *const val[4], int32_t hot)
{
    uint32_t i;
    for (i = 0; i < 4u; i++) {
        int32_t x = 10 + (int32_t)i * 56, w = 52, cx = x + w / 2;
        int on = hot == (int32_t)i;
        uint16_t bg = on ? fa_mix(FA_PAN, FA_OR, 70u) : FA_PAN;
        char k[3] = {'K', (char)('2' + i), 0};
        const aafont_t *f = cg_fit(val[i], w - 4);
        cv_rect(x, y, w, 62, bg);
        fa_pc_text(cx, y + 8 + (20 - fa_cap_h(f)) / 2, f, val[i], FA_WH, bg);
        fa_pc_text(cx, y + 36, cg_fit(lb[i], w - 4) == &AF_N || cg_fit(lb[i], w - 4) == &AF_M ? &AF_S : &AF_X, lb[i], FA_MU, bg);
        fa_pc_text(cx, y + 50, &AF_X, k, FA_DIM, bg);
    }
}
static void cg_line(int32_t y, const char *lb, const char *val, int hot)   /* a list line (22 px), big letters */
{
    uint16_t bg = hot ? fa_mix(FA_POP, FA_OR, 60u) : FA_POP;
    if (hot)
        cv_rect(12, y - 4, 216, 24, bg);
    fa_pl_text(20, y, &AF_M, lb, hot ? FA_OR : FA_CR, bg);
    cv_text_r(220, y - fa_cap_y(&AF_M), &AF_M, val, hot ? FA_OR : FA_WH, bg);
}
static void cg_box(int32_t x, int32_t y, int32_t w, int32_t h, const char *s, int sel, int dim)
{
    uint16_t bg = sel ? FA_OR : FA_PAN;
    const aafont_t *f = cg_fit(s, w - 8);
    cv_rect(x, y, w, h, bg);
    fa_pc_text(x + w / 2, y + h / 2 - fa_cap_h(f) / 2, f, s, sel ? FA_INK : dim ? FA_DIM : FA_WH, bg);
}
static void cg_frame_t(const char *title, const char *right, int right_on)
{
    cv_rect(0, 0, 240, 212, FA_POP);
    fa_pl_text(12, 8, &AF_N, title, FA_WH, FA_POP);
    if (right)
        cv_text_r(228, 13 - fa_cap_y(&AF_M), &AF_M, right, right_on ? FA_OR : FA_MU, FA_POP);
    cv_rect(0, 211, 240, 1, FA_SEP);
}
static void cg_hint(const char *s) { fa_pc_text(120, 196, &AF_S, s, FA_MU, FA_POP); }
static void cg_hint2(const char *a, const char *b)       /* the keys line: left, right (GLOBE goes back: always) */
{
    fa_pl_text(12, 194, &AF_S, a, FA_MU, FA_POP);
    cv_text_r(228, 194 - fa_cap_y(&AF_S), &AF_S, b, FA_MU, FA_POP);
}

static void cg_draw_tempo(void)
{
    static const char *const SND[4] = {"ARO", "BIP", "COWB.", "CHIMB."};
    static const char *const MET[4] = {"2/4", "3/4", "4/4", "6/8"};
    static const char *const SUB[4] = {"1/4", "1/8", "1/16", "TERC."};
    static const char *const CIN[3] = {"OFF", "1", "2"};
    static const char *const L0[4] = {"SOM", "COMPASSO", "SUBDIV.", "CONTAGEM"};
    static const char *const L1[4] = {"ACENTO 1", "VOLUME", "VISUAL", "CLOCK"};
    static const uint8_t BEATS[4] = {2, 3, 4, 6};
    char b[8], vol[6];
    const char *v[4];
    uint32_t i, n = BEATS[cg_meter & 3u], lit = 99u;
    int32_t w;
    cg_frame_t("TEMPO", cg_metro_on ? "CLICK ON" : "CLICK OFF", cg_metro_on);
    fmt_int(b, song.g[G_BPM]);
    w = text_w(&AF_H, b) <= 200 && b[0] ? text_w(&AF_L, b) : 0;
    (void)w;
    fa_pc_text(108, 44, &AF_L, b, FA_OR, FA_POP);
    fa_pl_text(108 + text_w(&AF_L, b) / 2 + 6, 58, &AF_S, "BPM", FA_WH, FA_POP);
    if (cg_metro_on && (uint32_t)(fm1_ms - cg_beat_ms) < 400u)   /* the bar's beats: a bar each, the one now lit */
        lit = cg_mt_i / (cg_sub == 1u ? 2u : cg_sub == 2u ? 4u : cg_sub == 3u ? 3u : 1u);
    for (i = 0; i < n; i++)
        cv_rect(120 - (int32_t)n * 11 + (int32_t)i * 22 + 3, 90, 16, 5, i == lit ? FA_OR : FA_LINE);
    if (cg_page == 0u) {
        v[0] = SND[cg_click_snd & 3u]; v[1] = MET[cg_meter & 3u]; v[2] = SUB[cg_sub & 3u]; v[3] = CIN[cg_cin % 3u];
        cg_cards(110, L0, v, -1);
    } else {
        fmt_int(vol, cg_click_vol);
        v[0] = cg_acc ? "ON" : "OFF"; v[1] = vol; v[2] = cg_vis ? "ON" : "OFF"; v[3] = cg_clk_out ? "SAI" : "OFF";
        cg_cards(110, L1, v, -1);
    }
    cg_hint2("K7 BPM", cg_page ? "< > P\xC1GINA 2/2" : "< > P\xC1GINA 1/2");
    fa_pc_text(120, 178, &AF_X, "TOQUE PARA NO TEMPO \xB7 SEGURE PARA: CLICK", FA_DIM, FA_POP);
}
static void cg_draw_chord(void)
{
    static const char *const L[4] = {"TIPO", "POSI\xC7\xC3O", "OITAVA", "BAIXO"};
    static const char *const POS[4] = {"FECH.", "ABERTA", "1\xAA INV", "2\xAA INV"};
    char b[24], nm[16], oc[4];
    const char *v[4];
    uint32_t i;
    cg_frame_t("ACORDES", cg_ch_on ? "ON" : "OFF", cg_ch_on);
    str_cpy(b, "tom ", 24);
    str_cpy(b + 4, CG_NOTE[cg_root % 12u], 4);
    str_cpy(b + str_len(b), " ", 2);
    str_cpy(b + str_len(b), cg_scale == 2u ? "menor" : cg_scale == 1u ? "maior" : CG_SCALE_NAME[cg_scale_i()], 14);
    fa_pl_text(12, 40, &AF_M, b, FA_MU, FA_POP);
    if (chord_last[0].n && chord_last[0].mask) {          /* the last chord: its root large, the rest of its name beside */
        uint32_t r = chord_last[0].root % 12u, rl = str_len(CG_NOTE[r]);
        int32_t wr, wq, x;
        cg_chord_name(nm, r, chord_last[0].mask);
        wr = text_w(&AF_L, CG_NOTE[r]);
        wq = text_w(&AF_N, nm + rl);
        x = 120 - (wr + wq + 2) / 2;
        fa_pl_text(x, 62, &AF_L, CG_NOTE[r], FA_OR, FA_POP);
        fa_pl_text(x + wr + 2, 69, &AF_N, nm + rl, FA_OR, FA_POP);
        b[0] = 0;
        for (i = 0; i < chord_last[0].n && i < 4u; i++) {
            if (i)
                str_cpy(b + str_len(b), " \xB7 ", 4);
            str_cpy(b + str_len(b), CG_NOTE[chord_last[0].note[i] % 12u], 4);
        }
        cv_text_r(228, 44 - fa_cap_y(&AF_S), &AF_S, b, FA_CR, FA_POP);
    } else
        fa_pc_text(120, 70, &AF_M, cg_ch_on ? "toque uma tecla" : "segure CHORD: liga", FA_MU, FA_POP);
    b[0] = cg_ch_oct > 0 ? '+' : cg_ch_oct < 0 ? '-' : 0;
    oc[0] = 0;
    fmt_int(oc, cg_ch_oct < 0 ? -cg_ch_oct : cg_ch_oct);
    if (b[0]) {
        b[1] = 0;
        str_cpy(b + 1, oc, 4);
    } else
        str_cpy(b, oc, 4);
    v[0] = CG_CH_NAME[cg_ch_type % 9u]; v[1] = POS[cg_ch_pos & 3u]; v[2] = b; v[3] = cg_ch_bass ? "ON" : "OFF";
    cg_cards(110, L, v, -1);
    cg_hint2("K7 TOM", "< > ESCALA");
    fa_pc_text(120, 178, &AF_X, cg_ch_type < 2u ? "CAMPO: cada tecla, o acorde do tom" : "cada tecla, o mesmo tipo de acorde",
               FA_DIM, FA_POP);
}
static void cg_draw_drum(void)
{
    static const char *const L[4] = {"AFINA\xC7\xC3O", "DECAY", "TIMBRE", "VOLUME"};
    char b[4][6];
    const char *v[4];
    uint32_t p = cg_drum_last < 16u ? cg_drum_last : 9u, ln = cg_lane_of_pad(p), i;
    cg_frame_t("BATERIA", CG_KIT_NAME[cg_kit & 3u], 1);
    fa_pc_text(120, 52, cg_fit(CG_PIECE[p], 220) == &AF_N ? &AF_N : &AF_M, CG_PIECE[p], FA_OR, FA_POP);
    for (i = 0; i < 4u; i++) {
        int32_t x = i < 3u ? cg_drum_ofs[ln][i] : trk[CG_DRUM_TRK].p[P_LN0 + ln] * 100 / 127;
        if (i < 3u && x > 0) {
            b[i][0] = '+';
            fmt_int(b[i] + 1, x);
        } else
            fmt_int(b[i], x);
        v[i] = b[i];
    }
    cg_cards(110, L, v, -1);
    cg_hint2("K7 KIT", "PE\xC7" "A: A \xDALTIMA");
    fa_pc_text(120, 178, &AF_X, cg_kit_keys ? "o kit tamb\xE9m nas teclas" : "as teclas seguem no preset", FA_DIM, FA_POP);
}
static const char *const CG_FX_NAME[16] = {"REP 1/8", "REP 1/16", "REP 1/32", "STUTTER", "F. GRAVE", "F. AGUDO",
                                           "FLANGER", "PHASER", "REVERSE", "TAPE STOP", "FREEZE", "GATE", "OITAVA +",
                                           "OITAVA -", "ECO", "REVERB JOG."};
static const uint32_t CG_GRP_RGB[4] = {0xC2604Cu, 0xC47880u, 0x9888A8u, 0xE2D4BCu};   /* ritmo, filtro e cor, tempo e fita, altura e espaço */
static void cg_draw_fx(void)
{
    char b[12];
    uint32_t i, held = cg_fx_held;
    cg_frame_t("EFEITOS", cg_fx_lock ? "TRAVADO" : "SEGURANDO", 1);
    fmt_int(b, song.g[G_BPM]);
    str_cpy(b + str_len(b), " BPM", 5);
    fa_pl_text(18, 46, &AF_S, b, FA_MU, FA_POP);
    for (i = 0; i < 16u; i++) {                           /* the pads' map: top row two groups, the bottom two */
        uint32_t row = i / 4u, col = i % 4u;              /* shown as 4 groups of 4 (pads 1-4, 5-8, 9-12, 13-16) */
        int32_t x = 14 + (int32_t)col * 53, y = 62 + (int32_t)row * 32;
        uint32_t g = i / 4u, on = (held >> i) & 1u;
        uint16_t c = FA_RGB((CG_GRP_RGB[g] >> 16) & 255u, (CG_GRP_RGB[g] >> 8) & 255u, CG_GRP_RGB[g] & 255u);
        cv_rect(x, y, 50, 28, on ? c : fa_mix(FA_POP, c, 50u));
        fa_pc_text(x + 25, y + 9, &AF_X, CG_FX_NAME[i], on ? FA_RGB(0x14, 0x10, 0x0D) : FA_CR, on ? c : fa_mix(FA_POP, c, 50u));
    }
    cg_hint(cg_fx_lock ? "TOQUE NOTE REPEAT: DESTRAVA" : "SOLTE SEM PAD: TRAVA");
}
static void cg_draw_pads(void)
{
    static const char *const L[4] = {"PRESETS", "BATERIA", "SETLIST", "KIT NAS TECLAS"};
    static const uint32_t C[4] = {0xF0E8D8u, 0xC2604Cu, 0x9888A8u, 0xD4848Cu};
    uint32_t i;
    cg_frame_t("PADS", "toque um pad", 0);
    for (i = 0; i < 4u; i++) {
        int32_t y = 46 + (int32_t)i * 34;
        int sel = i < 3u ? cg_padmode == i : 0;
        uint16_t c = FA_RGB((C[i] >> 16) & 255u, (C[i] >> 8) & 255u, C[i] & 255u);
        cv_rect(16, y, 208, 30, sel ? FA_OR : FA_PAN);
        if (sel)
            cv_rect(19, y + 3, 202, 24, FA_PAN);
        cv_rect(26, y + 8, 14, 14, c);
        fa_pl_text(50, y + 9, &AF_M, L[i], FA_CR, FA_PAN);
        if (i == 3u)
            cv_text_r(214, y + 11 - fa_cap_y(&AF_S), &AF_S, cg_kit_keys ? "ON" : "OFF", cg_kit_keys ? FA_OR : FA_MU, FA_PAN);
        else {
            char b[8] = "pad ";
            b[4] = (char)('1' + i);
            b[5] = 0;
            cv_text_r(214, y + 11 - fa_cap_y(&AF_S), &AF_S, b, FA_MU, FA_PAN);
        }
    }
    cg_hint("PADS 1 A 4 \xB7 SOLTE PATCH");
}
static void cg_name_of(char *d, uint32_t k)
{
    fa_slot_num(d, k);
    d[3] = ' ';
    str_cpy(d + 4, ENGINES[ENGI_FMINI]->presets[k].name, 13);
}
static void cg_draw_save(void)
{
    static const char *const OPT[4] = {"SALVAR", "C\xD3PIA", "RECUPERAR", "NOME"};
    char b[24];
    uint32_t i, cur = fa_cur_slot(), fac = cur < FMINI_NFACTORY;
    cg_frame_t("SALVAR", 0, 0);
    cg_name_of(b, cur);
    if (cg_dirty)
        str_cpy(b + str_len(b), " \xB7", 3);
    fa_pl_text(12, 40, cg_fit(b, 216), b, FA_WH, FA_POP);
    for (i = 0; i < 4u; i++)
        cg_box(10 + (int32_t)(i % 2u) * 112, 70 + (int32_t)(i / 2u) * 50, 108, 44, OPT[i], cg_pick == i,
               (i == 0u && fac) || (i == 2u && !cg_draft.ok));
    if (cg_pick == 0u)
        fa_pc_text(120, 174, &AF_S, fac ? "f\xE1" "brica: s\xF3 c\xF3pia" : "grava por cima deste preset", FA_MU, FA_POP);
    else if (cg_pick == 1u) {
        char nm[13];
        cg_copy_name(nm, ENGINES[ENGI_FMINI]->presets[cur].name);
        str_cpy(b, "novo: ", 24);
        str_cpy(b + 6, nm, 13);
        fa_pc_text(120, 174, &AF_S, b, FA_MU, FA_POP);
    } else if (cg_pick == 2u) {
        if (cg_draft.ok) {
            str_cpy(b, "rascunho de ", 24);
            fa_slot_num(b + 12, cg_draft.base);
            fa_pc_text(120, 174, &AF_S, b, FA_MU, FA_POP);
        } else
            fa_pc_text(120, 174, &AF_S, "nenhum som mexido guardado", FA_MU, FA_POP);
    } else
        fa_pc_text(120, 174, &AF_S, "escolher a posi\xE7\xE3o e o nome", FA_MU, FA_POP);
    cg_hint2("< > ESCOLHE", "BT CONFIRMA");
}
static void cg_draw_full(void)
{
    char b[24];
    cg_frame_t("MEM\xD3RIA CHEIA", 0, 0);
    fa_pc_text(120, 46, &AF_M, "as 200 posi\xE7\xF5" "es est\xE3o ocupadas", FA_MU, FA_POP);
    fa_pc_text(120, 70, &AF_M, "gravar a c\xF3pia por cima de:", FA_MU, FA_POP);
    cg_name_of(b, cg_full_slot);
    fa_pc_text(120, 100, cg_fit(b, 220), b, FA_RED, FA_POP);
    fa_pc_text(120, 140, &AF_M, "esse preset ser\xE1 perdido", FA_RED, FA_POP);
    cg_hint2("< > ESCOLHE", "BT GRAVA");
}
static void cg_draw_set(void)
{
    cg_frame_t("CORING\xC3O", 0, 0);
    cg_line(46, "TEMA", cg_theme ? "PALCO" : "MUM", cg_row == 0u);
    cg_line(74, "KIT NAS TECLAS", cg_kit_keys ? "ON" : "OFF", cg_row == 1u);
    cg_line(102, "PEDAL", cg_pedal ? "M\xDASICA" : "SUSTAIN", cg_row == 2u);
    cg_line(130, "PALCO NO SETLIST", cg_sl_palco ? "ON" : "OFF", cg_row == 3u);
    cg_line(158, "CLOCK MIDI SAI", cg_clk_out ? "ON" : "OFF", cg_row == 4u);
    cg_hint2("< > LINHA", "K7 MUDA");
}
static void cg_draw_slist(void)
{
    char b[24];
    uint32_t i, n = cg_sl_count(), cur = cg_sl_cur;
    const cg_song_t *s = cur < CG_SL_SONGS ? cg_song(cur) : 0;
    cv_rect(0, 0, 240, 240, FA_BGF);
    str_cpy(b, "SETLIST ", 24);
    fmt_int(b + 8, (int32_t)cg_sl_n + 1);
    fa_pl_text(12, 8, &AF_S, b, FA_MU, FA_BGF);
    if (s && s->used) {
        uint32_t pos = 0;
        for (i = 0; i <= cur; i++)
            pos += cg_song(i)->used != 0u;
        fmt_int(b, (int32_t)pos);
        str_cpy(b + str_len(b), " / ", 4);
        fmt_int(b + str_len(b), (int32_t)n);
        cv_text_r(228, 8 - fa_cap_y(&AF_S), &AF_S, b, FA_MU, FA_BGF);
        fmt_int(b, (int32_t)cur + 1);
        if (cur < 9u) {
            b[1] = b[0];
            b[0] = '0';
            b[2] = 0;
        }
        fa_pl_text(12, 30, &AF_M, b, FA_OR, FA_BGF);
        {   const aafont_t *f = text_w(&AF_L, s->name) <= 216 ? &AF_L : &AF_N;
            fa_pl_text(12, 50, f, s->name, FA_WH, FA_BGF);
        }
        if (s->bpm) {
            fmt_int(b, s->bpm);
            fa_pl_text(12, 92, &AF_L, b, FA_OR, FA_BGF);
            fa_pl_text(16 + text_w(&AF_L, b), 104, &AF_S, "BPM", FA_MU, FA_BGF);
        }
        cg_name_of(b, s->slot);
        cv_text_r(228, 104 - fa_cap_y(&AF_S), &AF_S, b, FA_MU, FA_BGF);
        if (s->note[0])
            fa_pl_text(12, 128, &AF_S, s->note, FA_CR, FA_BGF);
    } else
        fa_pc_text(120, 60, &AF_M, n ? "escolha uma m\xFAsica" : "setlist vazio", FA_MU, FA_BGF);
    cv_rect(12, 146, 216, 1, FA_SEP);
    {   /* the next songs: up to three */
        uint32_t k = cur < CG_SL_SONGS ? cur : CG_SL_SONGS - 1u, shown = 0;
        for (i = 0; i < CG_SL_SONGS && shown < 3u; i++) {
            k = (k + 1u) % CG_SL_SONGS;
            if (!cg_song(k)->used || (cur < CG_SL_SONGS && k <= cur && i))
                continue;
            fmt_int(b, (int32_t)k + 1);
            fa_pl_text(12, 154 + (int32_t)shown * 16, &AF_S, b, FA_MU, FA_BGF);
            fa_pl_text(36, 154 + (int32_t)shown * 16, &AF_S, cg_song(k)->name, FA_CR, FA_BGF);
            if (cg_song(k)->bpm) {
                fmt_int(b, cg_song(k)->bpm);
                cv_text_r(228, 154 + (int32_t)shown * 16 - fa_cap_y(&AF_S), &AF_S, b, FA_MU, FA_BGF);
            }
            shown++;
        }
    }
    fa_pc_text(120, 210, &AF_X, cg_pedal ? "PEDAL OU > PR\xD3XIMA \xB7 < ANTERIOR" : "> PR\xD3XIMA \xB7 < ANTERIOR \xB7 BT SEGURADO EDITA",
               FA_MU, FA_BGF);
    fa_pc_text(120, 224, &AF_X, "K6 TROCA O SETLIST \xB7 PATCH MOSTRA O SOM", FA_DIM, FA_BGF);
}
static void cg_draw_sledit(void)
{
    char b[24];
    uint32_t i;
    int32_t x;
    cg_frame_t("M\xDASICA", 0, 0);
    fmt_int(b, (int32_t)cg_sl_edit + 1);
    cv_text_r(228, 13 - fa_cap_y(&AF_M), &AF_M, b, FA_MU, FA_POP);
    for (i = 0; i < 2u; i++) {                            /* the two texts, letter by letter, the cursor under its letter */
        const char *t = i ? cg_sl_tmp.note : cg_sl_tmp.name;
        int hot = cg_row == (i ? 3u : 0u);
        int32_t y = i ? 140 : 40;
        uint16_t bg = hot ? fa_mix(FA_POP, FA_OR, 60u) : FA_POP;
        if (hot)
            cv_rect(8, y - 4, 224, 40, bg);
        fa_pl_text(14, y, &AF_X, i ? "NOTA" : "NOME", hot ? FA_OR : FA_MU, bg);
        x = 14;
        {
            uint32_t j;
            for (j = 0; j < 16u; j++) {
                char c[2] = {t[j] ? t[j] : ' ', 0};
                int32_t w = c[0] == ' ' ? 9 : text_w(&AF_M, c);
                if (hot && j == cg_sl_pos)
                    cv_rect(x, y + 32, w, 2, FA_OR);
                fa_pl_text(x, y + 14, &AF_M, c, FA_WH, bg);
                x += w + 1;
            }
        }
    }
    cg_name_of(b, cg_sl_tmp.slot);
    cg_line(88, "SOM", b, cg_row == 1u);
    if (cg_sl_tmp.bpm)
        fmt_int(b, cg_sl_tmp.bpm);
    else
        str_cpy(b, "-", 2);
    cg_line(112, "ANDAMENTO", b, cg_row == 2u);
    cg_hint2("< > LINHA \xB7 K2 LETRA", "BT SALVA");
}
static void cg_draw_toast(void)
{
    int32_t w = text_w(&AF_M, cg_toast) + 24;
    cv_rect(120 - w / 2, 96, w, 28, FA_OR);
    cv_rect(120 - w / 2 + 2, 98, w - 4, 24, FA_POP);
    fa_pc_text(120, 103, &AF_M, cg_toast, FA_OR, FA_POP);
}
static int cg_toast_on(void) { return cg_toast_until && (int32_t)(fm1_ms - cg_toast_until) < 0; }
static void cg_draw(void)                                 /* fa_scene: our screen (cg_pop) */
{
    switch (cg_scr) {
    case CG_TEMPO: cg_draw_tempo(); break;
    case CG_CHORD: cg_draw_chord(); break;
    case CG_FXMAP: cg_draw_fx(); break;
    case CG_PADS: cg_draw_pads(); break;
    case CG_SAVE: cg_draw_save(); break;
    case CG_FULL: cg_draw_full(); break;
    case CG_SET: cg_draw_set(); break;
    case CG_SLEDIT: cg_draw_sledit(); break;
    default:
        if (cg_padmode == 1u && cg_drum_until && (int32_t)(fm1_ms - cg_drum_until) < 0)
            cg_draw_drum();
        else if (cg_in_setlist() && cg_sl_view)
            cg_draw_slist();
        break;
    }
}
static void cg_draw_over(void)                            /* over everything: the toast, the dot is fa_scene's */
{
    if (cg_toast_on())
        cg_draw_toast();
}
static uint32_t cg_sig(void)                              /* fa_signature: what our screens show */
{
    uint32_t h = 2166136261u, i;
    const uint8_t *b;
    if (!cg_on)
        return 0;
    h = (h ^ cg_scr ^ (uint32_t)cg_row << 4 ^ (uint32_t)cg_pick << 9 ^ (uint32_t)cg_dirty << 11 ^ (uint32_t)cg_theme << 12 ^
         (uint32_t)cg_padmode << 13 ^ (uint32_t)cg_kit_keys << 15 ^ (uint32_t)cg_pedal << 16 ^ (uint32_t)cg_toast_on() << 17 ^
         (uint32_t)cg_fx_lock << 18 ^ (uint32_t)cg_metro_on << 19 ^ (uint32_t)cg_pop() << 20 ^ (uint32_t)fa_pal_theme << 21) * 16777619u;
    h = (h ^ cg_click_snd ^ (uint32_t)cg_meter << 2 ^ (uint32_t)cg_sub << 4 ^ (uint32_t)cg_cin << 6 ^ (uint32_t)cg_acc << 8 ^
         (uint32_t)cg_click_vol << 9 ^ (uint32_t)cg_vis << 16 ^ (uint32_t)cg_clk_out << 17 ^ (uint32_t)cg_sl_palco << 18) * 16777619u;
    h = (h ^ cg_ch_on ^ (uint32_t)cg_ch_type << 1 ^ (uint32_t)cg_ch_pos << 5 ^ (uint32_t)(cg_ch_oct + 2) << 7 ^ (uint32_t)cg_ch_bass << 10 ^
         (uint32_t)cg_root << 11 ^ (uint32_t)cg_scale << 15 ^ (uint32_t)chord_last[0].gen << 20) * 16777619u;
    if (cg_scr == CG_FXMAP)
        h = (h ^ cg_fx_held) * 16777619u;
    if (cg_scr == CG_TEMPO)
        h = (h ^ cg_mt_seq ^ (uint32_t)((uint32_t)(fm1_ms - cg_beat_ms) < 400u) << 16) * 16777619u;
    if (cg_scr == CG_FULL)
        h = (h ^ cg_full_slot) * 16777619u;
    h = (h ^ cg_page ^ (uint32_t)cg_draft.ok << 4) * 16777619u;
    if (cg_padmode == 1u)
        h = (h ^ cg_drum_seq ^ (uint32_t)cg_kit << 16 ^ (uint32_t)(cg_drum_until != 0u) << 18) * 16777619u;
    if (cg_drum_last < 16u) {
        uint32_t ln = cg_lane_of_pad(cg_drum_last);
        h = (h ^ (uint8_t)cg_drum_ofs[ln][0] ^ (uint32_t)(uint8_t)cg_drum_ofs[ln][1] << 8 ^
             (uint32_t)(uint8_t)cg_drum_ofs[ln][2] << 16 ^ (uint32_t)trk[CG_DRUM_TRK].p[P_LN0 + ln] << 24) * 16777619u;
    }
    if (cg_in_setlist()) {
        h = (h ^ cg_sl_n ^ (uint32_t)cg_sl_cur << 4 ^ (uint32_t)cg_sl_view << 12) * 16777619u;
        if (cg_sl_loaded) {
            b = (const uint8_t *)cg_sl.s[cg_sl_n % CG_SL_N];
            for (i = 0; i < sizeof cg_sl.s[0]; i++)
                h = (h ^ b[i]) * 16777619u;
        }
    }
    if (cg_scr == CG_SLEDIT) {
        b = (const uint8_t *)&cg_sl_tmp;
        for (i = 0; i < sizeof cg_sl_tmp; i++)
            h = (h ^ b[i]) * 16777619u;
        h = (h ^ cg_sl_pos) * 16777619u;
    }
    return h;
}

/* ------------------------------------------------------------- lights --- */
static void cg_leds(uint8_t *nl)                          /* fa_leds: the buttons' lamps as they are now meant */
{
    uint32_t beat = (uint32_t)(fm1_ms - cg_beat_ms) < 90u;
    if (!cg_on)
        return;
    led_put(nl, panel.btn[B_HOME], cg_scr == CG_PADS || fa_gl == 7u);
    if (!fa_tp)
        led_put(nl, panel.btn[B_EDIT], (cg_metro_on || cg_cin_left) ? (int)beat : cg_scr == CG_TEMPO ?
            (int)((fm1_ms % (60000u / (uint32_t)song.g[G_BPM])) < (60000u / (uint32_t)song.g[G_BPM]) / 4u) : 0);
    led_put(nl, panel.btn[B_ENV], cg_ch_on);
    led_put(nl, panel.btn[B_SCL], cg_scr == CG_CHORD);
    led_put(nl, panel.btn[B_LFO], cg_fx_lock || cg_pad_isr == 2u);
    led_put(nl, panel.btn[B_SAVE], fa_sv || cg_scr == CG_SAVE || cg_dirty);
}
#if BOARD_SMK37
static void fa_pad(uint32_t p, uint32_t rgb, uint32_t lv);   /* (fmini_app.c, below) */
/* the pads in our modes: 1 = lit here (fa_smk_pads returns); cg_pads_vis after either */
static int cg_pads(void)
{
    uint32_t p;
    if (!cg_on)
        return 0;
    if (cg_scr == CG_PADS) {
        static const uint32_t C[4] = {0xF0E8D8u, 0xC2604Cu, 0x9888A8u, 0xD4848Cu};
        for (p = 0; p < SMK_NPAD; p++)
            fa_pad(p, p < 4u ? C[p] : 0u, p < 4u ? ((p < 3u && cg_padmode == p) || (p == 3u && cg_kit_keys) ? 256u : 48u) : 0u);
        return 1;
    }
    if (cg_pad_isr == 2u) {                               /* the effects: their groups' colours, held ones bright */
        for (p = 0; p < SMK_NPAD; p++)
            fa_pad(p, CG_GRP_RGB[p / 4u], ((cg_fx_held >> p) & 1u) ? 256u : 40u);
        return 1;
    }
    if (cg_padmode == 1u) {                               /* the kit: dim terracotta, the one struck cream */
        int fl = (int32_t)(fm1_ms - cg_drum_flash) < 0;
        for (p = 0; p < SMK_NPAD; p++)
            fa_pad(p, p == cg_drum_last && fl ? 0xF0E8D8u : 0xC2604Cu, p == cg_drum_last && fl ? 256u : 36u);
        return 1;
    }
    if (cg_padmode == 2u) {                               /* the setlist: lilac the songs, cream the one playing */
        for (p = 0; p < SMK_NPAD; p++) {
            const cg_song_t *s = cg_sl_loaded ? cg_song(p) : 0;
            if (!s || !s->used)
                fa_pad(p, 0, 0);
            else
                fa_pad(p, p == cg_sl_cur ? 0xF0E8D8u : 0x9888A8u, p == cg_sl_cur ? 256u : 40u);
        }
        return 1;
    }
    return 0;
}
static void cg_pads_vis(void)                             /* MODO VISUAL: pad 1 flashes on the beat */
{
    if (cg_on && (cg_metro_on || cg_cin_left) && cg_vis && (uint32_t)(fm1_ms - cg_beat_ms) < 100u)
        fa_pad(0, 0xF0E8D8u, cg_beat_kind == 2u ? 256u : 96u);
}
#endif
