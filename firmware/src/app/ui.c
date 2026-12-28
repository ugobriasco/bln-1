/* SPDX-License-Identifier: GPL-3.0-only */
/* DUB-1 UI: the panel and the screen. Part of the unity build (after gfx.c and project.c); the host
 * simulator includes it too.
 *
 *   keys           the scale: each key adds or removes its note from the pool (the root stays)
 *   PLAY           plays / rests                   EDIT  tapped: the CHORDS page (eight slots: KNOB 1 the slot, the
 *                  keys its root, KNOB 2 its kind, KNOB 3 its type, KNOB 4 Play: Hold, Loop or Walk); held: the next chord
 *   REC            tapped: DUB HOLD (the echo repeats what it holds, the chord holds); held: the EFFECTS grid, played
 *                  on the white keys while they're held
 *   OCT- / OCT+    on a layer's page (Chord, Pings, Bass, Drums, Noise, and their sound pages): its level -5 / +5
 *                  (held: on); both together, quickly: the layer muted or back (held 5 s: the update mode)
 *   SEL            the ARRANGEMENT page (PERFORM's that was): the keys mute (white 1-7: the chord, the synth, pings, bass,
 *                  kick, hats, noise; held, a part's channel strip), solo (black 1-5: the chord, pings, bass, kick,
 *                  hats; held, that part thrown into the echo) and, held, make the dub moves (white 9-12) and four
 *                  effects (white 13-16); white 8 the EQ;
 *                  black 8-11 the dub sirens (a tap a short one, held a slow one, its knobs on the knobs); the knobs Width, Wet, Duck; the
 *                  screen the parts' meters
 *   SELECT         the DJ filter, on every page (1.4.0)   ALGORITHM the voice, the walk
 *                  (Chords), the noise's character, else the screen   PRESETS the piece, blended in;
 *                  on the Set page or with GLO held a cut 3 s after the last click (HOME held: at once)
 *   FX ENV LFO GLO / HOME SAVE ARP SEQ   the pages: DUB, CHORD, BASS, SETUP / FORM, NOISE, PINGS, DRUMS (1.4.0's
 *                  names: Space was Dub, Dub Form)
 *   KNOB 1-4       the page's four values
 *   GLO held       saves (it also saves by itself a few seconds after a change, while resting);
 *                  held on 1.5 s: the piece back to its recipe */
#include "../dsp/fastmath.h"
#include "names.h"                              /* (1.5.0: NAME_PX_BATT, the header's room) */

/* (1.5.0, the user's, 2026-11-22) the cues (step 7, cues.c) kept but off: none played, none shown, no Cues knob on the
 * Set page (KNOB 3 empty, Load still KNOB 4); a set's or WORK's CUES still read, kept and saved as ever. 1: as they
 * were (the tests' builds: host/build_host.sh's amb_host_cues; later, cues recorded live) */
#ifndef BLN1_CUES
#define BLN1_CUES 0
#endif

/* the pages, one a layer (a button each, NPAGES; the Noise page, V_NSND, SAVE's); SELECT steps through them in the
 * panel's order, PAGE_ORDER below (the view numbers stay as they were: the tests use them) */
/* (past NPAGES, on no button of their own: V_MIX (1.4.0: gone, its number kept: the tests use them); the layers' sound
 * pages, the layer's button pressed again) */
enum { V_DUB, V_CHORD, V_TEXTURE, V_BASS, V_DRUMS, V_SPACE, V_SETUP, NPAGES, V_MIX = NPAGES, V_CSND, V_PSND, V_BSND,
       V_DSND, V_CFM, V_PFM, V_BFM, V_CHORDS, V_PAT, V_PERF, V_KEY, V_NSND, V_ESND, V_NSND2, V_CLFO, V_NLFO, V_HATS, V_NVOX,
       V_STRIP, V_SONG, V_SMODE, V_WALK, V_SIREN, V_CFILT, V_STEP, V_CGLIDE, V_NGLIDE, V_DESC, V_SYNTH, V_SYNTH2, V_SYNTH3, NVIEWS };
static int syn_page(int v);                      /* (BLN-1: the Play pages) */
/* (V_PERF: PERFORM's knobs, the Arrangement page; V_STRIP a part's white key held (V_MIX, white 6 held, gone).
 * V_SONG (1.4.0, the user's: song structure): HOME again, the piece's song (its Intro, Main, Outro, Kind), HOME's
 * second; V_SMODE: the Set page (Song mode till 1.5.0: Mode, Endless, Song, Set; the pieces by name), GLO's first
 * (BLN-1, Ugo 2026-12-22; the Setup page GLO again: till then the other way round).
 * V_WALK (1.4.0, the user's): EDIT again, the Chords page's second: the circle of fifths, the walk's character and
 * Change. V_SIREN (format 34, the user's): a siren's key held in the Arrangement page, that siren's knobs (sir_page),
 * till it's let go. V_KEY: HOME again, the key and the tempo, the Form page's second. V_CLFO, V_NLFO (1.4.0): the chord's LFO, ENV a fourth time (after its FM page), and
 * the noise's, SAVE a third time; for now, till the big redesign). V_CFILT (format 36, the user's: "a page dedicated to
 * the filter"): the chord's filter, ENV a third time (Chord, Chord voice, Chord filter, Chord FM, Chord LFO): Cutoff,
 * Reso, Env and Env decay; the Chord voice page keeps Attack and Decay. V_STEP (format 38, the user's): a step's white
 * key held on the Pattern page, that step's own knobs (its Accent, Pitch, Chance, Sound), as a strip's; let go, the
 * Pattern page's. V_CGLIDE, V_NGLIDE (1.6.0, format 41, the user's: Quadrant Dub I's dissolve): the glide pages, the
 * chord's (ENV after its LFO page) and the noise's (SAVE after its LFO page): a knob of the piece's moved one way across
 * the song's main (Target, Amount, Direction, Span). Their numbers the last: the others kept */
/* (1.4.0, the user's: the names; the identifiers kept: V_DUB the Form page, HOME's; V_SPACE the Dub page, FX's, the echo
 * and the plate; V_PERF the Arrangement page, SEL's, PERFORM's that was. The layers' pages: each its part, then its
 * voice, then FM: V_DSND the Kick page, V_HATS the hats' (SEQ a third time), V_NVOX the Noise voice (SAVE again)) */
static const char *const VIEW_NAME[NVIEWS] = {"Form", "Chord", "Pings", "Bass", "Drums", "Dub", "Setup", "Mix",
                                              "Chord voice", "Pings voice", "Bass voice", "Kick",
                                              "Chord FM", "Pings FM", "Bass FM", "Chords", "Pattern", "Arrangement", "Key", "Noise",
                                              "Echo", "Noise space", "Chord LFO", "Noise LFO", "Hats", "Noise voice",
                                              "Strip", "Song", "Set", "Walk", "Siren", "Chord filter", "Step",
                                              "Chord glide", "Noise glide", "Drop", "Play", "Play 2", "Play 3"};
#define B_NONE 0xFFu
static const uint8_t VIEW_BTN[NVIEWS] = {B_HOME, B_ENV, B_ARP, B_LFO, B_SEQ, B_FX, B_GLO, B_NONE, B_NONE, B_NONE, B_NONE,
                                         B_NONE, B_NONE, B_NONE, B_NONE, B_NONE, B_NONE, B_NONE, B_NONE, B_SAVE, B_NONE, B_NONE,
                                         B_NONE, B_NONE, B_NONE, B_NONE, B_NONE, B_NONE, B_NONE, B_NONE, B_NONE,
                                         B_NONE, B_NONE, B_NONE, B_NONE, B_NONE, B_NONE, B_NONE, B_NONE};
/* HOME's screen views (the stored numbers; 3 and 4 gone, 1.4.0): ui_screen_ok */
enum { SCR_RIPPLES = 0, SCR_SCOPE = 1, SCR_SPEC = 2, SCR_TAPE = 5 };
static int sound_of(int v) { return v == V_CHORD ? V_CSND : v == V_TEXTURE ? V_PSND : v == V_BASS ? V_BSND : v == V_DRUMS ? V_DSND : -1; }
static int fm_of(int v) { return v == V_CHORD ? V_CFM : v == V_TEXTURE ? V_PFM : v == V_BASS ? V_BFM : -1; }
static int parent_of(int v)
{
    return v == V_CSND || v == V_CFILT || v == V_CFM || v == V_CLFO || v == V_CGLIDE ? V_CHORD : v == V_PSND || v == V_PFM ? V_TEXTURE : v == V_BSND || v == V_BFM ? V_BASS
         : v == V_DSND || v == V_HATS || v == V_PAT || v == V_STEP ? V_DRUMS : -1;
}
static int noise_page(int v) { return v == V_NSND || v == V_NVOX || v == V_NSND2 || v == V_NLFO || v == V_NGLIDE; }   /* (SAVE's) */
/* (1.4.0, the user's) the Arrangement page's channel strips: a part's white key held, V_STRIP, the knobs that part's
 * Level, Echo send, Plate send and Filter (a Low cut before format 28); the part (0..5: the chord, the pings, the bass, the kick, the hats (with
 * the rim and the clap), the noise: white 1, 3-7, the meters' rows; the user's: the kick and the hats apart, the noise its
 * own key) */
static uint8_t strip_part;                       /* (BLN-1, Ugo's: 6, SP_SYN, white 2 held: the Play synth's knobs; 7, SP_EQ, white 8
                                                  * held: the master EQ, the MST row's; numbered as EN_MT_*) */
static uint8_t sir_page;                         /* (format 34) the siren its page shows (EN_SIR_*) */
#define NSTRIP 8
#define SP_SYN 6                                 /* (BLN-1, Ugo 2026-12-22) the Play synth: white 2 held, Level, Cutoff, Drive,
                                                  * Crush (ui.syn) */
#define SP_EQ 7                                  /* (BLN-1, Ugo's) the master EQ: white 8 held, Low, Mid, High (ui.eq) */
static const char *const STRIP_NAME[NSTRIP] = {"Chord", "Pings", "Bass", "Kick", "Hats", "Noise", "Synth", "EQ"};
static int layer_of(int v) { v = parent_of(v) >= 0 ? parent_of(v) : v; return v == V_CHORD ? 0 : v == V_TEXTURE ? 1 : v == V_BASS ? 2 : 3; }
static int fm_off(int v) { return v >= V_CFM && v <= V_BFM && !en_voice_fm(v - V_CFM); }   /* an FM page, not FM */
static int fm_knob_off(int v, int i)             /* a knob there doing nothing: the voice not FM, or operators 3 and 4's
                                                  * Ratio (the pings' Upper) on a two-operator algorithm (1.4.0: the LFO
                                                  * its own page) */
{
    if (v == V_CGLIDE || v == V_NGLIDE)          /* (format 41, the user's: a glide crosses the song's main: in Endless,
                                                  * none; the knobs greyed, their values kept, a turn says so. The
                                                  * user's, 2026-11-25: a Wander needs no song, live in Endless too; the
                                                  * Direction always, to choose it) */
        return !proj.par[P_SMODE] && i != 2 && proj.par[v == V_NGLIDE ? P_NGDIR : P_CGDIR] != EN_GD_WANDER;
    if (v == V_SMODE)                            /* (the user's: Load, stopped alone; BLN-1: Transition always, each song
                                                  * its own Mode) */
        return (i == 3 || (i == 2 && !BLN1_CUES)) && en_playing;   /* (Store,
                                                  * 2026-11-23: stopped alone, as Load) */
    if (v < V_CFM || v > V_BFM || ((v == V_CFM || v == V_BFM) && i == 3))
        return 0;                                /* (1.4.0, the user's: the chord's Colour, the bass's Bite: every voice's) */
    if (!en_voice_fm(v - V_CFM))
        return 1;
    return i == (v == V_PFM ? 3 : 1) && en_fm_alg(v - V_CFM) == 8;
}
static int lfo_page(int v) { return v == V_CLFO || v == V_NLFO; }   /* (1.4.0) the LFO pages */
static int glide_page(int v) { return v == V_CGLIDE || v == V_NGLIDE; }   /* (format 41) the glide pages */
static int glide_wander(int v)                   /* (the user's, 2026-11-25) a glide page on Wander: KNOB 4 its Period */
{
    return glide_page(v) && proj.par[v == V_NGLIDE ? P_NGDIR : P_CGDIR] == EN_GD_WANDER;
}
static int lfo_knob(void)                        /* (1.4.0, the user's) the knob the chord's LFO moves: its Destination's */
{
    return proj.par[P_CLDEST] == EN_CLD_RESO ? P_CRES : proj.par[P_CLDEST] == EN_CLD_COLOUR ? P_CCOL : P_CCUT;
}
static int nlfo_knob(void)                       /* (1.4.0, the user's) the noise's: Tone's or Air's; the Filter has no
                                                  * knob (the Noise LFO page's trace shows it) */
{
    return proj.par[P_NLDEST] == EN_NLD_TONE ? P_NCOL : proj.par[P_NLDEST] == EN_NLD_AIR ? P_NROOM : -1;
}
static int lfo_on_knob(int k, float *now, float *reach)   /* an LFO moving knob k: where it is and how far it goes,
                                                  * as shares of the knob's sweep (the chord's in octaves of its
                                                  * Cutoff, 5.5 the sweep; the noise's a quarter a unit) */
{
    if (k == lfo_knob() && en_lfo_reach > 0.001f) {
        *now = en_lfo_now * (1.0f / 5.5f), *reach = en_lfo_reach * (1.0f / 5.5f);
        return 1;
    }
    if (k == nlfo_knob() && en_nlfo_reach > 0.001f) {
        *now = 0.25f * en_nlfo_now, *reach = 0.25f * en_nlfo_reach;
        return 1;
    }
    return 0;
}
/* (format 41, the user's, 2026-11-26: the target's ring shows its glide, as an LFO's) a glide moving knob k: the band
 * it moves in (*a .. *b, the knob's steps) and where it is now as heard (*now: the piece's value plus the glide's
 * offset, en_glide_o, within the knob's ends). A Wander: the piece's value either way by its reach (Amount, no further
 * than the knob's nearer end, as gl_step), anywhere; Rise and Fall: from the piece's value to the end value (Amount a
 * share of the room left that way), in Song and Set alone (Endless: they don't move). Amount 0: none */
static int glide_on_knob(int k, float *a, float *b, float *now)
{
    int g;
    for (g = 0; g < 2; g++) {
        const int p = en_glide_par(g, proj.par[g ? P_NGTGT : P_CGTGT]), amt = proj.par[g ? P_NGAMT : P_CGAMT],
                  d = proj.par[g ? P_NGDIR : P_CGDIR];
        float v, lo, hi, e;
        if (p != k || amt <= 0)
            continue;
        v = (float)proj.par[p], lo = (float)en_param_info(p)->lo, hi = (float)en_param_info(p)->hi;
        if (d == EN_GD_WANDER) {
            e = fm_minf((float)amt, fm_minf(v - lo, hi - v));
            if (e < 0.5f)
                continue;
            *a = v - e, *b = v + e;
        } else {
            e = d ? 0.01f * (float)amt * (hi - v) : -0.01f * (float)amt * (v - lo);
            if (!proj.par[P_SMODE] || fm_fabsf(e) < 0.5f)
                continue;
            *a = fm_minf(v, v + e), *b = fm_maxf(v, v + e);
        }
        *now = fm_clampf(v + en_glide_o[g], lo, hi);
        return 1;
    }
    return 0;
}
/* (1.4.0, the user's: the dub mixer) a part's knob as the mixer has it now: its level or a send moved by the ride
 * (en_mx_db, en_mx_snd: dB), in the knob's own units, as its law has it (the chord's, the pings' and the bass's level
 * squared; the kick's and the hats' 0.24 dB a step; the noise's level and the sends straight) */
static float ride_knob(int part, int what, float v)
{
    const float db = what ? en_mx_snd[part][what - 1] : en_mx_db[part];
    if (!what && (part == 3 || part == 4))
        return v + db * (1.0f / 0.2408f);
    return v * fm_exp2f(db * ((!what && part <= 2) ? 1.0f / 12.041f : 1.0f / 6.0206f));
}
static int page_of(int v)                        /* a sound page: its layer's; the Echo page: Space's */
{
    return v == V_KEY || v == V_SONG || v == V_DESC ? V_DUB : v == V_SMODE ? V_SETUP : v == V_ESND ? V_SPACE : noise_page(v) ? V_NSND
         : parent_of(v) >= 0 ? parent_of(v) : v;
}
/* SELECT's round and the dots, as the buttons sit on the panel: FX ENV LFO GLO, then HOME SAVE ARP SEQ */
#define NROUND 8
static const uint8_t PAGE_ORDER[NROUND] = {V_SPACE, V_CHORD, V_BASS, V_SETUP, V_DUB, V_NSND, V_TEXTURE, V_DRUMS};
static int round_pos(int v)                      /* a page's place in the round (-1: none) */
{
    int i;
    for (i = 0; i < NROUND; i++)
        if (PAGE_ORDER[i] == v)
            return i;
    return -1;
}
/* the layer a page is (OCT- / OCT+: its level and its mute): the Chord, Pings, Bass, Drums and Noise pages and
 * their sound, FM and Pattern pages; -1 elsewhere (the Chords page too) */
#define NLAYER 5
#define NOCT 7                                   /* (OCT's: the five layers, then the Kick and the Hats strips') */
static int oct_layer(int v)
{
    static const int8_t SL[NSTRIP] = {0, 1, 2, 5, 6, 4, -1, -1};   /* (the synth, the EQ: no layer's level, OCT the tempo) */
    v = parent_of(v) >= 0 ? parent_of(v) : v;
    if (v == V_STRIP)                            /* (a strip: its part's, OCT- / OCT+ its level too: the kick's and the
                                                  * hats' their own, 5 and 6) */
        return SL[strip_part];
    return v == V_CHORD ? 0 : v == V_TEXTURE ? 1 : v == V_BASS ? 2 : v == V_DRUMS ? 3 : noise_page(v) ? 4 : -1;
}
/* the four knobs of each page: a parameter, or one of these; and what the knob is called there */
enum { K_LEDS = 300, K_CPU, K_NONE, K_SLOT, K_CQ, K_CX,    /* (the Chords page: the slot, and its kind and type) */
       K_LANE, K_LCH,                                        /* (the Pattern page: the lane, and its chance) */
       K_FILTER, K_DUB, K_ENERGY, K_SPACE, K_DRIVE,          /* the master actions (EN_MAC_*), in that order */
       K_MODE,                                               /* (the Key page: the mode, as ALGORITHM sets it) */
       K_KSHAPE,                                             /* (1.4.0, the Drums page: the kick's shape: Four, Ghost, Half,
                                                              * One, P_KDENS's) */
       K_PLAY,                                               /* (the Chords page: Hold, Loop or Walk, P_PMODE bits 3 and 2) */
       K_WALK,                                               /* (1.4.0, the Walk page: the walk's character, P_PMODE's
                                                              * bits 0-1: Home, Wander, Free) */
       K_LOAD,                                               /* (the user's, 2026-11-22: the Set page's KNOB 4, a stored
                                                              * set loaded from the FM-1 itself (Setup's Save was here:
                                                              * GLO held saves, the header's disk shows what isn't) */
       K_VALUES,                                             /* (1.4.0, the user's: the knobs' numbers, Peek or Always:
                                                              * proj.values, global) */
       K_SPITCH, K_SRATE, K_SDEPTH, K_SECHO,                /* (format 34, the user's) the siren page's: the siren held's
                                                              * (sir_page) Pitch, Rate, Depth, Echo (EN_SK_*'s order;
                                                              * proj.sir, global) */
       K_TRANS,                                              /* (1.4.0, the user's: a Set's Transition, LP, Segue, Mix:
                                                              * proj.trans, global; Set mode alone) */
       K_CUES,                                               /* (1.5.0, step 7) a set's cues played, or not:
                                                              * !proj.cues_off, the player's, global */
       K_STORE,                                              /* (the user's, 2026-11-23: the Set page's KNOB 3, the
                                                              * cues' off) the pieces now stored as a set, from the
                                                              * FM-1 itself: the set it goes into (store_turn) */
       K_DACC, K_DPIT, K_DCHN, K_DSND,
       K_DSPEAK, K_DSREL, K_DSBRI, K_DSSET, K_DSLOCK,
       K_EQLO, K_EQMID, K_EQHI,
       K_PAGES,
       K_SYVOICE, K_SYCUT, K_SYRES, K_SYDRIVE, K_SYCRUSH, K_SYLEVEL, K_SYSYNC, K_SYLOOP,
       K_SYFILT, K_SYENV, K_SYATT, K_SYDEC, K_SYSUS, K_SYREL };   /* (BLN-1, Ugo 2026-12-21) the Play page's synth (EN_SY_*'s
                                                  * order): ui.syn, never saved, as the master EQ */                                            /* (BLN-1, Ugo's UX plan, phase 1: Setup's KNOB 3, the
                                                              * pages the buttons step through: Basic or All, proj.values'
                                                              * bit 1) */      /* (BLN-1, format 44, Ugo's) the Drop page (V_DESC): the
                                                              * descent's stages, in phrases (P_DESC's, en_ds_len);
                                                              * Lock in on ALGORITHM */                     /* (format 38, the user's) a step's own, its key held on the
                                                              * Pattern page (V_STEP): its accent (P_DACC0's bit), its
                                                              * pitch, its chance and its sound (en_dstep's) */
static const char *const LANE_NAME[EN_NDRUM] = {"Kick", "Shaker", "Open", "Rim", "Clap"};
_Static_assert(P_NPARAMS <= K_LEDS, "the knobs' own codes must come after the parameters");   /* (format 38: 226
                                                  * parameters, past 200: the codes from 300) */
static const uint16_t VIEW_KNOB[NVIEWS][4] = {
    {K_ENERGY, P_VARY, P_MOTION, P_MOVE},      /* (1.4.0, the user's: Energy here alone (the Arrangement page's
                                                  * until its Width); the Filter on SELECT only; the old Drift the Chord
                                                  * page's Change; format 30, the fourth Drift, how much the sound moves) */
    {P_STABS, P_CTHROW, P_DRIFT, P_CVARY},       /* (1.4.0, the user's: the chord's part: Change, how long a chord lasts
                                                  * (Drift, from the Form page), Vary; Wet to the channel strip, to come) */
    {P_DENSITY, P_PVARY, P_POCT, P_PTON},        /* (BLN-1, UX plan: the empty two the voice's Octave and Tone,
                                                  * the first press what's reached for) */
           /* (1.4.0, the user's: the layers' parts, the empty places kept: the
                                                  * pings' Wet to the channel strip, their Octave to their voice; Cloud
                                                  * to the Echo page, the plate's) */
    {P_GROOVE, P_BVARY, P_BNOTES, P_FIFTH},      /* (the user's: Groove, its Vary where the LFO was, Density, Fifth) */
    {K_KSHAPE, P_HITS, P_DVARY, P_KPICK},        /* (Duck: the Arrangement page's; the kick a switch, 1.4.0; the hats'
                                                  * level and tone on the Hats page; BLN-1, format 46: Pickup) */
    {P_ECHO, P_ETIME, P_FEEDBACK, P_REVERB},
    {P_TUNE, P_MIDI, K_PAGES, K_VALUES},         /* (BLN-1, UX plan: KNOB 3 Pages; Lights on ALGORITHM here) */
             /* (the user's, 2026-11-22: Values here from the Set page; Save
                                                  * gone: GLO held saves all eight) */
    {P_CHORD, P_PINGS, P_BASS, P_DRUMS},
    {P_CATT, P_DECAY, P_CCOL, K_NONE},           /* (1.4.0, the user's: the chord's voice; Colour on the FM page.
                                                  * Format 36, the user's: the filter its own page, V_CFILT, its Cutoff,
                                                  * Reso, Env and Env decay; here the stab's strike and length, and
                                                  * Colour (the FM page's too); KNOB 4 free, the Wet the Arrangement's) */
    {P_POCT, P_PTON, P_PLEN, P_PBEND},           /* (1.4.0, the user's: the voices, each its register first) */
    {P_BASSOCT, P_BSHAPE, P_BLEN, P_BSLIDE},     /* (Bite to the FM page, every voice's) */
    {P_KTUNE, P_KLEN, P_KPUNCH, P_RUMBLE},       /* (the Kick page: the rumble back, the user's second try) */
    {P_CALG, P_CFRAT, P_CFB, P_CCOL},            /* (1.4.0: the chord's LFO its own page; the pings' and the bass's gone;
                                                  * the user's: Colour here, on every voice, the only one on a voice not FM) */
    {P_PALG, P_PRAT, P_PFB, P_PFRAT},            /* (the pings: Ratio the modulator's, Upper operators 3 and 4's) */
    {P_BALG, P_BFRAT, P_BFB, P_BBITE},           /* (Bite on every voice, the only one on a voice not FM) */
    {K_SLOT, K_CQ, K_CX, K_PLAY},
    {K_LANE, P_DACCENT, K_LCH, P_DMODE},
    {P_EWIDTH, P_SHAPE, K_DUB, P_DUCK},          /* (BLN-1, format 46: KNOB 2 Shape, the kick's filter and the rumble
                                                  * riding the song. Wet: an offset for playing; Duck the piece's own. 1.4.0, the
                                                  * user's: the Filter on SELECT only; KNOB 2 the dub mixer, how much
                                                  * the desk rode itself, gone (format 30: its rides Form's Drift's;
                                                  * format 31, its moves Motion's): free;
                                                  * KNOB 1 the desk's Width, the whole mix's stereo field (from the
                                                  * Echo page), Energy on the Form page alone) */
    {P_TEMPO, P_ROOT, K_MODE, P_SWING},
    {P_NGRAIN, P_NVARY, P_NROOM, P_NCOL},        /* (BLN-1, UX plan: the voice's Air and Tone too) */
            /* (the noise's part, its groove; the level on OCT- / OCT+, as the
                                                  * layers'; its Drift the recipes') */
    {P_EBLUR, P_ETONE, P_SIZE, P_CLOUD},         /* (1.4.0, the user's: the space together; Width to the Form page) */
    {P_NWIDTH, P_NPLATE, P_NECHO, K_NONE},       /* (the Noise page's third: SAVE again; its Change the recipes') */
    {P_CLTRIM, P_CLWAVE, P_CLRATE, P_CLDEST},   /* (1.4.0) the LFO pages: (format 30, the variety plan's step 2) its
                                                  * Drift on Form's Drift; (layout B, the user's) its Wave, the wave's
                                                  * share against the wander; its rate; where it goes (ALGORITHM's too) */
    {P_NLTRIM, P_NLWAVE, P_NLRATE, P_NLDEST},
    {P_HATSLVL, P_HTONE, P_HLEN, P_ROLL},        /* (1.4.0) the Hats page: SEQ a third time, the Pattern after it;
                                                  * (BLN-1, format 46) Roll, the low tom under the kick */
    {P_NROOM, P_NCOL, P_NTUNE, P_NWIDTH},        /* (1.4.0) the Noise voice: SAVE again; its Width from the Noise space
                                                  * page (gone: its sends the noise's channel strip) */
    {P_CHORD, P_CECHO, P_CPLATE, P_CLOW},        /* (1.4.0) a strip: the chord's here; vknob() the part's (STRIP_PAR) */
    {P_SINTRO, P_SMAIN, P_SOUTRO, P_SKIND},      /* (1.4.0, the user's) the Song page: the song's lengths in its order,
                                                  * in bars (a phrase a click), and which parts come first */
    {P_SMODE, K_TRANS, BLN1_CUES ? K_CUES : K_STORE, K_LOAD},   /* (the Set page: GLO; the player's, global; the
                                                  * user's: KNOB 2 a Set's Transition, Set mode alone; (1.5.0, step 7)
                                                  * KNOB 3 Cues, BLN1_CUES only: else (2026-11-23) Store;
                                                  * (2026-11-22) KNOB 4 Load, a stored set, Values to Setup) */
    {K_WALK, P_DRIFT, K_NONE, K_NONE},           /* (1.4.0, the user's) the Walk page: EDIT again; the walk's character
                                                  * (also on ALGORITHM, as ever) and Change, the Chord page's too */
    {K_SPITCH, K_SRATE, K_SDEPTH, K_SECHO},      /* (format 34, the user's) a siren's page: its key held */
    {P_CCUT, P_CRES, P_CENV, P_CEDEC},           /* (format 36, the user's) the Chord filter page: the Cutoff around the
                                                  * piece's own, Reso; Env, how far each stab opens it (the voice's own
                                                  * at 0, none at the left, twice at the right), Env decay, how quickly
                                                  * it closes (REPORT-stabenv) */
    {K_DACC, K_DPIT, K_DCHN, K_DSND},            /* (format 38, the user's) a step's own: its key held on the Pattern page */
    {P_CGTGT, P_CGAMT, P_CGDIR, P_CGSPAN},       /* (format 41, the user's) the glide pages: what it moves (ALGORITHM's
                                                  * too), how far (the knob's steps), which way, over which part of
                                                  * the song */
    {P_NGTGT, P_NGAMT, P_NGDIR, P_NGSPAN},
    {K_DSPEAK, K_DSREL, K_DSBRI, K_DSSET},       /* (BLN-1, format 44, Ugo's) the Drop page: HOME a fourth time; the
                                                  * descent's first four stages, Lock in on ALGORITHM */
    {K_SYVOICE, K_SYCUT, K_SYDRIVE, K_SYCRUSH},  /* (BLN-1, Ugo 2026-12-21) the Play page: SEL again on the Arrangement
                                                  * page; Reso on ALGORITHM, Level on PRESETS (Ugo's), both on Play 2 too */
    {K_SYFILT, K_SYENV, K_SYSYNC, K_SYLOOP},     /* (BLN-1, Ugo 2026-12-21) Play 2: SEL once more; REC the loop (Ugo's
                                                  * 2026-12-27: the filter's kind and its Env here, Reso and Level on
                                                  * ALGORITHM and PRESETS) */
    {K_SYATT, K_SYDEC, K_SYSUS, K_SYREL},        /* (BLN-1, Ugo 2026-12-27) Play 3: SEL once more; the envelope */
};
static const uint16_t STRIP_PAR[NSTRIP][4] = {
    {P_CHORD, P_CECHO, P_CPLATE, P_CLOW}, {P_PINGS, P_PECHO, P_PPLATE, P_PLOW}, {P_BASS, P_BECHO, P_BPLATE, P_BLOW},
    {P_KLVL, P_KECHO, P_KPLATE, P_KLOW}, {P_HATSLVL, P_DECHO, P_DPLATE, P_DLOW}, {P_CRACKLE, P_NECHO, P_NPLATE, P_NLOW},
    {K_SYLEVEL, K_SYCUT, K_SYDRIVE, K_SYCRUSH},  /* (BLN-1, Ugo 2026-12-22: the Play synth, white 2's) */
    {K_EQLO, K_EQMID, K_EQHI, K_NONE}};          /* (BLN-1, Ugo's: the master EQ, white 8's; KNOB 4 none) */
/* (the Kick strip's level its own, x1 at 50; the Hats strip's the Hats page's Level, the shaker's and the open hat's
 * (the rim and the clap in its sends and its Filter, their level the kit's: P_DRUMS, the Drums pages' OCT, over both)) */
static int vknob(int v, int i)                   /* a page's knob i: VIEW_KNOB's, a strip's its part's */
{
    return v == V_STRIP ? STRIP_PAR[strip_part][i] : VIEW_KNOB[v][i];
}
/* each button's pages, in the order a press steps through them (1.4.0: HOME's Song page, GLO's Set page, EDIT's Walk;
 * format 36: ENV's Chord filter; format 41: the glide pages; BLN-1: HOME's Drop page) */
static const uint8_t PG_SEQ[9][6] = {{V_DUB, V_SONG, V_KEY, V_DESC}, {V_CHORD, V_CSND, V_CFILT, V_CFM, V_CLFO, V_CGLIDE},
                                     {V_TEXTURE, V_PSND, V_PFM},
                                     {V_BASS, V_BSND, V_BFM}, {V_DRUMS, V_DSND, V_HATS, V_PAT}, {V_SPACE, V_ESND},
                                     {V_NSND, V_NVOX, V_NLFO, V_NGLIDE}, {V_SMODE, V_SETUP}, {V_CHORDS, V_WALK}};
static const uint8_t PG_LEN[9] = {4, 6, 3, 3, 4, 2, 4, 2, 2};
static const uint8_t PG_BTN[9] = {B_HOME, B_ENV, B_ARP, B_LFO, B_SEQ, B_FX, B_SAVE, B_GLO, B_EDIT};
/* (BLN-1, Ugo's UX plan, phase 1) Pages, Setup's KNOB 3: Basic (0, the default: older saves' too) steps only through the
 * main pages; the expert ones (the FM pages, the LFOs, the glides, the Drop's descent, the Walk) only with All. They
 * stay in the presets and the sound, and a nudge never opens one in Basic */
static int pages_all(void) { return proj.values >> 1 & 1u; }
static int page_hidden(int v)
{
    return !pages_all() && (v == V_DESC || v == V_CFM || v == V_PFM || v == V_BFM || v == V_CLFO || v == V_CGLIDE ||
                            v == V_NLFO || v == V_NGLIDE || v == V_WALK);
}
static int page_next(int v, int b)               /* button b pressed on page v, one of its: the next it shows (-1: v not
                                                  * b's) */
{
    int s, i, j;
    for (s = 0; s < 9; s++)
        if (PG_BTN[s] == b)
            for (i = 0; i < PG_LEN[s]; i++)
                if (PG_SEQ[s][i] == v) {
                    for (j = 1; j < PG_LEN[s]; j++)
                        if (!page_hidden(PG_SEQ[s][(i + j) % PG_LEN[s]]))
                            return PG_SEQ[s][(i + j) % PG_LEN[s]];
                    return PG_SEQ[s][0];
                }
    return -1;
}
static void page_pos(int v, int *n, int *m)     /* (1.4.0, the user's) a page's place among its button's: n of m (m 1: alone;
                                                  * BLN-1: the pages shown, Basic's or All's) */
{
    int s, i, k, c;
    if (v == V_STEP)                             /* (format 38: a step's knobs, on the Pattern page's place) */
        v = V_PAT;
    for (s = 0; s < 9; s++)
        for (i = 0; i < PG_LEN[s]; i++)
            if (PG_SEQ[s][i] == v) {
                for (k = c = 0; k < PG_LEN[s]; k++)
                    if (!page_hidden(PG_SEQ[s][k]) || PG_SEQ[s][k] == v) {
                        c++;
                        if (k == i)
                            *n = c;
                    }
                *m = c;
                return;
            }
    *n = *m = 1;
}
static const char *step_name(void);
static const char *view_name(int v)              /* a page's name (a strip's: its part's, "Chord strip"; a siren's, "Wail
                                                  * siren") */
{
    static const char *const SN[NSTRIP] = {"Chord strip", "Pings strip", "Bass strip", "Kick strip", "Hats strip",
                                           "Noise strip", "Synth strip", "Master EQ"};
    static const char *const RN[EN_NSIR] = {"Wail siren", "U1 sound key", "U2 sound key", "U3 sound key"};
    if (v == V_STEP)                             /* (format 38: "Kick step 5") */
        return step_name();
    return v == V_STRIP ? SN[strip_part] : v == V_SIREN ? RN[sir_page % EN_NSIR] : VIEW_NAME[v];
}
static const char *const KNOB_LABEL[NVIEWS][4] = {
    {"Energy", "Vary", "Motion", "Drift"},
    {"Density", "Throws", "Change", "Vary"},
    {"Density", "Vary", "Octave", "Tone"},
    {"Groove", "Vary", "Density", "Fifth"},
    {"Kick", "Hits", "Vary", "Pickup"},
    {"Echo", "Echo time", "Feedback", "Reverb"},
    {"Tune", "MIDI", "Pages", "Values"},
    {"Chord", "Pings", "Bass", "Drums"},
    {"Attack", "Decay", "Colour", ""},
    {"Octave", "Tone", "Length", "Bend"},
    {"Octave", "Shape", "Gate", "Glide"},        /* (1.4.0, the user's: the common words) */
    {"Tune", "Length", "Punch", "Rumble"},
    {"Algo", "Ratio", "Feedback", "Colour"},
    {"Algo", "Ratio", "Feedback", "Upper"},
    {"Algo", "Ratio", "Feedback", "Bite"},
    {"Slot", "Chord", "Type", "Play"},
    {"Lane", "Accent", "Chance", "Play"},
    {"Spread", "Shape", "Wet", "Duck"},   /* (BLN-1, UX plan: Width renamed, the Noise voice's is another) */
    {"Tempo", "Root", "Mode", "Swing"},
    {"Density", "Vary", "Air", "Tone"},
    {"Blur", "Tone", "Size", "Cloud"},
    {"Width", "Plate", "Echo", ""},
    {"Drift", "Wave", "Rate", "Target"},
    {"Drift", "Wave", "Rate", "Target"},
    {"Level", "Tone", "Length", "Roll"},
    {"Air", "Tone", "Decay", "Width"},
    {"Level", "Echo", "Plate", "Filter"},   /* (1.4.0, format 28, KellyOffski's: the Low cut a centred filter) */
    {"Intro", "Main", "Outro", "Kind"},
#if BLN1_CUES
    {"Mode", "Transition", "Cues", "Load"},
#else
    {"Mode", "Transition", "Store", "Load"},     /* (KNOB 3: the cues' off: Store) */
#endif
    {"Walk", "Change", "", ""},
    {"Pitch", "Rate", "Depth", "Echo"},
    {"Cutoff", "Reso", "Env", "Env decay"},
    {"Accent", "Pitch", "Chance", "Sound"},
    {"Target", "Amount", "Direction", "Span"},
    {"Target", "Amount", "Direction", "Span"},
    {"Peak", "Release", "Bridge", "Settle"},
    {"Voice", "Cutoff", "Drive", "Crush"},
    {"Filter", "Env", "Sync", "Loop"},
    {"Attack", "Decay", "Sustain", "Release"},
};
/* what each knob does, a line: under the big ring in the middle while it's being turned (each fits 228 px: the
 * host's expect helpfit) */
static const char *const KNOB_HELP[NVIEWS][4] = {
    {"Sparse and dry, to busy and bright", "How much the loop changes: held to restless",
     "How much the arrangement changes", "How much the sound moves: still to restless"},
    {"Stabs a bar, 1 to 6; then figures", "How often a stab is thrown to the echo", "How long a chord lasts",
     "The stabs' turns, more or less; left: Hold"},
    {"How many notes each loop holds", "The loops' changes, more or less; left: Hold",
     "The pings two octaves down to two up", "The ping, round to metallic"},
    {"The pattern, from sparse to busy", "Its figure's changes, more or less; left: Hold", "How many of the groove's notes play",
     "How often the fifth, not the root"},
    {"The kick's shape, Vary its wander", "How busy the hats are", "The kick's and hats' changes; left: Hold",
     "Ghost and double kicks at phrase ends"},
    {"How much goes into the echo", "The tape loop's length, in beats", "How long the repeats go on",
     "How much goes into the plate"},
    {"Fine tuning, in cents", "Sync: follow a clock. Out: send", "Basic: the main pages. All: every page",
     "The knobs' numbers: shown a moment, or always"},
    {"The chord's level", "The pings' level", "The bass's level", "The drums' level"},
    {"The strike: a snap, to a swell", "How long each stab rings", "The voice's own colour", ""},
    {"The pings two octaves down to two up", "The ping, round to metallic", "How long each ping rings",
     "The pitch falling at the strike"},
    {"The bass an octave down or up", "A pure sine, to a square", "How long each note holds (its gate)",
     "How long it slides to the next"},
    {"The kick's pitch, in semitones", "How long the kick booms", "The kick's click and start pitch",
     "A dark roar under the kick"},
    {"Which operators modulate which", "Operators 3 and 4's pitch", "Op 4 on itself: pure to gritty",
     "The voice's own colour"},
    {"Which operators modulate which", "The modulator: harmonic to clangy", "Op 4 on itself: pure to gritty",
     "Operators 3 and 4's pitch"},
    {"Which operators modulate which", "Operators 3 and 4's pitch", "Op 4 on itself: pure to gritty",
     "Drive: clean to growling"},
    {"The slot you're writing", "Its kind (Empty: a gap)", "Triad, 6, 7, Maj7, 9, 11, Add9",
     "Hold, loop the slots, or walk"},
    {"The lane you're writing", "How much quieter the other steps", "How likely the lane's steps play",
     "Auto, or your own: 1, 2 or 4 bars"},
    {"The echoes in the middle, to wide", "Kick filtered in and out, rumble riding", "The whole music dry, or drowned",
     "How far each beat pushes the rest down"},
    {"Beats a minute", "The key's root note", "The scale: Minor, Dorian, ...", "Off sixteenths late: the whole groove"},
    {"How many hits ring, in two bars", "Its groove's changes, more or less; left: Hold",
     "The hiss under it, softer or more", "The rings darker, or brighter"},
    {"Clean repeats, to a dissolving wash", "The repeats darker, or brighter", "How long the plate rings",
     "The reverb through the grain cloud"},
    {"The noise mono, to wide", "How much of it rings in the plate", "How much of it goes into the echo", ""},
    {"More or less than Drift; left: still", "Wander to wave: 0 wander, 100 wave", "How long the wave: 1 to 32 bars",
     "What it moves: Cutoff, Reso, Colour"},
    {"More or less than Drift; left: still", "Wander to wave: 0 wander, 100 wave", "How long the wave: 1 to 32 bars",
     "What it moves: Filter, Tone, Air"},
    {"The hats' level against the kick", "The hats, dark to bright", "How long the hats ring",
     "A low tom rolling under the kick"},
    {"The hiss under it, softer or more", "The rings darker, or brighter", "How long each hit rings on the chord",
     "The noise mono, to wide"},
    {"The part's level", "How much it sends into the echo", "How much it sends into the plate",
     "Left darker, right thinner, before the sends"},
    {"The parts coming in, a phrase a click", "The piece itself, before the outro", "The parts leaving, then silence",
     "Ambient first, or the kick and the bass"},
    {"This song: endless, stops, or goes on", "A set's hand-over: LP, Segue or Mix", BLN1_CUES ? "A set's moves: played, or not" : "Your pieces as a set: rest on one to store",
     "A stored set: rest on it to load it"},
    {"Home, Wander, Free, or Prog techno", "How long a chord lasts", "", ""},
    {"Up or down an octave", "How fast it goes round", "How far its pitch swings", "Into the echo; past half, repeats stack"},
    {"Darker, or brighter, than the piece's own", "The filter's resonance", "How far each stab opens it; left: not at all",
     "How quickly it closes again: quick to slow"},
    {"This step louder than the rest, or not", "This step's pitch, in semitones", "How likely it plays; Lane: the lane's",
     "Its sound: the lane's, or a kit's"},
    {"Cutoff, Reso, Colour, Decay or Level", "How far towards its end: 100 all the way",
     "Fall: down. Rise: up. Wander: around it", "Main; to the end; its first or second half"},
    {"Filter, Tone, Air, Level or Width", "How far towards its end: 100 all the way",
     "Fall: down. Rise: up. Wander: around it", "Main; to the end; its first or second half"},
    {"After the Drop: full power, in phrases", "Easing back from the peak; 0: skip",
     "Held and hypnotic, echo and space up", "A steady groove, less drama"},
    {"Saws, Keys, Organ, Pad, Bell, Wheel, Noise", "The filter: dark to bright", "Clean, to overdriven",
     "Clean, to bitcrushed lo-fi"},
    {"Low-pass, Band-pass, High-pass, Notch", "How far each note opens the filter",
     "Off: at once. Else on the groove's next step", "REC's loop: 1, 2 or 4 bars"},
    {"How fast a note rises: 1 ms to 2 s", "How fast it falls to Sustain", "The level a held note keeps",
     "How long it rings once let go"},
};
static const char *const GLIDE_OFF = "Only in Song and Set";   /* (format 41: a glide page's knobs in Endless) */
/* a knob's name and help as its page has them now (the user's, 2026-11-25: a glide on Wander, KNOB 4 its Period, KNOB 2
 * how far either way) */
static const char *const EQ_LABEL[4] = {"Low", "Mid", "High", ""};   /* (BLN-1, Ugo's: the master EQ's, SP_EQ) */
static const char *const EQ_HELP[4] = {"The bass and the kick; left: killed", "The middle; left: killed",
                                       "The hats and the air; left: killed", ""};
static const char *const SYN_LABEL[4] = {"Level", "Cutoff", "Drive", "Crush"};   /* (BLN-1: the synth's strip, SP_SYN) */
static const char *const SYN_HELP[4] = {"The synth against the rest", "The filter: dark to bright",
                                        "Clean, to overdriven", "Clean, to bitcrushed lo-fi"};
static const char *const UK_LABEL[4] = {"Sound", "Pitch", "Sync", "Echo"};   /* (BLN-1: a sound key's, U1-U3) */
static const char *klabel(int v, int i)
{
    if (v == V_STRIP && strip_part == SP_EQ)
        return EQ_LABEL[i];
    if (v == V_STRIP && strip_part == SP_SYN)
        return SYN_LABEL[i];
    if (v == V_SIREN && en_sir_user(sir_page))
        return UK_LABEL[i];
    return i == 3 && glide_wander(v) ? "Period" : KNOB_LABEL[v][i];
}
static const char *khelp(int v, int i)
{
    if (v == V_STRIP && strip_part == SP_EQ)
        return EQ_HELP[i];
    if (v == V_STRIP && strip_part == SP_SYN)
        return SYN_HELP[i];
    return !glide_wander(v) ? KNOB_HELP[v][i] : i == 3 ? "How slowly it wanders: 8 to 64 bars"
                                              : i == 1 ? "How far it wanders either way; 0: none" : KNOB_HELP[v][i];
}
/* (format 34) the siren page's help, each siren its own (the big ring's, as KNOB_HELP's) */
static const char *const SIR_HELP[EN_NSIR][4] = {
    {"Up or down an octave, on the key's notes", "One wail held, a note value (4 bars)",
     "Its top, on the key's notes (an octave)", "Into the echo; past half, repeats stack"},
    {"Which sound: Squelch, Steam, Boom ...", "Up or down an octave, on the key's notes",
     "When: the next 1/16, 8th, beat or bar", "Into the echo"},
    {"Which sound: Squelch, Steam, Boom ...", "Up or down an octave, on the key's notes",
     "When: the next 1/16, 8th, beat or bar", "Into the echo"},
    {"Which sound: Squelch, Steam, Boom ...", "Up or down an octave, on the key's notes",
     "When: the next 1/16, 8th, beat or bar", "Into the echo"},
};
/* (the user's) Transition's help, a line a choice (each fits 228 px in FONT_XS: the host's expect helpfit); and while
 * a glide's knob in Endless */
static const char *const TRANS_HELP[EN_NTRANS] = {"Each song ends; a pause, then the next",
                                                  "The next song from the bar after the outro",
                                                  "Tempos glide; the next pulse under the echo",
                                                  "As Mix, the tempos glide over 4 bars",
                                                  "As Mix, the tempos glide over 16 bars"};

/* the screen's colours (BLN-1): industrial, as the site. Concrete black, off-white, one safety orange as the
 * accent and the kick; the chord in hazard yellow, the pings in steel blue, the bass in concrete grey; dub hold
 * in signal red. Each layer has a dark tint for the shapes at rest. */
#define K_BG RGB(12, 12, 12)
#define K_PANEL RGB(38, 38, 38)
#define K_LINE RGB(68, 68, 68)
#define K_DIM RGB(154, 150, 142)
#define K_TEXT RGB(232, 230, 225)
#define K_ACC RGB(255, 90, 31)           /* the accent: the page, the knob being turned, a message's word */
#define K_BELL RGB(143, 163, 176)
#define K_BELL_T RGB(58, 68, 76)
#define K_PAD RGB(255, 90, 31)
#define K_PAD_T RGB(110, 46, 22)
#define K_PULSE RGB(242, 183, 5)
#define K_PULSE_T RGB(100, 78, 16)
#define K_BASS RGB(184, 178, 166)
#define K_BASS_T RGB(80, 77, 72)
#define K_FROST RGB(232, 48, 42)         /* dub hold */
#define K_FROST_T RGB(110, 30, 28)
#define K_RIM RGB(200, 106, 154)         /* the rim */
#define K_RIM_T RGB(92, 50, 72)
#define K_CLAP RGB(232, 211, 90)         /* the clap */
#define K_CLAP_T RGB(104, 94, 42)
#define K_NOISE RGB(138, 133, 124)       /* the noise (its level ring) */
#define K_SYN RGB(34, 184, 166)          /* (BLN-1) the Play synth: its row on the Arrangement page (the emulator's teal) */

static struct {
    uint8_t view;
    uint8_t perf, perf_from;           /* PERFORM (SEL): the keys play the mutes and the moves, the knobs
                                        * the mix; the page it was started from */
    uint8_t strip_key, strip_used;     /* (1.4.0) a part's white key down (its index + 1; 0: none), a strip knob
                                        * turned while it is (its release then no mute) */
    uint32_t strip_t;                  /* when it went down */
    uint32_t mutes, moves;             /* the layers muted (EN_M_*), the moves held (EN_PF_*) */
    uint8_t bkey, bkey_thr;            /* (1.4.0) a black key down in PERFORM (its index + 1), its throw begun */
    uint32_t bkey_t;                   /* when it went down */
    uint32_t dclk_t, syth_t;           /* (BLN-1, Ugo 2026-12-22) the chord's black key let go after a tap, waiting for a
                                        * second (its solo, if none); the synth's throw let go early: when it ends */
    uint8_t skey, skey_hold;           /* (1.4.0) a siren's key down in PERFORM (its index + 1), its hold begun */
    uint32_t skey_t;                   /* when it went down */
    uint32_t pfx;                      /* PERFORM's effects held (EN_FX_* bits), with the grid's */
    uint32_t solo;                     /* the layers soloed (EN_M_*): the others muted while any is */
    int8_t mac[EN_NMAC];               /* the master actions (HOME's Filter, PERFORM's knobs): -50..50, never saved */
    int8_t eq[EN_NEQ];                 /* (BLN-1, Ugo's) the master EQ, white 8 held: -50 killed .. 0 .. 50, never
                                        * saved, kept across the pieces */
    uint8_t rec_mom;                   /* (BLN-1, UX plan phase 3) REC held: dub hold while it is (rec_tick) */
    int8_t syn[EN_NSY];                /* (BLN-1, Ugo 2026-12-21) the Play page's synth: Voice, Cutoff, Reso, Drive, Crush
                                        * (EN_SY_*), never saved, kept across the pieces */
    int8_t syn_oct;                    /* its keyboard's octave, -2..+2 (OCT- / OCT+ on the page) */
    uint8_t syn_mon;                   /* on for MIDI channel 2 alone (off the page): its notes held */
    uint32_t syn_keys;                 /* the keys held on the page (their notes, to let go as it closes) */
    uint8_t syn_kn[NKEYS];             /* each key's note as it was pressed (an octave changed meanwhile) */
    uint32_t syn_mt;                   /* MIDI channel 2's last note, plat_ms() */
    uint8_t syn_mheld;                 /* MIDI channel 2's notes held now */
    uint8_t syn_cm;                    /* (Ugo 2026-12-27) the chord muted as a Play page opened the synth: unmuted
                                        * as it closes (white 1 brings it back meanwhile: the two together) */
    uint8_t syn_eng;                   /* the engine's synth on (the page, MIDI channel 2, or a loop playing) */
    uint8_t syn_mute;                  /* (Ugo 2026-12-21) the synth muted (OCT- and OCT+ together on a Play page): the
                                        * engine's Level 0, the knob's kept; the Arrangement page's SYN row dark */
    uint8_t slot, chords_from;         /* the Chords page: the slot edited; the page it was opened from */
    uint8_t noise_from;                /* the Noise page (SAVE): the page it was opened from */
    uint8_t noise_round;               /* (1: SELECT brought it, and goes on from it) */
    uint8_t oct_both, oct_done;        /* OCT- and OCT+ down together this press; its mute done (or too late) */
    uint32_t oct_t, oct_rep;           /* when both went down; an OCT held: its next step */
    uint8_t oct_ring;                  /* the level ring in the middle: its layer + 1 (0: none) */
    uint32_t card_until, card_t0;      /* a nudge's card in the middle: up until, then fading; when it came */
    uint8_t card_shake;                /* the card a big move's (red: a shake, new chords, a reset) or not */
    uint16_t card_col;                 /* its colour */
    uint8_t lock;                      /* Lock (SEL held): each phrase keeps what it has */
    char card_head[20], card_text[40];   /* ("BACK TO THE MAIN": 16 and its end) */
    uint32_t oct_until, oct_pulse;     /* the ring: up until, then fading; its last step (a pulse) */
    uint32_t big_until;                /* (1.4.0) the big ring (a knob turning, SELECT's filter): up until, then fading */
    int16_t big_k;                     /* its knob (VIEW_KNOB's codes) */
    float big_v;                       /* its arc, gliding to the value */
    char big_name[16];                 /* its name, under it */
    const char *big_help;              /* what it does, under the name (KNOB_HELP's; 0: none) */
    char big_txt[16];                  /* (a value of no knob's: the screen's view) its text, and its place 0..1 */
    float big_tf;
    uint16_t big_col;                  /* its colour: the layer's, or the accent */
    float oct_v;                       /* the ring's arc, gliding to the level */
    uint32_t prog_gen;                 /* the engine's slots, as last taken (en_prog_gen) */
    int16_t cut_base;                  /* (BLN-1) PRESETS spun with HOME held: the tempo before the spin (passing
                                        * a faster piece doesn't carry its tempo on) */
    uint32_t cut_t;                    /* its last click */
    int16_t tlive;                     /* (BLN-1) the tempo playing, carried from the piece before (never slower),
                                        * when it isn't the piece's own (0: the piece's own) */
    int8_t bl_to, bl_nx;               /* (BLN-1) PRESETS while playing: the piece cued, blending in (-1 none); one
                                        * more turned during the blend, cued after it */
    uint8_t bl_st, bl_frz;             /* its stage (BL_*); the echo held by it (over the bass's swap) */
    uint32_t bl_h, bl_c0;              /* the hand-over's downbeat, the cue's time: en_bars' sixteenths */
    uint32_t bl_o;                     /* en_bars started again under it (Song, Set: the new song from its top): the
                                        * sixteenths before that */
    int8_t bl_sent[7];                 /* the ramped values as last sent (BL_R*) */
    int8_t bl_from;                    /* the piece it blends from (the header's; once the new one is proj.piece) */
    int8_t pk_to;                      /* (BLN-1) a piece picked with GLO while playing, not in yet (-1 none) */
    uint32_t pk_t;                     /* its last click: PICK_MS after it, the cut */
    int8_t cue_from;                   /* (1.4.0) a Set's Transition cued: the piece still ending (its outro, to the
                                        * downbeat), the header's name till then; -1 none */
    uint32_t q_drops;                  /* (1.4.1) the engine's dropped commands, as last seen (en_queue_drops) */
    uint32_t prog_from;                /* (1.4.0) and taken only from this command on (en_queue_w after a piece's regrow):
                                        * PRESET spun fast handed a piece the slots of the one passed through */
    uint8_t lane;                      /* the Pattern page: the lane edited */
    uint8_t pbar;                      /* (format 47) the Pattern page's bar shown and edited, 0..3 (pat_bar: past
                                          * Play's bars, bar 1) */
    uint8_t step_key;                  /* (format 38) a step's white key down there (its step + 1; 0: none): V_STEP */
    uint16_t step_tog;                 /* the steps whose keys are down and toggle on their release (no knob turned
                                        * on them, no accent made, not held to STRIP_HOLD) */
    uint32_t step_t;                   /* when step_key went down */
    uint32_t btn, keys, btn_used;
    uint32_t enc_t[NE];
    uint8_t enc_run[NE];               /* detents in the current quick run, per knob (accel) */
    uint32_t down_t[NB];               /* when each button went down */
    uint32_t turn_t;                   /* the last knob turn */
    uint8_t reset_done;                /* SAVE held: the piece went back to its recipe this hold */
    uint8_t reset_warned;              /* (BLN-1, UX plan) GLO held past RESET_WARN: the card said keep holding */
    uint32_t dkey_t;                   /* (BLN-1, UX plan) the Drop key's press: a tap the Drop, held the outro */
    uint8_t mkey, mkey_used, mv_key;   /* (BLN-1, movements) the M key held (its index + 1), a Drop picked while it
                                        * was (no tap then); the M key whose movement is on (+ 1) */
    uint8_t dirty;                     /* the project changed since the last save */
    uint32_t act_t, saved_t;
    char msg[2][24];
    uint32_t msg_until;
    int8_t touched;                    /* the knob turned last (0..3), shown bright for a moment */
    uint32_t touch_until;
    uint32_t peek_until;                         /* (1.4.0) the knobs' numbers shown till then (a page opened) */
    uint32_t frame;
    uint32_t sig[3];                   /* what each band shows: redrawn when it changes */
    uint8_t ask_op;                    /* (1.5.0, step 4) the set protocol's question on the screen (setwire.c's op), 0 none */
    uint8_t ask_swallow;               /* answered: nothing more till every button and key is let go */
    uint16_t out_col, out_scol;        /* (1.5.0, the user's) the question's outcome on the whole screen (out_show):
                                        * its word's colour, its line's */
    uint32_t out_t0, out_until;        /* when it came, till when it stays (0: not up) */
    char out_head[16], out_word[20], out_sub[24], out_name[28];   /* what was asked, the outcome, a line under it,
                                        * the set's name (or the restore's what, what was kept) */
    uint8_t ld;                        /* (the Set page's Load) the stored set chosen last: its number (1..8), 0 none */
    uint32_t ld_t;                     /* its knob's last click while choosing (0: nothing to ask) */
    uint8_t st;                        /* (2026-11-23, the Set page's Store) the set being chosen to store into (1..8),
                                        * 0: none (the knob shows store_def's) */
    uint32_t st_t;                     /* its knob's last click while choosing (0: nothing to ask) */
    uint8_t again;                     /* (beta2, the user's) a set just stored into the set loaded: its number (1..8),
                                        * LOAD IT NOW? asked once its outcome is over (again_tick); 0 none */
} ui;
static int syn_level(void)                       /* (BLN-1) the Play synth's Level as the engine has it: 0 muted, or soloed out
                                                  * (the chord's solo keeps it: its voices are the chord's) */
{
    return ui.syn_mute || (ui.solo && !(ui.solo & 1u)) ? 0 : ui.syn[EN_SY_LEVEL];
}

/* (1.5.0, step 7) the cue player's state (cues.c): about 700 bytes, the list 512 of them */
#define CUE_NACT 8                       /* things due at a step: a hold's end, a siren's slow one */
#define CUE_NRIDE 4                      /* rides at once (a master action's, a siren's knob, a knob's) */
static struct {
    d1c_cue_t q[CUE_MAX];                /* the playing piece's cues (read from where they are as it comes) */
    uint64_t done;                       /* each fired, or dropped (its part over first) */
    uint32_t moves, fx;                  /* the moves (EN_PF_*) and effects (EN_FX_*) the cues hold, sent with the keys' */
    uint32_t bars;                       /* en_bars as last seen */
    uint32_t knobs[(P_NPARAMS + 31) / 32];   /* the parameters a cue rode: the piece's own sent again at the end */
    uint16_t sirk;                       /* the sirens' knobs a cue rode (siren x 4 + knob) */
    struct {
        uint32_t at;
        uint8_t what, arg;
    } act[CUE_NACT];
    struct {
        uint32_t t0;                     /* its first step */
        uint16_t len;                    /* its steps (0: the slot free) */
        int16_t from, to, now;
        uint8_t op, arg, on;             /* (on 0, len not: done, its last value kept for the next ride on it) */
    } ride[CUE_NRIDE];
    cuesrc_t src;                        /* where the list was read from */
    uint8_t n;                           /* its cues */
    int8_t slot;                         /* whose they are (-1: none read yet) */
    uint8_t live;                        /* armed: playing, cues on, this run's */
    uint8_t siren, sheld;                /* a siren a cue holds (its number + 1), its slow one begun */
    uint8_t mset, mwas, sset, swas;      /* (Decisions 7) the parts whose mute (solo) a cue changed last, and how each
                                          * was before the cues touched it: put back when the music stops (a key's own
                                          * tap on one makes it yours again: its bit cleared) */
    uint8_t played;                      /* en_playing as last seen (a stop: its fall) */
} cue;
static void cue_touch(int k);

/* the screen reader (announce.c; speak() below): a message went to it this frame, so speak() leaves what it
 * changed be; and the transport as last said (PLAY says its own: the engine takes it a block later) */
static uint8_t sp_said;
static char sp_buf[ANN_MAX + 1];                 /* (the screen reader's text, built below) */
static uint32_t sp_n;
static void sp_cat(const char *s);
static struct {
    uint8_t playing;
    uint32_t play_t;                   /* when PLAY (or the start) set it: the engine catches up within ms */
} sp_tp;
static void sp_piece(void);
static void msg_text(const char *a, const char *b, char *t)   /* the message as a reader gets it: "a b" */
{
    uint32_t i, k = 0;
    for (i = 0; i < 23u && a && a[i]; i++)
        t[k++] = a[i];
    if (b && b[0])
        t[k++] = ' ';
    for (i = 0; i < 23u && b && b[i]; i++)
        t[k++] = b[i];
    while (k && t[k - 1] == '.')               /* "UPDATE MODE IN 3..": the dots are for the eye */
        k--;
    t[k] = 0;
}
/* a message for a moment in the header; flags: how a screen reader gets it (0: the caller tells it) */
static void caps(char *d, const char *s, int n);
static void say_as(const char *a, const char *b, uint32_t flags)
{
    uint32_t i;
    char t[48];
    for (i = 0; i < 23u && a && a[i]; i++)
        ui.msg[0][i] = a[i];
    ui.msg[0][i] = 0;
    for (i = 0; i < 23u && b && b[i]; i++)
        ui.msg[1][i] = b[i];
    ui.msg[1][i] = 0;
    ui.msg_until = plat_ms() + 1300u;
    if (flags && ann_on()) {
        msg_text(a, b, t);
        ann_say(t, 0, flags);
        sp_said = 1;
    }
}
static void say(const char *a, const char *b) { say_as(a, b, ANN_NOW); }
/* (1.4.0, the user's: the value is the big ring's) the header shows the name alone; the reader hears it with its value */
static void say_name(const char *a, const char *b)
{
    say_as(a, 0, 0);
    if (ann_on()) {
        char t[48];
        msg_text(a, b, t);
        ann_say(t, 0, ANN_NOW);
        sp_said = 1;
    }
}
/* a long press's card in the middle (a nudge, a shake, the next chord, new chords, saved, a reset): what it did, in
 * big, outlined in its colour; it fades out CARD_SHOW after (draw_card) */
#define CARD_SHOW 800u                   /* (1.4.0, the user's: they distract; a second, fade and all, till the aids
                                          * can be turned off) */
#define CARD_FADE 200u
static int str_begins(const char *s, const char *p)   /* (the firmware's libc has no strcmp, strncmp) */
{
    while (*p && *s == *p)
        s++, p++;
    return !*p;
}
static int card_on(uint32_t now) { return ui.card_until && now < ui.card_until + CARD_FADE; }
static void card_show(const char *head, const char *text, uint16_t col, int big)
{
    int i;
    for (i = 0; head && head[i] && i < (int)sizeof ui.card_head - 1; i++)
        ui.card_head[i] = head[i];
    ui.card_head[i] = 0;
    for (i = 0; text && text[i] && i < (int)sizeof ui.card_text - 1; i++)
        ui.card_text[i] = text[i];
    ui.card_text[i] = 0;
    ui.card_col = col;
    ui.card_shake = (uint8_t)big;
    ui.card_t0 = plat_ms();
    ui.card_until = ui.card_t0 + CARD_SHOW;
}
/* something did not happen: a screen reader says it whole (what follows does not cut it off) */
static void warn(const char *a, const char *b) { say_as(a, b, ANN_NOW | ANN_KEEP); }
void ui_say(const char *a, const char *b) { say(a, b); }

static void itoa_u(uint32_t v, char *b)
{
    char t[12];
    int n = 0;
    do {
        t[n++] = (char)('0' + v % 10u);
        v /= 10u;
    } while (v);
    while (n)
        *b++ = t[--n];
    *b = 0;
}

/* (BLN-1, Ugo 2026-12-27: "the actions on the fm1 are mirrored in studio") what BLN Web Studio hasn't been told yet
 * (sxw_mirror, below): a bit a value changed by hand here (P_*, K_*), a bit a siren's or sound key's knob, the scale and
 * the player's settings (MIR_*); the buttons and keys pressed and let go. What the engine changes on its own (the walk's
 * chords, a cue's ride) and what the Studio itself sent (studio_live) isn't marked */
enum { MIR_POOL = 1, MIR_LEDS = 2, MIR_VALUES = 4, MIR_TRANS = 8 };
enum { MIR_BTN = 32, MIR_SAVED = MIR_BTN + NB, MIR_RESET };   /* (an event: a key 0..26, a button from 32, or these; + 0x80
                                                  * pressed) */
#define MIR_NEV 16u
static struct {
    uint32_t v[(K_SYREL + 32) / 32], sir, btn, keys;
    uint32_t lb, lk;                             /* the lights, as last lit */
    uint8_t set, off, n, piece, ev[MIR_NEV];
} mir;
static void mir_mark(int k)
{
    if (!mir.off && k >= 0 && k <= K_SYREL)
        mir.v[k >> 5] |= 1u << (k & 31);
}
static void mir_set(uint32_t m) { if (!mir.off) mir.set |= (uint8_t)m; }
static void mir_ev(uint32_t e)
{
    if (mir.n < MIR_NEV)
        mir.ev[mir.n++] = (uint8_t)e;
}

static void mark_dirty(void) { ui.dirty = 1; }
int ui_dirty(void) { return ui.dirty != 0; }

static int pool_count(uint32_t p)
{
    int n = 0, i;
    for (i = 0; i < 12; i++)
        n += (int)(p >> i & 1u);
    return n;
}
static uint32_t pool_abs(void)                 /* the pool as absolute pitch classes */
{
    uint32_t p = proj.pool, r = (uint32_t)proj.par[P_ROOT];
    return ((p << r) | (p >> (12u - r))) & 0xFFFu;
}
static const char *mode_name(void)
{
    return proj.pool == EN_MODE_POOL[proj.par[P_MODE]] ? EN_MODE_NAME[proj.par[P_MODE]] : "Custom";
}

/* ------------------------------------------------------------ values --- */
/* the modes as they're stepped through (ALGORITHM, the Key page's Mode): the most common first. (The values kept
 * are the engine's, MODE_*) */
static const uint8_t MODE_ORDER[EN_NMODES] = {MODE_AEOLIAN, MODE_IONIAN, MODE_DORIAN, MODE_MIXOLYDIAN, MODE_PENT_MIN,
                                              MODE_PENT_MAJ, MODE_PHRYGIAN, MODE_LYDIAN, MODE_HIRAJOSHI, MODE_IN,
                                              MODE_IWATO, MODE_YO, MODE_INSEN};   /* (1.4.0, KellyOffski's: the Japanese last) */
static int mode_pos(int m)
{
    int i;
    for (i = 0; i < EN_NMODES && MODE_ORDER[i] != m; i++)
        ;
    return i < EN_NMODES ? i : 0;
}
/* the Chords page's slots (amb.h): written (a kind), the walk's (no kind, a degree + 1 as the root) or a gap */
static int slot_is_walk(int i) { return !proj.par[P_CQ0 + i] && proj.par[P_CR0 + i]; }
static int slot_is_gap(int i) { return !proj.par[P_CQ0 + i] && !proj.par[P_CR0 + i]; }
static int scale_steps(void)
{
    int n = 0, i;
    for (i = 0; i < 12; i++)
        n += (int)(proj.pool >> i & 1u);
    return n ? n : 1;
}
static void walk_written(int i, int *r, int *q, int *x)   /* a walk slot's chord, as it would be written */
{
    en_walk_chord(proj.pool, proj.par[P_ROOT], (proj.par[P_CR0 + i] - 1) % scale_steps(), r, q, x);
}
static void knob_set(int k, int v);
static void slot_write(int i)                    /* a walk slot about to be edited: written as it sounds */
{
    int r, q, x;
    if (!slot_is_walk(i))
        return;
    walk_written(i, &r, &q, &x);
    knob_set(P_CR0 + i, r);
    knob_set(P_CX0 + i, x);
    knob_set(P_CQ0 + i, q);
}
/* (the user's, 2026-11-22) the Set page's Load: the sets stored, by their headers (plat_fs_has: no payload read, so
 * cheap enough for the knob's picture each time it's drawn); bit n set n + 1 */
static uint32_t load_mask(void)
{
    uint32_t m = 0, i;
    for (i = 0; i < SXW_NSETS; i++)
        if (plat_fs_has(FS_SET, i))
            m |= 1u << i;
    return m;
}
static uint32_t load_count(void)
{
    uint32_t m = load_mask(), n = 0;
    for (; m; m &= m - 1u)
        n++;
    return n;
}
/* (the user's, 2026-11-23: the Set page's KNOB 3, Store) the set Store offers first, 0..7: the set loaded, as far as it
 * is still known (setwire.c's sxw_live_find: the player's main case, the set loaded changed and kept into it again),
 * else the first empty one, else set 1. Found again only when what it hangs on may have changed (the sets stored, the
 * set loaded, the pieces' name, the computer's requests, a question): the knob's picture asks every frame */
static uint32_t hash(uint32_t h, uint32_t v);
static int store_def(void)
{
    static uint32_t key;
    static uint8_t have;
    static int8_t def;
    const uint32_t m = load_mask();
    uint32_t k = hash(hash(hash(0x53544F52u, m), (uint32_t)(sxw_live + 1)), sxw.in), i;
    k = hash(k, (uint32_t)sxw.state | (uint32_t)sxw.op << 8 | (uint32_t)sxw.index << 16);
    for (i = 0; i < PROJ_NAME && proj.name[i]; i++)
        k = hash(k, (uint8_t)proj.name[i]);
    if (have && k == key)
        return def;
    have = 1, key = k;
    if ((def = (int8_t)sxw_live_find()) < 0)
        for (def = 0; def < (int)SXW_NSETS && (m >> def & 1u); def++)
            ;
    if (def >= (int)SXW_NSETS)
        def = 0;
    return def;
}
/* (format 38, the user's) a step's own: the step held (V_STEP), its 11 bits (en_dstep), its knobs' values; written a
 * word at a time through knob_set (the engine told, the piece changed), each word it spans */
static int step_at(void) { return ui.step_key ? ui.step_key - 1 : 0; }
static int step_val(int k)
{
    const int st = step_at(), f = en_dstep(proj.par, ui.lane, st), p = EN_DS_PITCH(f);
    return k == K_DACC ? (int)((uint32_t)(uint16_t)proj.par[P_DACC0 + ui.lane] >> st & 1u)
         : k == K_DPIT ? (p < -EN_DS_PMAX ? -EN_DS_PMAX : p > EN_DS_PMAX ? EN_DS_PMAX : p)
         : k == K_DCHN ? EN_DS_CHN(f) : EN_DS_SND(f) <= EN_NKIT ? EN_DS_SND(f) : 0;
}
static void step_put(int k, int v, int send)     /* (send 0: the reader's dump, proj alone) */
{
    const int st = step_at(), d = ui.lane;
    int f = en_dstep(proj.par, d, st), i;
    int16_t w[EN_DSTEP_W];
    if (k == K_DACC) {
        const uint32_t a = (uint32_t)(uint16_t)proj.par[P_DACC0 + d], b = v ? a | 1u << st : a & ~(1u << st);
        if (send)
            knob_set(P_DACC0 + d, (int)(int16_t)(uint16_t)b);
        else
            proj.par[P_DACC0 + d] = (int16_t)(uint16_t)b;
        return;
    }
    f = EN_DS_MAKE(k == K_DPIT ? v : EN_DS_PITCH(f), k == K_DCHN ? v : EN_DS_CHN(f), k == K_DSND ? v : EN_DS_SND(f));
    memcpy(w, &proj.par[P_DSTEP0], sizeof w);
    en_dstep_put(proj.par, d, st, f);
    for (i = 0; send && i < EN_DSTEP_W; i++)
        if (proj.par[P_DSTEP0 + i] != w[i]) {    /* (as a knob: the old value back, then set) */
            const int nv = proj.par[P_DSTEP0 + i];
            proj.par[P_DSTEP0 + i] = w[i];
            knob_set(P_DSTEP0 + i, nv);
        }
}
static const char *step_name(void)               /* "Kick step 5" (V_STEP's page) */
{
    static char b[20];
    const char *n = LANE_NAME[ui.lane % EN_NDRUM];
    int i = 0;
    while (*n)
        b[i++] = *n++;
    b[i++] = ' ', b[i++] = 's', b[i++] = 't', b[i++] = 'e', b[i++] = 'p', b[i++] = ' ';
    itoa_u((uint32_t)step_at() + 1u, b + i);
    return b;
}

static int knob_get(int k)
{
    if (k < P_NPARAMS)
        return proj.par[k];
    if (k == K_LEDS)
        return proj.leds;
    if (k == K_CPU)
        return (int)plat_cpu_pct();
    if (k == K_SLOT)
        return ui.slot;
    if (k == K_CQ || k == K_CX) {
        if (slot_is_walk(ui.slot)) {             /* the walk's: its chord as it would be written */
            int r, q, x;
            walk_written(ui.slot, &r, &q, &x);
            return k == K_CQ ? q : x;
        }
        return proj.par[(k == K_CQ ? P_CQ0 : P_CX0) + ui.slot];
    }
    if (k == K_LANE)
        return ui.lane;
    if (k == K_LCH)
        return proj.par[P_DCH0 + ui.lane];
    if (k >= K_DACC && k <= K_DSND)
        return step_val(k);
    if (k >= K_DSPEAK && k <= K_DSLOCK)         /* (format 44) a stage's phrases */
        return en_ds_len(proj.par, k - K_DSPEAK);
    if (k == K_FILTER)                           /* (format 39, the user's: the piece's own, saved; a cue's ride on it
                                                  * the engine's only, shown while it rides: cue.knobs) */
        return cue.knobs[P_DJF >> 5] >> (P_DJF & 31) & 1u ? ui.mac[0] : proj.par[P_DJF];
    if (k >= K_FILTER && k <= K_DRIVE)
        return ui.mac[k - K_FILTER];
    if (k >= K_EQLO && k <= K_EQHI)
        return ui.eq[k - K_EQLO];
    if (k >= K_SYVOICE && k <= K_SYREL)
        return ui.syn[k - K_SYVOICE];
    if (k == K_MODE)
        return mode_pos(proj.par[P_MODE]);
    if (k == K_KSHAPE) {                         /* (the user's order, four on the floor first: Four, Ghost, Half, One:
                                                  * P_KDENS 100, 75, 50, 25, the kick thinning; format 43, the user's,
                                                  * 2026-11-29: Drop, 3 alone, between Half and One, its own value) */
        static const int8_t POS[5] = {4, 4, 2, 1, 0};   /* (by P_KDENS to the nearest 25: 0, 25, 50, 75, 100) */
        int q = (proj.par[P_KDENS] + 12) / 25;
        if (proj.par[P_KDENS] == EN_KDROP)
            return 3;
        return POS[q < 0 ? 0 : q > 4 ? 4 : q];
    }
    if (k == K_PLAY)                             /* (BLN-1, UX plan phase 4: Hold, Loop, Walk) */
        return proj.par[P_PMODE] & EN_PHOLD ? 0 : proj.par[P_PMODE] & EN_PLOOP ? 1 : 2;
    if (k == K_WALK)
        return (proj.par[P_PMODE] & 3) % EN_NWALK;
    if (k == K_LOAD)                             /* (the set chosen last, 0..7: its place on the big ring) */
        return ui.ld ? ui.ld - 1 : 0;
    if (k == K_STORE)                            /* (the set it would store into, 0..7: the one being chosen, else
                                                  * store_def's) */
        return ui.st ? ui.st - 1 : store_def();
    if (k == K_VALUES)
        return proj.values & 1u;
    if (k == K_PAGES)
        return proj.values >> 1 & 1u;
    if (k >= K_SPITCH && k <= K_SECHO)          /* (format 34: as it plays: the tuned ones on the key's notes) */
        return en_sir_eff(sir_page, k - K_SPITCH, proj.sir[sir_page % EN_NSIR][k - K_SPITCH]);
    if (k == K_TRANS)
        return proj.trans < EN_NTRANS ? proj.trans : 0;
    if (k == K_CUES)
        return !proj.cues_off;
    return 0;
}
static void knob_range(int k, int *lo, int *hi)
{
    if (k >= K_SYVOICE && k <= K_SYREL) {       /* (BLN-1: the Play pages') */
        *lo = 0;
        *hi = k == K_SYVOICE ? EN_NCV - 1 : k == K_SYSYNC ? EN_NSYS - 1 : k == K_SYLOOP ? 2 : k == K_SYFILT ? EN_NSYF - 1 : 100;
    } else if (k >= K_SPITCH && k <= K_SECHO) {
        en_sir_range(sir_page, k - K_SPITCH, lo, hi);
    } else if (k == K_DPIT) {                    /* (format 38: semitones, as the kick's Tune) */
        *lo = -EN_DS_PMAX;
        *hi = EN_DS_PMAX;
    } else if (k < P_NPARAMS) {
        *lo = en_param_info(k)->lo;
        *hi = en_param_info(k)->hi;
    } else if (k == K_DRIVE) {                   /* (BLN-1) Drive: 0 the piece as it is .. 50, shown 0..100 */
        *lo = 0;
        *hi = 50;
    } else if ((k >= K_FILTER && k <= K_SPACE) || (k >= K_EQLO && k <= K_EQHI)) {
        *lo = -50;
        *hi = 50;
    } else {
        *lo = 0;
        *hi = k == K_PLAY ? 2 : k == K_VALUES || k == K_PAGES || k == K_CUES ? 1 : k == K_LOAD || k == K_STORE ? SXW_NSETS - 1 : k == K_TRANS ? EN_NTRANS - 1 : k == K_WALK ? EN_NWALK - 1 : k == K_KSHAPE ? 4 : k == K_MODE ? EN_NMODES - 1 : k == K_LEDS ? 2 : k == K_CPU ? 100 : k == K_SLOT ? EN_NPROG - 1 : k == K_CQ ? EN_NCQ - 1 : k == K_CX ? EN_NCX - 1
            : k == K_LANE ? EN_NDRUM - 1 : k == K_LCH ? 100 : k == K_DACC ? 1 : k == K_DCHN ? EN_DS_NCH - 1 : k == K_DSND ? EN_NKIT
            : k >= K_DSPEAK && k <= K_DSLOCK ? EN_DS_MAX : 0;
    }
}
static const char *knob_name(int k)
{
    if (k < P_NPARAMS)
        return en_param_info(k)->name;
    return k == K_LEDS ? "Lights" : k == K_CPU ? "CPU" : k == K_SLOT ? "Slot" : k == K_CQ ? "Chord" : k == K_CX ? "Type"
         : k == K_LANE ? "Lane" : k == K_LCH ? "Chance" : k == K_FILTER ? "Filter" : k == K_DUB ? "Wet"
         : k == K_ENERGY ? "Energy" : k == K_SPACE ? "Duck" : k == K_DRIVE ? "Drive" : k == K_MODE ? "Mode" : k == K_KSHAPE ? "Kick" : k == K_PLAY ? "Play" : k == K_WALK ? "Walk" : k == K_LOAD ? "Load" : k == K_STORE ? "Store" : k == K_VALUES ? "Values" : k == K_PAGES ? "Pages"
         : k >= K_SPITCH && k <= K_SECHO && en_sir_user(sir_page) ? UK_LABEL[k - K_SPITCH]
         : k == K_SPITCH ? "Pitch" : k == K_SRATE ? "Rate" : k == K_SDEPTH ? "Depth" : k == K_SECHO ? "Echo" : k == K_TRANS ? "Transition" : k == K_CUES ? "Cues"
         : k == K_DACC ? "Accent" : k == K_DPIT ? "Pitch" : k == K_DCHN ? "Chance" : k == K_DSND ? "Sound"
         : k == K_DSPEAK ? "Peak" : k == K_DSREL ? "Release" : k == K_DSBRI ? "Bridge" : k == K_DSSET ? "Settle"
         : k == K_DSLOCK ? "Lock in" : k == K_EQLO ? "Low" : k == K_EQMID ? "Mid" : k == K_EQHI ? "High"
         : k == K_SYVOICE ? "Voice" : k == K_SYCUT ? "Cutoff" : k == K_SYRES ? "Reso" : k == K_SYDRIVE ? "Drive"
         : k == K_SYCRUSH ? "Crush" : k == K_SYLEVEL ? "Level" : k == K_SYSYNC ? "Sync" : k == K_SYLOOP ? "Loop"
         : k == K_SYFILT ? "Filter" : k == K_SYENV ? "Env" : k == K_SYATT ? "Attack" : k == K_SYDEC ? "Decay"
         : k == K_SYSUS ? "Sustain" : k == K_SYREL ? "Release" : "";
}
static void knob_text(int k, char *b)
{
    int v = knob_get(k);
    if ((k == P_CGSPAN || k == P_NGSPAN) && proj.par[k - 1] == EN_GD_WANDER) {   /* (a Wander's Period: "16 bars") */
        itoa_u(EN_GPERIOD[(unsigned)v < EN_NGSPAN ? v : 0], b);
        while (*b)
            b++;
        b[0] = ' ', b[1] = 'b', b[2] = 'a', b[3] = 'r', b[4] = 's', b[5] = 0;
    } else if (k == P_TEMPO && en_ext && en_bpm > 0.0f) {   /* (BLN-1: a MIDI clock's, measured: "128.4 EXT") */
        const int d = (int)(en_bpm * 10.0f + 0.5f);
        itoa_u((uint32_t)(d / 10), b);
        while (*b)
            b++;
        b[0] = '.', b[1] = (char)('0' + d % 10), b[2] = ' ', b[3] = 'E', b[4] = 'X', b[5] = 'T', b[6] = 0;
    } else if (k < P_NPARAMS) {
        en_param_text(k, v, b);
    } else if (k >= K_DSPEAK && k <= K_DSLOCK) {   /* (format 44) "Off", "8 bars" .. "56 bars" */
        if (!v) {
            b[0] = 'O', b[1] = 'f', b[2] = 'f', b[3] = 0;
            return;
        }
        itoa_u((uint32_t)v * 8u, b);
        while (*b)
            b++;
        b[0] = ' ', b[1] = 'b', b[2] = 'a', b[3] = 'r', b[4] = 's', b[5] = 0;
    } else if (k == K_LEDS) {                    /* On: the keys, and the unlit buttons glow; Keys: no glow */
        const char *n = v == 2 ? "Keys" : v ? "On" : "Off";
        while ((*b++ = *n++))
            ;
    } else if (k == K_CPU) {
        itoa_u((uint32_t)v, b);
        while (*b)
            b++;
        *b++ = '%';
        *b = 0;
    } else if (k == K_SLOT) {
        itoa_u((uint32_t)v + 1u, b);
    } else if (k == K_CQ || k == K_CX) {
        en_param_text((k == K_CQ ? P_CQ0 : P_CX0) + ui.slot, v, b);
    } else if (k == K_LANE) {
        const char *n = LANE_NAME[(unsigned)v < EN_NDRUM ? v : 0];
        while ((*b++ = *n++))
            ;
    } else if (k == K_LCH) {
        itoa_u((uint32_t)v, b);
        while (*b)
            b++;
        *b++ = '%';
        *b = 0;
    } else if (k == K_FILTER) {                  /* Off in the middle; Shut (the low-pass) down, Open up, 0..100 */
        const char *n = v < 0 ? "Shut " : "Open ";
        if (!v) {
            n = "Off";
            while ((*b++ = *n++))
                ;
            return;
        }
        while (*n)
            *b++ = *n++;
        itoa_u((uint32_t)(v < 0 ? -v : v) * 2u, b);
    } else if (k >= K_EQLO && k <= K_EQHI) {     /* (BLN-1) in dB: "+6", "0", "-12"; "Kill" at the far left */
        int db;
        if (v <= -50) {
            const char *n = "Kill";
            while ((*b++ = *n++))
                ;
            return;
        }
        db = (int)(fm_log2f(en_eq_gain(v)) * 6.0206f + (v < 0 ? -0.5f : 0.5f));
        if (db)
            *b++ = db < 0 ? '-' : '+';
        itoa_u((uint32_t)(db < 0 ? -db : db), b);
    } else if (k == K_DRIVE) {                   /* (BLN-1) 0..100 */
        itoa_u((uint32_t)(v < 0 ? 0 : v) * 2u, b);
    } else if (k == K_SYVOICE) {                 /* (BLN-1: the Play page's voice, the chord's names) */
        const char *n = EN_CV_NAME[(unsigned)v < EN_NCV ? v : 0];
        while ((*b++ = *n++))
            ;
    } else if (k == K_SYFILT) {                  /* (BLN-1, Ugo's 2026-12-27: Play 2's, the filter's kind) */
        static const char *const FN[EN_NSYF] = {"Low-pass", "Band-pass", "High-pass", "Notch"};
        const char *n = FN[(unsigned)v < EN_NSYF ? v : 0];
        while ((*b++ = *n++))
            ;
    } else if (k == K_SYATT || k == K_SYDEC || k == K_SYREL) {   /* (Play 3's times: as amb.c's syn_apply has them) */
        const float ms = k == K_SYATT ? fm_exp2f(10.966f * (float)v * 0.01f) : 10.0f * fm_exp2f(8.644f * (float)v * 0.01f);
        if (ms < 99.5f) {                        /* ("5 ms"; "0.30 s"; "1.2 s") */
            itoa_u((uint32_t)(ms + 0.5f), b);
            while (*b)
                b++;
            *b++ = ' ', *b++ = 'm', *b++ = 's', *b = 0;
        } else if (ms < 995.0f) {
            const uint32_t c = (uint32_t)(ms * 0.1f + 0.5f);   /* (hundredths) */
            *b++ = '0', *b++ = '.', *b++ = (char)('0' + c / 10u), *b++ = (char)('0' + c % 10u), *b++ = ' ', *b++ = 's', *b = 0;
        } else {
            const uint32_t t = (uint32_t)(ms * 0.01f + 0.5f);   /* (tenths of a second) */
            itoa_u(t / 10u, b);
            while (*b)
                b++;
            *b++ = '.', *b++ = (char)('0' + t % 10u), *b++ = ' ', *b++ = 's', *b = 0;
        }
    } else if (k == K_SYSYNC || k == K_SYLOOP) { /* (BLN-1: Play 2's) */
        static const char *const SY[EN_NSYS] = {"Off", "1/16", "8th", "Beat"}, *const LP[3] = {"1 bar", "2 bars", "4 bars"};
        const char *n = k == K_SYSYNC ? SY[(unsigned)v < EN_NSYS ? v : 0] : LP[(unsigned)v < 3u ? v : 1];
        while ((*b++ = *n++))
            ;
    } else if ((k >= K_SYCUT && k <= K_SYLEVEL) || k == K_SYENV || k == K_SYSUS) {
        if (!v && (k == K_SYDRIVE || k == K_SYCRUSH)) {
            const char *n = "Off";
            while ((*b++ = *n++))
                ;
            return;
        }
        itoa_u((uint32_t)(v < 0 ? 0 : v), b);
    } else if (k >= K_DUB && k <= K_SPACE) {     /* 0: the piece as it is; more or less of it, -100..+100 */
        if (v)
            *b++ = v < 0 ? '-' : '+';
        itoa_u((uint32_t)(v < 0 ? -v : v) * 2u, b);
    } else if (k == K_MODE) {
        const char *n = mode_name();
        while ((*b++ = *n++))
            ;
    } else if (k == K_KSHAPE) {
        static const char *const KN[5] = {"Four", "Ghost", "Half", "Drop", "One"};   /* (format 43: Drop) */
        const char *n = KN[(unsigned)v < 5u ? v : 4];
        while ((*b++ = *n++))
            ;
    } else if (k == K_WALK) {
        const char *n = EN_WALK_NAME[(unsigned)v < EN_NWALK ? v : 0];
        while ((*b++ = *n++))
            ;
    } else if (k == K_PLAY) {
        const char *n = v == 0 ? "Hold" : v == 1 ? "Loop" : "Walk";
        while ((*b++ = *n++))
            ;
    } else if (k == K_LOAD) {                    /* (at rest: the sets stored, "3 sets"; "None") */
        const uint32_t n = load_count();
        if (!n) {
            const char *z = "None";
            while ((*b++ = *z++))
                ;
            return;
        }
        itoa_u(n, b);
        while (*b)
            b++;
        {
            const char *z = n == 1u ? " set" : " sets";
            while ((*b++ = *z++))
                ;
        }
    } else if (k == K_STORE) {                   /* ("Set 3": the set it would store into) */
        b[0] = 'S', b[1] = 'e', b[2] = 't', b[3] = ' ', b[4] = (char)('1' + v), b[5] = 0;
    } else if (k == K_PAGES) {
        const char *n = v ? "All" : "Basic";
        while ((*b++ = *n++))
            ;
    } else if (k == K_VALUES) {
        const char *n = v ? "Always" : "Peek";
        while ((*b++ = *n++))
            ;
    } else if (k == K_CUES) {                    /* (step 7) */
        const char *n = v ? "On" : "Off";
        while ((*b++ = *n++))
            ;
    } else if (k >= K_SPITCH && k <= K_SECHO) {   /* (format 34: "+3", "1/8", "2.5 Hz", "12 st", "70") */
        en_sir_text(sir_page, k - K_SPITCH, v, b);
    } else if (k == K_TRANS) {
        const char *n = EN_TRANS_NAME[(unsigned)v < EN_NTRANS ? v : 0];
        while ((*b++ = *n++))
            ;
    } else if (k == K_DPIT) {                    /* (format 38) "+2", "0", "-2": semitones */
        if (v)
            *b++ = v < 0 ? '-' : '+';
        itoa_u((uint32_t)(v < 0 ? -v : v), b);
    } else if (k == K_DACC || k == K_DCHN || k == K_DSND) {   /* "On"; "Lane", "25%"; "Lane", "Dusty" */
        const char *n = k == K_DACC ? (v ? "On" : "Off") : !v ? "Lane" : k == K_DSND ? EN_KIT_NAME[(v - 1) % EN_NKIT] : 0;
        if (!n) {
            itoa_u(EN_DS_CH[v % EN_DS_NCH], b);
            while (*b)
                b++;
            *b++ = '%';
            *b = 0;
            return;
        }
        while ((*b++ = *n++))
            ;
    } else {
        b[0] = 0;
    }
}

static void set_mode(int m);
static void do_save(void)                       /* GLO held (Setup's KNOB 4, Save, till 1.5.0: the user's, gone) */
{
    const int rc = project_save();
    if (rc == 0) {
        ui.dirty = 0;
        say("SAVED", 0);
    } else if (rc == PLAT_FS_BUSY) {             /* (1.5.0: playing, no frame erased ahead; an erase only while stopped:
                                                  * autosave saves it then, still dirty) */
        warn("NOT SAVED YET", "SAVES WHEN STOPPED");
    } else if (rc == PLAT_FS_HELD) {             /* (1.5.0, step 4: a set coming in holds the store; autosave after) */
        warn("NOT SAVED YET", "A SET COMING IN");
    } else {
        warn("NOT SAVED", "FLASH ERROR");
    }
}
/* (format 47) Play turned to more bars: an empty new bar starts as a copy of the ones before it (2 bars: bar 1; 4 bars
 * from 2: bars 1 and 2), so the pattern plays on as it was until you change it; a bar with steps kept */
static void pat_grow(int was, int v)
{
    const int a = EN_DBARS(was) < 1 ? 1 : EN_DBARS(was), n = EN_DBARS(v);
    int b, d;
    for (b = a; b < n; b++) {
        for (d = 0; d < EN_NDRUM && !proj.par[EN_DPAT_W(d, b)]; d++)
            ;
        if (d < EN_NDRUM)
            continue;
        for (d = 0; d < EN_NDRUM; d++)
            knob_set(EN_DPAT_W(d, b), proj.par[EN_DPAT_W(d, b % a)]);
    }
}
static void knob_set(int k, int v)
{
    int lo, hi;
    if (k == K_CPU || k == K_NONE || k == K_LOAD || k == K_STORE)   /* (Load: load_turn's; Store: store_turn's) */
        return;
    cue_touch(k);                                /* (step 7) a cue riding it: yours from here */
    knob_range(k, &lo, &hi);
    v = v < lo ? lo : v > hi ? hi : v;
    if (v == knob_get(k))
        return;
    if (k >= K_SPITCH && k <= K_SECHO) {
        if (!mir.off)
            mir.sir |= 1u << (sir_page % EN_NSIR * EN_NSK + k - K_SPITCH);
    } else {
        mir_mark(k);
        mir_set(k == K_LEDS ? MIR_LEDS : k == K_VALUES || k == K_PAGES ? MIR_VALUES : k == K_TRANS ? MIR_TRANS : 0);
    }
    if (k < P_NPARAMS) {
        int was = proj.par[k];
        proj.par[k] = (int16_t)v;
        if (k == P_TEMPO)
            ui.tlive = 0, en_tempo_glide(v);     /* (BLN-1: the tempo on the go, glided while playing; the piece's own
                                                  * again, a carried one let go) */
        else
            en_set(k, v);
        if (k == P_PMODE && (was & EN_PLOOP) && !(v & EN_PLOOP))
            en_prog_rotate();                    /* (from Loop, by hand: the slot playing up to slot 1) */
        if (k == P_DMODE)
            pat_grow(was, v);
    } else if (k == K_LEDS) {
        proj.leds = (uint8_t)v;
    } else if (k == K_VALUES) {
        proj.values = (uint8_t)((proj.values & 2u) | (v ? 1u : 0u));
    } else if (k == K_PAGES) {
        proj.values = (uint8_t)((proj.values & 1u) | (v ? 2u : 0u));
    } else if (k >= K_SPITCH && k <= K_SECHO) {   /* (format 34) the siren held's: kept for its next tap or hold, saved;
                                                  * the tuned ones' Pitch and Depth a note of the key a click (not past
                                                  * 0: the notch) */
        const int sk = k - K_SPITCH, was = knob_get(k);
        int d = v - was, n = was;
        while (d) {
            const int m = en_sir_step(sir_page, sk, n, d > 0 ? 1 : -1);
            if ((was > 0 && m < 0) || (was < 0 && m > 0) || m == n) {
                n = (was > 0 && m < 0) || (was < 0 && m > 0) ? 0 : n;
                break;
            }
            n = m, d += d > 0 ? -1 : 1;
        }
        proj.sir[sir_page % EN_NSIR][sk] = (int8_t)n;
        en_sir_set(sir_page, sk, n);
    } else if (k == K_CUES) {
        proj.cues_off = (uint8_t)!v;             /* (step 7: the player follows, cue_tick) */
    } else if (k == K_TRANS) {
        proj.trans = (uint8_t)v;                 /* (the engine told by set_tick) */
    } else if (k == K_SLOT) {
        ui.slot = (uint8_t)v;
        return;                                  /* (only where the page looks: nothing saved) */
    } else if (k == K_CQ || k == K_CX) {
        slot_write(ui.slot);
        knob_set((k == K_CQ ? P_CQ0 : P_CX0) + ui.slot, v);
        if (k == K_CQ && !v) {                   /* Empty: a gap (the chord before it held) */
            knob_set(P_CR0 + ui.slot, 0);
            knob_set(P_CX0 + ui.slot, 0);
        }
        return;
    } else if (k == K_LANE) {
        ui.lane = (uint8_t)v;
        return;
    } else if (k == K_LCH) {
        knob_set(P_DCH0 + ui.lane, v);
        return;
    } else if (k >= K_DACC && k <= K_DSND) {     /* (format 38) the step held's own (the step on: pattern_touch) */
        step_put(k, v, 1);
        return;
    } else if (k >= K_DSPEAK && k <= K_DSLOCK) { /* (format 44) the stage's phrases, into the piece's P_DESC */
        const int16_t was = proj.par[P_DESC];    /* (as a step's: the new word made, the old back, then set) */
        int16_t nv;
        en_ds_put(proj.par, k - K_DSPEAK, v);
        nv = proj.par[P_DESC];
        proj.par[P_DESC] = was;
        knob_set(P_DESC, nv);
        return;
    } else if (k == K_FILTER) {                  /* (format 39, the user's: "on Q-Loop the filter at about 40 suits the
                                                  * piece") the DJ filter the piece's own (P_DJF): saved with it, set
                                                  * again as it's chosen; a cue's ride on it yours from here */
        cue.knobs[P_DJF >> 5] &= ~(1u << (P_DJF & 31));
        ui.mac[0] = (int8_t)v;
        knob_set(P_DJF, v);
        return;
    } else if (k >= K_FILTER && k <= K_DRIVE) {
        ui.mac[k - K_FILTER] = (int8_t)v;
        en_macro(k - K_FILTER, v);
        return;                                  /* (for playing: nothing saved) */
    } else if (k >= K_EQLO && k <= K_EQHI) {     /* (BLN-1, Ugo's: the master EQ, for playing: nothing saved) */
        ui.eq[k - K_EQLO] = (int8_t)v;
        en_eq(k - K_EQLO, v);
        return;
    } else if (k >= K_SYVOICE && k <= K_SYREL) {   /* (BLN-1, Ugo's: the Play page's synth, nothing saved) */
        ui.syn[k - K_SYVOICE] = (int8_t)v;
        en_synth(k - K_SYVOICE, k == K_SYLEVEL ? syn_level() : v);
        return;
    } else if (k == K_MODE) {                    /* (the knob: the place in MODE_ORDER) */
        set_mode(MODE_ORDER[v]);
        return;
    } else if (k == K_KSHAPE) {                  /* (the kick's shape: P_KDENS 25 .. 100; format 43, Drop its own) */
        static const int16_t KV[5] = {100, 75, 50, EN_KDROP, 25};
        knob_set(P_KDENS, KV[(unsigned)v < 5u ? v : 0]);
        return;
    } else if (k == K_PLAY) {                    /* (the walk's character kept) */
        knob_set(P_PMODE, (proj.par[P_PMODE] & 3) | (v == 0 ? EN_PLOOP | EN_PHOLD : v == 1 ? EN_PLOOP : 0));
        if (v == 2 && !en_drift_bars(proj.par[P_DRIFT]))   /* (BLN-1: Walk with the Chord page's Change on Hold
                                                  * would never move: 8 bars) */
            knob_set(P_DRIFT, 2);
        return;
    } else if (k == K_WALK) {                    /* (Loop kept; its chords walked again at once, as ALGORITHM does) */
        knob_set(P_PMODE, (proj.par[P_PMODE] & (EN_PLOOP | EN_PHOLD)) | v);
        en_prog_rewalk();
        return;
    }
    mark_dirty();
}

/* (BLN-1, Ugo 2026-12-15) BLN Web Studio's Live (setwire.c's PARAM): each value as a knob turned to it on the piece
 * playing (a parameter), or a siren's or sound key's knob; no card, no voice: the Studio is where they're turned */
static void studio_live(void)
{
    int k, v, n = 0;
    mir.off = 1;                                 /* (the Studio's own: not told back) */
    while (n++ < (int)SXW_PQ && sxw_param_take(&k, &v)) {
        if (k < P_NPARAMS) {
            knob_set(k, v);
        } else if (k >= 0x8000 && k < 0x8000 + EN_NSIR * EN_NSK) {
            const int s = (k - 0x8000) / EN_NSK, kk = (k - 0x8000) % EN_NSK;
            int lo, hi;
            en_sir_range(s, kk, &lo, &hi);
            v = v < lo ? lo : v > hi ? hi : v;
            if (proj.sir[s][kk] != v) {
                proj.sir[s][kk] = (int8_t)v;
                en_sir_set(s, kk, v);
                mark_dirty();
            }
        }
    }
    mir.off = 0;
}

/* knob acceleration by speed (X0X's): a few clicks are one step each however quick, so small
 * corrections stay exact; a longer quick turn speeds up to 8 a detent, so half a turn sweeps 0-100.
 * Small ranges never accelerate. */
static uint8_t accel_off;              /* the host simulator's "spin": exact steps */
static int32_t accel(int role, int32_t s, int range)
{
    uint32_t now = plat_ms(), dt = now - ui.enc_t[role], a = (uint32_t)(s < 0 ? -s : s), m;
    ui.enc_t[role] = now;
    if (!a)
        return s;
    if (a > 1)
        dt /= a;                                      /* per detent */
    ui.enc_run[role] = (uint8_t)(dt < 60u ? (ui.enc_run[role] + a > 255u ? 255u : ui.enc_run[role] + a) : a);
    if (range <= 24 || accel_off || ui.enc_run[role] < 4u)
        return s;
    m = dt < 12u ? 8u : dt < 25u ? 5u : dt < 45u ? 3u : 1u;
    if (range < 100 && m > 3u)
        m = 3u;
    return s * (int32_t)m;
}

static void turn(int role, int k, int32_t e)
{
    int lo, hi;
    if (!e || k == K_NONE || k == K_CPU || k == K_LOAD || k == K_STORE)
        return;
    knob_range(k, &lo, &hi);
    if (hi - lo < 10 && !accel_off) {            /* (1.4.0, the user's) a switch: one position a click, the encoder's
                                                  * double counts (a click read as two) within 35 ms as one */
        static uint32_t sw_t[16];
        const uint32_t now = plat_ms();
        if (now - sw_t[role & 15] < 35u)
            return;
        sw_t[role & 15] = now;
        knob_set(k, knob_get(k) + (e > 0 ? 1 : -1));
        return;
    }
    if (lo < 0 && hi > 0 && hi - lo >= 10) {     /* (1.3.0) a centred knob: a notch at 0, three clicks to leave it */
#define NOTCH 2                                  /* (the clicks out of 0 held back) */
        static int8_t held[16];
        static uint32_t held_t[16];
        int v = knob_get(k), n, r = role & 15;
        if (v == 0) {                            /* (clicks out of 0 held back, NOTCH of them, one way, within 3 s of
                                                  * each other: a slow ride, a click a second, leaves it; a stray one
                                                  * doesn't) */
            int32_t a = e > 0 ? e : -e, dir = e > 0 ? 1 : -1;
            if (plat_ms() - held_t[r] > 3000u || (held[r] > 0) != (dir > 0))
                held[r] = 0;
            held_t[r] = plat_ms();
            while (a > 0 && (held[r] > 0 ? held[r] : -held[r]) < NOTCH)
                held[r] = (int8_t)(held[r] + dir), a--;
            if (!a)
                return;
            e = dir * a;
            held[r] = 0;
        }
        n = v + accel(role, e, hi - lo);
        knob_set(k, (v > 0 && n < 0) || (v < 0 && n > 0) ? 0 : n);   /* (and it stops at 0 on the way through) */
        return;
    }
    knob_set(k, knob_get(k) + accel(role, e, hi - lo));
}

/* ------------------------------------------------------------- the pool --- */
static void toggle_note(int pc)                 /* a key: its note in or out of the scale */
{
    int rel = (pc - proj.par[P_ROOT] + 12) % 12;
    uint32_t p = proj.pool ^ (1u << rel);
    if (rel == 0) {
        warn("THE ROOT STAYS", "(HOME, KEY)");
        return;
    }
    if (pool_count(p) < 3) {
        warn("3 NOTES", "AT LEAST");
        return;
    }
    proj.pool = (uint16_t)p;
    mir_set(MIR_POOL);
    en_pool(p);
    say(p >> rel & 1u ? "ADDED" : "REMOVED", EN_NOTE_NAME[pc]);
    mark_dirty();
}

static void set_mode(int m)
{
    m = (m % EN_NMODES + EN_NMODES) % EN_NMODES;
    proj.par[P_MODE] = (int16_t)m;
    proj.pool = EN_MODE_POOL[m];
    mir_mark(P_MODE), mir_set(MIR_POOL);
    en_set(P_MODE, m);
    en_pool(proj.pool);
    say("MODE", EN_MODE_NAME[m]);
    mark_dirty();
}

/* the voices: ALGORITHM on a layer's page steps through that layer's (round: after the last, the first) */
static int view_voice(int v)
{
    v = page_of(v);
    return v == V_CHORD ? P_CVOICE : v == V_TEXTURE ? P_PVOICE : v == V_BASS ? P_BVOICE : v == V_DRUMS ? P_KIT : -1;
}
static void set_voice(int p, int v)
{
    const en_param_t *pi = en_param_info(p);
    char t[12];
    int n = pi->hi - pi->lo + 1;
    v = ((v - pi->lo) % n + n) % n + pi->lo;
    proj.par[p] = (int16_t)v;
    mir_mark(p);
    en_set(p, v);
    if (p == P_KIT && proj.par[P_DSND]) {        /* (format 38, the user's) the whole kit: every lane its sound again */
        proj.par[P_DSND] = 0;
        mir_mark(P_DSND);
        en_set(P_DSND, 0);
    }
    en_param_text(p, v, t);
    say_name(p == P_KIT ? "KIT" : "VOICE", t);
    mark_dirty();
}

/* (BLN-1, Ugo's: "the transition between presets is clumsy and random") the blend: PRESETS turned while playing
 * cues the piece (the header's tag orange, its name) and hands it over a part at a time from the next phrase's
 * downbeat (two bars away at the least), as a DJ mixes one record into the next, over eight bars. All of it here, in
 * the app: the engine's own commands, sent at their bar (a sixteenth ahead, its queue takes them by then).
 *   the cue on       the tempo glides to the new piece's (2 BPM a second, the Key page's)
 *   4 bars before    the old chord's filter closes (its Cutoff to -30, its strip's filter to a low-pass), and the
 *                    pings', to bar 4; the pings out over bars 2-4, the chord over bar 3-4, its echo send pushed
 *                    (to 100) from bar 2; the echo held (REC's dub hold) from bar 3's half to bar 6, so the old
 *                    harmony rings on in it over the bass's swap, the echo's new time taken as it lets go
 *   the downbeat     the new drums and noise: the kit, the kick, the hats, their patterns, the noise (faded in
 *                    over 4 bars); the old bass, chord and pings play on over them
 *   bar 4            the bass swapped on its downbeat, as a DJ swaps the low EQ; the key, the space, the rest of the
 *                    piece with it (the piece now the new one, its loops grown); its chord and pings held silent
 *   bars 6-8         its chord in at bar 6 and its pings at 7, each a bar, through a high-pass opening to their own
 * Resting, a turn changes the piece at once, as ever. A turn back to the piece playing, before the downbeat, calls
 * the blend off */
/* (BLN-1, Ugo's: "the set is made to dance") a piece changed while playing never slows the music down: a slower
 * piece plays on at the tempo playing now (ui.tlive; its own value, saved, as it was: the Key page's Tempo or OCT on
 * the Arrangement page take it from there), till the music stops. A faster one glides up to its own. Changed at
 * rest: its own */
static int tempo_now(void) { return ui.tlive ? ui.tlive : proj.par[P_TEMPO]; }
static int16_t carry_from;                       /* (a cut's spin: its tempo before, else 0: the tempo now) */
static int tempo_carry(int to)
{
    const int t = proj.slot[to].par[P_TEMPO], c = carry_from ? carry_from : tempo_now();
    return c > t ? c : t;
}
static void tempo_live(int t)                    /* (the piece just taken: t its tempo now) */
{
    ui.tlive = (int16_t)(t != proj.par[P_TEMPO] ? t : 0);
}
enum { BL_OFF, BL_CUED, BL_DRUMS, BL_IN };
enum { BL_RCCUT, BL_RCLOW, BL_RPLOW, BL_RCHORD, BL_RPINGS, BL_RNOISE, BL_RCECHO, BL_NR };
static const uint8_t BL_RP[BL_NR] = {P_CCUT, P_CLOW, P_PLOW, P_CHORD, P_PINGS, P_CRACKLE, P_CECHO};
#define BL_BAR 16u                               /* (en_bars counts sixteenths) */
static int bl_drum(int p)                        /* the drums' and the noise's: in on the downbeat */
{
    return p == P_DRUMS || p == P_HITS || p == P_SWING || p == P_HATS || p == P_DUCK || p == P_CRACKLE ||
           p == P_KIT || (p >= P_KTUNE && p <= P_HTONE) || (p >= P_DPAT0 && p <= P_DMODE) ||
           (p >= P_NCOL && p <= P_NCHAR) || p == P_HATSLVL || p == P_KDENS || p == P_NTUNE ||
           (p >= P_NWIDTH && p <= P_RUMBLE) || p == P_NLRATE || p == P_NLWAVE || p == P_NLWALK || p == P_DVARY ||
           p == P_NVARY || p == P_DECHO || p == P_DPLATE || p == P_DLOW || p == P_NLOW || (p >= P_KLVL && p <= P_NLDEST) ||
           p == P_NLTRIM || (p >= P_DSND && p < P_DSTEP0 + EN_DSTEP_W) || (p >= P_NGTGT && p <= P_NGSPAN) ||
           (p >= P_DPATB0 && p < P_NOTE0);   /* (format 47: bars 2 to 4; 48: the notes not drums) */
}
static int bl_wrap(int i) { return (i % NPIECES + NPIECES) % NPIECES; }
static float bl_x(uint32_t s, uint32_t a, uint32_t b)   /* how far from a to b (sixteenths), 0..1 */
{
    return s <= a ? 0.0f : s >= b ? 1.0f : (float)(s - a) / (float)(b - a);
}
static uint32_t bl_now(void) { return en_bars + ui.bl_o; }   /* the blend's clock */
static void bl_send(int r, float v)              /* a ramped value, sent when it moves */
{
    const int i = (int)(v < 0.0f ? v - 0.5f : v + 0.5f);
    if (i != ui.bl_sent[r]) {
        ui.bl_sent[r] = (int8_t)i;
        en_set(BL_RP[r], i);
    }
}
static void bl_ramps(void)                       /* the values ramped, as far as the blend is */
{
    const uint32_t s = bl_now(), h = ui.bl_h;
    const int16_t *o = proj.par;                 /* (before bar 4 the old piece's; after, the new one's) */
    if (ui.bl_st == BL_IN) {
        const float c = bl_x(s, h + 6u * BL_BAR, h + 7u * BL_BAR), p = bl_x(s, h + 7u * BL_BAR, h + 8u * BL_BAR);
        bl_send(BL_RCHORD, c * (float)o[P_CHORD]);
        bl_send(BL_RPINGS, p * (float)o[P_PINGS]);
        bl_send(BL_RCLOW, 50.0f + bl_x(s, h + 6u * BL_BAR, h + 8u * BL_BAR) * (float)(o[P_CLOW] - 50));
        bl_send(BL_RPLOW, 50.0f + p * (float)(o[P_PLOW] - 50));
        return;
    }
    {
        const uint32_t a = ui.bl_c0 > h - 4u * BL_BAR ? ui.bl_c0 : h - 4u * BL_BAR, b = h + 4u * BL_BAR;
        const float x = bl_x(s, a, b);
        bl_send(BL_RCCUT, (float)o[P_CCUT] + x * x * (float)(-30 - o[P_CCUT]));
        bl_send(BL_RCLOW, (float)o[P_CLOW] + x * (float)(-30 - o[P_CLOW]));
        bl_send(BL_RPLOW, (float)o[P_PLOW] + x * (float)(-50 - o[P_PLOW]));
        bl_send(BL_RCHORD, (1.0f - bl_x(s, h + 3u * BL_BAR, b)) * (float)o[P_CHORD]);
        bl_send(BL_RPINGS, (1.0f - bl_x(s, h + 2u * BL_BAR, b)) * (float)o[P_PINGS]);
        bl_send(BL_RCECHO, (float)o[P_CECHO] + bl_x(s, h + 2u * BL_BAR, b) * (float)(100 - o[P_CECHO]));
        if (ui.bl_st == BL_DRUMS)
            bl_send(BL_RNOISE, bl_x(s, h, b) * (float)proj.slot[ui.bl_to].par[P_CRACKLE]);
    }
}
static void bl_sent_now(void)                    /* the ramped values as the engine has them: the piece's own */
{
    int r;
    for (r = 0; r < BL_NR; r++)
        ui.bl_sent[r] = (int8_t)proj.par[BL_RP[r]];
}
static void bl_cue(int to)                       /* cued (again): the downbeat, the tempo's glide */
{
    const uint32_t s = en_bars;
    if (ui.bl_st == BL_OFF) {
        ui.bl_h = (s / (8u * BL_BAR) + 1u) * 8u * BL_BAR;
        if (ui.bl_h - s < 2u * BL_BAR)           /* (two bars at the least: the old chord's filter, the glide) */
            ui.bl_h += 8u * BL_BAR;
        if (en_song_ph == EN_SG_OUTRO && en_song_be * BL_BAR > s && en_song_be * BL_BAR < ui.bl_h)
            ui.bl_h = en_song_be * BL_BAR;       /* (Song, Set: no later than the song's end, where the music stops) */
        ui.bl_c0 = s, ui.bl_o = 0u;
        bl_sent_now();
        ui.bl_st = BL_CUED;
    }
    ui.bl_to = (int8_t)to, ui.bl_from = (int8_t)proj.piece;
    en_tempo_glide(tempo_carry(to));
    say_as("NEXT", piece_name(to), ANN_NOW);
    ui.msg_until = 0;                            /* (the header shows it on its way: draw_move) */
    card_show("NEXT", piece_name(to), K_ACC, 0);
}
static void bl_unhold(void)                      /* (the echo the blend held, let go) */
{
    if (ui.bl_frz)
        en_freeze(0);
    ui.bl_frz = 0;
}
static void bl_off(void)                         /* called off before the downbeat: the old piece as it was */
{
    int r;
    for (r = 0; r < BL_NR; r++)
        en_set(BL_RP[r], proj.par[BL_RP[r]]);
    en_tempo_glide(tempo_now());
    ui.bl_st = BL_OFF, ui.bl_to = ui.bl_nx = -1;
}
static void set_piece(int i);
static void blend_finish(void)                  /* a blend cued called off; one under way done at once */
{
    if (ui.bl_st == BL_CUED) {
        bl_off();
    } else if (ui.bl_st != BL_OFF) {
        const int to = ui.bl_to;
        bl_unhold();
        ui.bl_st = BL_OFF, ui.bl_to = ui.bl_nx = -1;
        if (proj.piece != to)
            project_piece(to);
    }
}
static void piece_now(int to)                    /* piece `to` at once, a cut */
{
    set_piece(to);
    if (en_playing && proj.par[P_SMODE])         /* (Song, Set: its song from its intro, on the next bar) */
        en_song_top(0);
    carry_from = 0;
}
static void preset_turn(int e, int cut)          /* PRESETS turned (cut: HOME held) */
{
    ui.pk_to = -1;
    if (!en_playing || en_tr_cue || cut) {       /* (resting, a Set's own hand-over on its way, or HOME held: at once,
                                                  * as ever; a blend under way finished at once first) */
        blend_finish();
        if (cut && en_playing) {                 /* (a spin: the clicks a second apart at most, from the tempo before) */
            const uint32_t now = plat_ms();
            if (now - ui.cut_t > 1000u || !ui.cut_t)
                ui.cut_base = (int16_t)tempo_now();
            ui.cut_t = now;
            carry_from = ui.cut_base;
        }
        piece_now(proj.piece + e);
        return;
    }
    if (ui.bl_st == BL_OFF) {
        bl_cue(bl_wrap(proj.piece + e));
    } else if (ui.bl_st == BL_CUED) {
        const int to = bl_wrap(ui.bl_to + e);
        if (to == proj.piece) {
            bl_off();
            say_as("PIECE", piece_name(proj.piece), ANN_NOW);
        } else {
            bl_cue(to);
        }
    } else {                                     /* (blending: the one after, cued at its end) */
        ui.bl_nx = (int8_t)bl_wrap((ui.bl_nx >= 0 ? ui.bl_nx : ui.bl_to) + e);
        say_as("NEXT", piece_name(ui.bl_nx), ANN_NOW);
    }
}
/* (BLN-1, Ugo 2026-12-23: "GLO method just moves to the next song after 3 seconds. This should help live performance with
 * mixer") a piece picked on the Set page or with GLO held: at rest at once; playing, a cut PICK_MS after the last click,
 * no blend; turned back to the one playing, nothing. A blend cued before it is called off */
#define PICK_MS 3000u
static void piece_pick(int e)
{
    int from = ui.pk_to >= 0 ? ui.pk_to : ui.bl_st != BL_OFF ? ui.bl_to : proj.piece;
    if (!en_playing) {
        preset_turn(e, 0);
        return;
    }
    if (ui.bl_st == BL_CUED)
        bl_off();
    from = bl_wrap(from + e);
    if (from == (ui.bl_st != BL_OFF ? ui.bl_to : proj.piece)) {
        ui.pk_to = -1;
        say_as("PIECE", piece_name(from), ANN_NOW);
        return;
    }
    ui.pk_to = (int8_t)from, ui.pk_t = plat_ms();
    say_as("NEXT", piece_name(from), ANN_NOW);
    ui.msg_until = 0;
    card_show("NEXT", piece_name(from), K_ACC, 0);
}
static void pick_tick(void)
{
    const int to = ui.pk_to;
    if (to < 0 || (en_playing && plat_ms() - ui.pk_t < PICK_MS))
        return;                                  /* (the music stopped: at once, for PLAY to start it) */
    ui.pk_to = -1;
    blend_finish();
    if (to != proj.piece)
        piece_now(to);
}
static void blend_tick(void)
{
    uint32_t s;
    int p;
    if (ui.bl_st == BL_DRUMS && !ui.bl_o && en_playing && en_bars + 2u * BL_BAR < ui.bl_h)
        ui.bl_o = ui.bl_h;                       /* (the new song's top, on the downbeat: en_bars from 0) */
    s = bl_now();
    if (!en_playing && ui.tlive) {               /* (the music stopped: a carried tempo let go, the piece's own) */
        ui.tlive = 0;
        en_set(P_TEMPO, proj.par[P_TEMPO]);
    }
    if (ui.bl_st == BL_OFF)
        return;
    if (!en_playing || en_tr_cue) {              /* (stopped, or a Set's hand-over: the blend done at once) */
        const int to = ui.bl_to, st = ui.bl_st;
        bl_unhold();
        if (st == BL_CUED) {
            bl_off();
        } else {
            ui.bl_st = BL_OFF, ui.bl_to = ui.bl_nx = -1;
            if (st == BL_DRUMS)
                set_piece(to);
            else {
                project_apply();
                if (ui.tlive)
                    en_set(P_TEMPO, ui.tlive);
            }
        }
        return;
    }
    if (ui.bl_st == BL_CUED && s + 1u >= ui.bl_h) {   /* (the downbeat's sixteenth before: the new drums, the noise) */
        const int16_t *n = proj.slot[ui.bl_to].par;
        if (n[P_SMODE]) {                        /* (Song, Set: its song from its intro on the downbeat, its own shape) */
            en_song_top(1);
            for (p = P_SINTRO; p <= P_SKIND; p++)
                en_set(p, n[p]);
        }
        en_set(P_SMODE, n[P_SMODE]);             /* (its own Mode from here: an old song's end never stops it) */
        for (p = 0; p < P_NPARAMS; p++)
            if (bl_drum(p) && p != P_CRACKLE)
                en_set(p, n[p]);
        ui.bl_st = BL_DRUMS;
    } else if (ui.bl_st == BL_DRUMS && !ui.bl_frz && !en_frozen && s >= ui.bl_h + 3u * BL_BAR + BL_BAR / 2u &&
               s + 1u < ui.bl_h + 4u * BL_BAR) {   /* (bar 3's half: the echo held, the old chord's last in it) */
        en_freeze(1);
        ui.bl_frz = 1;
    } else if (ui.bl_st == BL_DRUMS && s + 1u >= ui.bl_h + 4u * BL_BAR) {   /* (bar 4: the bass, the key, the rest) */
        const slot_t *sl;
        const int tp = tempo_carry(ui.bl_to);
        en_set(P_CRACKLE, proj.slot[ui.bl_to].par[P_CRACKLE]);
        project_piece(ui.bl_to);
        tempo_live(tp);                          /* (glided to, as at the cue; never sent, below) */
        en_tempo_glide(tp);
        sl = &proj.slot[proj.piece];
        for (p = 0; p < P_NPARAMS; p++)
            if (!bl_drum(p) && p != P_TEMPO && p != P_CHORD && p != P_PINGS && p != P_CLOW && p != P_PLOW &&
                (p != P_ETIME || !ui.bl_frz))   /* (the echo held: its time as it lets go) */
                en_set(p, proj.par[p]);
        en_set(P_CHORD, 0), en_set(P_PINGS, 0), en_set(P_CLOW, 50), en_set(P_PLOW, 50);
        ui.bl_sent[BL_RCHORD] = ui.bl_sent[BL_RPINGS] = 0, ui.bl_sent[BL_RCLOW] = ui.bl_sent[BL_RPLOW] = 50;
        en_pool(proj.pool);
        en_pings(sl->pings_ok ? sl->pings : 0);
        en_seed(plat_ms());
        en_regrow();
        ui.prog_from = en_queue_w();
        ui.bl_st = BL_IN;
        say_as("PIECE", piece_name(proj.piece), 0);
        sp_piece();
        mark_dirty();
    } else if (ui.bl_st == BL_IN && ui.bl_frz && s >= ui.bl_h + 6u * BL_BAR) {   /* (bar 6: the echo let go) */
        en_freeze(0);
        en_set(P_ETIME, proj.par[P_ETIME]);
        ui.bl_frz = 0;
    } else if (ui.bl_st == BL_IN && s >= ui.bl_h + 8u * BL_BAR) {   /* (done: the piece's own values) */
        const int nx = ui.bl_nx;
        for (p = 0; p < BL_NR; p++)
            en_set(BL_RP[p], proj.par[BL_RP[p]]);
        ui.bl_st = BL_OFF, ui.bl_to = ui.bl_nx = -1;
        if (nx >= 0 && nx != proj.piece)
            bl_cue(nx);
        return;
    }
    bl_ramps();
}

static void set_piece(int i)                    /* the piece playing kept as it is; piece i as it was left */
{
    const int tp = en_playing ? tempo_carry(bl_wrap(i)) : 0;   /* (playing: never slower) */
    project_piece(i);
    project_apply();
    tempo_live(tp ? tp : proj.par[P_TEMPO]);
    if (ui.tlive)
        en_set(P_TEMPO, ui.tlive);
    en_seed(plat_ms());
    en_regrow();
    ui.prog_from = en_queue_w();
    say_as("PIECE", piece_name(proj.piece), 0);
    sp_piece();                                  /* a screen reader: the piece with its key and tempo */
    mark_dirty();
}

/* ----------------------------------------------------------- PERFORM --- */
/* SEL's mode, on the keys from F3 up (1.4.0, the user's: six parts, the noise its own key; an empty white key between
 * the parts and the moves, to tell them apart; the Mix, white 6 held, gone: each part's Level its strip's. The moves
 * rethought: a throw a part, on its black key held; the whites after the gap the global moves, then five of the
 * grid's effects):
 *   white 1-7    the parts, a tap each: muted and back, their levels kept (chord, synth, pings, bass, kick, hats,
 *                noise: the mutes OCT- + OCT+ make on a layer's page, the same); held, the part's channel strip on the
 *                knobs. White 2 (PERF_SYNKEY; Ugo's, 2026-12-22: after the chord) the Play synth, its own mute and its
 *                own knobs (SP_SYN)
 *   black 1-5    the chord (F#3), the pings, the bass (A#3), the kick (C#4), the hats (D#4) (Ugo's, 2026-12-22: the
 *                kick before the hats, as the whites; the noise none). A tap: soloed and back (more than one: they
 *                play together; the rest muted); held: that part thrown into the echo while held (the chord every stab
 *                thrown; the others their echo send pushed, a little more feedback), the tails left to ring. The
 *                chord's twice, quickly, while the Play synth is on: the synth thrown, till let go, a beat at least
 *                (syth_*; the chord's own throw: the synth has the chord's voices)
 *   white 8      (BLN-1) held: the master EQ (PERF_EQKEY)
 *   white 9-12   the global moves, held as long as the key is: the echo pushed (all in, feeding back; first, Ugo's
 *                2026-12-15), the filter pushed open, pushed shut, the floor dropped (the kick and the bass out)
 *   white 13-16  four effects, held as long as the key is: Riser (a noise sweeping up, louder as it climbs), the
 *                False stop (Ugo's, 2026-12-22, Freeze's key: silence while held, all back on the beat), Wash (the dry down, all into the echo and the plate), Stutter (Ugo's: four, 2026-12-22, Wash on
 *                Pump's key; Pump and Time x2 for the cues alone)
 *   black 8      (the user's) the dub siren Wail (A#4), tuned to the key, into the echo. A tap: a short one, about a
 *                bar, played to its end; held past a third of a second: the slow one, from where it is, looping till
 *                let go (then it fades, the echo ringing on). (Format 34) held, its own page (V_SIREN): the knobs its
 *                Pitch, Rate, Depth and Echo while held, kept for its next tap or hold (proj.sir)
 *   black 9-11   (BLN-1, Ugo's 2026-12-14) the sound keys U1-U3 (C#5, D#5, F#5; Whoop, Hi-lo and the Laser's
 *                before): a sound each (Squelch, Steam, Boom by default), locked to the groove: a tap arms
 *                it (blinking) and it strikes on its next Sync point; held, on every one till let go, its page
 *                (V_SIREN, "SOUND KEY") the knobs Sound, Pitch, Sync, Echo (proj.sir rows 1-3)
 * Each key that does something is lit: a part while it sounds, a solo (blinking while on), a move, an effect, a
 * throw, a siren (dark while held, or sounding). (BLN-1) black 6 (F#4) the Drop (held: the outro), black 7 (G#4)
 * Gate, held as long as the key is (the REC grid's, retired); MIDI notes in still change the scale */
#define PERF_NP 6                                /* the parts: 0..5; the moves 6..9; the effects 10..13; the blacks 14..18 */
#define PERF_NM 4
#define PERF_NF 4                                /* (BLN-1, Ugo 2026-12-22: four; Gate, black 7 before: a scene key, S2) */
#define PERF_NB 5
#define PERF_N (PERF_NP + PERF_NM + PERF_NF + PERF_NB)
#define PERF_F0 (PERF_NP + PERF_NM)
#define PERF_B0 (PERF_F0 + PERF_NF)
static const uint8_t STEP_KEY[16] = {0, 2, 4, 6, 7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 26};   /* the white keys */
static const uint8_t PERF_KEY[PERF_N] = {0, 4, 6, 7, 9, 11,          /* white 1, 3-7: the parts (white 2 the synth) */
                                         16, 18, 19, 14,             /* white 10-12: the moves (Open, Shut, Cut); white 9:
                                                                      * Echo (Ugo's, 2026-12-15: the moves together) */
                                         21, 23, 24, 26,             /* white 13-16: the effects */
                                         1, 3, 5, 8, 10};            /* black 1-5: the parts' solos and throws */
static const char *const PERF_NAME[PERF_N] = {"CHORD", "PINGS", "BASS", "KICK", "HATS", "NOISE", "OPEN", "SHUT", "CUT",
                                              "ECHO", "RISER", "FALSE STOP", "WASH", "STUTTER", "CHORD",
                                              "PINGS", "BASS", "KICK", "HATS"};
static const uint16_t PERF_MBIT[PERF_NM] = {EN_PF_OPEN, EN_PF_CLOSE, EN_PF_KICKDROP, EN_PF_ECHO};
static const uint8_t PERF_FX[PERF_NF] = {EN_FX_RISER, EN_FX_STOP, EN_FX_WASH, EN_FX_STUTTER};
static const uint8_t PERF_BPART[PERF_NB] = {0, 1, 2, 3, 4};   /* each black key's part (EN_M_* bit) */
static const uint16_t PERF_BTHR[PERF_NB] = {EN_PF_THROW, EN_PF_PTHROW, EN_PF_BTHROW, EN_PF_KTHROW, EN_PF_HATTHROW};
static const char *const PERF_THRNAME[PERF_NB] = {"CHORD THROW", "PINGS THROW", "BASS THROW", "KICK THROW", "HATS THROW"};
static const char *const PERF_THRWHAT[PERF_NB] = {"every stab into the echo", "the pings into the echo",
                                                  "the bass into the echo", "the kick into the echo",
                                                  "the hats into the echo"};
#define PERF_NS 3                                /* (BLN-1) the sound keys U1-U3, black 9-11 (EN_SIR_U1.., key i siren i + 1;
                                                  * the Wail's key, black 8, S3 now: the Wail for the cues alone) */
static const uint8_t PERF_SKEY[PERF_NS] = {20, 22, 25};   /* (C#5, D#5, F#5) */
static const char *const PERF_SNAME[EN_NSIR] = {"WAIL", "U1", "U2", "U3"};
/* (BLN-1, Ugo's, 2026-12-14/15: movements, called scenes since 2026-12-22, S1-S3) black 6-8 (F#4, G#4, A#4; the Drop's, Gate's and the Wail's keys before),
 * S1-S3: each a movement (amb.h's en_move: a short arrangement of the piece's layers). S1 the Drop: the piece's four
 * (en_mv_drop, by its recipe), the one picked holding S1 and tapping white 1-4 (proj.values bits 2-3, global); S2
 * Tunnel, S3 Rebuild (Ugo, 2026-12-22; Gate before, an effect for the cues alone now). A tap arms it (blinking; again: on to its last block, again: off); S1
 * held DKEY_HOLD alone, the outro */
#define PERF_NMK 3
static const uint8_t PERF_MKEY[PERF_NMK] = {13, 15, 17};
static int drop_pick_now(void) { return proj.values >> 2 & 3u; }
static int mkey_move(int m)                      /* the movement M m + 1 plays (EN_MV_*) */
{
    return m == 0 ? en_mv_drop(piece_recipe(proj.piece), drop_pick_now()) : m == 1 ? EN_MV_TUNNEL : EN_MV_REBUILD;
}
static int mkey_state(void)                      /* the movement on: 0 none, 1 armed, 2 playing, 3 the bar it lands */
{
    return en_mv_state ? en_mv_state : en_cl_state;   /* (Slam: the Drop's own) */
}
static const char *const PERF_STAP[EN_NSIR] = {"one bar", "on its next Sync point", "on its next Sync point",
                                               "on its next Sync point"};
static const char *const PERF_SHOLD[EN_NSIR] = {"held: slow wails", "held: on every Sync point",
                                                "held: on every Sync point", "held: on every Sync point"};   /* (format
                                                  * 34: the Wail's rate the knobs'; BLN-1, the sound keys' cards:
                                                  * uk_card) */
static const char *uk_card(int s, int held)      /* (BLN-1) a sound key's card: "Tom, on the next beat" */
{
    static const char *const W[EN_NUY] = {"1/16", "8th", "beat", "bar"};
    static char b[40];
    const char *a = EN_US_NAME[en_sir_eff(s, EN_UK_SOUND, proj.sir[s % EN_NSIR][EN_UK_SOUND])], *w;
    int i = 0;
    while (*a && i < 20)
        b[i++] = *a++;
    for (a = held ? ", every " : ", on the next ", w = W[en_sir_eff(s, EN_UK_SYNC, proj.sir[s % EN_NSIR][EN_UK_SYNC])];
         *a; )
        b[i++] = *a++;
    while (*w)
        b[i++] = *w++;
    b[i] = 0;
    return b;
}
#define DKEY_HOLD 500u                           /* (BLN-1, UX plan) the Drop key held this long: the outro */
static void outro_call(void)                     /* (1.4.0, the user's) the outro from the next phrase, in any Song mode;
                                                  * again, in it or while it waits: back to the main (HOME held + PLAY;
                                                  * BLN-1, UX plan: the Drop key held too) */
{
    const int back = (en_song_ph == EN_SG_OUTRO || en_song_ask) && !en_tr_cue;   /* (as the engine has it: in it, or
                                                  * asked by hand; a planned one near is only kept: OUTRO) */
    if (!en_playing || en_tr_cue)                /* (a Transition's cue: the next piece set, nothing to call) */
        return;
    en_outro();
    say("OUTRO", back ? "OFF" : "NEXT PHRASE");
    card_show(back ? "BACK TO THE MAIN" : "OUTRO", back ? "the outro left" : "from the next phrase", K_ACC, 0);
}
static void mv_upper(const char *a, char *b)     /* "Fake-Out" as the screen's head: "FAKE-OUT" */
{
    int i;
    for (i = 0; a[i] && i < 15; i++)
        b[i] = a[i] >= 'a' && a[i] <= 'z' ? (char)(a[i] - 32) : a[i];
    b[i] = 0;
}
static void drop_pick(int i)                     /* (BLN-1, movements) S1 held + white i + 1: Drop i + 1 */
{
    static char h[8], w[40];
    char u[16];
    const int m = en_mv_drop(piece_recipe(proj.piece), i), n = en_mv_bars(m);
    proj.values = (uint8_t)((proj.values & ~0x0Cu) | (unsigned)i << 2);
    mir_set(MIR_VALUES);
    ui.mkey_used = 1;
    h[0] = 'D', h[1] = 'R', h[2] = 'O', h[3] = 'P', h[4] = ' ', h[5] = (char)('1' + i), h[6] = 0;
    mv_upper(EN_MV_NAME[m], u);
    say(h, u);
    {
        const char *a = EN_MV_NAME[m];
        int k = 0;
        while (*a && k < 20)
            w[k++] = *a++;
        w[k++] = ',', w[k++] = ' ';
        if (n >= 10)
            w[k++] = (char)('0' + n / 10);
        w[k++] = (char)('0' + n % 10);
        for (a = " bars"; *a; )
            w[k++] = *a++;
        w[k] = 0;
    }
    card_show(h, w, K_FROST, 0);
}
static void mkey_fire(int i)                     /* a scene key tapped: its movement armed, on to its end, or off */
{
    const int m = mkey_move(i);
    char h[4], u[16];
    h[0] = 'S', h[1] = (char)('1' + i), h[2] = 0;
    if (!en_playing) {
        say(h, "PLAY FIRST");
        card_show(h, "press PLAY first", K_DIM, 0);
        return;
    }
    mv_upper(EN_MV_NAME[m], u);
    {
        const int st = ui.mv_key == i + 1 ? mkey_state() : 0;
        en_move(m);
        if (st == 1 || (st && en_mv_blk >= en_mv_last(m))) {
            ui.mv_key = 0;
            say(u, "OFF");
            card_show(u, "called off", K_DIM, 0);
        } else if (st) {
            say(u, "TO ITS END");
            card_show(u, "on to its last part", K_FROST, 0);
        } else {
            ui.mv_key = (uint8_t)(i + 1);
            say(u, "ARMED");
            card_show(u, "from the next phrase", K_FROST, 0);
        }
    }
}
static void perf_mkey(int i, int down)           /* a scene key: down, held; up, a tap (S1 held long alone: the outro) */
{
    if (down) {
        ui.mkey = (uint8_t)(i + 1);
        ui.mkey_used = 0;
        ui.dkey_t = plat_ms() | 1u;
        return;
    }
    if (ui.mkey != i + 1)
        return;
    ui.mkey = 0;
    if (ui.mkey_used) {                          /* (a Drop picked while held: no tap) */
        ui.mkey_used = 0;
        return;
    }
    if (i == 0 && plat_ms() - ui.dkey_t >= DKEY_HOLD) {
        if (!en_playing) {
            say("OUTRO", "PLAY FIRST");
            card_show("OUTRO", "press PLAY first", K_DIM, 0);
            return;
        }
        outro_call();
        return;
    }
    mkey_fire(i);
}
static void perf_mutes(void)                     /* to the engine: the mutes, and with a solo, all but it */
{
    en_mute(ui.mutes | (ui.solo ? 0x3Fu & ~ui.solo : 0u));
    en_synth(EN_SY_LEVEL, syn_level());          /* (BLN-1: the synth too) */
}
static int perf_sounds(int i)                    /* part i (0..5) heard: not muted, not soloed out */
{
    if (ui.solo && !(ui.solo >> i & 1u))
        return 0;
    return !(ui.mutes >> i & 1u);
}
static void set_view(int v);
static void lock_toggle(void)                    /* SEL held: Lock, on or off: the phrases keep their kick, groove and plan,
                                                  * the borrowed groove rests (not saved; off at boot) */
{
    ui.lock = (uint8_t)!ui.lock;
    en_lock(ui.lock);
    say("LOCK", ui.lock ? "ON" : "OFF");
    card_show("LOCK", ui.lock ? "the groove kept" : "the groove free", K_ACC, 0);
}
/* (1.4.0, the user's) PERFORM's keys said in the middle too, on a card: a mute, a solo, a move */
static const uint16_t PERF_COL[PERF_NP] = {K_PAD, K_BELL, K_BASS, K_PULSE, K_TEXT, K_NOISE};
static const char *const PERF_WHAT[PERF_NM] = {"the filter pushed open", "the filter pushed shut",
                                               "the kick and the bass out", "the echo pushed, feeding back"};
static const char *const PERF_LOW[PERF_NP] = {"chord", "pings", "bass", "kick", "hats", "noise"};
static void perf_fx_send(void) { en_fx(ui.pfx | cue.fx); }   /* (the grid's and PERFORM's effects together; (step 7)
                                                  * and the cues') */
static void perf_send(void) { en_perf(ui.moves | cue.moves); }   /* (step 7) the keys' moves and the cues' together */
static void perf_solo(int b)                     /* a black key tapped: its part soloed, or not */
{
    const int p = PERF_BPART[b];
    const uint32_t m = 1u << p;
    ui.solo ^= m;
    cue.sset &= (uint8_t)~m;                     /* (Decisions 7: yours now, kept at a stop) */
    perf_mutes();
    if (ui.solo & m) {
        say("SOLO", PERF_NAME[PERF_B0 + b]);
        card_show("SOLO", PERF_LOW[p], K_CLAP, 0);
    } else if (ui.solo) {                        /* (one let go, others still soloed) */
        say(PERF_NAME[PERF_B0 + b], "SOLO OFF");
        card_show(PERF_NAME[PERF_B0 + b], "solo off", K_CLAP, 0);
    } else {
        say("SOLO", "OFF");
        card_show("SOLO", "off: all heard", K_CLAP, 0);
    }
}
#define DCLK_MS 250u                             /* (a double click: the second press this soon after the first's release) */
static void perf_syn_throw(void)                 /* (BLN-1, Ugo 2026-12-22) the chord's black key a second time, quickly: the
                                                  * Play synth thrown (it plays the chord's voices: the chord's throw) */
{
    ui.moves |= EN_PF_THROW;
    perf_send();
    say("SYNTH THROW", 0);
    card_show("SYNTH THROW", "the synth into the echo", K_SYN, 0);
}
static void perf_throw(int b, int on)            /* a black key held: its part thrown into the echo; let go: no more */
{
    if (on)
        ui.moves |= PERF_BTHR[b];
    else
        ui.moves &= ~(uint32_t)PERF_BTHR[b];
    perf_send();
    if (on) {
        say(PERF_THRNAME[b], 0);
        card_show(PERF_THRNAME[b], PERF_THRWHAT[b], K_FROST, 0);
    }
}
static void perf_siren(int s, int down)          /* a siren's key: the short one at once; held, the slow one (strip_tick);
                                                  * let go: a held one fades, a tap's plays to its end */
{
    if (down) {
        if (ui.view == V_SIREN)                  /* (format 34: another takes over; its page, if held, its own) */
            set_view(V_PERF);
        ui.skey = (uint8_t)(s + 1);
        ui.skey_t = plat_ms();
        ui.skey_hold = 0;
        en_siren(s, EN_SIR_TAP);
        say(PERF_SNAME[s], 0);
        card_show(PERF_SNAME[s], s ? uk_card(s, 0) : PERF_STAP[s], s ? K_ACC : K_FROST, 0);
        return;
    }
    if (ui.skey != s + 1)
        return;                                  /* (another took over: this one's already gone) */
    if (ui.skey_hold)
        en_siren(s, EN_SIR_OFF);
    ui.skey = 0, ui.skey_hold = 0;
    if (ui.view == V_SIREN)                      /* (format 34: its page gone, back to the Arrangement's) */
        set_view(V_PERF);
}
#define PERF_SYNKEY 2                            /* (BLN-1, Ugo 2026-12-22: white 2, G3: the Play synth, muted; held, its knobs) */
#define PERF_EQKEY 12                            /* (BLN-1, Ugo's: white 8, F4, held: the master EQ on the knobs) */
static void syn_mute_toggle(void)                /* the synth muted or back, its Level kept: white 2 here, OCT- and OCT+
                                                  * together on a Play page */
{
    ui.syn_mute ^= 1u;
    en_synth(EN_SY_LEVEL, syn_level());
    say("SYNTH", ui.syn_mute ? "MUTED" : "ON");
    card_show("SYNTH", ui.syn_mute ? "MUTED" : "ON", K_SYN, 0);
}
static void perf_key(uint32_t key, int down)
{
    int i;
    if (ui.mkey == 1 && down) {                  /* (BLN-1, movements: S1 held, white 1-4: Drop 1-4 picked) */
        for (i = 0; i < EN_NDROP && STEP_KEY[i] != key; i++)   /* (white 1-4) */
            ;
        if (i < EN_NDROP) {
            drop_pick(i);
            return;
        }
    }
    if (key == PERF_SYNKEY || key == PERF_EQKEY) {   /* (as a part's key: held, its strip; a tap: the synth's mute, the
                                                  * EQ's a card) */
        const int sp = key == PERF_SYNKEY ? SP_SYN : SP_EQ;
        if (down) {
            ui.strip_key = (uint8_t)(sp + 1);
            ui.strip_t = plat_ms();
            ui.strip_used = 0;
            return;
        }
        if (ui.strip_key != sp + 1)
            return;
        ui.strip_key = 0;
        if (ui.view == V_STRIP) {
            set_view(V_PERF);
            return;
        }
        if (sp == SP_SYN) {
            syn_mute_toggle();
            return;
        }
        say("EQ", "HOLD");
        card_show("MASTER EQ", "hold: low, mid, high", K_PAD, 0);
        return;
    }
    for (i = 0; i < PERF_NMK && PERF_MKEY[i] != key; i++)
        ;
    if (i < PERF_NMK) {
        perf_mkey(i, down);
        return;
    }
    for (i = 0; i < PERF_NS && PERF_SKEY[i] != key; i++)
        ;
    if (i < PERF_NS) {
        perf_siren(i + 1, down);
        return;
    }
    for (i = 0; i < PERF_N && PERF_KEY[i] != key; i++)
        ;
    if (i >= PERF_N)
        return;
    if (i >= PERF_B0) {                          /* a black key: a tap a solo, a hold a throw (decided by how long it is
                                                  * held: strip_tick starts the throw; the release a solo if none began) */
        const int bk = i - PERF_B0;
        if (down) {
            ui.bkey = (uint8_t)(bk + 1);
            ui.bkey_t = plat_ms();
            ui.bkey_thr = 0;
            if (bk == 0) {
                ui.syth_t = 0;
                if (ui.dclk_t) {                 /* (twice: strip_tick hasn't soloed it yet) */
                    ui.dclk_t = 0;
                    ui.bkey_thr = 2;
                    perf_syn_throw();
                }
            }
            return;
        }
        if (ui.bkey != bk + 1)
            return;
        ui.bkey = 0;
        if (ui.bkey_thr == 2 && plat_ms() - ui.bkey_t < 60000u / (uint32_t)tempo_now())
            ui.syth_t = (ui.bkey_t + 60000u / (uint32_t)tempo_now()) | 1u;   /* (a quick one: a beat of it) */
        else if (ui.bkey_thr)
            perf_throw(bk, 0);
        else if (bk == 0 && ui.syn_eng)
            ui.dclk_t = plat_ms() | 1u;          /* (the synth on: a second press may come; its solo a moment later) */
        else
            perf_solo(bk);
        ui.bkey_thr = 0;
        return;
    }
    if (i < PERF_NP) {                           /* the chord, pings, bass, kick, hats, noise: a tap, a mute (the levels
                                                  * kept); (1.4.0, the user's) held, the part's channel strip
                                                  * (strip_tick): the mute then on the key's release, if it was a tap */
        if (down) {
            ui.strip_key = (uint8_t)(i + 1);
            ui.strip_t = plat_ms();
            ui.strip_used = 0;
            return;
        }
        if (ui.strip_key != i + 1)
            return;                              /* (its press went elsewhere: SEL, or another key's strip) */
        ui.strip_key = 0;
        if (ui.view == V_STRIP) {                /* a hold: back to the page, no mute */
            set_view(V_PERF);
            return;
        }
        ui.mutes ^= 1u << i;                     /* (bit i: EN_M_CHORD .. EN_M_NOISE, in this order) */
        cue.mset &= (uint8_t)~(1u << i);         /* (Decisions 7: yours now, kept at a stop) */
        perf_mutes();
        say(PERF_NAME[i], ui.mutes >> i & 1u ? "OFF" : "ON");
        card_show(PERF_NAME[i], ui.mutes >> i & 1u ? "muted" : "on", ui.mutes >> i & 1u ? K_DIM : PERF_COL[i], 0);
        return;
    }
    if (i >= PERF_F0) {                          /* an effect, the grid's, held as long as the key is */
        const uint32_t m = 1u << PERF_FX[i - PERF_F0];
        if (down)
            ui.pfx |= m;
        else
            ui.pfx &= ~m;
        perf_fx_send();
        if (down) {
            say(PERF_NAME[i], 0);
            card_show(PERF_NAME[i], "held", K_FROST, 0);
        }
        return;
    }
    i -= PERF_NP;                                /* a move: its bit, EN_PF_OPEN .. EN_PF_ECHO */
    if (down)
        ui.moves |= PERF_MBIT[i];
    else
        ui.moves &= ~(uint32_t)PERF_MBIT[i];
    perf_send();
    if (down) {
        say(PERF_NAME[PERF_NP + i], 0);
        card_show(PERF_NAME[PERF_NP + i], PERF_WHAT[i], K_FROST, 0);
    }
}

static void set_view(int v);
#define KNB_PEEK 1500u                          /* (1.4.0) ms a page's knobs show their numbers as it opens */
#define STRIP_HOLD 300u                          /* ms a part's white key is held before its strip shows */
static void strip_open(void)                     /* the held key's part's strip on the knobs (white 1-7: the chord, the
                                                  * pings, the bass, the kick, the hats, the noise: the meters' rows) */
{
    strip_part = (uint8_t)(ui.strip_key - 1);
    set_view(V_STRIP);                           /* (the reader: the page, "Chord strip page: Level 52, ...") */
}
static void strip_tick(void)                     /* a part's key held long enough: its strip; a black key: its throw; a
                                                  * siren's: its slow one */
{
    if (ui.skey && !ui.skey_hold && ui.perf && plat_ms() - ui.skey_t >= STRIP_HOLD) {
        const int s = ui.skey - 1;
        ui.skey_hold = 1;
        en_siren(s, EN_SIR_HOLD);
        say(PERF_SNAME[s], "HELD");
        if (ui.view == V_PERF || ui.view == V_SIREN) {   /* (format 34, the user's) its page: the knobs ride it till
                                                  * it's let go (a strip open stays; the page itself says it: no card) */
            sir_page = (uint8_t)s;
            set_view(V_SIREN);
            ui.card_until = 0;
        } else {
            card_show(PERF_SNAME[s], s ? uk_card(s, 1) : PERF_SHOLD[s], s ? K_ACC : K_FROST, 0);
        }
    }
    if (ui.strip_key && ui.perf && ui.view == V_PERF && plat_ms() - ui.strip_t >= STRIP_HOLD)
        strip_open();
    if (ui.dclk_t && (int32_t)(plat_ms() - ui.dclk_t) >= (int32_t)DCLK_MS) {   /* (no second press: the chord's solo) */
        ui.dclk_t = 0;
        perf_solo(0);
    }
    if (ui.syth_t && (int32_t)(plat_ms() - ui.syth_t) >= 0) {
        ui.syth_t = 0;
        perf_throw(0, 0);
    }
    if (ui.bkey && !ui.bkey_thr && ui.perf && plat_ms() - ui.bkey_t >= STRIP_HOLD) {
        ui.bkey_thr = 1;
        perf_throw(ui.bkey - 1, 1);
    }
}
static void perf_set(int on)                     /* on: the mixer on the knobs; off: back to the page */
{
    ui.perf = (uint8_t)on;
    if (on) {
        if (ui.view != V_PERF && ui.view != V_STRIP && ui.view != V_SIREN && !syn_page(ui.view))
            ui.perf_from = ui.view;
        set_view(V_PERF);
    } else {
        if (ui.moves) {                          /* the moves and throws let go; the mutes stay */
            ui.moves = 0;
            perf_send();
        }
        if (ui.pfx) {                            /* (its effects too; the grid's held on) */
            ui.pfx = 0;
            perf_fx_send();
        }
        ui.strip_key = 0;
        ui.bkey = 0, ui.bkey_thr = 0;
        ui.dclk_t = ui.syth_t = 0;
        if (ui.skey) {                           /* (a siren held: let go, it fades) */
            if (ui.skey_hold)
                en_siren(ui.skey - 1, EN_SIR_OFF);
            ui.skey = 0, ui.skey_hold = 0;
        }
        if (ui.view == V_PERF || ui.view == V_STRIP || ui.view == V_SIREN || syn_page(ui.view))
            set_view(ui.perf_from);
    }
    if (ann_on()) {                              /* (1.4.0, the user's: not on the screen, the page itself shows it; the
                                                  * reader still hears it) */
        char t[48];
        msg_text("ARRANGEMENT", on ? "ON" : "OFF", t);
        ann_say(t, 0, ANN_NOW);
        sp_said = 1;
    }
}

/* ------------------------------------------------------------- REC held --- */
/* (BLN-1, UX plan phase 3) the effects grid retired: its effects that are worth playing are on the Arrangement page
 * (white 9-16, black 7), or in the Drop. A tap on REC: dub hold on or off, as before; REC held (REC_HOLD): dub hold
 * only while it's held, let go and the echo plays on (from dub hold off: held, on; let go, off again) */
#define REC_HOLD 300u
static void rec_tick(void)
{
    if (!(ui.btn >> B_REC & 1u) || ui.rec_mom || (ui.btn_used >> B_REC & 1u) || plat_ms() - ui.down_t[B_REC] < REC_HOLD ||
        syn_page(ui.view))                       /* (BLN-1: the Play pages' REC the loop's: held, cleared, syn_tick) */
        return;
    ui.btn_used |= 1u << B_REC;                  /* (its release: no tap) */
    if (en_frozen)
        return;                                  /* (held on already: it stays, a tap lets it go) */
    ui.rec_mom = 1;
    en_freeze(1);
    say("DUB HOLD", "HELD");
    card_show("DUB HOLD", "while REC is held", K_FROST, 0);
}
static void rec_release(void)
{
    if (!ui.rec_mom)
        return;
    ui.rec_mom = 0;
    en_freeze(0);
    say("DUB HOLD", "OFF");
}

#include "cues.c"                                /* (1.5.0, step 7) the cue player */

/* ----------------------------------------------------------- the chords --- */
/* EDIT tapped: the Chords page, the eight coming: the walk's (teal: degrees, they follow the key), yours (white)
 * and gaps (the chord before held). KNOB 1 the slot, the keys its root (a walk's chord becomes yours, its kind and
 * type kept; a gap becomes a minor chord), KNOB 2 its kind (Empty: a gap), KNOB 3 its type, KNOB 4 Play:
 * Endless (slot 1 playing; on, all move up and the walk writes slot 8) or Loop (the slots in turn, to the last
 * that isn't a gap). The engine holds them (it writes the walk's): prog_take mirrors them into the project.
 * EDIT again, or any page's button: back. EDIT held: the next chord */
#define NEXT_HOLD 500u
static int prog_count(void)                      /* how far the slots run (Loop): to the last that isn't a gap */
{
    int i, n = 0;
    for (i = 0; i < EN_NPROG; i++)
        if (!slot_is_gap(i))
            n = i + 1;
    return n;
}
static const char *slot_label(int i, char *nm)   /* written: its name; the walk's: the chord the scale gives it */
{
    if (slot_is_walk(i)) {
        int pcs[EN_NPAD + 1], iv[4], t[4], d = (proj.par[P_CR0 + i] - 1) % scale_steps(), k;
        en_chord_tones(proj.pool, proj.par[P_ROOT], d, t);
        en_voicing(proj.pool, d, proj.par[P_CX0 + i] & 1, iv);
        pcs[0] = t[0];
        for (k = 0; k < EN_NPAD; k++)
            pcs[k + 1] = (t[0] + iv[k]) % 12;
        return en_chord_name(pcs, EN_NPAD + 1, nm);
    }
    return en_chord_label(proj.par[P_CR0 + i], proj.par[P_CQ0 + i], proj.par[P_CX0 + i], nm);
}
/* (1.4.0, the user's) a slot's chord as the stabs voice it: its four notes (MIDI, ascending; the root first, in C3..B3,
 * as the engine puts it), from its kind and type (yours) or the scale's degree (the walk's); a gap: the chord before
 * it, *held set (the one it holds); none before: 0 notes */
static int slot_notes(int i, int *nt, int *held)
{
    int iv[4], r, k, j = i;
    *held = 0;
    while (j >= 0 && slot_is_gap(j))
        j--, *held = 1;
    if (j < 0)
        return 0;
    if (slot_is_walk(j)) {
        int t[4], d = (proj.par[P_CR0 + j] - 1) % scale_steps();
        en_chord_tones(proj.pool, proj.par[P_ROOT], d, t);
        en_voicing(proj.pool, d, proj.par[P_CX0 + j] & 1, iv);
        r = t[0];
    } else {
        en_chord_iv(proj.par[P_CQ0 + j], proj.par[P_CX0 + j], iv);
        r = proj.par[P_CR0 + j];
    }
    r = ((r % 12) + 12) % 12;
    for (k = 0; k < 4; k++)
        nt[k] = 48 + r + iv[k];
    return 4;
}
static void prog_take(void)                      /* the engine's slots (the walk writes them, Endless moves them) */
{
    int i;
    if (en_prog_gen == ui.prog_gen || (int32_t)(en_prog_q - ui.prog_from) < 0)
        return;                                  /* (none new, or the piece's own still on its way) */
    ui.prog_gen = en_prog_gen;
    for (i = 0; i < EN_NPROG; i++) {
        proj.par[P_CR0 + i] = en_prog_slot[i][0];
        proj.par[P_CQ0 + i] = en_prog_slot[i][1];
        proj.par[P_CX0 + i] = en_prog_slot[i][2];
    }
}
static void set_view(int v);
static void slot_key(uint32_t key)               /* the Chords page: a key, the slot's root */
{
    char nm[16];
    slot_write(ui.slot);                         /* (the walk's: its kind and type kept, the root yours) */
    if (!proj.par[P_CQ0 + ui.slot])              /* (a gap: a Minor, its kind first: a root alone reads as the walk's
                                                  * degree, and K_CQ would write that degree's chord over it) */
        knob_set(P_CQ0 + ui.slot, EN_CQ_MINOR);
    knob_set(P_CR0 + ui.slot, (int)((5u + key) % 12u));
    say(slot_label(ui.slot, nm), 0);
}
static uint8_t edit_new;                         /* EDIT held on: the new progression made this hold */
static void edit_released(uint32_t held)
{
    if (edit_new) {                              /* (held on: done already) */
        edit_new = 0;
    } else if (held >= NEXT_HOLD) {              /* held: the next chord */
        en_next();
        say("NEXT CHORD", en_playing ? "ON THE BAR" : 0);
        card_show("NEXT CHORD", en_playing ? "on the bar" : "", K_PULSE, 0);
    } else if (ui.view == V_CHORDS) {            /* tapped again: the Walk page (1.4.0, the user's), then back (BLN-1:
                                                  * with Pages on All; Basic stays) */
        if (!page_hidden(V_WALK))
            set_view(V_WALK);
    } else if (ui.view == V_WALK) {
        set_view(V_CHORDS);
    } else {
        if (ui.perf) {                           /* (a page's button leaves PERFORM: the keys the scale again) */
            perf_set(0);
            set_view(V_DUB);
        }
        ui.chords_from = (uint8_t)ui.view;
        set_view(V_CHORDS);
    }
}

/* ---------------------------------------------------------- the pattern --- */
/* the Drums button a third time: the Pattern page. KNOB 1 the lane (kick, shaker, open hat, rim, clap), the white keys
 * its sixteen steps (a key, a step: on or off, on its release), a black key held with a white one: that step accented;
 * KNOB 2 the accents' strength, KNOB 3 the lane's chance, KNOB 4 Play: Auto (generated, as ever) or Pattern. The first
 * edit takes the pattern over from what Auto plays. The arrangement still takes lanes out (a Break, a fill).
 * (Format 38, the user's) a step's key held: the knobs that step's own (V_STEP, as a strip's on the Arrangement page:
 * at once if a knob turns, else after STRIP_HOLD), its Accent, Pitch, Chance and Sound; let go, the lane's again. So a
 * step toggles on its key's release, and only after a short tap (1.5.1, the user's: let go before STRIP_HOLD, no knob
 * turned on it, no accent made with it; a hold never toggles, as the Arrangement page's strips); a knob turned on a
 * step that is off turns it on. ALGORITHM here: the lane's sound, any kit's (the Drums pages': the whole kit) */
static void big_show_text(const char *name, const char *txt, float tf, uint16_t col);
/* (format 47) the bar the page shows and edits (ui.pbar, bar 1 past Play's bars), and lane d's word in it */
static int pat_bar(void) { return ui.pbar < EN_DBARS(proj.par[P_DMODE]) ? ui.pbar : 0; }
static int pat_w(int d) { return EN_DPAT_W(d, pat_bar()); }
static uint32_t lane_steps(int d) { return proj.par[P_DMODE] ? (uint32_t)(uint16_t)proj.par[pat_w(d)] : en_drum_pat[d]; }
static void pattern_take(void)                   /* the first edit: Auto's pattern, taken over */
{
    int k;
    if (proj.par[P_DMODE])
        return;
    for (k = 0; k < EN_NDRUM; k++)
        knob_set(P_DPAT0 + k, (int)(int16_t)(uint16_t)en_drum_pat[k]);
    knob_set(P_DMODE, 1);
}
static void step_said(int st, const char *what)  /* the reader: "Step 4 on" (the header: the lane) */
{
    char t[24];
    t[0] = 0;
    itoa_u((uint32_t)st + 1u, t);
    say_as(LANE_NAME[ui.lane], 0, 0);
    if (ann_on()) {
        sp_n = 0;
        sp_buf[0] = 0;
        sp_cat("Step ");
        sp_cat(t);
        sp_cat(what);
        ann_say(sp_buf, 0, ANN_NOW);
        sp_said = 1;
    }
}
static void pattern_touch(void)                  /* (format 38) a knob turned on the step held: no toggle at its release;
                                                  * the step on (the pattern taken over) */
{
    const int st = step_at(), d = ui.lane;
    ui.step_tog &= (uint16_t)~(1u << st);
    pattern_take();
    if (!((uint32_t)(uint16_t)proj.par[pat_w(d)] >> st & 1u))
        knob_set(pat_w(d), (int)(int16_t)(uint16_t)((uint32_t)(uint16_t)proj.par[pat_w(d)] | 1u << st));
}
static void pattern_key(uint32_t key, uint32_t keys, int down)
{
    int st, d = ui.lane, acc;
    uint32_t m, black;
    for (st = 0; st < 16 && STEP_KEY[st] != key; st++)
        ;
    if (st >= 16)
        return;                                  /* (a black key: an accent's, with a white one) */
    if (!down) {                                 /* (format 38) let go: back to the lane's knobs; a short tap toggles */
        const int tog = (int)(ui.step_tog >> st & 1u);
        ui.step_tog &= (uint16_t)~(1u << st);
        if (ui.step_key == st + 1) {
            ui.step_key = 0;
            if (ui.view == V_STEP)
                set_view(V_PAT);
        }
        if (!tog)
            return;
        pattern_take();
        m = (uint32_t)(uint16_t)proj.par[pat_w(d)];
        knob_set(pat_w(d), (int)(int16_t)(uint16_t)(m ^ 1u << st));
        step_said(st, proj.par[pat_w(d)] >> st & 1 ? " on" : " off");
        return;
    }
    for (m = 0; m < 16; m++)
        keys &= ~(1u << STEP_KEY[m]);
    black = keys;
    ui.step_key = (uint8_t)(st + 1);             /* (held: its own knobs, V_STEP, after STRIP_HOLD or a knob) */
    ui.step_t = plat_ms();
    if (!black) {
        ui.step_tog |= (uint16_t)(1u << st);
        return;
    }
    ui.step_tog &= (uint16_t)~(1u << st);        /* accent it (on, too), or not: now, no toggle after */
    pattern_take();
    m = (uint32_t)(uint16_t)proj.par[pat_w(d)];
    acc = (int)((uint32_t)(uint16_t)proj.par[P_DACC0 + d] >> st & 1u);
    knob_set(P_DACC0 + d, (int)(int16_t)(uint16_t)((uint32_t)(uint16_t)proj.par[P_DACC0 + d] ^ (1u << st)));
    knob_set(pat_w(d), (int)(int16_t)(uint16_t)(m | 1u << st));
    step_said(st, acc ? " not accented" : " accented");
}
static void pattern_tick(void)                   /* (format 38) a step's key held long enough: its own knobs */
{
    if (ui.step_key && (ui.view == V_PAT || ui.view == V_STEP) && !ui.perf && plat_ms() - ui.step_t >= STRIP_HOLD) {
        ui.step_tog = 0;                         /* (1.5.1, the user's: a hold never toggles, as the strips never mute;
                                                  * every key still down went down no later than this one) */
        if (ui.view == V_PAT)
            set_view(V_STEP);
    }
}
static void lane_sound(int e)                    /* (format 38) ALGORITHM on the Pattern page: the lane's sound, a kit's,
                                                  * round (0 kept for the piece's own kit: the lane as it was) */
{
    const int d = ui.lane, k = ((en_dlane_kit(proj.par, d) + e) % EN_NKIT + EN_NKIT) % EN_NKIT;
    const int c = k == proj.par[P_KIT] ? 0 : k + 1;
    char nm[12];
    int i;
    knob_set(P_DSND, (proj.par[P_DSND] & ~(7 << 3 * d)) | c << 3 * d);
    for (i = 0; LANE_NAME[d][i] && i < 11; i++)
        nm[i] = (char)(LANE_NAME[d][i] >= 'a' ? LANE_NAME[d][i] - 32 : LANE_NAME[d][i]);
    nm[i] = 0;
    say_name(nm, EN_KIT_NAME[k]);               /* ("SHAKER", "Dusty") */
    big_show_text(LANE_NAME[d], EN_KIT_NAME[k], (float)k / (float)(EN_NKIT - 1), K_PULSE);
}

/* ------------------------------------------------------------ buttons --- */
/* (BLN-1, Ugo 2026-12-21) the Play pages (V_SYNTH, V_SYNTH2): SEL again on the Arrangement page, and once more. Their
 * keys play the chord's four voices as a synth (amb.c's en_synth), F3 to G5 an octave of OCT- / OCT+ away. Play: Voice,
 * Cutoff, Drive, Crush; Play 2: Reso, Sync, Loop, Level; Level on ALGORITHM on both (ui.syn, never saved). REC there: the
 * loop (a tap: armed, recording, looping, on top; held 1 s: cleared). MIDI channel 2's notes play it from any page
 * (syn_midi). The engine's synth is on (the piece's chord resting) while a page is open, channel 2 plays, or a loop is */
static int syn_page(int v) { return v == V_SYNTH || v == V_SYNTH2 || v == V_SYNTH3; }
static void syn_engine(int on)
{
    int i;
    if ((on != 0) == (ui.syn_eng != 0))
        return;
    ui.syn_eng = (uint8_t)(on != 0);
    if (!on && ui.syn_cm) {                      /* (the chord as it was before the Play page) */
        ui.syn_cm = 0;
        ui.mutes &= ~(uint32_t)EN_M_CHORD;
        perf_mutes();
    }
    if (on)
        for (i = 0; i < EN_NSY; i++)             /* (its knobs first: the engine applies them as it turns on) */
            en_synth(i, i == EN_SY_LEVEL ? syn_level() : ui.syn[i]);
    en_synth(-1, on);
}
static void syn_keys_off(void)
{
    uint32_t i;
    for (i = 0; i < NKEYS; i++)                  /* (the keys still held let go) */
        if (ui.syn_keys >> i & 1u)
            en_synth_note(ui.syn_kn[i], 0);
    ui.syn_keys = 0;
}
static void syn_key(int i, int down)
{
    const uint32_t m = 1u << i;
    if (down) {
        int n = 53 + i + 12 * ui.syn_oct;        /* (key 0 is F3, MIDI 53) */
        if (ui.syn_keys & m)
            return;
        n = n < 0 ? 0 : n > 127 ? 127 : n;
        ui.syn_kn[i] = (uint8_t)n;
        ui.syn_keys |= m;
        en_synth_note(n, 1);
    } else if (ui.syn_keys & m) {
        ui.syn_keys &= ~m;
        en_synth_note(ui.syn_kn[i], 0);
    }
}
static void syn_oct_step(int d)
{
    static const char *const ON[5] = {"-2", "-1", "0", "+1", "+2"};
    const int o = ui.syn_oct + d;
    if (o < -2 || o > 2)
        return;
    ui.syn_oct = (int8_t)o;
    say("OCTAVE", ON[o + 2]);
    card_show("OCTAVE", ON[o + 2], K_ACC, 1);
}
static void syn_midi(uint32_t n, int on)         /* MIDI channel 2: a note, on any page */
{
    if (on) {
        syn_engine(1);
        ui.syn_mon = 1;
        if (ui.syn_mheld < 255)
            ui.syn_mheld++;
    } else if (ui.syn_mheld) {
        ui.syn_mheld--;
    }
    ui.syn_mt = plat_ms();
    en_synth_note((int)n, on);
}
static void syn_rec_tap(void)                    /* REC on a Play page: the loop's next state, said */
{
    static const char *const WHAT[] = {"OFF", "FROM THE NEXT BAR", "LOOPING", "ON TOP, ONE PASS", "LOOPING"};
    static const uint8_t NEXT[] = {EN_SL_ARMED, EN_SL_EMPTY, EN_SL_LOOP, EN_SL_DUB, EN_SL_LOOP};
    const int s = en_syn_loop < 5 ? NEXT[en_syn_loop] : EN_SL_LOOP;
    en_synth(EN_SY_REC, 1);
    say("LOOP", WHAT[s]);
    card_show("LOOP", WHAT[s], K_ACC, 0);
}
#define SYN_MIDI_REST 4000u              /* (MIDI channel 2 quiet this long, nothing held, off the page: the chord back) */
#define SYN_CLEAR_HOLD 1000u             /* (REC held on a Play page: the loop cleared) */
static void syn_tick(void)
{
    if (ui.syn_mon && !ui.syn_mheld && plat_ms() - ui.syn_mt > SYN_MIDI_REST)
        ui.syn_mon = 0;
    if (ui.syn_eng && !syn_page(ui.view) && !ui.syn_mon && en_syn_loop == EN_SL_EMPTY)
        syn_engine(0);                           /* (the chord back: no page, no MIDI, no loop) */
    if (syn_page(ui.view) && (ui.btn >> B_REC & 1u) && !(ui.btn_used >> B_REC & 1u) &&
        plat_ms() - ui.down_t[B_REC] >= SYN_CLEAR_HOLD) {
        ui.btn_used |= 1u << B_REC;
        en_synth(EN_SY_REC, 0);
        say("LOOP", "CLEARED");
        card_show("LOOP", "CLEARED", K_ACC, 0);
    }
}

static void set_view(int v)
{
    if (syn_page(v) && !syn_page(ui.view)) {
        if (!ui.syn_eng && !(ui.mutes & EN_M_CHORD)) {   /* (Ugo's 2026-12-27: the synth alone at first, the chord
                                                  * muted; white 1 on the Arrangement page brings it back, both then) */
            ui.mutes |= EN_M_CHORD;
            ui.syn_cm = 1;
            perf_mutes();
        }
        syn_engine(1);                           /* (BLN-1: a Play page opened; closed, syn_tick lets it go) */
    }
    else if (!syn_page(v) && syn_page(ui.view))
        syn_keys_off();
    if (v != ui.view) {
        ui.big_until = 0;                        /* (a new page: the last page's big ring gone) */
        ui.peek_until = plat_ms() + KNB_PEEK;    /* (and its knobs' numbers a moment: the encoders can't be read
                                                  * without turning them) */
    }
    if (v == V_STEP && !ui.step_key)
        v = V_PAT;                               /* (format 38: a step's page only while its key is down: PERFORM left
                                                  * back to it, the Pattern page's) */
    if (v != V_PAT && v != V_STEP)
        ui.step_key = 0, ui.step_tog = 0;        /* (format 38: a step held, let go with its page) */
    ui.view = (uint8_t)v;
    ui.touched = -1;
}

static void button(int b)
{
    int v;
    if (ui.perf && (b == B_HOME || b == B_ENV || b == B_ARP || b == B_LFO || b == B_SEQ || b == B_FX || b == B_GLO ||
                    b == B_SAVE || b == B_EDIT)) {   /* (1.3.0) a page's button leaves PERFORM: the keys the scale
                                                      * again, the page its first (SEL brings PERFORM back) */
        perf_set(0);
        set_view(V_DUB);
        if (b == B_HOME)
            return;
    }
    if (b != B_EDIT && (v = page_next(ui.view, b)) >= 0) {   /* (BLN-1, UX plan) a button again on one of its pages:
                                                  * the next it shows (Pages: Basic skips the expert ones) */
        set_view(v);
        return;
    }
    if (sound_of(ui.view) >= 0 && b == VIEW_BTN[ui.view]) {   /* the layer's button again: its sound page */
        set_view(sound_of(ui.view));
        return;
    }
    if (parent_of(ui.view) >= 0 && b == VIEW_BTN[parent_of(ui.view)]) {   /* again: an FM voice's FM page; then back */
        int pv = parent_of(ui.view);
        if (ui.view == V_CSND)
            set_view(V_CFILT);                   /* (format 36, the user's) the chord: its filter, then its FM */
        else if ((ui.view == sound_of(pv) || ui.view == V_CFILT) && fm_of(pv) >= 0)   /* (on a voice that isn't FM,
                                                  * the page says so) */
            set_view(fm_of(pv));
        else if (ui.view == V_CFM)
            set_view(V_CLFO);                    /* (1.4.0) the chord: its LFO, then back */
        else if (ui.view == V_CLFO)
            set_view(V_CGLIDE);                  /* (format 41, the user's) then its glide, then back */
        else if (ui.view == sound_of(pv) && pv == V_DRUMS)
            set_view(V_HATS);                    /* the drums: the hats (1.4.0), then their pattern */
        else if (ui.view == V_HATS)
            set_view(V_PAT);
        else
            set_view(pv);
        return;
    }
    if (b == B_FX && (ui.view == V_SPACE || ui.view == V_ESND)) {   /* FX again: the Echo page; again: back */
        set_view(ui.view == V_SPACE ? V_ESND : V_SPACE);
        return;
    }
    if (b == B_HOME && (ui.view == V_DUB || ui.view == V_SONG || ui.view == V_KEY)) {   /* HOME again: the Song page
                                                  * (1.4.0), then the Key page (the key and the tempo), then (BLN-1)
                                                  * the Drop page (the descent); again: back */
        set_view(ui.view == V_DUB ? V_SONG : ui.view == V_SONG ? V_KEY : V_DESC);
        return;
    }
    if (b == B_GLO) {                            /* (BLN-1, Ugo 2026-12-22) GLO: the Set page; again (page_next): Setup */
        set_view(V_SMODE);
        return;
    }
    for (v = 0; v < NPAGES; v++)                 /* a page's button: its page */
        if (VIEW_BTN[v] == b) {
            set_view(v);
            return;
        }
    switch (b) {
    case B_SEL:                                  /* PERFORM: one page, so again stays (1.3.0: a page's button or
                                                  * SELECT leaves it) */
        if (!ui.perf) {
            perf_set(1);
        } else if (ui.view == V_STRIP || ui.view == V_SIREN || ui.view == V_SYNTH3) {
            set_view(V_PERF);
        } else if (ui.view == V_PERF) {          /* (BLN-1, Ugo 2026-12-21) again: the Play page, the keys a synth */
            set_view(V_SYNTH);
            say("PLAY", "the keys play the synth");
        } else if (ui.view == V_SYNTH) {         /* (once more: Play 2, Sync and the loop) */
            set_view(V_SYNTH2);
        } else if (ui.view == V_SYNTH2) {        /* (and once more: Play 3, the envelope; Ugo's 2026-12-27) */
            set_view(V_SYNTH3);
        }
        break;
    case B_EDIT:                                 /* (its release: edit_released, in input) */
        break;
    case B_PLAY:
        if (ui.btn >> B_HOME & 1u) {             /* (1.4.0, the user's) HOME held + PLAY: the outro from the next
                                                  * phrase, in any Song mode; again, in it or while it waits: back to
                                                  * the main */
            ui.btn_used |= 1u << B_HOME;
            outro_call();
            break;
        }
        sp_tp.playing = !en_playing;
        sp_tp.play_t = plat_ms();
        if (en_playing) {
            en_play(0);
            say("RESTING", 0);
        } else {
            en_seed(plat_ms());
            en_play(1);
            say("PLAYING", 0);
        }
        break;
    case B_REC:                                  /* (a tap: held, rec_tick's) */
        if (syn_page(ui.view)) {                 /* (BLN-1: the Play pages: the loop) */
            syn_rec_tap();
            break;
        }
        say("DUB HOLD", en_frozen ? "OFF" : "ON");
        en_freeze(!en_frozen);                   /* the engine takes it at its next block */
        break;
    case B_SAVE:                                 /* the Noise page (one page: again stays; saving: GLO held, Setup's
                                                  * KNOB 4) */
        if (noise_page(ui.view)) {               /* (1.3.0: two pages now, 1.4.0 four, the user's: its part, its
                                                  * voice, its space, its LFO; SAVE again steps through) */
            set_view(ui.view == V_NSND ? V_NVOX : ui.view == V_NVOX ? V_NLFO : ui.view == V_NLFO ? V_NGLIDE : V_NSND);   /* (format
                                                  * 41: the Noise glide after its LFO) */   /* (1.4.0: the Noise space page gone, its sends the noise's channel strip, its Width the Noise voice's) */
        } else {
            ui.noise_from = (uint8_t)ui.view;
            ui.noise_round = 0;
            set_view(V_NSND);
        }
        break;
    default: break;
    }
}

/* ---------------------------------------------------------- OCT- / OCT+ --- */
/* on a layer's page (oct_layer): a tap its level -5 / +5 (on its release), held on from 400 ms a step every 100 ms;
 * both together, let go within a second: the layer muted, or back (on the first release: held longer, nothing, so
 * the update mode, both held 5 s, main_fm1.c, never mutes). Elsewhere nothing, for now */
#define OCT_STEP 5
#define OCT_REPEAT0 400u
#define OCT_REPEAT 100u
#define OCT_QUICK 1000u
#define OCT_SHOW 1200u                           /* the ring up after the last press, then OCT_FADE fading */
#define OCT_FADE 250u
static const uint8_t LAYER_LEVEL[NOCT] = {P_CHORD, P_PINGS, P_BASS, P_DRUMS, P_CRACKLE, P_KLVL, P_HATSLVL};
static const char *const LAYER_NAME[NOCT] = {"CHORD", "PINGS", "BASS", "DRUMS", "NOISE", "KICK", "HATS"};
static const uint32_t LAYER_MUTE[NOCT] = {EN_M_CHORD, EN_M_PINGS, EN_M_BASS, EN_M_KICK | EN_M_HATS, EN_M_NOISE, EN_M_KICK,
                                          EN_M_HATS};
static void oct_show(int l)                      /* the ring up (from where it was, if it was: it glides) */
{
    uint32_t now = plat_ms();
    if (ui.oct_ring != l + 1 || now >= ui.oct_until + OCT_FADE)
        ui.oct_v = (float)proj.par[LAYER_LEVEL[l]] * 0.01f;
    ui.oct_ring = (uint8_t)(l + 1);
    ui.oct_until = now + OCT_SHOW;
    ui.big_until = 0;                            /* (one ring at a time) */
    ui.oct_pulse = now;
}
/* (1.4.0, the user's: "the large circle ... take it further"; the screen too small to see what a knob changes) the
 * big ring: a knob turning shows its value over the middle, large, its name under it; one ring at a time, the last
 * one turned; it fades out OCT_SHOW after the last click */
static float big_frac(int k)                     /* the knob's place, 0..1 of its range */
{
    int lo, hi;
    knob_range(k, &lo, &hi);
    return hi > lo ? (float)(knob_get(k) - lo) / (float)(hi - lo) : 0.0f;
}
static void big_show_help(int k, const char *name, uint16_t col, const char *help);
static void big_show(int k, const char *name, uint16_t col) { big_show_help(k, name, col, 0); }
static void big_show_help(int k, const char *name, uint16_t col, const char *help)
{
    uint32_t now = plat_ms();
    int i;
    if (ui.big_k != k || now >= ui.big_until + OCT_FADE)
        ui.big_v = big_frac(k);
    ui.big_k = (int16_t)k;
    for (i = 0; name && name[i] && i < (int)sizeof ui.big_name - 1; i++)
        ui.big_name[i] = (char)(name[i] >= 'a' && name[i] <= 'z' ? name[i] - 32 : name[i]);
    ui.big_name[i] = 0;
    ui.big_col = col;
    ui.big_help = help;
    ui.big_txt[0] = 0;
    ui.big_until = now + OCT_SHOW;
    ui.oct_ring = 0;                             /* (one ring at a time: the last one turned) */
}
static int big_on(uint32_t now) { return ui.big_until && now < ui.big_until + OCT_FADE; }
static void big_show_text(const char *name, const char *txt, float tf, uint16_t col)   /* (no knob's: the screen) */
{
    int i;
    big_show_help(K_NONE, name, col, 0);
    for (i = 0; txt[i] && i < (int)sizeof ui.big_txt - 1; i++)
        ui.big_txt[i] = txt[i];
    ui.big_txt[i] = 0;
    ui.big_tf = tf;
    ui.big_v = tf;
}
static int oct_ring_on(uint32_t now)             /* the ring's layer + 1, while it shows on this page (else 0) */
{
    if (!ui.oct_ring || now >= ui.oct_until + OCT_FADE || oct_layer(ui.view) != ui.oct_ring - 1)
        return 0;
    return ui.oct_ring;
}
/* (BLN-1, Ugo's) on the Arrangement page (SEL's), OCT- / OCT+ the tempo: 1 BPM a press, held it keeps going, glided
 * to as the Key page's KNOB 1 glides it while playing (2 BPM a second); both together, the piece's recipe's tempo */
static void oct_tempo(int d)
{
    char t[8];
    int v = tempo_now() + d;
    if (!d) {
        int16_t rec[P_NPARAMS];
        uint16_t pool;
        en_piece(piece_recipe(proj.piece), rec, &pool);
        v = rec[P_TEMPO];
    }
    if (v == proj.par[P_TEMPO] && ui.tlive)      /* (back to the piece's own from a carried one: knob_set sees no change) */
        ui.tlive = 0, en_tempo_glide(v);
    knob_set(P_TEMPO, v);
    itoa_u((uint32_t)proj.par[P_TEMPO], t);
    say("TEMPO", t);
    big_show(P_TEMPO, "Tempo", K_ACC);
}
/* (BLN-1, format 47, Ugo's: "maybe using oct to move pagination") on the Pattern page OCT- / OCT+ page through the
 * bars (Play's 2 or 4); both together copy the bar shown into the next one, and show it */
static int pat_page(void) { return ui.view == V_PAT || ui.view == V_STEP; }
static void pat_bar_show(const char *what)
{
    char t[24] = "BAR ";
    t[4] = (char)('1' + pat_bar()), t[5] = '/', t[6] = (char)('0' + EN_DBARS(proj.par[P_DMODE])), t[7] = 0;
    say(t, what);
    card_show(t, what, K_ACC, 0);
}
static int pat_one_bar(void)                    /* (1 bar, or Auto: nothing to page) */
{
    if (EN_DBARS(proj.par[P_DMODE]) > 1)
        return 0;
    say("1 BAR", "turn Play to 2 or 4 bars");
    card_show("1 BAR", "turn Play to 2 or 4 bars", K_DIM, 0);
    return 1;
}
static void pat_oct(int d)                       /* d: -1, +1 a bar; 0 (both) the copy */
{
    const int n = EN_DBARS(proj.par[P_DMODE]), b = pat_bar();
    int k;
    if (pat_one_bar())
        return;
    if (d) {
        ui.pbar = (uint8_t)(b + d < 0 ? 0 : b + d >= n ? n - 1 : b + d);
        pat_bar_show(d > 0 ? "next bar" : "bar before");
        return;
    }
    if (b + 1 >= n) {
        pat_bar_show("the last: nothing after it");
        return;
    }
    for (k = 0; k < EN_NDRUM; k++)
        knob_set(EN_DPAT_W(k, b + 1), proj.par[EN_DPAT_W(k, b)]);
    ui.pbar = (uint8_t)(b + 1);
    pat_bar_show("copied from the bar before");
}
static void oct_step(int b)
{
    int l = oct_layer(ui.view);
    char t[8];
    if (syn_page(ui.view)) {                     /* (BLN-1: the Play pages: the keyboard's octave) */
        syn_oct_step(b == B_OCTUP ? 1 : -1);
        return;
    }
    if (pat_page()) {
        pat_oct(b == B_OCTUP ? 1 : -1);
        return;
    }
    if (l < 0 && ui.view == V_PERF)
        oct_tempo(b == B_OCTUP ? 1 : -1);
    if (l < 0)
        return;
    knob_set(LAYER_LEVEL[l], proj.par[LAYER_LEVEL[l]] + (b == B_OCTUP ? OCT_STEP : -OCT_STEP));
    itoa_u((uint32_t)proj.par[LAYER_LEVEL[l]], t);
    say(LAYER_NAME[l], t);
    oct_show(l);
}
static void oct_mute(void)
{
    int l = oct_layer(ui.view);
    uint32_t m;
    if (syn_page(ui.view)) {                     /* (BLN-1, Ugo 2026-12-21: the Play pages: the synth muted or back, its
                                                  * Level kept) */
        syn_mute_toggle();
        return;
    }
    if (pat_page()) {
        pat_oct(0);
        return;
    }
    if (l < 0 && ui.view == V_PERF)
        oct_tempo(0);
    if (l < 0)
        return;
    m = LAYER_MUTE[l];
    if ((ui.mutes & m) == m)                     /* (the drums: both out, back; else both out) */
        ui.mutes &= ~m;
    else
        ui.mutes |= m;
    cue.mset &= (uint8_t)~m;                     /* (Decisions 7: yours now, kept at a stop) */
    perf_mutes();
    say(LAYER_NAME[l], (ui.mutes & m) == m ? "MUTED" : "ON");
    oct_show(l);
}
static void oct_press(int b)
{
    const int other = b == B_OCTUP ? B_OCTDN : B_OCTUP;
    if (ui.btn >> other & 1u) {                  /* both: a mute, if let go soon (the taps' steps not taken) */
        ui.oct_both = 1;
        ui.oct_done = 0;
        ui.oct_t = plat_ms();
        ui.btn_used |= 1u << B_OCTDN | 1u << B_OCTUP;
    } else {
        ui.oct_both = 0;
        ui.oct_rep = plat_ms() + OCT_REPEAT0;
    }
}
static void oct_release(int b)
{
    if (ui.oct_both) {
        if (!ui.oct_done && plat_ms() - ui.oct_t < OCT_QUICK)
            oct_mute();
        ui.oct_done = 1;
    } else if (!(ui.btn_used >> b & 1u)) {
        oct_step(b);                             /* a tap */
    }
}
static void oct_hold(void)                       /* one OCT held on: its steps */
{
    uint32_t dn = ui.btn >> B_OCTDN & 1u, up = ui.btn >> B_OCTUP & 1u, now = plat_ms();
    int b = up ? B_OCTUP : B_OCTDN;
    if (ui.oct_both || dn == up || (int32_t)(now - ui.oct_rep) < 0)
        return;
    ui.btn_used |= 1u << b;                      /* (its release then takes no step) */
    ui.oct_rep = now + OCT_REPEAT;
    oct_step(b);
}

/* MIDI CC in, channel 1 (a controller's knobs and faders): a fixed map onto the panel's knobs, 0..127 over each
 * one's whole range (64 a centred knob's 0); the big ring and the reader show it, as a turn would */
static const struct { uint8_t cc; uint16_t k; } CC_MAP[] = {
    {1, K_FILTER},                                         /* (the mod wheel: the DJ filter, SELECT's) */
    {20, P_CHORD}, {21, P_PINGS}, {22, P_BASS}, {23, P_DRUMS},   /* the layers' levels */
    {24, P_KLVL}, {25, P_HATSLVL}, {26, P_CRACKLE},        /* the Kick, Hats and Noise strips' levels */
    {27, K_DUB}, {28, K_ENERGY}, {29, P_DUCK},             /* Wet, Energy (for playing) and the Arrangement page's Duck */
    {36, K_DRIVE},                                         /* (BLN-1) Drive, ALGORITHM's */
    {30, K_EQLO}, {31, K_EQMID}, {32, K_EQHI},             /* (BLN-1, Ugo's) the master EQ: Low, Mid, High */
    {33, P_KPICK}, {34, P_ROLL}, {35, P_SHAPE},            /* (BLN-1, format 46) the kick's moves: Pickup, Roll, Shape */
    {71, P_CRES}, {72, P_DECAY}, {73, P_CATT}, {74, P_CCUT},   /* the chord's voice (the GM sound controllers') */
    {91, P_REVERB}, {92, P_ECHO}, {93, P_FEEDBACK}, {94, P_ETIME}, {95, P_CLOUD},   /* the space */
    {102, P_DENSITY}, {103, P_VARY}, {104, P_HITS}, {105, P_SWING}, {106, P_SIZE},
};
static void cc_in(uint32_t cc, uint32_t v)
{
    unsigned i;
    int k, lo, hi;
    char n[16], t[12];
    const char *s;
    for (i = 0; i < sizeof CC_MAP / sizeof CC_MAP[0] && CC_MAP[i].cc != cc; i++)
        ;
    if (i == sizeof CC_MAP / sizeof CC_MAP[0])
        return;
    k = CC_MAP[i].k;
    knob_range(k, &lo, &hi);
    knob_set(k, lo + (int)((v * (uint32_t)(hi - lo) + 63u) / 127u));
    knob_text(k, t);
    s = knob_name(k);
    for (i = 0; s[i] && i < sizeof n - 1; i++)
        n[i] = (char)(s[i] >= 'a' && s[i] <= 'z' ? s[i] - 32 : s[i]);
    n[i] = 0;
    say_name(n, t);
    big_show(k, s, K_ACC);                       /* (not a turn: ui.turn_t left, so a controller sending doesn't
                                                  * cancel HOME's Shake, the nudges or EDIT's held keys) */
}

/* (BLN-1, 2026-12-19) a MIDI clock followed: PLAY armed for the outside's bar line, said and shown; the clock gone,
 * its tempo kept as the tempo playing (ui.tlive: the piece's own as saved, as a slower piece's carry) */
static void ext_watch(void)
{
    static uint8_t was_ext, was_arm;
    static float bpm;
    if (en_ext)
        bpm = en_bpm;
    if (was_ext && !en_ext && bpm > 0.0f) {
        const int t = (int)(bpm + 0.5f);
        tempo_live(t < 40 ? 40 : t > EN_TEMPO_HI ? EN_TEMPO_HI : t);
        if (ui.tlive)
            en_set(P_TEMPO, ui.tlive);
    }
    if (en_ext_arm && !was_arm) {
        say("PLAY", "ON THE CLOCK'S BAR");
        card_show("PLAY", "on the clock's bar", K_PULSE, 0);
    }
    was_ext = en_ext, was_arm = en_ext_arm;
}

/* MIDI in (USB and the TRS jack): channel 1 notes add or remove their note from the scale, its CCs turn knobs
 * (CC_MAP); clock, start / continue / stop and Song Position drive the grid (a real-time byte's packet carries its
 * arrival stamp in its upper half: the platform's, amb.h's EN_RT_*; 0 none) */
static void midi_in(void)
{
    uint32_t pkt;
    while (plat_midi_in(&pkt)) {
        uint32_t st = (pkt >> 8) & 0xFFu, n = (pkt >> 16) & 0x7Fu, v = pkt >> 24;
        if (st == 0xF8u || st == 0xFAu || st == 0xFBu || st == 0xFCu)
            en_clock(st == 0xF8u ? EN_CLK_TICK : st == 0xFAu ? EN_CLK_START : st == 0xFBu ? EN_CLK_CONTINUE : EN_CLK_STOP,
                     (int)(pkt >> 16));
        else if (st == 0xF2u)                    /* (BLN-1) Song Position: its sixteenths, 14 bits */
            en_clock(EN_CLK_SPP, (int)(n | (v & 0x7Fu) << 7));
        else if (st == 0x90u && v)
            toggle_note((int)(n % 12u));
        else if (st == 0x91u || st == 0x81u)     /* (BLN-1, Ugo 2026-12-21) channel 2: the Play pages' synth */
            syn_midi(n, st == 0x91u && v);
        else if (st == 0xB0u)
            mir.off = 1, cc_in(n, v & 0x7Fu), mir.off = 0;   /* (the emulator's come from the Studio: not told back) */
    }
}


#define RESET_HOLD 3000u                 /* GLO held on: the piece back to its recipe (BLN-1, UX plan: 3 s, was 1.5; a
                                          * card from RESET_WARN says so: let go before and it only saves) */
#define RESET_WARN 1200u

/* NUDGE: a layer's button held (ENV the chord, ARP the pings, LFO the bass, SEQ the drums): its sound a small step
 * further, a few of its values each a few units, a walk pulled back to the piece's recipe (the further a value has
 * gone, the likelier it steps back), so nudges explore round the piece's sound and never wander off. The biggest
 * change said, and the layer's sound page shown, that knob lit. (1.4.0, format 29, the variety plan: Evolve's own
 * nudges, by themselves, gone: the sound moves by hand, by Drift's LFOs and the dub mixer; Vary is the patterns) */
#define NUDGE_HOLD 500u
#define SHAKE_HOLD 1500u                  /* held on: a shake (a new voice, every value a big step) */
#define NNUDGE 6
static const uint8_t NUDGE_BTN[NNUDGE] = {B_ENV, B_ARP, B_LFO, B_SEQ, B_FX, B_SAVE};
static const char *const NUDGE_NAME[NNUDGE] = {"CHORD", "PINGS", "BASS", "DRUMS", "SPACE", "NOISE"};
#define NUDGE_NP 10                             /* (format 36: ten, the chord's filter envelope in) */
static const uint8_t NUDGE_PAR[NNUDGE][NUDGE_NP] = {   /* (the FM ones, the last two of the first three, on an FM voice
                                                        * only; a repeat is chosen once) */
    {P_CATT, P_CCOL, P_CRES, P_DECAY, P_CCUT, P_CENV, P_CEDEC, P_CATT, P_CFRAT, P_CFB},   /* (format 36, the user's: Env
                                                  * and Env decay, the Chord filter page's, nudged too) */
    {P_PTON, P_PRAT, P_PLEN, P_PBEND, P_PTON, P_PLEN, P_PTON, P_PTON, P_PFRAT, P_PFB},   /* (1.4.0: Wet, off the page, left be) */
    {P_BBITE, P_BSHAPE, P_BLEN, P_BSLIDE, P_FIFTH, P_BLEN, P_BLEN, P_BLEN, P_BFRAT, P_BFB},
    {P_KTUNE, P_KLEN, P_KPUNCH, P_HTONE, P_KLEN, P_HATSLVL, P_HTONE, P_KTUNE, P_KTUNE, P_KTUNE},   /* (Hats: their level, against the kick) */
    {P_ECHO, P_FEEDBACK, P_REVERB, P_SIZE, P_CLOUD, P_ECHO, P_ECHO, P_ECHO, P_ECHO, P_ECHO},   /* (the space: FX; its shake, a new echo time) */
    {P_NCOL, P_NGRAIN, P_NTUNE, P_NROOM, P_NCOL, P_NGRAIN, P_NTUNE, P_NCOL, P_NCOL, P_NCOL},   /* (the noise: SAVE; its shake, a new character) */
};
static uint32_t nudge_seed = 0x9E3779B9u;
static int nrand(int n)
{
    nudge_seed = nudge_seed * 1664525u + 1013904223u;
    return n > 0 ? (int)((nudge_seed >> 8) % (uint32_t)n) : 0;
}
/* the bass's groove, a step to a neighbour (Drone, Offbeat, Dotted, Sync, Roller, the knob's row; Quadrant's next): back towards the
 * piece's own as often as not (pull: 0..100, how likely back when it isn't the piece's). (Format 43, the user's,
 * 2026-11-29) the reggae grooves (Steppers, Nile, Zion, Satta) a row of their own: a nudge moves among them, rarely, as
 * Quadrant's to Roller, and never out of it (a reggae piece's bass stays a reggae one) */
static void groove_step(int recipe, int pull)
{
    int g = proj.par[P_GROOVE], lo = g >= EN_GROOVE_STEP ? EN_GROOVE_STEP : 0,
        hi = g >= EN_GROOVE_STEP ? en_param_info(P_GROOVE)->hi : g > 4 ? EN_GROOVE_QUAD : 4, d;   /* (format 40:
                                                  * Quadrant, past Roller, only where the piece is: a nudge never
                                                  * takes a piece into a new format by itself) */
    if (g != recipe && nrand(100) < pull)
        d = g > recipe ? -1 : 1;
    else
        d = g == lo ? 1 : g == hi ? -1 : nrand(2) ? 1 : -1;
    if (g + d < lo || g + d > hi)                /* (format 43: the riffs' row its own) */
        d = -d;
    knob_set(P_GROOVE, g + d);
}
enum { NUDGE_HAND, NUDGE_SHAKE };
/* how a nudge goes: HAND (the button held: 3-4 values, steps
 * up to an eighth of the range), SHAKE (held on: a new voice or kit, and every value a big step). Each value walks
 * from where it is, pulled back to the recipe: back as likely as it is far from it, always back from a quarter of
 * the range away */
static uint8_t nudge_quiet;                      /* (HOME held on: the shakes all at once, said once, the page kept) */
static void nudge(int layer, int how)
{
    /* (1.4.0: the layer's pages its knobs are on: the first the one shown, unless another's moved most) */
    /* (format 36: the chord's four, its filter page between) */
    static const uint8_t SND[NNUDGE][4] = {{V_CSND, V_CFILT, V_CFM, V_CHORD}, {V_PSND, V_PFM, V_TEXTURE, V_TEXTURE},
                                           {V_BSND, V_BFM, V_BASS, V_BASS}, {V_DSND, V_HATS, V_DRUMS, V_DRUMS},
                                           {V_SPACE, V_ESND, V_SPACE, V_SPACE}, {V_NVOX, V_NSND, V_NSND, V_NSND}};
    static const uint8_t VOICE[NNUDGE] = {P_CVOICE, P_PVOICE, P_BVOICE, P_KIT, P_ETIME, P_NCHAR};
    int16_t rec[P_NPARAMS];
    uint16_t pool;
    int j, best = -1, bd = 0, fm, n, np = 0;
    uint8_t pick[NUDGE_NP];
    char vn[24] = "";
    if (how == NUDGE_SHAKE && layer == 4) {      /* the space's: another echo time */
        int nt = en_param_info(P_ETIME)->hi + 1, cur = proj.par[P_ETIME], v = (cur + 1 + nrand(nt - 1)) % nt;
        knob_set(P_ETIME, v);
        en_param_text(P_ETIME, v, vn);
    } else if (how == NUDGE_SHAKE) {             /* a new voice (another than this), first: the values then fit it */
        const en_param_t *pi = en_param_info(VOICE[layer]);
        int nv = pi->hi - pi->lo + 1 - (layer == 0), cur = proj.par[VOICE[layer]] - pi->lo, v;
        v = (cur + 1 + nrand(nv > 1 ? nv - 1 : 1)) % nv;   /* (the chord's: not Noise, the last, an effect more
                                                             * than a colour; ALGORITHM still has it; counted from
                                                             * the first: BLN-1's pings from Drop) */
        if (v == cur)
            v = (v + 1) % nv;
        set_voice(VOICE[layer], v + pi->lo);
        en_param_text(VOICE[layer], proj.par[VOICE[layer]], vn);
    }
    fm = layer < 3 && en_voice_fm(layer);
    en_piece(piece_recipe(proj.piece), rec, &pool);
    if (how == NUDGE_SHAKE && layer == 2) {      /* the bass's shake: a new groove too, a neighbour */
        int k = 0;
        groove_step(rec[P_GROOVE], 50);
        while (vn[k] && k < 10)
            k++;
        vn[k++] = ',';
        vn[k++] = ' ';
        vn[k] = 0;
        {
            char gn[12];
            int i;
            en_param_text(P_GROOVE, proj.par[P_GROOVE], gn);
            for (i = 0; gn[i] && k < 23; i++)
                vn[k++] = gn[i];
            vn[k] = 0;
        }
    }
    for (j = 0; j < (fm ? NUDGE_NP : NUDGE_NP - 2); j++) {         /* (the values to choose from, each once) */
        int q, dup = 0;
        for (q = 0; q < np; q++)
            dup |= pick[q] == NUDGE_PAR[layer][j];
        if (!dup)
            pick[np++] = NUDGE_PAR[layer][j];
    }
    n = how == NUDGE_SHAKE ? np : 3 + nrand(2);
    for (j = 0; j < n && np; j++) {
        int w = nrand(np), p = pick[w], lo = p == P_KPUNCH && proj.par[p] >= EN_KSOFT ? EN_KSOFT : en_param_info(p)->lo,
            hi = en_param_info(p)->hi;           /* (format 42: Punch nudged as before, never into its Soft zone; a hand
                                                  * takes it there, and from there it's nudged over the whole knob) */
        int st = (hi - lo) / (p == P_DECAY || p == P_CCUT || p == P_FEEDBACK ? 16 : 8), v = proj.par[p], d;
        pick[w] = pick[--np];                    /* (not twice in one nudge) */
        if (p == P_KTUNE)
            st = 2;                              /* (the kick's tune: semitones) */
        if (how == NUDGE_SHAKE)
            st = st * 3 / 2;
        if (st < 1)
            st = 1;
        d = 1 + nrand(st);                       /* a step of 1..st; back towards the recipe as likely as it is far
                                                  * from it (a quarter of the range away: always back), else either way */
        if (v != rec[p] && nrand(hi - lo) < 4 * (v > rec[p] ? v - rec[p] : rec[p] - v))
            d = v > rec[p] ? -d : d;
        else if (nrand(2))
            d = -d;
        v += d;
        v = v < lo ? lo : v > hi ? hi : v;
        d = v - proj.par[p];
        if (!d)
            continue;
        knob_set(p, v);
        if (d * d > bd * bd)
            best = p, bd = d;
    }
    if (layer == 1 && (how == NUDGE_SHAKE || nrand(2)))   /* the pings: now and then a note of one loop, another */
        en_ping_nudge();
    {   /* said: "CHORD NUDGE  Colour +9", "CHORD SHAKE  Keys" */
        char t[24], head[16], v[8];
        const char *nm = how == NUDGE_SHAKE ? vn : best >= 0 ? en_param_info(best)->name : "";
        int k = 0, i;
        while (*nm && k < (how == NUDGE_SHAKE ? 23 : 14))
            t[k++] = *nm++;
        if (how == NUDGE_HAND && best >= 0) {
            t[k++] = ' ';
            t[k++] = bd > 0 ? '+' : '-';
            itoa_u((uint32_t)(bd > 0 ? bd : -bd), v);
            for (i = 0; v[i] && k < 23; i++)
                t[k++] = v[i];
        }
        t[k] = 0;
        for (i = 0; NUDGE_NAME[layer][i]; i++)
            head[i] = NUDGE_NAME[layer][i];
        for (k = 0; (how == NUDGE_SHAKE ? " SHAKE" : " NUDGE")[k] && i < 15; k++)
            head[i++] = (how == NUDGE_SHAKE ? " SHAKE" : " NUDGE")[k];
        head[i] = 0;
        if (!nudge_quiet)
            say(head, t);
        if (!nudge_quiet)                        /* (a card in the middle too) */
            card_show(head, t, how == NUDGE_SHAKE ? K_FROST : K_PULSE, how == NUDGE_SHAKE);
    }
    if (!ui.perf && !nudge_quiet) {
        int sv = SND[layer][0], q;
        for (q = 0; q < 4 && how == NUDGE_HAND; q++) {   /* (1.4.0: the page whose knob moved most: the voice page, the FM
                                                  * one, the Hats page...) */
            if (page_hidden(SND[layer][q]))
                continue;                        /* (BLN-1: Basic: not a hidden page; the card says it) */
            for (j = 0; j < 4 && !(VIEW_KNOB[SND[layer][q]][j] == best && !fm_knob_off(SND[layer][q], j)); j++)
                ;
            if (j < 4) {
                sv = SND[layer][q];
                break;
            }
        }
        if (noise_page(sv) && !noise_page(ui.view)) {
            ui.noise_from = (uint8_t)ui.view;   /* (SAVE again goes back there) */
            ui.noise_round = 0;
        }
        set_view(sv);
        for (j = 0; j < 4; j++)
            if (vknob(ui.view, j) == best && how == NUDGE_HAND) {
                ui.touched = (int8_t)j;
                ui.touch_until = plat_ms() + 1500u;
            }
    }
}
static void groove_tick(void)                    /* (1.4.0, format 29) the bass's borrowed groove: on a phrase's first
                                                  * bar, now and then, by the bass's amount (Vary and its trim) */
{
    static uint8_t last_pb = 0xFF;
    uint8_t pb = en_phrase_bar;
    const int t = proj.par[P_BVARY];
    const float a = t <= -50 ? 0.0f : 100.0f * en_vary_amount(proj.par[P_VARY] + t);   /* (format 35: the amount, on
                                                  * the knob's new scale) */
    if (pb == last_pb)
        return;
    last_pb = pb;
    if (pb != 0 || !en_playing || en_frozen || a <= 0.0f || ui.lock)   /* (Lock, or the bass held: it rests) */
        return;
    if ((float)nrand(4000000) < a * a * 7.0f) {   /* the bass's groove, rarely, to a neighbour and back: as the square
                                                  * of the amount, no threshold (100: 7 phrases in 400, every few
                                                  * minutes, as Evolve 100 had it; 50: a quarter of that; 0 never) */
        int16_t rec[P_NPARAMS];
        uint16_t pool;
        en_piece(piece_recipe(proj.piece), rec, &pool);
        groove_step(rec[P_GROOVE], 70);
    }
}
static void ask_done(int st);
/* (1.5.0, the user's: a header message for 1.3 s couldn't be read) the question's outcome, on the whole screen in the
 * question's style (draw_out): OUT_SHOW, or till a button, key or knob after OUT_GRACE (that press doing nothing
 * else: the answer's knob, still turning, doesn't take it away at once) */
#define OUT_SHOW 3000u
#define OUT_GRACE 400u
#define K_WARN K_PULSE                   /* (not done, not stored: the warning's amber; an error, a delete: K_FROST) */
static int out_on(uint32_t now) { return ui.out_until && (int32_t)(ui.out_until - now) > 0; }
static void out_cpy(char *d, const char *s, uint32_t n)
{
    uint32_t i = 0;
    while (s && s[i] && i + 1u < n)
        d[i] = s[i], i++;
    d[i] = 0;
}
static void out_show(const char *head, const char *word, uint16_t col, const char *sub, uint16_t scol, const char *name)
{
    out_cpy(ui.out_head, head, sizeof ui.out_head);
    out_cpy(ui.out_word, word, sizeof ui.out_word);
    out_cpy(ui.out_sub, sub, sizeof ui.out_sub);
    out_cpy(ui.out_name, name, sizeof ui.out_name);
    ui.out_col = col, ui.out_scol = scol;
    ui.out_t0 = plat_ms();
    ui.out_until = (ui.out_t0 + OUT_SHOW) | 1u;
    ui.sig[0] = ui.sig[1] = ui.sig[2] = 0;
}
static void out_end(int early)                   /* gone (early: a press took it away; the header's copy too) */
{
    ui.out_until = 0;
    ui.sig[0] = ui.sig[1] = ui.sig[2] = 0;
    if (early)
        ui.msg_until = 0;
}
/* (1.5.0, step 4) the set protocol's question up (setwire.c): GLO alone yes; any other button, key or knob no; then
 * nothing more till every button and key is let go (their releases and holds do nothing). The outcome up after it:
 * any button, key or knob takes it away, and does nothing else */
static void ask_input(void)
{
    const uint32_t btn = plat_buttons(), keys = plat_keys(), press = btn & ~ui.btn, kp = keys & ~ui.keys;
    int e, turned = 0;
    for (e = 0; e < NE; e++)
        turned |= plat_enc(e) != 0;
    ui.btn = btn, ui.keys = keys;
    ui.btn_used |= btn;
    ui.reset_done = 1;                           /* (GLO held on: no reset after it) */
    midi_in();
    if (btn || keys || turned)
        ui.act_t = plat_ms();
    if (turned && (ui.ask_swallow || sxw_asking() || ui.out_until))
        ui.turn_t = plat_ms();                   /* (a knob still turning after it answered or took the outcome away:
                                                  * its detents swallowed too, till it rests) */
    if (sxw_asking() && (press || kp || turned)) {
        ui.ask_swallow = 1;
        ask_done(sxw_answer(press == 1u << B_GLO && !kp && !turned));
    } else if (ui.out_until && (press || kp || turned)) {
        ui.ask_swallow = 1;
        if (plat_ms() - ui.out_t0 >= OUT_GRACE)
            out_end(1);
    }
    if (!btn && !keys && plat_ms() - ui.turn_t >= 250u)
        ui.ask_swallow = 0;
}
/* (the user's, 2026-11-22) the Set page's KNOB 4, Load: a stored set loaded from the FM-1 itself. A click a stored set
 * (the empty numbers skipped; it stops at the first and the last), the big ring showing the one chosen: its number in
 * the ring, its place among the eight round it, its name and pieces under it. Resting on it LOAD_REST, the FM-1 asks
 * LOAD SET n? <name>, the question a load from the computer asks (setwire.c's sxw_load: the same screen, answer,
 * outcome and STATUS; GLO yes, anything else no, 30 s), and its yes loads it as APPLY's does (ask_done). Only while
 * stopped, as the computer's; while playing, or with no set stored, a turn only says so */
#define LOAD_REST 1200u                          /* (the big ring's own time, OCT_SHOW: the question comes as the ring
                                                  * would start to fade, so the set last shown is the set asked; a slow
                                                  * turn, a click a second, still moves on before it) */
static void sp_int(uint32_t v);
static void ask_cat(char *t, uint32_t *k, const char *s, uint32_t max);
static char ld_help[PROJ_NAME + 16];             /* (the big ring's line: "Echospace 12, 5 pieces") */
static uint8_t ld_nlen;                          /* (its name's length: the outcome's name) */
static void load_said(const char *head, const char *line)   /* the header's word, and the reader's whole line */
{
    say_as(head, 0, 0);
    if (ann_on()) {
        ann_say(line, 0, ANN_NOW);
        sp_said = 1;
    }
}
static void load_turn(int i, int32_t e)
{
    const uint32_t now = plat_ms(), m = load_mask();
    const char *lb = KNOB_LABEL[ui.view][i];
    int ix = ui.ld ? ui.ld - 1 : -1, n, j;
    char nm[PROJ_NAME + 1], d[4];
    uint32_t len, np = 0;
    int f;
    ui.ld_t = 0;
    if (en_playing) {                            /* (as the computer's: sets load only while stopped) */
        big_show_text(lb, "Stop", 0.0f, K_DIM);
        ui.big_help = "Stop first: sets load only while stopped";
        load_said("STOP FIRST", "Load, stop first: sets load only while stopped");
        return;
    }
    if (!m) {
        big_show_text(lb, "None", 0.0f, K_DIM);
        ui.big_help = "No sets stored: send one from the Sets page";
        load_said("NO SETS STORED", "Load, no sets stored");
        return;
    }
    if (!accel_off) {                            /* (a switch's: the encoder's double counts within 35 ms as one) */
        static uint32_t t0;
        if (now - t0 < 35u)
            return;
        t0 = now;
    }
    for (n = accel_off ? (e < 0 ? (int)-e : (int)e) : 1; n > 0; n--) {   /* (the next stored, that way) */
        j = ix < 0 ? (e > 0 ? -1 : (int)SXW_NSETS) : ix;
        do
            j += e > 0 ? 1 : -1;
        while (j >= 0 && j < (int)SXW_NSETS && !(m >> j & 1u));
        if (j < 0 || j >= (int)SXW_NSETS)
            break;                               /* (the first or the last: it stays) */
        ix = j;
    }
    if (ix < 0 || !(m >> ix & 1u))               /* (the one chosen before gone since: the nearest end, that way) */
        for (ix = e > 0 ? (int)SXW_NSETS - 1 : 0; !(m >> ix & 1u); ix += e > 0 ? -1 : 1)
            ;
    ui.ld = (uint8_t)(ix + 1);
    ui.ld_t = now | 1u;
    nm[0] = 0;
    if ((f = plat_fs_find(FS_SET, (uint32_t)ix, 0, &len)) < 0 || project_set_info(f, len, nm, &np))
        nm[0] = 0, np = 0;                       /* (not one this DUB-1 reads: asked, its answer says so) */
    {
        uint32_t k = 0;
        ask_cat(ld_help, &k, nm[0] ? nm : "no name", sizeof ld_help - 1u);
        ld_nlen = (uint8_t)k;
        if (np) {
            char t[4];
            itoa_u(np, t);
            ask_cat(ld_help, &k, ", ", sizeof ld_help - 1u);
            ask_cat(ld_help, &k, t, sizeof ld_help - 1u);
            ask_cat(ld_help, &k, np == 1u ? " piece" : " pieces", sizeof ld_help - 1u);
        }
    }
    d[0] = (char)('1' + ix), d[1] = 0;
    big_show_text(lb, d, (float)ix / (float)(SXW_NSETS - 1u), K_ACC);
    ui.big_help = ld_help;
    if (ann_on()) {                              /* ("Load, set 3, Echospace 12", once the knob rests a moment) */
        sp_n = 0;
        sp_cat("Load, set ");
        sp_int((uint32_t)ix + 1u);
        sp_cat(", ");
        sp_cat(nm[0] ? nm : "no name");
        ann_later(sp_buf, ANN_NOW, 120u, now);
        sp_said = 1;
    }
}
static void load_tick(void)                      /* (every frame) the knob rested on a set: its question */
{
    const uint32_t now = plat_ms();
    char t[16], why[24];
    int rc;
    uint32_t k = 0;
    if (!ui.ld_t || now - ui.ld_t < LOAD_REST)
        return;
    ui.ld_t = 0;
    if (ui.view != V_SMODE || ui.touched != 3 || !ui.ld || sxw_asking() || ui.out_until)
        return;                                  /* (moved on: another page, another knob, the grid; a question up) */
    if ((rc = sxw_load(ui.ld - 1u, now)) == 0) {
        ui.big_until = 0;                        /* (asked: ask_watch says it, draw_ask shows it) */
        return;
    }
    ask_cat(t, &k, "LOAD SET ", sizeof t - 1u);
    t[k++] = (char)('0' + ui.ld), t[k] = 0;
    k = 0;
    ask_cat(why, &k, rc == -1 ? "only while stopped" : rc == -2 ? "the computer is busy"   /* (the outcome's line: 23
                                                  * characters at most) */
                     : rc == SXW_E_NONE ? "no longer stored" : rc == SXW_E_NEWER ? "made by a newer BLN-1"
                     : "a set it can't read", sizeof why - 1u);
    say(t, rc == -1 ? "STOP FIRST" : "NOT LOADED");
    ld_help[ld_nlen < sizeof ld_help ? ld_nlen : 0] = 0;   /* (the name alone, as every outcome shows it) */
    out_show(t, rc == -1 ? "STOP FIRST" : "NOT LOADED", K_WARN, why, K_TEXT, ld_help);
}
/* (the user's, 2026-11-23) the Set page's KNOB 3, Store: the pieces as they are now kept as a stored set, from the
 * FM-1 itself. At rest the knob shows the set it would store into (store_def: the set loaded, else the first empty);
 * the first click wakes it on that one, each click after it the next set number, used or empty (1 to 8, stopping at
 * the ends), the big ring showing the number and what is there ("empty", "replaces Night Set"). Resting on it
 * LOAD_REST (Load's), the FM-1 saves the pieces (as GLO held does), writes them as a set and asks STORE SET n? <name>,
 * the question a set sent from the computer asks (setwire.c's sxw_store: the same screen, answer, outcome and STATUS;
 * GLO yes, anything else no, 30 s). The set: the set loaded's pieces (1 to its last; all eight with none loaded) and its
 * name ("SET n" with none), its Mode, Transition, sirens and Tune the player's now. Its yes makes it the set loaded
 * (no LOAD IT NOW?: the pieces are it). Only while stopped, as Load; while playing a turn only says so */
static char st_help[PROJ_NAME + 16];             /* (the big ring's line: "empty", "replaces Night Set") */
static void store_turn(int i, int32_t e)
{
    const uint32_t now = plat_ms();
    const char *lb = KNOB_LABEL[ui.view][i];
    int ix = ui.st ? ui.st - 1 : store_def(), n = accel_off ? (e < 0 ? (int)-e : (int)e) : 1;
    char nm[PROJ_NAME + 1], d[2];
    uint32_t len, np, k = 0;
    int f;
    ui.st_t = 0;
    if (en_playing) {                            /* (as Load: the erases interrupt the sound) */
        ui.st = 0;
        big_show_text(lb, "Stop", 0.0f, K_DIM);
        ui.big_help = "Stop first: sets store only while stopped";
        load_said("STOP FIRST", "Store, stop first: sets store only while stopped");
        return;
    }
    if (!accel_off) {                            /* (a switch's: the encoder's double counts within 35 ms as one) */
        static uint32_t t0;
        if (now - t0 < 35u)
            return;
        t0 = now;
    }
    if (!ui.st)                                  /* (the first click: the set it offers, not moved yet) */
        n--;
    ix += e > 0 ? n : -n;
    ix = ix < 0 ? 0 : ix >= (int)SXW_NSETS ? (int)SXW_NSETS - 1 : ix;
    ui.st = (uint8_t)(ix + 1);
    ui.st_t = now | 1u;
    nm[0] = 0;
    if ((f = plat_fs_find(FS_SET, (uint32_t)ix, 0, &len)) >= 0 && project_set_info(f, len, nm, &np))
        nm[0] = 0;                               /* (there, not one this DUB-1 reads: replaced all the same) */
    if (f < 0) {
        ask_cat(st_help, &k, "empty", sizeof st_help - 1u);
    } else {
        ask_cat(st_help, &k, "replaces ", sizeof st_help - 1u);
        ask_cat(st_help, &k, nm[0] ? nm : "a set without a name", sizeof st_help - 1u);
    }
    d[0] = (char)('1' + ix), d[1] = 0;
    big_show_text(lb, d, (float)ix / (float)(SXW_NSETS - 1u), K_ACC);
    ui.big_help = st_help;
    if (ann_on()) {                              /* ("Store, set 3, replaces Night Set", once the knob rests a moment) */
        sp_n = 0;
        sp_cat("Store, set ");
        sp_int((uint32_t)ix + 1u);
        sp_cat(", ");
        sp_cat(st_help);
        ann_later(sp_buf, ANN_NOW, 120u, now);
        sp_said = 1;
    }
}
static void store_tick(void)                     /* (every frame) the knob rested on a set: saved, written, asked */
{
    const uint32_t now = plat_ms();
    char t[16], nm[PROJ_NAME + 1];
    uint32_t k = 0, ix;
    int rc;
    if (!ui.st_t || now - ui.st_t < LOAD_REST)
        return;
    ui.st_t = 0;
    ix = ui.st - 1u;
    ui.st = 0;                                   /* (at rest again: the knob shows the set it offers) */
    if (ui.view != V_SMODE || ui.touched != 2 || sxw_asking() || ui.out_until)
        return;                                  /* (moved on: another page, another knob, the grid; a question up) */
    if (proj.name[0]) {                          /* (the set's name: the set loaded's, else "SET n") */
        ask_cat(nm, &k, proj.name, PROJ_NAME);
    } else {
        ask_cat(nm, &k, "SET ", PROJ_NAME);
        nm[k++] = (char)('1' + ix), nm[k] = 0;
    }
    rc = sxw_store(ix, nm, proj.setlen ? proj.setlen : NPIECES, now);
    if (rc == 0 || rc == -4)
        ui.dirty = 0;                            /* (the pieces saved first) */
    if (rc == 0) {
        ui.big_until = 0;                        /* (asked: ask_watch says it, draw_ask shows it) */
        return;
    }
    k = 0;
    ask_cat(t, &k, "STORE SET ", sizeof t - 1u);
    t[k++] = (char)('1' + ix), t[k] = 0;
    if (rc == -3 || rc == -4) {
        warn(t, "FLASH ERROR");
        out_show(t, "FLASH ERROR", K_FROST, rc == -3 ? "not stored, not saved" : "not stored", K_TEXT, nm);
        return;
    }
    say(t, rc == -1 ? "STOP FIRST" : "NOT STORED");
    out_show(t, rc == -1 ? "STOP FIRST" : "NOT STORED", K_WARN, rc == -1 ? "only while stopped" : rc == -2 ?
             "the computer is busy" : "not a set it can store", K_TEXT, nm);
}

/* (beta2, the user's: a set stored from the computer into the set loaded didn't change what played: loading copies a
 * set into the pieces) its STORED outcome over (or taken away), LOAD IT NOW? (sxw_load's question: GLO yes, anything
 * else no, 30 s; its yes LOADED as the Load knob's). Not askable then (the music started, the computer busy): the
 * outcome again, saying so (STORED, load it to hear it) */
static void again_tick(void)
{
    char t[16], nm[PROJ_NAME + 1];
    uint32_t k = 0, i;
    if (!ui.again || ui.out_until || sxw_asking())
        return;
    i = ui.again - 1u;
    ui.again = 0;
    for (k = 0; sxw.name[k] && k < PROJ_NAME; k++)   /* (the set's name: the question's, which a refusal leaves) */
        nm[k] = sxw.name[k];
    nm[k] = 0;
    if (sxw_load_again(i, plat_ms()) == 0)
        return;                                  /* (asked: ask_watch says it, draw_ask shows it) */
    k = 0;
    ask_cat(t, &k, "STORE SET ", sizeof t - 1u);
    t[k++] = (char)('1' + i), t[k] = 0;
    say(t, "LOAD IT TO HEAR IT");
    out_show(t, "STORED", K_ACC, "load it to hear it", K_TEXT, nm);
}
static void studio_key(int k, int down)
{
    static const char *const INS[] = {"CHORD", "PINGS", "BASS", "KICK", "SHAKER", "OPEN", "RIM", "CLAP"};
    const int t = sxw_ins(plat_ms()) - 1;
    sxw_key(k, down, en_playing ? (int)((en_bars - 1u) & 15u) : 0x80);
    en_audition(t, k - 12, down);
    if (down && (unsigned)t < sizeof INS / sizeof INS[0]) {
        static const char *const IV[12] = {"R", "b2", "2", "b3", "3", "4", "b5", "5", "b6", "6", "b7", "7"};
        char b[8];
        const int s = k - 12;
        uint32_t n = 0;
        if (s < 0)
            b[n++] = '-';
        else if (s >= 12)
            b[n++] = '+';
        {
            const char *iv = t >= 1 && t <= 2 ? IV[(s % 12 + 12) % 12] : "HIT";
            while (*iv && n < 7u)
                b[n++] = *iv++;
        }
        b[n] = 0;
        card_show(INS[t], b, K_FROST, 0);
    }
}
/* What BLN Web Studio follows its emulator by (web/emu/amb_web.c's web_mirrored; Ugo 2026-12-27): the state, then the presses
 * since, then the values changed since, each once, as they are now. In order:
 *   0 the length of the state (these 28 bytes: a newer BLN-1 may add to its end), 1 the page (V_*), 2 the piece,
 *   3 flags (1 playing, 2 the Arrangement page's keys, 4 dub hold, 8 Lock, 16 the Play synth muted), 4 the strip's part or
 *   the siren's page, 5 the Chords slot | the lane << 4, 6 the step held | the bar << 4, 7 the Play octave + 2, 8 the
 *   parts muted, 9 soloed, 10 MASTER 0..64, 11 the sixteenth playing (0x80: stopped), 12 u16 the moves held (EN_PF_*),
 *   14 u16 the effects held (EN_FX_* bits), 16 u16 the buttons down, 18 u32 the keys down, 22 u16 the buttons lit,
 *   24 u32 the keys lit; then u8 n, n events (MIR_*), and to the end u16 index, i16 value: a P_*; 0x4000 + 0..5 Energy,
 *   Wet, Drive, EQ low, mid, high, + 6.. the Play synth's (EN_SY_*); 0x4100 the scale, + 1 the lights, + 2 Values
 *   and Pages and the Drop picked, + 3 the Transition; 0x8000 + siren x 4 + knob */
#define MIR_NST 28u
#define MIR_MAX 48u                              /* (values an answer: the rest in the next) */
static uint32_t mir_put(uint8_t *d, uint32_t w, uint32_t id, int v)
{
    sxw_wr16(d + w, id), sxw_wr16(d + w + 2, (uint32_t)v & 0xFFFFu);
    return w + 4u;
}
#ifdef EN_HOST                                   /* (the browser's emulator tells the Studio so; the FM-1 itself never does) */
static uint32_t sxw_mirror(uint8_t *d, int fresh)
{
    static const uint16_t LIVE[6] = {K_ENERGY, K_DUB, K_DRIVE, K_EQLO, K_EQMID, K_EQHI};
    uint32_t w, i, n = 0;
    if (fresh || mir.piece != proj.piece)        /* (another piece: its values are not this one's changes) */
        for (i = 0; i < P_NPARAMS; i++)
            mir.v[i >> 5] &= ~(1u << (i & 31));
    if (fresh) {
        memset(mir.v, 0, sizeof mir.v);
        mir.sir = 0, mir.set = 0, mir.n = 0;
    }
    mir.piece = proj.piece;
    d[0] = MIR_NST, d[1] = ui.view, d[2] = proj.piece;
    d[3] = (uint8_t)((en_playing ? 1u : 0u) | (ui.perf ? 2u : 0u) | (en_frozen ? 4u : 0u) | (ui.lock ? 8u : 0u) |
                     (ui.syn_mute ? 16u : 0u));
    d[4] = ui.view == V_SIREN ? sir_page : strip_part;
    d[5] = (uint8_t)(ui.slot | ui.lane << 4), d[6] = (uint8_t)(step_at() | pat_bar() << 4), d[7] = (uint8_t)(ui.syn_oct + 2);
    d[8] = (uint8_t)ui.mutes, d[9] = (uint8_t)ui.solo, d[10] = (uint8_t)(plat_master() >> 6);
    d[11] = (uint8_t)(en_playing ? (en_bars - 1u) & 15u : 0x80u);
    sxw_wr16(d + 12, ui.moves), sxw_wr16(d + 14, ui.pfx), sxw_wr16(d + 16, mir.btn);
    sxw_wr16(d + 18, mir.keys & 0xFFFFu), sxw_wr16(d + 20, mir.keys >> 16), sxw_wr16(d + 22, mir.lb);
    sxw_wr16(d + 24, mir.lk & 0xFFFFu), sxw_wr16(d + 26, mir.lk >> 16);
    w = MIR_NST;
    d[w++] = mir.n;
    for (i = 0; i < mir.n; i++)
        d[w++] = mir.ev[i];
    mir.n = 0;
    for (i = 0; i < P_NPARAMS && n < MIR_MAX; i++)
        if (mir.v[i >> 5] >> (i & 31) & 1u)
            mir.v[i >> 5] &= ~(1u << (i & 31)), w = mir_put(d, w, i, proj.par[i]), n++;
    for (i = 0; i < 6u + EN_NSY && n < MIR_MAX; i++) {
        const uint32_t k = i < 6u ? LIVE[i] : K_SYVOICE + i - 6u;
        if (mir.v[k >> 5] >> (k & 31) & 1u)
            mir.v[k >> 5] &= ~(1u << (k & 31)), w = mir_put(d, w, 0x4000u + i, knob_get((int)k)), n++;
    }
    for (i = 0; i < EN_NSIR * EN_NSK && n < MIR_MAX; i++)
        if (mir.sir >> i & 1u)
            mir.sir &= ~(1u << i), w = mir_put(d, w, 0x8000u + i, proj.sir[i / EN_NSK][i % EN_NSK]), n++;
    for (i = 0; i < 4u && n < MIR_MAX; i++)
        if (mir.set >> i & 1u)
            mir.set &= (uint8_t)~(1u << i), n++,
            w = mir_put(d, w, 0x4100u + i, i == 0 ? proj.pool : i == 1 ? proj.leds : i == 2 ? proj.values : knob_get(K_TRANS));
    return w;
}
#endif
static void mir_input(uint32_t btn, uint32_t keys)   /* the presses, for it */
{
    uint32_t i, b = btn ^ mir.btn, k = keys ^ mir.keys;
    mir.btn = btn, mir.keys = keys;
    for (i = 0; i < NB; i++)
        if (b >> i & 1u)
            mir_ev((MIR_BTN + i) | (btn >> i & 1u) << 7);
    for (i = 0; i < NKEYS; i++)
        if (k >> i & 1u)
            mir_ev(i | (keys >> i & 1u) << 7);
}
/* THE DONGLE (Ugo 2026-12-27: "in dongle mode the device shall not play its own music or change its state at all. When the
 * fm1 is in dongle mode it needs to control studio only"): while BLN Web Studio asks for it (setwire.c's DONGLE), this BLN-1
 * is stopped and silent, and nothing done on it is done here: the presses, the keys and the encoders' clicks go to the
 * Studio, whose own BLN-1 (the browser's) acts on them; its lights come back. The pieces, the page, the
 * mutes, what isn't saved yet: all as they were when it ends (once nothing is held).
 *   asked: u8 2, u16 the buttons to light, u32 the keys; then, for the screen, DG_SHOW bytes (sxw_show's, from the
 *   Studio's BLN-1; without them the splash) (what more comes is left alone)
 *   answered: u8 15 (this part's length), u16 buttons down, u32 keys down, u8 MASTER 0..64, 7 x u8 clicks + 64 (SELECT,
 *   ALGORITHM, PRESETS, KNOB 1-4) since the last; then u8 n, n events (MIR_*, + 0x80 pressed) */
#define DG_SHOW 61u                              /* POS_N, the song's place (pos_pack), + SP_NB bands 0..255 */
static struct {
    uint32_t lk;
    uint16_t lb;
    uint8_t on, shown;                           /* (shown: show holds the Studio's) */
    int8_t acc[NE];
    uint8_t show[DG_SHOW];
} dg;
static volatile uint8_t ui_quiet;                      /* (the FM-1's volume at 0: a dub hold or a tail would ring on) */
static uint32_t sxw_dongle_io(uint8_t *d, uint32_t k, int fresh)
{
    uint32_t i, w = 15;
    if (fresh) {
        memset(dg.acc, 0, sizeof dg.acc);
        mir.n = 0;
    }
    if (k >= 7u)
        dg.lb = (uint16_t)(d[1] | d[2] << 8), dg.lk = d[3] | (uint32_t)d[4] << 8 | (uint32_t)d[5] << 16 | (uint32_t)d[6] << 24;
    dg.shown = k >= 7u + DG_SHOW;
    if (dg.shown)
        memcpy(dg.show, d + 7, DG_SHOW);
    d[0] = (uint8_t)w;
    sxw_wr16(d + 1, mir.btn), sxw_wr16(d + 3, mir.keys & 0xFFFFu), sxw_wr16(d + 5, mir.keys >> 16);
    d[7] = (uint8_t)(plat_master() >> 6);
    for (i = 0; i < NE; i++)
        d[8 + i] = (uint8_t)(dg.acc[i] + 64), dg.acc[i] = 0;
    d[w++] = mir.n;
    for (i = 0; i < mir.n; i++)
        d[w++] = mir.ev[i];
    mir.n = 0;
    return w;
}
static void keys_in(uint32_t keys);
static int dongle(uint32_t btn, uint32_t keys)   /* 1: the controls are the Studio's */
{
    uint32_t i;
    int32_t e;
    if (!sxw_dongle(plat_ms())) {
        if (!dg.on)
            return 0;
        for (i = 0; i < NE; i++)
            (void)plat_enc((int)i);
        if (btn || keys)                         /* (still held from there: not a press here) */
            return 1;
        ui.sig[0] = ui.sig[1] = ui.sig[2] = 0;   /* (the screen drawn again) */
        ui.act_t = plat_ms();
        ui_quiet = dg.on = 0;
        return 0;
    }
    if (!dg.on) {
        dg.on = ui_quiet = 1;
        ui.sig[0] = ui.sig[1] = ui.sig[2] = 0;
        keys_in(0);                              /* (what's held, let go; a button's release does nothing) */
        ui.btn = 0, ui.btn_used = ~0u, ui.oct_both = 0, edit_new = 0;
        if (en_playing)
            en_play(0);
    }
    {
        uint32_t pkt;
        while (plat_midi_in(&pkt)) {}            /* (nor MIDI's: not kept for later) */
    }
    mir_input(btn, keys);
    for (i = 0; i < NE; i++)
        if ((e = plat_enc((int)i)) != 0) {
            e += dg.acc[i];
            dg.acc[i] = (int8_t)(e > 60 ? 60 : e < -60 ? -60 : e);
        }
    return 1;
}
static void keys_in(uint32_t keys)  /* the keys pressed and let go */
{
    uint32_t i, ch;
    ch = keys ^ ui.keys;
    ui.keys = keys;
    for (i = 0; i < NKEYS; i++)
        if (ch >> i & 1u) {
            int down = (int)(keys >> i & 1u);
            if (sxw_ins(plat_ms())) {            /* (BLN-1, Ugo 2026-12-16) BLN Web Studio's instrument window: the keys
                                                  * play it, F4 its root, and go to the Studio (its REC) */
                studio_key((int)i, down);
                continue;
            }
            if (syn_page(ui.view)) {             /* (BLN-1, Ugo 2026-12-21) the Play pages: the keys a synth */
                syn_key((int)i, down);
                continue;
            }
            if ((ui.view == V_PAT || ui.view == V_STEP) && !ui.perf) {   /* the Pattern page: the white keys, the
                                                  * lane's steps (format 38: on their release; held, their own knobs) */
                pattern_key(i, keys, down);
                continue;
            }
            if (ui.view == V_CHORDS && !ui.perf) {   /* the Chords page: the keys, the slot's root */
                if (down)
                    slot_key(i);
                continue;
            }
            if (ui.perf)
                perf_key(i, (int)(keys >> i & 1u));
            else if (keys >> i & 1u)
                toggle_note((int)((5u + i) % 12u));   /* key 0 is F3 */
        }
}
static void input(void)
{
    uint32_t btn = plat_buttons(), keys = plat_keys(), ch, i;
    int32_t e;
    if (!(sxw_asking() || ui.ask_swallow || ui.out_until) && dongle(btn, keys))
        return;                                  /* (a question of the set protocol's is answered here all the same) */
#ifdef EN_HOST
    if (!dg.on)
        mir_input(btn, keys);
#endif
    if (ui.out_until && !out_on(plat_ms()))
        out_end(0);
    if (sxw_asking() || ui.ask_swallow || ui.out_until) {
        ask_input();
        return;
    }
    ch = btn ^ ui.btn;
    ui.btn = btn;
    for (i = 0; i < NB; i++) {
        uint32_t m = 1u << i;
        if (!(ch & m))
            continue;
        if (btn & m) {
            ui.btn_used &= ~m;
            ui.down_t[i] = plat_ms();
            if (i == B_GLO)
                ui.reset_done = 0, ui.reset_warned = 0;
            if (i == B_PLAY)                   /* transport on the press */
                button((int)i);
            if (i == B_OCTDN || i == B_OCTUP)
                oct_press((int)i);
        } else if (i == B_OCTDN || i == B_OCTUP) {
            oct_release((int)i);
        } else if (i == B_REC && (ui.btn_used & m)) {   /* (BLN-1: REC held and let go: dub hold off, if it held it) */
            rec_release();
        } else if (i == B_EDIT) {               /* EDIT: the Chords page (a tap), the next chord (held) */
            edit_released(plat_ms() - ui.down_t[B_EDIT]);
        } else if (i == B_GLO && !(ui.btn_used & m) && plat_ms() - ui.down_t[B_GLO] >= NUDGE_HOLD) {
            mir_ev(MIR_SAVED);
            do_save();                           /* GLO held and let go: saved (held on: the reset, below, unsaved) */
            if (!ui.dirty)
                card_show("SAVED", "all eight pieces", K_ACC, 0);
        } else if (i == B_SEL && !(ui.btn_used & m) && plat_ms() - ui.down_t[B_SEL] >= NUDGE_HOLD) {
            lock_toggle();                       /* (SEL held: Lock; a tap, PERFORM) */
        } else if (!(ui.btn_used & m) && i != B_PLAY) {
            button((int)i);
        }
    }
    oct_hold();
    syn_tick();
    for (i = 0; i < NNUDGE; i++) {               /* a layer's button held: a nudge; held on: a shake (its release
                                                  * then does nothing) */
        static uint8_t shaken;
        uint32_t m = 1u << NUDGE_BTN[i], held = plat_ms() - ui.down_t[NUDGE_BTN[i]];
        if (!(btn & m)) {
            shaken &= (uint8_t)~(1u << i);
        } else if (!(ui.btn_used & m) && held >= NUDGE_HOLD) {
            ui.btn_used |= m;
            nudge((int)i, NUDGE_HAND);
        } else if ((ui.btn_used & m) && held >= SHAKE_HOLD && !(shaken >> i & 1u) &&
                   (int32_t)(ui.turn_t - ui.down_t[NUDGE_BTN[i]]) <= 0) {
            shaken |= (uint8_t)(1u << i);
            nudge((int)i, NUDGE_SHAKE);
        }
    }
    {   /* (1.3.0) HOME held on (1.5 s, nothing turned meanwhile): a shake of everything that shakes,
         * the chord, the pings, the bass, the drums and the noise, at once; again and again, till something sounds */
        static uint8_t home_shaken;
        const uint32_t m = 1u << B_HOME;
        if (!(btn & m)) {
            home_shaken = 0;
        } else if (!home_shaken && !(ui.btn_used & m) && plat_ms() - ui.down_t[B_HOME] >= SHAKE_HOLD &&
                   (int32_t)(ui.turn_t - ui.down_t[B_HOME]) <= 0) {
            static const uint8_t ALL[5] = {0, 1, 2, 3, 5};
            int j;
            home_shaken = 1;
            ui.btn_used |= m;
            nudge_quiet = 1;
            for (j = 0; j < 5; j++)
                nudge(ALL[j], NUDGE_SHAKE);
            nudge_quiet = 0;
            say("SHAKE", "EVERYTHING");
            card_show("SHAKE ALL", "chord pings bass drums noise", K_FROST, 1);
        }
    }
    if ((btn >> B_EDIT & 1u) && !edit_new && plat_ms() - ui.down_t[B_EDIT] >= SHAKE_HOLD &&
        (int32_t)(ui.turn_t - ui.down_t[B_EDIT]) <= 0) {   /* EDIT held on: a new progression, the walk's chords
                                                  * all walked again (yours, the gaps and the one playing kept) */
        edit_new = 1;
        en_prog_rewalk();
        say("NEW CHORDS", EN_WALK_NAME[(proj.par[P_PMODE] & 3) % EN_NWALK]);
        card_show("NEW CHORDS", EN_WALK_NAME[(proj.par[P_PMODE] & 3) % EN_NWALK], K_FROST, 1);
    }
    ch = keys ^ ui.keys;
    keys_in(keys);
    if (btn || keys || ch)
        ui.act_t = plat_ms();
    midi_in();
    ext_watch();
    if ((e = plat_enc(EN_SELECT)) != 0) {        /* (1.4.0, the user's: the DJ filter, on every page, as the Form
                                                  * page's KNOB 1; its notch at Off; a ring while it turns. 1.5.1, the
                                                  * user's: no more HOME held + SELECT for the tempo, AMB-1's: a piece's
                                                  * tempo isn't played mid-song, and the Key page has it) */
        char t[12];
        turn(EN_SELECT, K_FILTER, e);
        knob_text(K_FILTER, t);
        say_name("FILTER", t);
        big_show_help(K_FILTER, "Filter", K_ACC, "Shut: under water. Open: thin");
        ui.turn_t = plat_ms();
    }
    if ((e = plat_enc(EN_ALGO)) != 0) {         /* a layer's page: its voice; the Chords page: the walk; elsewhere: nothing */
        int vp = view_voice(ui.view);
        if (syn_page(ui.view)) {                 /* (BLN-1, Ugo's 2026-12-21) the Play pages: Reso */
            char t[8];
            knob_set(K_SYRES, knob_get(K_SYRES) + 2 * (int)e);
            knob_text(K_SYRES, t);
            say_name("RESO", t);
            big_show_help(K_SYRES, "Reso", K_ACC, "The filter's peak");
        } else if (ui.view == V_DESC) {                 /* (BLN-1, format 44) the Drop page: Lock in, the descent's last stage */
            knob_set(K_DSLOCK, knob_get(K_DSLOCK) + (int)e);
            big_show_help(K_DSLOCK, "Lock in", K_ACC, "The groove held at the piece's energy");
        } else if (glide_page(ui.view)) {        /* (format 41) a glide page: what it moves, round, as KNOB 1 */
            const int k = ui.view == V_NGLIDE, n = k ? EN_NNGT : EN_NCGT, p = k ? P_NGTGT : P_CGTGT;
            if (fm_knob_off(ui.view, 0)) {
                big_show_help(p, "Target", K_DIM, GLIDE_OFF);   /* (Endless: as its knobs, the value kept; a Wander's live) */
            } else {
                const int d = ((proj.par[p] + (int)(e % n)) % n + n) % n;
                knob_set(p, d);
                say_name("TARGET", k ? EN_NGT_NAME[d] : EN_CGT_NAME[d]);
                big_show_help(p, "Target", k ? K_NOISE : K_PAD, "What the glide moves");
            }
        } else if (noise_page(ui.view) && ui.view != V_NLFO) {   /* the Noise pages: its character */
            int c = ((proj.par[P_NCHAR] + (int)(e % EN_NNCHAR)) % EN_NNCHAR + EN_NNCHAR) % EN_NNCHAR;
            knob_set(P_NCHAR, c);
            say_name("NOISE", EN_NCHAR_NAME[c]);
            big_show(P_NCHAR, "Noise", K_NOISE);  /* (1.4.0, the user's: ALGORITHM big in the centre too) */
        } else if (ui.view == V_CHORDS || ui.view == V_WALK) {   /* the walk's character: its chords walked again, at
                                                  * once (1.4.0: the Walk page's KNOB 1 too) */
            int w = (((proj.par[P_PMODE] & 3) + (int)(e % EN_NWALK)) % EN_NWALK + EN_NWALK) % EN_NWALK;
            knob_set(P_PMODE, (proj.par[P_PMODE] & (EN_PLOOP | EN_PHOLD)) | w);
            en_prog_rewalk();
            {   /* the character, and what it does */
                static const char *const WHAT[EN_NWALK] = {"Home: stays near home", "Wander: roams wider",
                                                         "Free: goes anywhere"};
                say("WALK", WHAT[w]);
            }
        } else if (ui.view == V_NLFO) {          /* (1.4.0, the user's) the Noise LFO page: where its LFO and drift go
                                                  * (Filter, Tone, Air), round; its character on the other Noise pages */
            int d = ((proj.par[P_NLDEST] + (int)(e % EN_NNLDEST)) % EN_NNLDEST + EN_NNLDEST) % EN_NNLDEST;
            knob_set(P_NLDEST, d);
            say_name("DESTINATION", EN_NLDEST_NAME[d]);
            big_show_help(P_NLDEST, "Destination", K_NOISE, "What the LFO moves");
        } else if (ui.view == V_CLFO) {          /* (1.4.0, the user's) the Chord LFO page: where the LFO and the drift go
                                                  * (Cutoff, Reso, Colour), round */
            int d = ((proj.par[P_CLDEST] + (int)(e % EN_NCLDEST)) % EN_NCLDEST + EN_NCLDEST) % EN_NCLDEST;
            knob_set(P_CLDEST, d);
            say_name("DESTINATION", EN_CLDEST_NAME[d]);
            big_show_help(P_CLDEST, "Destination", K_PAD, "What the LFO moves");
        } else if (ui.view == V_PAT || ui.view == V_STEP) {   /* (format 38, the user's) the Pattern page: the lane's
                                                  * sound alone, any kit's */
            lane_sound((int)e);
        } else if (ui.view == V_SETUP) {         /* (BLN-1, UX plan) the Setup page: the Lights (its KNOB 3 Pages now) */
            static const char *const LN[3] = {"OFF", "ON", "KEYS"};
            const int l = ((proj.leds + (int)(e % 3)) % 3 + 3) % 3;
            knob_set(K_LEDS, l);
            say_name("LIGHTS", LN[l]);
            big_show_help(K_LEDS, "Lights", K_ACC, "On: keys and glow. Keys: keys only");
            mark_dirty();
        } else if (ui.view == V_SMODE) {         /* (BLN-1, Ugo 2026-12-22) the Set page: the lit song's tempo, as OCT- /
                                                  * OCT+ on the Arrangement page; a quick turn goes faster */
            const int d = accel(EN_ALGO, e, 100);
            if (d)                               /* (0 there: back to its recipe's) */
                oct_tempo(d);
        } else if (vp >= 0) {
            static const uint16_t LC[NOCT] = {K_PAD, K_BELL, K_BASS, K_PULSE, K_NOISE, K_PULSE, K_TEXT};
            const int l = oct_layer(ui.view);
            set_voice(vp, proj.par[vp] + (int)e);   /* (every detent: a quick turn comes as several at once) */
            big_show(vp, vp == P_KIT ? "Kit" : "Voice", l >= 0 ? LC[l] : K_ACC);   /* (1.4.0: big in the centre) */
        } else {                                 /* (BLN-1, Ugo's 2026-12-20) elsewhere: Drive, the set's crescendo (the drums' groove,
                                                  * pump, the bass rolling, the hats' offbeats, the rumble, the swing),
                                                  * the BPM kept; for playing, not saved (the screen the spectrum, always) */
            knob_set(K_DRIVE, knob_get(K_DRIVE) + (int)e);
            {
                char t[8];
                knob_text(K_DRIVE, t);
                say_name("DRIVE", t);
            }
            big_show_help(K_DRIVE, "Drive", K_ACC, "The crescendo, the BPM kept");
        }
        ui.turn_t = plat_ms();
    }
    if ((e = plat_enc(EN_PRESET)) != 0) {
        const int glo = (int)(btn >> B_GLO & 1u), cut = (int)(btn >> B_HOME & 1u);
        ui.btn_used |= btn & (1u << B_HOME | 1u << B_GLO);
        if (glo)                                 /* (this hold then neither saves nor resets) */
            ui.reset_done = 1;
        if (cut) {                               /* HOME held: the piece at once, on any page */
            preset_turn((int)e, 1);
        } else if (glo || ui.view == V_SMODE) {  /* (BLN-1, Ugo 2026-12-23) GLO held, or the Set page: a cut, 3 s after */
            piece_pick((int)e);
        } else if (syn_page(ui.view)) {          /* (BLN-1, Ugo's 2026-12-21) the Play pages: the synth's Level against
                                                  * the rest */
            char t[8];
            knob_set(K_SYLEVEL, knob_get(K_SYLEVEL) + 2 * (int)e);
            knob_text(K_SYLEVEL, t);
            say_name("LEVEL", t);
            big_show_help(K_SYLEVEL, "Level", K_ACC, "The synth against the rest");
        } else {                                 /* elsewhere: the piece, blended in (Ugo 2026-12-23; Energy for a day) */
            preset_turn((int)e, 0);
        }
        ui.turn_t = plat_ms();
    }
    if ((btn >> B_GLO & 1u) && !ui.reset_done && !ui.reset_warned && plat_ms() - ui.down_t[B_GLO] > RESET_WARN) {
        ui.reset_warned = 1;                     /* (BLN-1, UX plan) a save held a moment long: say what holding on does */
        say("KEEP HOLDING", "TO RESET");
        card_show("KEEP HOLDING", "to reset the preset; let go: save", K_WARN, 0);
    }
    if ((btn >> B_GLO & 1u) && !ui.reset_done && plat_ms() - ui.down_t[B_GLO] > RESET_HOLD) {
        ui.reset_done = 1;                     /* held on: the piece back to its recipe (not saved) */
        ui.btn_used |= 1u << B_GLO;
        mir_ev(MIR_RESET);
        project_piece_reset();
        for (i = 0; i < P_NPARAMS; i++)
            mir_mark((int)i);
        mir_set(MIR_POOL);
        project_apply();
        ui.tlive = 0;                            /* (BLN-1: the piece's own tempo again) */
        en_regrow();
        ui.prog_from = en_queue_w();
        say("RESET", piece_name(proj.piece));
        card_show("RESET", piece_name(proj.piece), K_FROST, 1);
        mark_dirty();
    }
    strip_tick();
    pattern_tick();
    rec_tick();
    for (i = 0; i < 4; i++)
        if ((e = plat_enc(EN_K1 + (int)i)) != 0) {
            if (sxw_remote(plat_ms())) {         /* (BLN-1, 2026-12-15) BLN Web Studio asks (setwire.c's REMOTE): the knob
                                                  * turns its rack's knob, not BLN-1's; a card says so */
                static uint32_t rm_t;
                if (plat_ms() - rm_t > 3000u)
                    card_show("STUDIO", "KNOBS ON THE COMPUTER", K_FROST, 0);
                rm_t = plat_ms();
                sxw_remote_turn((int)i, e);
                ui.act_t = plat_ms();
                continue;
            }
            if (ui.strip_key && ui.perf && ui.view == V_PERF)
                strip_open();                    /* (a part's key down and a knob turned: its strip at once) */
            if (ui.view == V_STRIP)
                ui.strip_used = 1;
            if (ui.step_key && ui.view == V_PAT && !ui.perf)
                set_view(V_STEP);                /* (format 38: a step's key down and a knob turned: its own at once) */
            if (ui.view == V_STEP)
                pattern_touch();
            if (vknob(ui.view, i) == K_LOAD) {   /* (the Set page's Load: its own turn, ring and words) */
                load_turn((int)i, e);
                goto shown;
            }
            if (vknob(ui.view, i) == K_STORE) {   /* (2026-11-23: Store, the same) */
                store_turn((int)i, e);
                goto shown;
            }
            if (fm_knob_off(ui.view, (int)i) && glide_page(ui.view)) {
                big_show_help(vknob(ui.view, i), klabel(ui.view, (int)i), K_DIM, GLIDE_OFF);
                                                  /* (format 41, a glide: Song and Set;
                                                  * the turn says so, the value kept) */
                ui.touched = (int8_t)i;
                ui.touch_until = plat_ms() + 1200u;
                ui.act_t = ui.turn_t = plat_ms();
                continue;
            }
            if (fm_knob_off(ui.view, (int)i) || vknob(ui.view, i) == K_NONE)
                continue;                        /* (an FM page on a voice that isn't FM: the knobs rest, greyed; a
                                                  * knob of none, 1.4.0, rests too) */
            turn(EN_K1 + (int)i, vknob(ui.view, i), e);
            /* (1.4.0, the user's: no more the knob's name in the header: the big ring names it, over it; the header
             * the piece's) */
            {   /* (1.4.0) the big ring: the knob's value large over the middle (not where the page itself is the
                 * picture: the Chords and the Pattern pages; nor the CPU) */
                static const uint16_t LC[NOCT] = {K_PAD, K_BELL, K_BASS, K_PULSE, K_NOISE, K_PULSE, K_TEXT};
                const int k = vknob(ui.view, i), l = oct_layer(ui.view);
                if (ui.view != V_CHORDS && ui.view != V_PAT && k != K_CPU && k != K_NONE)
                {
                    char sn[24];                 /* (a strip's: its part's name first, "CHORD ECHO") */
                    const char *nm = klabel(ui.view, (int)i);
                    if (ui.view == V_SIREN) {    /* (format 34: a siren's, its own help, in its red) */
                        big_show_help(k, nm, K_FROST, SIR_HELP[sir_page % EN_NSIR][i]);
                        goto shown;
                    }
                    if (ui.view == V_STRIP || ui.view == V_STEP) {   /* (format 38: a step's, "Step 5 Pitch") */
                        int a = 0, b = 0;
                        if (ui.view == V_STEP) {
                            sn[a++] = 'S', sn[a++] = 't', sn[a++] = 'e', sn[a++] = 'p', sn[a++] = ' ';
                            itoa_u((uint32_t)step_at() + 1u, sn + a);
                            while (sn[a])
                                a++;
                        } else {
                            while (STRIP_NAME[strip_part][a])
                                sn[a] = STRIP_NAME[strip_part][a], a++;
                        }
                        sn[a++] = ' ';
                        while (nm[b] && a < (int)sizeof sn - 1)
                            sn[a++] = nm[b++];
                        sn[a] = 0;
                        nm = sn;
                    }
                    big_show_help(k, nm, l >= 0 ? LC[l] : ui.view == V_STRIP && strip_part == SP_SYN ? K_SYN : K_ACC, k == K_TRANS ? TRANS_HELP[knob_get(k)] : khelp(ui.view, (int)i));
                }
            }
        shown:
            ui.touched = (int8_t)i;
            ui.touch_until = plat_ms() + 1200u;
            ui.act_t = ui.turn_t = plat_ms();
        }
}

/* ------------------------------------------------------------- screen --- */
/* three bands: the header (28 px), the main screen (140), the knobs (72). (1.4.0, the user's: the knobs' rule 2 px
 * more room above and below; the main screen 4 px shorter, its pictures drawn as they were, all 4 px higher: main_begin
 * draws at MAIN_SHIFT over the canvas's top, so its drawing coordinates still run 0 .. MAIN_DH, the top 4 rows off it) */
#define HDR_H 28
#define MAIN_Y 28
#define MAIN_H 140
#define MAIN_SHIFT 4
#define MAIN_DH (MAIN_H + MAIN_SHIFT)
#define KNB_Y 168
#define KNB_H 72

static uint32_t hash(uint32_t h, uint32_t v) { return (h ^ v) * 16777619u; }
static void main_begin(uint16_t bg)               /* the main screen's canvas: drawn 0 .. MAIN_DH, shown from MAIN_SHIFT */
{
    cv_begin(240, MAIN_H, bg);
    cv_oy = -MAIN_SHIFT;
}

/* a rectangle with rounded corners (radius r, up to 6) */
static void cv_round(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint16_t c)
{
    static const uint8_t IN[7][6] = {{0}, {1}, {1, 0}, {2, 1, 0}, {2, 1, 0, 0}, {3, 2, 1, 0, 0}, {4, 2, 1, 1, 0, 0}};
    int32_t j;
    if (r > 6)
        r = 6;
    if (r > h / 2)
        r = h / 2;
    cv_rect(x, y + r, w, h - 2 * r, c);
    for (j = 0; j < r; j++) {
        int32_t d = IN[r][j];
        cv_rect(x + d, y + j, w - 2 * d, 1, c);
        cv_rect(x + d, y + h - 1 - j, w - 2 * d, 1, c);
    }
}

/* a filled circle of radius r (0..6) centred on (cx, cy): HW[r][d] is the half width d rows from the middle */
static void cv_disc(int32_t cx, int32_t cy, int32_t r, uint16_t c)
{
    static const uint8_t HW[7][7] = {{0}, {1, 0}, {2, 1, 0}, {3, 2, 2, 0}, {4, 4, 3, 2, 0}, {5, 5, 4, 4, 3, 0},
                                     {6, 6, 5, 5, 4, 3, 0}};
    int32_t j;
    if (r <= 0) {
        cv_rect(cx, cy, 1, 1, c);
        return;
    }
    if (r > 6)
        r = 6;
    for (j = -r + 1; j < r; j++) {
        int32_t w = HW[r][j < 0 ? -j : j];
        cv_rect(cx - w, cy + j, 2 * w + 1, 1, c);
    }
}

static void text_c(int32_t cx, int32_t y, const felucca_font_t *f, const char *s, uint16_t c)
{
    cv_text(cx - text_w(f, s) / 2, y, f, s, c);
}

/* (1.4.0) a rounded rectangle's corner inset at row j of its r rows (0 the outermost) */
static int32_t round_in(int32_t r, int32_t j)
{
    const float dy = (float)(r - j) - 0.5f;
    return r - (int32_t)(fm_sqrtf(fm_maxf((float)(r * r) - dy * dy, 0.0f)) + 0.5f);
}
/* (1.4.0) a rounded rectangle's pixels blended towards c by a/16 (12: what was there a quarter): a see-through panel */
static void cv_shade(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint32_t a, uint16_t c)
{
    int32_t j, i;
    const uint32_t cr = (uint32_t)(c >> 11) * a, cg = (uint32_t)((c >> 5) & 63u) * a, cb = (uint32_t)(c & 31u) * a,
                   na = 16u - a;
    if (!a)
        return;
    for (j = 0; j < h; j++) {
        const int32_t yy = y + j + cv_oy, in = j < r ? round_in(r, j) : j >= h - r ? round_in(r, h - 1 - j) : 0;
        int32_t x0, x1;
        if (yy < cv_y0 || yy >= cv_y1)
            continue;
        x0 = x + in < 0 ? 0 : x + in;
        x1 = x + w - in > (int32_t)cv_w ? (int32_t)cv_w : x + w - in;
        for (i = x0; i < x1; i++) {
            uint16_t *q = &cv_px[(uint32_t)yy * cv_w + (uint32_t)i];
            const uint32_t b = swap16(*q);
            *q = swap16(((((b >> 11) * na + cr) >> 4) << 11) | (((((b >> 5) & 63u) * na + cg) >> 4) << 5) |
                        (((b & 31u) * na + cb) >> 4));
        }
    }
}
/* (1.4.0) a rounded rectangle's edge, 1 px, in c */
static void cv_round_edge(int32_t x, int32_t y, int32_t w, int32_t h, int32_t r, uint16_t c)
{
    int32_t j;
    cv_rect(x + r, y, w - 2 * r, 1, c);
    cv_rect(x + r, y + h - 1, w - 2 * r, 1, c);
    cv_rect(x, y + r, 1, h - 2 * r, c);
    cv_rect(x + w - 1, y + r, 1, h - 2 * r, c);
    for (j = 0; j < r; j++) {                    /* (the corners: from this row's inset to the next's) */
        const int32_t a = round_in(r, j), b = j + 1 < r ? round_in(r, j + 1) : 0, len = a - b > 0 ? a - b : 1;
        cv_rect(x + b, y + j, len, 1, c);
        cv_rect(x + w - b - len, y + j, len, 1, c);
        cv_rect(x + b, y + h - 1 - j, len, 1, c);
        cv_rect(x + w - b - len, y + h - 1 - j, len, 1, c);
    }
}
/* anti-aliased drawing (X0X's): a pixel blended over the canvas, a disc, and a knob's ring */
static void px_blend(int32_t x, int32_t y, uint16_t c, uint32_t a)
{
    uint16_t *q;
    uint32_t bg;
    y += cv_oy;
    if ((uint32_t)x >= cv_w || y < cv_y0 || y >= cv_y1 || !a)
        return;
    q = &cv_px[(uint32_t)y * cv_w + (uint32_t)x];
    if (a >= 16u) {
        *q = swap16(c);
        return;
    }
    bg = swap16(*q);
    *q = swap16((uint32_t)(((((c >> 11) * a + (bg >> 11) * (16u - a)) >> 4) << 11) |
                           (((((c >> 5) & 63u) * a + ((bg >> 5) & 63u) * (16u - a)) >> 4) << 5) |
                           (((c & 31u) * a + (bg & 31u) * (16u - a)) >> 4)));
}

static void disc(float cx, float cy, float r, uint16_t c)
{
    int32_t x0 = (int32_t)fm_floorf(cx - r - 1.0f), x1 = (int32_t)(cx + r + 1.0f);
    int32_t y0 = (int32_t)fm_floorf(cy - r - 1.0f), y1 = (int32_t)(cy + r + 1.0f), x, y;
    for (y = y0; y <= y1; y++)
        for (x = x0; x <= x1; x++) {
            float dx = (float)x + 0.5f - cx, dy = (float)y + 0.5f - cy, d = fm_sqrtf(dx * dx + dy * dy);
            px_blend(x, y, c, (uint32_t)(fm_clampf(r - d + 0.5f, 0.0f, 1.0f) * 16.0f + 0.5f));
        }
}

/* atan2 in turns, 0..1 from +x going clockwise on screen (y down) */
static float turns(float y, float x)
{
    float ax = fm_fabsf(x), ay = fm_fabsf(y), a = ax < ay ? ax / (ay + 1e-9f) : ay / (ax + 1e-9f), s = a * a, r;
    r = ((-0.0464964749f * s + 0.15931422f) * s - 0.327622764f) * s * a + a;   /* atan on [0, 1] */
    if (ay > ax)
        r = 1.57079637f - r;
    if (x < 0.0f)
        r = FM_PI - r;
    if (y < 0.0f)
        r = FM_TWO_PI - r;
    return r * (1.0f / FM_TWO_PI);
}

/* a knob: a 270-degree track from 7:30 to 4:30, anti-aliased, round ends; the value filled from
 * the start (or from the top, for a centred value) and a round handle */
static float arc_org = 0.5f;                     /* (format 42) a centred ring's 0, its place (0.5: the top; Punch's,
                                                  * -90 .. +50, further right) */
static void arc_th(int32_t cx, int32_t cy, int32_t r, float th, float v, uint16_t track, uint16_t fill, uint16_t bg,
                   int bipolar)
{
    const float a0 = 0.375f, sweep = 0.75f;
    float ro = (float)r, ri = ro - th, rm = ro - th * 0.5f, fx = (float)cx + 0.5f, fy = (float)cy + 0.5f, lo, hi;
    int32_t x, y;
    const int nohandle = bipolar & 2;            /* (1.4.0: an LFO's dot in its place: the fill alone says where) */
    bipolar &= 1;
    v = fm_clampf(v, 0.0f, 1.0f);
    lo = bipolar ? (v < arc_org ? v : arc_org) : 0.0f;
    hi = bipolar ? (v < arc_org ? arc_org : v) : v;
    for (y = -r - 1; y <= r + 1; y++)
        for (x = -r - 1; x <= r + 1; x++) {
            float dx = (float)x, dy = (float)y, d = fm_sqrtf(dx * dx + dy * dy), t, a;
            a = fm_clampf(ro + 0.5f - d, 0.0f, 1.0f) * fm_clampf(d - ri + 0.5f, 0.0f, 1.0f);
            if (a <= 0.0f)
                continue;
            t = turns(dy, dx) - a0;
            if (t < 0.0f)
                t += 1.0f;
            t /= sweep;
            if (t > 1.0f)
                continue;
            px_blend(cx + x, cy + y, (t >= lo && t <= hi) ? fill : track, (uint32_t)(a * 16.0f + 0.5f));
        }
    {
        float e0 = a0 * FM_TWO_PI, e1 = (a0 + sweep) * FM_TWO_PI, ev = (a0 + sweep * v) * FM_TWO_PI;
        float el = (a0 + sweep * lo) * FM_TWO_PI;
        disc(fx + fm_cosf(e0) * rm - 0.5f, fy + fm_sinf(e0) * rm - 0.5f, th * 0.5f, lo <= 0.0f && hi > 0.0f ? fill : track);
        disc(fx + fm_cosf(e1) * rm - 0.5f, fy + fm_sinf(e1) * rm - 0.5f, th * 0.5f, hi >= 1.0f ? fill : track);
        if (hi > lo)
            disc(fx + fm_cosf(el) * rm - 0.5f, fy + fm_sinf(el) * rm - 0.5f, th * 0.5f, fill);
        if (!nohandle) {
            disc(fx + fm_cosf(ev) * rm - 0.5f, fy + fm_sinf(ev) * rm - 0.5f, th * 0.5f + 1.3f, bg);
            disc(fx + fm_cosf(ev) * rm - 0.5f, fy + fm_sinf(ev) * rm - 0.5f, th * 0.5f + 0.6f, fill);
        } else if (hi > lo) {
            disc(fx + fm_cosf(ev) * rm - 0.5f, fy + fm_sinf(ev) * rm - 0.5f, th * 0.5f, fill);   /* (the fill's end
                                                  * round) */
        }
    }
}

static void arc(int32_t cx, int32_t cy, int32_t r, float v, uint16_t track, uint16_t fill, uint16_t bg, int bipolar)
{
    arc_th(cx, cy, r, 3.4f, v, track, fill, bg, bipolar);
}
/* (1.4.0, the user's) over a knob's ring: the span f0..f1 (0..1 of its sweep) in col, and a dot at fn: what an LFO
 * does to it, its reach and where it is now (the Chord page's Cutoff) */
static void arc_span_w(int32_t cx, int32_t cy, int32_t r, float f0, float f1, float fn, uint16_t col, uint16_t dot,
                      int bold)
{
    const float a0 = 0.375f, sweep = 0.75f, th = 3.4f, rm = (float)r - th * 0.5f,
                ro = (float)r + ((bold & 1) ? 3.7f : 2.7f), ri = (float)r + 1.0f,   /* (the span just outside the ring, under 2
                                                  * px: the knob's own fill left to read; bold, over 3) */
                io = (float)r - th - 0.6f, ii = io - ((bold & 1) ? 2.8f : 1.5f);   /* (and just inside it, the user's: the reach
                                                  * doubled) */
    int32_t x, y;
    const int nodot = bold & 2;                  /* (format 41: a glide's band under an LFO's or a ride: their dot the one) */
    bold &= 1;
    f0 = fm_clampf(f0, 0.0f, 1.0f), f1 = fm_clampf(f1, 0.0f, 1.0f), fn = fm_clampf(fn, 0.0f, 1.0f);
    for (y = -r - 5; y <= r + 5; y++)
        for (x = -r - 5; x <= r + 5; x++) {
            float dx = (float)x, dy = (float)y, d = fm_sqrtf(dx * dx + dy * dy), t, a;
            a = fm_clampf(ro + 0.5f - d, 0.0f, 1.0f) * fm_clampf(d - ri + 0.5f, 0.0f, 1.0f) +
                fm_clampf(io + 0.5f - d, 0.0f, 1.0f) * fm_clampf(d - ii + 0.5f, 0.0f, 1.0f);
            if (a <= 0.0f)
                continue;
            t = turns(dy, dx) - a0;
            if (t < 0.0f)
                t += 1.0f;
            t /= sweep;
            if (t >= f0 && t <= f1)
                px_blend(cx + x, cy + y, col, (uint32_t)(fm_minf(a, 1.0f) * 16.0f + 0.5f));
        }
    if (!nodot) {
        const float e = (a0 + sweep * fn) * FM_TWO_PI, dx = (float)cx + fm_cosf(e) * rm, dy = (float)cy + fm_sinf(e) * rm;
        if (bold)                                /* (a dark rim round a bigger dot: it reads on the band and the ring) */
            disc(dx, dy, th * 0.5f + 2.6f, K_BG);
        disc(dx, dy, th * 0.5f + (bold ? 1.6f : 0.9f), dot);
    }
}
static void arc_span(int32_t cx, int32_t cy, int32_t r, float f0, float f1, float fn, uint16_t col, uint16_t dot)
{
    arc_span_w(cx, cy, r, f0, f1, fn, col, dot, 0);
}
/* a mark across a knob's ring at v (0..1 of its sweep), a little past both its edges: where a knob's behaviour changes
 * (Motion's regions, 40 and 70) */
static void arc_mark_th(int32_t cx, int32_t cy, int32_t r, float th, float v, uint16_t col)
{
    const float a = (0.375f + 0.75f * v) * FM_TWO_PI, c = fm_cosf(a), sn = fm_sinf(a), sx = -sn * 0.7f, sy = c * 0.7f;
    float d;
    for (d = (float)r - th - 1.8f; d <= (float)r + 1.6f; d += 0.4f) {
        px_blend(cx + (int32_t)(c * d + 0.5f), cy + (int32_t)(sn * d + 0.5f), col, 16u);
        if (th > 4.0f)                          /* (on the big ring, two pixels wide) */
            px_blend(cx + (int32_t)(c * d + sx + 0.5f), cy + (int32_t)(sn * d + sy + 0.5f), col, 16u);
    }
}
static void arc_mark(int32_t cx, int32_t cy, int32_t r, float v, uint16_t col) { arc_mark_th(cx, cy, r, 3.4f, v, col); }

/* (format 31, the variety plan's step 3) a knob's zones: a continuous knob whose range moves something all the way
 * (no dead zone), each zone where a new kind of event joins (decision 6). Each zone: where it begins (the knob's
 * value), its name (under the big ring's value, round the ring, the reader's), its sentence (the help line while it's
 * turned). Motion's first; (format 32, step 4) Hits' and the bass's Density's; (format 42) the kick's Punch, its Soft
 * zone left of -50 (a new kind of attack, not a new event). Every other knob has none: continuous
 * (0..100 or centred, every step moving), or a selector (its named or counted values: Stabs, Groove, Kick, Change, ...);
 * Energy, Vary, Drift and the Densities of the pings and the noise continuous, no event joining at a threshold */
typedef struct {
    int16_t at;
    const char *name, *help, *help0;             /* (help0: the sentence at its first value, if that's another: 0) */
} zone_t;
static const zone_t MOTION_ZONES[] = {
    {0, "Breathes", "Parts out and back; the kick, off Four, a bar", "Nothing leaves: the loop as it is"},   /* (BLN-1:
                                                  * on Four the kick stays, KICK_STEADY) */
    {40, "Sections", "Thin and Groove phrases join, rarely to often", 0},
    {70, "Breaks", "Breaks join: the kick and the bass out a phrase", 0},
};
/* (format 32, the variety plan's step 4) the Drums page's Hits: the shaker's steps growing all the way (each its last
 * step faded in), the open hat joining at 15 (the offbeats of one and three), on every offbeat from 40, the rim on two
 * and four from 70 (hats_publish) */
static const zone_t HITS_ZONES[] = {
    {0, "Shaker", "The shaker alone, a step more as it turns", "No hats at all"},
    {15, "Open hat", "The open hat joins on one and three's offbeat", 0},
    {40, "Offbeats", "The open hat on every offbeat", 0},
    {70, "Rim", "The rim joins on two and four: the dub snare", 0},
};
/* the Bass page's Density: from the bar's first note alone to the whole groove (the last note faded in); from 30 a busy
 * fourth or eighth bar plays the whole groove and a pickup into the next (ph_bar) */
static const zone_t BNOTES_ZONES[] = {
    {0, "Sparse", "The groove's notes join one by one", "The bar's first note alone"},
    {30, "Pickups", "Busy bars add a pickup into the next", 0},
};
/* (format 42, the user's: "the typical dub kick is not snappy") the Kick page's Punch: left of -50 its Soft zone, the
 * attack 1 to 40 ms (its value in ms), the click gone; from -50 the start's pitch and its click, as before */
static const zone_t PUNCH_ZONES[] = {
    {EN_KSOFT_LO, "Soft", "A slow attack: the kick swells in, no click", "The slowest attack: 40 ms, no click"},
    {EN_KSOFT, "Punch", "The kick's click and start pitch", 0},
};
static const char *zone_help(const zone_t *z, int v)
{
    if (z == &HITS_ZONES[3] && proj.par[P_KDENS] == EN_KDROP)   /* (format 43, the user's: with the kick on Drop, the
                                                  * rim on 3 with it, hats_publish) */
        return "The rim joins on three, with the kick: one drop";
    return z->help0 && v == z->at ? z->help0 : z->help;
}
static const struct {
    uint16_t k;
    uint8_t n;
    const zone_t *z;
} KNOB_ZONES[] = {
    {P_MOTION, 3, MOTION_ZONES},
    {P_HITS, 4, HITS_ZONES},
    {P_BNOTES, 2, BNOTES_ZONES},
    {P_KPUNCH, 2, PUNCH_ZONES},
};
#define NKNOB_ZONES ((int)(sizeof KNOB_ZONES / sizeof KNOB_ZONES[0]))
static int knob_zones(int k, const zone_t **z)   /* its zones, how many (0: none) */
{
    int i;
    for (i = 0; i < NKNOB_ZONES; i++)
        if (KNOB_ZONES[i].k == k) {
            *z = KNOB_ZONES[i].z;
            return KNOB_ZONES[i].n;
        }
    *z = 0;
    return 0;
}
static int centred(int k, int lo, int hi)        /* a centred knob: its ring filled from its 0 (arc_org set to its
                                                  * place; format 42: Punch's 0 right of the top, -90 .. +50), its 0
                                                  * marked over the top when that's where it is */
{
    arc_org = k == P_KPUNCH && lo < 0 && hi > lo ? (float)-lo / (float)(hi - lo) : 0.5f;   /* (the others as they
                                                  * were) */
    return lo < 0;
}
static int zone_at(int k, int v)                 /* the zone v is in (-1: the knob has none) */
{
    const zone_t *z;
    int n = knob_zones(k, &z), i;
    for (i = n - 1; i > 0 && v < z[i].at; i--)
        ;
    return n ? i : -1;
}
static float zone_frac(int k, int v)             /* a value's place on the ring, 0..1 */
{
    const en_param_t *p = en_param_info(k);
    return p->hi > p->lo ? (float)(v - p->lo) / (float)(p->hi - p->lo) : 0.0f;
}
/* the ring in segments, one a zone: a gap in the background's colour where each begins, the zone the knob is in its
 * track lit a little (its fill as it is) */
static void arc_zones_th(int32_t cx, int32_t cy, int32_t r, float th, int k, int v, uint16_t lit, uint16_t bg)
{
    const zone_t *z;
    const int n = knob_zones(k, &z), at = zone_at(k, v);
    int i;
    if (!n)
        return;
    {   /* (the zone's track, past the value, lit) */
        const float a0 = 0.375f, sweep = 0.75f, f0 = fm_maxf(zone_frac(k, z[at].at), zone_frac(k, v)),
                    f1 = at + 1 < n ? zone_frac(k, z[at + 1].at) : 1.0f, ro = (float)r, ri = ro - th;
        int32_t x, y;
        for (y = -r - 1; y <= r + 1; y++)
            for (x = -r - 1; x <= r + 1; x++) {
                float dx = (float)x, dy = (float)y, d = fm_sqrtf(dx * dx + dy * dy), t, a;
                a = fm_clampf(ro + 0.5f - d, 0.0f, 1.0f) * fm_clampf(d - ri + 0.5f, 0.0f, 1.0f);
                if (a <= 0.0f)
                    continue;
                t = turns(dy, dx) - a0;
                if (t < 0.0f)
                    t += 1.0f;
                t /= sweep;
                if (t > f0 + 0.02f && t < f1)
                    px_blend(cx + x, cy + y, lit, (uint32_t)(a * 16.0f + 0.5f));
            }
    }
    for (i = 1; i < n; i++) {                    /* (the gaps: a radial line, ~2 px wide (3 on the big ring)) */
        const float a = (0.375f + 0.75f * zone_frac(k, z[i].at)) * FM_TWO_PI, c = fm_cosf(a), sn = fm_sinf(a);
        const float w = th > 4.0f && r > 30 ? 1.4f : 0.9f;
        float d, o;
        for (d = (float)r - th - 0.8f; d <= (float)r + 0.8f; d += 0.4f)
            for (o = -w; o <= w; o += 0.45f)
                px_blend(cx + (int32_t)(c * d - sn * o + 0.5f), cy + (int32_t)(sn * d + c * o + 0.5f), bg, 16u);
    }
}

static void caps(char *d, const char *s, int n)  /* s in capitals, at most n - 1 characters */
{
    int i;
    for (i = 0; i < n - 1 && s[i]; i++)
        d[i] = (char)(s[i] >= 'a' && s[i] <= 'z' ? s[i] - 32 : s[i]);
    d[i] = 0;
}

static uint16_t mix(uint16_t a, uint16_t b, int t)   /* t 0..16: a -> b */
{
    int r, g, bl;
    if (t <= 0)
        return a;
    if (t >= 16)
        return b;
    r = ((a >> 11) * (16 - t) + (b >> 11) * t) / 16;
    g = (((a >> 5) & 63) * (16 - t) + ((b >> 5) & 63) * t) / 16;
    bl = ((a & 31) * (16 - t) + (b & 31) * t) / 16;
    return (uint16_t)(r << 11 | g << 5 | bl);
}
static int q16(float x) { return x <= 0.0f ? 0 : x >= 1.0f ? 16 : (int)(x * 16.0f + 0.5f); }

static void tag(int32_t *x, const char *s, uint16_t bg, uint16_t fg)
{
    int32_t w = text_w(&FONT_XS, s) + 10;
    cv_round(*x, 6, w, 16, 6, bg);
    cv_text(*x + 5, 7, &FONT_XS, s, fg);
    *x += w + 4;
}

/* the battery (dxsloop's thresholds on the divider's raw reading): three bars, 591 up, 561, 531; on USB
 * (powering and charging it: there is no charger line) the bars fill one, two, three in turn */
static int batt_bars(void)
{
    int32_t b = plat_battery();
    return b >= 591 ? 3 : b >= 561 ? 2 : b >= 531 ? 1 : 0;
}
static int batt_pct(void)                        /* a rough charge, 521 .. 601 */
{
    int32_t p = (plat_battery() - 521) * 100 / 80;
    return p < 0 ? 0 : p > 100 ? 100 : (int)p;
}
static void draw_battery(int32_t bx)
{
    int lvl = plat_usb_power() ? 1 + (int)((plat_ms() / 600u) % 3u) : batt_bars(), k;
    uint16_t c = !plat_usb_power() && lvl <= 1 ? K_FROST : K_DIM, o = !plat_usb_power() && !lvl ? K_FROST : K_DIM;
    cv_rect(bx, 9, 15, 1, o);                    /* (empty: the outline red) */
    cv_rect(bx, 17, 15, 1, o);
    cv_rect(bx, 9, 1, 9, o);
    cv_rect(bx + 14, 9, 1, 9, o);
    cv_rect(bx + 15, 11, 2, 5, o);
    for (k = 0; k < lvl; k++)
        cv_rect(bx + 2 + k * 4, 11, 3, 5, c);
}

/* the header (1.4.0, the user's: "where we are" moved up here, read at a glance, the main area's corner free): the
 * piece in a tag; then the phrase: the section's word (or the song's part: INTRO, OUTRO) and its eight bars as cells,
 * the B bars (4 and 8) taller, the bar playing lit and flashing white on each beat, the 8th blinking on its bar when
 * the next phrase brings a change; resting, the cells dim and a play triangle after them. On the right, only what
 * matters now: the battery when low or charging (Setup: always, with its charge), a dot while unsaved, EXT while an
 * external clock leads, the red "!" while the master clips; Setup's audio load. In a song, a line along the
 * bottom: the whole song, its parts in their hues, filled as far as it has gone. (The tempo lives on the Key
 * page.) Messages take its place for a moment. */
static int clip_on(uint32_t now);
static int hdr_song(void) { return en_song_ph != EN_SG_OFF && en_song_be > 0u; }
static int batt_low(void) { return plat_battery() >= 0 && !plat_usb_power() && batt_pct() < 20; }
static int hdr_batt(int32_t name_w)              /* the battery shown: on Setup, or low (under 20%), or charging (USB) */
{
    if (plat_battery() < 0 && !plat_usb_power())
        return 0;
    if (ui.view != V_SETUP && name_w > NAME_PX_BATT && !batt_low())
        return 0;                                /* (1.5.0, Decisions 3: a wide name takes its room, names.h; Decisions 4:
                                                  * never a low battery's warning, the name cut then) */
    return ui.view == V_SETUP || plat_usb_power() || batt_pct() < 20;
}
/* (Decisions 4) the tag's name cut to max px with an ellipsis (three dots after it, ELL_W px): beside a low battery */
#define ELL_W 10
static uint8_t hdr_cut;                          /* (the host's "expect hdrcut") the last header's name cut */
static int32_t name_cut(char *t, const char *s, int32_t max)   /* s's start that fits max - ELL_W into t: its width */
{
    int32_t k = 0, w = 0;
    t[0] = 0;
    while (s[k] && k < PROJ_NAME) {
        t[k] = s[k], t[k + 1] = 0;
        if (text_w(&FONT_B, t) > max - ELL_W) {
            t[k] = 0;
            break;
        }
        k++;
    }
    while (k > 0 && t[k - 1] == ' ')             /* ("Woodward…", not "Woodward …") */
        t[--k] = 0;
    w = text_w(&FONT_B, t);
    return w;
}
static void hdr_phrase(int32_t x0, int32_t x1, uint32_t now)   /* the word and the cells, between x0 and x1 */
{
    char t[12];
    const int song_part = en_song_ph == EN_SG_INTRO || en_song_ph == EN_SG_OUTRO;
    int32_t tw, cs = 6, gap = 3, cw, x, b;
    caps(t, en_song_ph == EN_SG_INTRO ? "Intro" : en_song_ph == EN_SG_OUTRO ? "Outro" : EN_SEC_NAME[en_section], sizeof t);
    tw = text_w(&FONT_XS, t);
    cw = 8 * cs + 7 * gap;
    if (x0 + tw + 6 + cw > x1)                    /* (a long name: the cells smaller; then the word left out) */
        cs = 5, gap = 2, cw = 8 * cs + 7 * gap;
    if (x0 + tw + 6 + cw > x1)
        tw = -6;
    if (x0 + tw + 6 + cw > x1)
        return;                                   /* (no room at all: Setup's load, a long name) */
    if (tw > 0)
        cv_text(x0, 6, &FONT_XS, t, en_section == SEC_FULL && !song_part ? K_DIM : K_ACC);
    x = x0 + tw + 6;
    for (b = 0; b < 8; b++) {
        const int bb = (b == 3 || b == 7) && !ui.lock, lit = en_playing && b <= en_phrase_bar,   /* (Lock: all alike) */
                  now_b = en_playing && b == en_phrase_bar;
        uint16_t c = !en_playing ? (bb ? mix(K_BG, K_LINE, 12) : mix(K_BG, K_LINE, 9))
                   : now_b ? ((en_bars & 3u) == 0u ? K_TEXT : K_ACC)   /* (a white flash on each beat) */
                   : lit ? (bb ? K_TEXT : K_DIM) : (bb ? K_DIM : K_LINE);
        if (b == 7 && now_b && en_change_next)
            c = (now / 200u) & 1u ? K_ACC : K_LINE;
        cv_round(x + b * (cs + gap), bb ? 8 : 10, cs, bb ? 11 : 9, 1, c);
    }
    if (!en_playing) {                            /* resting: a play triangle after them */
        const int32_t px = x + cw + 7;
        int32_t j;
        if (px + 6 <= x1)
            for (j = 0; j < 5; j++)
                cv_rect(px + j, 9 + j, 1, 11 - 2 * j, K_DIM);
    }
}
static const uint16_t SONG_HUE[3] = {K_ACC, K_TEXT, K_PULSE};   /* a song's parts: the intro, the main, the outro */
static void hdr_song_line(void)                  /* a song: a line along the bottom, its parts, how far it has gone */
{
    /* (1.4.0, the user's: the parts in their own hues: the intro teal, the main a light neutral, the outro coral; each
     * dim ahead and bright where already played, a dark pixel between parts, the place where it is white; 3 px high:
     * one read badly, two thin still: the user's, zzy) */
    const float k = 224.0f / (float)en_song_be, at = fm_minf((float)en_bars * (1.0f / 16.0f), (float)en_song_be);
    const int32_t xi = 8 + (int32_t)((float)en_song_b0 * k + 0.5f), xo = 8 + (int32_t)((float)en_song_bo * k + 0.5f),
                  xd = 8 + (int32_t)(at * k + 0.5f), y = HDR_H - 3;
    int32_t x;
    for (x = 8; x < 232; x++) {
        const int part = x < xi ? 0 : x < xo ? 1 : 2, done = x < xd;
        if ((x == xi && xi > 8) || (x == xo && xo < 232))
            continue;                            /* (a gap where one part ends and the next begins) */
        cv_rect(x, y, 1, 3, mix(K_BG, SONG_HUE[part], done ? (part == 1 ? 11 : 14) : (part == 1 ? 4 : 6)));
    }
    if (en_song_ph != EN_SG_END)
        cv_rect(xd - 1 < 8 ? 8 : xd - 1, y - 1, 3, 4, K_TEXT);   /* (where it is: a row over the line) */
}
/* (BLN-1, Ugo 2026-12-23: "show in the screen to which song are we transitioning to") on the way from one piece to
 * another, on every page: the piece playing in its tag, an arrow, the next one's tag in the accent, and how long: a
 * blend's bars to its downbeat ("IN 5"), then its bar of eight ("MIX 3/8"); a pick's seconds ("3 S"); a Set's own
 * hand-over, its last eight bars. In place of the section and the phrase's cells, back when it has arrived */
static int set_next(void);
static int hdr_move(int *from, char *n)          /* the piece on its way (-1: none), the one it leaves, the count */
{
    int to = -1;
    n[0] = 0;
    if (ui.pk_to >= 0 && en_playing) {
        const uint32_t d = plat_ms() - ui.pk_t;
        to = ui.pk_to, *from = proj.piece;
        n[0] = (char)('1' + (d < PICK_MS ? (PICK_MS - 1u - d) / 1000u : 0u)), n[1] = ' ', n[2] = 'S', n[3] = 0;
    } else if (ui.bl_st != BL_OFF) {
        const uint32_t s = bl_now();
        to = ui.bl_to, *from = ui.bl_from;
        if (ui.bl_st == BL_CUED) {
            n[0] = 'I', n[1] = 'N', n[2] = ' ';
            itoa_u(s < ui.bl_h ? (ui.bl_h - s + BL_BAR - 1u) / BL_BAR : 1u, n + 3);
        } else {
            const uint32_t b = s > ui.bl_h ? (s - ui.bl_h) / BL_BAR : 0u;
            n[0] = 'M', n[1] = 'I', n[2] = 'X', n[3] = ' ';
            n[4] = (char)('1' + (b < 7u ? b : 7u)), n[5] = '/', n[6] = '8', n[7] = 0;
        }
    } else if (en_tr_cue && ui.cue_from >= 0 && ui.cue_from != proj.piece) {
        to = proj.piece, *from = ui.cue_from;
        n[0] = 'I', n[1] = 'N', n[2] = ' ', n[3] = '1', n[4] = 0;
    } else if (en_playing && en_song_ph == EN_SG_OUTRO && proj.trans && set_next() >= 0 &&
               en_song_be * BL_BAR > en_bars && en_song_be * BL_BAR - en_bars <= 8u * BL_BAR) {
        to = set_next(), *from = proj.piece;     /* (a Set's Segue or Mix: over the outro's last phrase) */
        n[0] = 'I', n[1] = 'N', n[2] = ' ';
        itoa_u((en_song_be * BL_BAR - en_bars + BL_BAR - 1u) / BL_BAR, n + 3);
    }
    return to;
}
static int32_t hdr_tag(int32_t x, const char *t, uint16_t c)   /* a piece's tag; its width */
{
    const int32_t w = text_w(&FONT_B, t) + 12;
    cv_round(x, 4, w, 20, 6, c);
    cv_text(x + 6, 6, &FONT_B, t, K_BG);
    return w;
}
static void draw_move(int from, int to, const char *n, int32_t x1)   /* (what fits before x1: the next one always, then
                                                  * the count, then the one it leaves) */
{
    const int32_t wf = text_w(&FONT_B, piece_name(from)) + 12, wt = text_w(&FONT_B, piece_name(to)) + 12,
                  wn = n[0] ? text_w(&FONT_XS, n) + 6 : 0;
    int32_t x = 4, j;
    if (4 + wf + 14 + wt + wn <= x1)
        x += hdr_tag(x, piece_name(from), K_TEXT);
    for (j = 0; j < 5; j++)
        cv_rect(x + 4 + j, 9 + j, 1, 11 - 2 * j, K_ACC);
    x += 14;
    x += hdr_tag(x, piece_name(to), K_ACC);
    if (x + wn <= x1)
        cv_text(x + 6, 6, &FONT_XS, n, K_ACC);
}
static void draw_header(void)
{
    const uint32_t now = plat_ms();
    int msg = now < ui.msg_until && !big_on(now) && !oct_ring_on(now), clip = clip_on(now);
                                                 /* (1.4.0, the user's: a ring names itself; the header keeps the
                                                  * piece) */
    int mv_from = proj.piece;
    char mv_n[16];
    const int mv = hdr_move(&mv_from, mv_n);     /* (BLN-1: the piece on its way in) */
    const char *pn = piece_name(proj.piece);     /* (the tag's) */
    if (mv >= 0 && en_tr_cue)                    /* (a Set's own: the header's PIECE not over it) */
        msg = 0;
    const int song = hdr_song(), batt = hdr_batt(text_w(&FONT_B, pn));
    uint32_t h = hash(hash(hash(2166136261u, proj.piece | (uint32_t)ui.view << 8 | (uint32_t)batt << 16),
                           en_playing | ui.dirty << 4 | (uint32_t)msg << 5 | (uint32_t)en_ext << 6 | (uint32_t)ui.lock << 7),
                      (uint32_t)(ui.view == V_SETUP ? batt_pct() : 0) << 22 | (uint32_t)batt_bars() << 29 | (uint32_t)plat_usb_power() << 31 |
                      (plat_usb_power() ? (now / 600u) % 3u << 7 : 0u) | (ui.view == V_SETUP ? plat_cpu_pct() << 8 | plat_cpu_peak() << 15 |
                                                                           (plat_xruns() & 0x1FFu) << 22 : 0u));
    h = hash(h, (uint32_t)en_section | (uint32_t)en_song_ph << 4 | (uint32_t)en_phrase_bar << 8 | (uint32_t)en_change_next << 12);
    h = hash(h, (uint32_t)(mv + 1) | (uint32_t)mv_from << 4 | (uint32_t)sxw_studio(now) << 9);
    h = hash(h, (uint32_t)mv_n[0] | (uint32_t)(mv_n[0] ? mv_n[3] : 0) << 8 | (uint32_t)(mv_n[0] && mv_n[3] ? mv_n[4] : 0) << 16);
    if (msg)
        h = hash(hash(h, (uint32_t)ui.msg[0][0] << 8 | ui.msg[0][1]), ui.msg_until);
    if (en_playing)
        h = hash(h, (uint32_t)((en_bars & 3u) == 0u) | (en_phrase_bar == 7 && en_change_next ? (now / 200u) & 1u : 0u) << 1);
    if (song)
        h = hash(h, (uint32_t)((float)en_bars * (1.0f / 16.0f) * 224.0f / (float)en_song_be) | en_song_be << 12 | en_song_bo << 22);
    h = hash(h, (uint32_t)clip | (uint32_t)(ui.solo != 0) << 1 | (uint32_t)en_frozen << 2 | (uint32_t)en_tr_cue << 3);
    if (h == ui.sig[0])
        return;
    ui.sig[0] = h;
    cv_begin(240, HDR_H, K_BG);
    if (msg) {
        int32_t x = cv_text(10, 6, &FONT_B, ui.msg[0], K_TEXT);
        cv_text(x + 8, 6, &FONT_B, ui.msg[1], K_ACC);
    } else {
        int32_t x = 232, w;
        if (batt) {                              /* the battery, at the right edge, when it matters */
            draw_battery(219);
            x = 213;
        }
        if (ui.view == V_SETUP && batt) {        /* Setup: the charge, by the icon */
            char c[8];
            if (plat_usb_power()) {
                c[0] = 'U', c[1] = 'S', c[2] = 'B', c[3] = 0;
            } else {
                uint32_t k;
                itoa_u((uint32_t)batt_pct(), c);
                for (k = 0; c[k]; k++)
                    ;
                c[k++] = '%', c[k] = 0;
            }
            x -= text_w(&FONT_XS, c);
            cv_text(x, 8, &FONT_XS, c, K_TEXT);
            x -= 8;
        }
        if (ui.dirty) {                            /* unsaved: a small disk (1.4.0, the user's: the dot read as nothing) */
            const int32_t dx = x - 9, dy = 9;
            cv_rect(dx, dy, 8, 10, K_DIM);         /* (its body, a corner cut at the top right) */
            cv_rect(dx + 8, dy + 2, 1, 8, K_DIM);
            cv_rect(dx + 2, dy, 4, 3, K_BG);       /* (the shutter's window, its slot lit) */
            cv_rect(dx + 4, dy, 1, 2, K_DIM);
            cv_rect(dx + 2, dy + 6, 5, 3, K_BG);   /* (the label) */
            x -= 15;
        }
        if (ui.view == V_SETUP) {                 /* Setup: the audio load (now/peak), and any dropouts ("!n") */
            char c[24] = "CPU ";
            uint32_t k;
            itoa_u(plat_cpu_pct(), c + 4);
            for (k = 0; c[k]; k++)
                ;
            c[k++] = '/';
            itoa_u(plat_cpu_peak(), c + k);
            if (plat_xruns()) {
                for (; c[k]; k++)
                    ;
                c[k++] = ' ', c[k++] = '!';
                itoa_u(plat_xruns() > 999u ? 999u : plat_xruns(), c + k);
            }
            x -= text_w(&FONT_XS, c);
            cv_text(x, 8, &FONT_XS, c, K_DIM);   /* (the leftmost on the right: its changing width moves nothing) */
            x -= 4;
        } else if (en_ext) {                      /* an external clock leads: said, small */
            x -= text_w(&FONT_XS, "EXT");
            cv_text(x, 8, &FONT_XS, "EXT", K_DIM);
            x -= 6;
        }
        {   /* (1.4.0, the user's) dub hold, Lock and a solo: at the right end, in red (SOLO in the clap's colour) */
            static const char *const W[3] = {"SOLO", "LOCK", "HOLD"};
            const int on[3] = {ui.solo != 0, ui.lock != 0, en_frozen != 0};
            int k;
            for (k = 0; k < 3; k++)
                if (on[k]) {
                    x -= text_w(&FONT_XS, W[k]);
                    cv_text(x, 8, &FONT_XS, W[k], k ? K_FROST : K_CLAP);
                    x -= 6;
                }
        }
        if (clip) {                              /* (1.4.0, the user's) the master clipping: a red "!", a second; on
                                                  * a red tag of its own, not Setup's grey "!n" (the dropouts) */
            const int32_t cw = text_w(&FONT_B, "!") + 6;
            cv_round(x - 2 - cw, 5, cw, 18, 4, RGB(236, 64, 56));
            cv_text(x - 2 - cw + 3, 6, &FONT_B, "!", K_TEXT);
            x -= cw + 6;
        }
        hdr_cut = batt && ui.view != V_SETUP && text_w(&FONT_B, pn) > NAME_PX_BATT && !sxw_studio(now);
        if (sxw_studio(now)) {                   /* (BLN-1, Ugo 2026-12-15) BLN Web Studio connected: the FM-1 its
                                                  * peripheral, the tag says so (the piece's name is in the Studio) */
            w = text_w(&FONT_B, "BLN-1 STUDIO") + 12;
            cv_round(4, 4, w, 20, 6, K_ACC);
            cv_text(10, 6, &FONT_B, "BLN-1 STUDIO", K_BG);
        } else if (mv >= 0) {
            w = 0;
            draw_move(mv_from, mv, mv_n, x - 6);
        } else if (hdr_cut) {                           /* (Decisions 4) a low battery beside a wide name: the name cut,
                                                  * "Woodwar…" */
            char t[PROJ_NAME + 1];
            const int32_t tw = name_cut(t, pn, NAME_PX_BATT);
            int32_t d;
            w = tw + ELL_W + 12;
            cv_round(4, 4, w, 20, 6, K_TEXT);
            cv_text(10, 6, &FONT_B, t, K_BG);
            for (d = 0; d < 3; d++)              /* (the ellipsis: three dots on the baseline) */
                cv_rect(10 + tw + 2 + d * 3, 19, 2, 2, K_BG);
        } else {                                 /* the piece, in a tag (on its way to another: draw_move, above) */
            w = hdr_tag(4, pn, K_TEXT);
        }
        /* (1.4.0, the user's: the piece's name alone; its key on the Key page) */
        if (mv < 0 || sxw_studio(now))
            hdr_phrase(4 + w + 10, x - 6, now);       /* then where we are */
        if (song && ui.view != V_PERF && ui.view != V_STRIP && ui.view != V_SIREN)   /* (BLN-1: the Arrangement page has its own) */
            hdr_song_line();
    }
    cv_blit(0, 0);
}

/* (BLN-1, Ugo's 2026-12-21: the ripples, the specks and the tape gone with their screens; their rings', peaks' and
 * specks' state with them. CX, CY: the middle, for the pictures left) */
#define CX 120
#define CY 48
static int scr_layer(int v)                      /* a layer's own page (and the Noise page): the screen that layer's */
{
    return v == V_CHORD || v == V_TEXTURE || v == V_BASS || v == V_DRUMS || v == V_NSND || v == V_NVOX || v == V_NSND2 ||
           (v >= V_CSND && v <= V_DSND) || v == V_HATS ? oct_layer(v) : -1;                    /* (1.3.0: the sound pages too, live, not the envelope) */
}

static void circle(int32_t cx, int32_t cy, int32_t r, uint16_t c)   /* an outline, one pixel (midpoint) */
{
    int32_t x = r, y = 0, e = 1 - r;
    while (x >= y) {
        cv_pset(cx + x, cy + y, c), cv_pset(cx - x, cy + y, c), cv_pset(cx + x, cy - y, c), cv_pset(cx - x, cy - y, c);
        cv_pset(cx + y, cy + x, c), cv_pset(cx - y, cy + x, c), cv_pset(cx + y, cy - x, c), cv_pset(cx - y, cy - x, c);
        y++;
        if (e < 0) {
            e += 2 * y + 1;
        } else {
            x--;
            e += 2 * (y - x) + 1;
        }
    }
}

static const char *chord_now(char *nm)          /* the chord's name, as the screen shows it ("Em7") */
{
    int pcs[EN_NPAD + 1], k;
    if (en_chord_slot >= 0 && proj.par[P_CQ0 + en_chord_slot])   /* a slot's: its own name */
        return slot_label(en_chord_slot, nm);
    pcs[0] = en_chord_root;
    for (k = 0; k < EN_NPAD; k++)
        pcs[k + 1] = en_chord[k] % 12;
    return en_chord_name(pcs, EN_NPAD + 1, nm);
}

/* (BLN-1, Ugo's 2026-12-16: the scope gone, its buffers with it: the spectrum is the screen) */

/* the middle as a spectrum (a Winamp's): the output's last 512 samples at 22 kHz, windowed and transformed,
 * in 18 bands a third of an octave or more wide, 43 Hz to 11 kHz; each a column of segments, teal low, brass,
 * amber, red at the top, rising at once and falling slowly, a cap held at its peak a moment */
#define SP_NB 18
#define SP_X 13                                  /* (1.4.0, the user's: nearly the screen's width; was 126 wide at 58) */
#define SP_PITCH 12                              /* (a band's column and its gap) */
#define SP_BW 10
#define SP_BOT 88
#define SP_SEG 18                                /* segments a column, 3 px each */
static float sp_lv[SP_NB], sp_cap[SP_NB];
static uint8_t sp_hold[SP_NB];
static void fft512(float *re, float *im)         /* in place, radix 2 */
{
    int n = EN_SPEC_N, i, j = 0, len, k;
    for (i = 1; i < n; i++) {                    /* the bit-reversed order */
        int b = n >> 1;
        for (; j & b; b >>= 1)
            j ^= b;
        j ^= b;
        if (i < j) {
            float t = re[i];
            re[i] = re[j], re[j] = t;
            t = im[i];
            im[i] = im[j], im[j] = t;
        }
    }
    for (len = 2; len <= n; len <<= 1) {
        float a = -6.2831853f / (float)len, wr = fm_cosf(a), wi = fm_sinf(a);
        for (i = 0; i < n; i += len) {
            float cr = 1.0f, ci = 0.0f;
            for (k = 0; k < len / 2; k++) {
                int p = i + k, q = p + len / 2;
                float tr = re[q] * cr - im[q] * ci, ti = re[q] * ci + im[q] * cr, nr;
                re[q] = re[p] - tr, im[q] = im[p] - ti;
                re[p] += tr, im[p] += ti;
                nr = cr * wr - ci * wi;
                ci = cr * wi + ci * wr;
                cr = nr;
            }
        }
    }
}

static void spec_levels(float *lev)              /* the bands now, 0..1 each */
{
    static const uint16_t EDGE[SP_NB + 1] = {1, 2, 3, 4, 5, 6, 7, 9, 12, 16, 22, 30, 40, 55, 75, 102, 138, 188, 256};
    float *const re = app_scratch.fft[0], *const im = app_scratch.fft[1];   /* (a frame's: the scratch's, app.h) */
    uint32_t w = en_spec_w;
    int i, b;
    for (i = 0; i < EN_SPEC_N; i++) {            /* (the oldest first, a Hann window) */
        float h = 0.5f - 0.5f * fm_cosf(6.2831853f * (float)i * (1.0f / (float)(EN_SPEC_N - 1)));
        re[i] = (float)en_spec[(w + (uint32_t)i) & (EN_SPEC_N - 1u)] * (1.0f / 32000.0f) * h;
        im[i] = 0.0f;
    }
    fft512(re, im);
    for (b = 0; b < SP_NB; b++) {
        float pw = 1e-9f, db;
        for (i = EDGE[b]; i < EDGE[b + 1]; i++)
            pw += re[i] * re[i] + im[i] * im[i];
        db = 3.0103f * fm_log2f(pw) - 42.1f + 1.5f * (float)b;   /* dB of full scale, tilted up 1.5 dB a band */
        lev[b] = en_playing ? fm_clampf((db + 56.0f) * (1.0f / 48.0f), 0.0f, 1.0f) : 0.0f;
    }
}
static void spec_move(const float *lev)          /* a frame on: the columns and their caps follow the bands */
{
    int b;
    for (b = 0; b < SP_NB; b++) {
        const float f = lev[b];
        float *const lv = sp_lv, *const cap = sp_cap;
        lv[b] = f > lv[b] ? f : lv[b] - 0.04f;   /* up at once, down slowly */
        if (lv[b] >= cap[b]) {
            cap[b] = lv[b];
            sp_hold[b] = 12;                     /* (frames: ~0.6 s) */
        } else if (sp_hold[b]) {
            sp_hold[b]--;
        } else {
            cap[b] -= 0.025f;
        }
    }
}
static void spec_draw(int32_t bot, int32_t ph, int frost)   /* the columns, their foot at bot, a segment every ph px */
{
    int b, g;
    for (b = 0; b < SP_NB; b++) {
        const int32_t x = SP_X + b * SP_PITCH, n = (int32_t)(sp_lv[b] * (float)SP_SEG + 0.5f);
        for (g = 0; g < SP_SEG; g++) {
            uint16_t c = g >= SP_SEG - 3 ? K_FROST : g >= SP_SEG * 2 / 3 ? K_PULSE : g >= SP_SEG / 3 ? K_BASS : K_PAD;
            if (frost)
                c = K_FROST;
            cv_rect(x, bot - ph * g - (ph - 1), SP_BW, ph - 1, g < n ? c : g == 0 ? K_LINE : K_BG);
        }
        if (sp_cap[b] > 0.03f)
            cv_rect(x, bot - ph * (int32_t)(sp_cap[b] * (float)SP_SEG + 0.5f) - 1, SP_BW, 1, K_TEXT);
    }
}
static void draw_spec(void)
{
    float lev[SP_NB];
    spec_levels(lev);
    spec_move(lev);
    spec_draw(SP_BOT, 3, en_frozen);
}

/* an FM page: the voice's algorithm, as the FM synths draw it: the operators as boxes, each modulator above
 * the one it modulates, the carriers on the bottom line (they're heard), op 4's feedback a loop */
static const int8_t ALG_XY[EN_FM_NALG][4][2] = {   /* each op's place (x in half steps from the middle, y up) */
    {{0, 0}, {0, 1}, {0, 2}, {0, 3}},   {{0, 0}, {0, 1}, {-1, 2}, {1, 2}}, {{0, 0}, {-1, 1}, {-1, 2}, {1, 1}},
    {{0, 0}, {-1, 1}, {1, 1}, {1, 2}},  {{-1, 0}, {-1, 1}, {1, 0}, {1, 1}}, {{-2, 0}, {0, 0}, {2, 0}, {0, 1}},
    {{-2, 0}, {0, 0}, {2, 0}, {2, 1}},  {{-3, 0}, {-1, 0}, {1, 0}, {3, 0}}, {{0, 0}, {0, 1}, {0, -9}, {0, -9}},
};
static const uint16_t ALG_EDGE[EN_FM_NALG] = {   /* bit 4 * from + to (ops 0..3): from modulates to */
    1u << (4 * 1 + 0) | 1u << (4 * 2 + 1) | 1u << (4 * 3 + 2), 1u << (4 * 1 + 0) | 1u << (4 * 2 + 1) | 1u << (4 * 3 + 1),
    1u << (4 * 1 + 0) | 1u << (4 * 2 + 1) | 1u << (4 * 3 + 0), 1u << (4 * 1 + 0) | 1u << (4 * 2 + 0) | 1u << (4 * 3 + 2),
    1u << (4 * 1 + 0) | 1u << (4 * 3 + 2),                     1u << (4 * 3 + 0) | 1u << (4 * 3 + 1) | 1u << (4 * 3 + 2),
    1u << (4 * 3 + 2),                                         0u,
    1u << (4 * 1 + 0),
};
static void line(int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint16_t c)   /* Bresenham */
{
    int32_t dx = x1 > x0 ? x1 - x0 : x0 - x1, dy = y1 > y0 ? y0 - y1 : y1 - y0, sx = x0 < x1 ? 1 : -1,
            sy = y0 < y1 ? 1 : -1, e = dx + dy;
    for (;;) {
        int32_t e2 = 2 * e;                      /* (taken before either step: else a short slope can overshoot) */
        cv_pset(x0, y0, c);
        if (x0 == x1 && y0 == y1)
            break;
        if (e2 >= dy) {
            e += dy;
            x0 += sx;
        }
        if (e2 <= dx) {
            e += dx;
            y0 += sy;
        }
    }
}
static void draw_alg(int layer)
{
    static const char *const D[4] = {"1", "2", "3", "4"};
    int alg = en_fm_alg(layer), k, f, t;
    int32_t px[4], py[4];
    char tt[12];
    if (!en_voice_fm(layer)) {                   /* the FM voices, to choose with ALGORITHM */
        char vn[12], t[24];
        en_param_text(view_voice(ui.view), proj.par[view_voice(ui.view)], vn);
        caps(t, vn, 12);
        text_c(120, 28, &FONT_B, t, K_TEXT);
        text_c(120, 48, &FONT_XS, layer == 0 ? "IS NOT FM: ITS COLOUR ALONE" : "IS NOT FM: ITS BITE ALONE", K_DIM);   /* (1.4.0,
                                                  * the user's: the chord's Colour here, the bass's Bite, every voice's) */
        text_c(120, 66, &FONT_XS, "ALGORITHM, FOR ONE:", K_DIM);
        text_c(120, 80, &FONT_XS, layer == 0 ? "KEYS, BELL" : "PUNCH, RUBBER, PLUCK, GROWL", K_ACC);
        return;
    }
    for (k = 0; k < 4; k++) {
        px[k] = 120 + ALG_XY[alg][k][0] * 17;
        py[k] = 80 - ALG_XY[alg][k][1] * 18;
    }
    for (f = 0; f < 4; f++)                      /* the connections, under the boxes */
        for (t = 0; t < 4; t++)
            if (ALG_EDGE[alg] >> (4 * f + t) & 1u)
                line(px[f], py[f] + 7, px[t], py[t] - 7, K_DIM);
    for (k = 0; k < 4; k++) {
        int carrier = ALG_XY[alg][k][1] == 0;
        if (ALG_XY[alg][k][1] < 0)
            continue;                            /* (two operators: 3 and 4 unused) */
        if (carrier)
            line(px[k], py[k] + 7, px[k], 91, K_PAD);
        cv_round(px[k] - 7, py[k] - 7, 15, 15, 3, carrier ? K_PAD : K_BELL);
        text_c(px[k] + 1, py[k] - 7, &FONT_XS, D[k], K_BG);
    }
    if (alg != 8) {                              /* op 4's feedback */
        line(px[3] + 7, py[3] - 3, px[3] + 11, py[3] - 3, K_DIM);
        line(px[3] + 11, py[3] - 3, px[3] + 11, py[3] - 10, K_DIM);
        line(px[3] + 11, py[3] - 10, px[3], py[3] - 10, K_DIM);
        line(px[3], py[3] - 10, px[3], py[3] - 7, K_DIM);
    }
    cv_rect(62, 91, 117, 1, K_PAD);
    tt[0] = 'A', tt[1] = 'L', tt[2] = 'G', tt[3] = 'O', tt[4] = ' ';
    itoa_u((uint32_t)(alg + 1), tt + 5);
    if (alg == 8) {
        tt[5] = '2', tt[6] = '-', tt[7] = 'O', tt[8] = 'P', tt[9] = 0;
    }
    text_c(120, MAIN_SHIFT - 1, &FONT_XS, tt, K_DIM);   /* (where it was on the screen: the canvas's top, 1.4.0) */
}

/* (1.4.0, the user's: "the levels are of course the most important part") the Arrangement page: a desk's meters, a
 * row a part (the chord, the pings, the bass, the kick, the hats, the noise; the synth's after the chord's: white 1-7) and the master under them, LED
 * segments left to right, -48 .. 0 dB, 2 dB a segment; the peak held a second, then falling back; the part's level
 * (its strip's Level; OCT on its page) a fader's marker on its row; a part muted dark, soloed out dimmed; under the master the duck, as a
 * compressor's gain reduction, eating segments from the right. The other pages' level strips and duck meter gone (a
 * red dot in the header if the master clips). Two builds to try on the FM-1, the colours apart (EN_METER_CLASSIC):
 * 1 green, yellow, red on every row; 0 each row its layer's colour, its top two amber and red */
#ifndef EN_METER_CLASSIC
#define EN_METER_CLASSIC 1
#endif
#define MT_SEG 24                                /* segments a row, MT_DB dB each, up to 0 dB */
#define MT_DB 2.0f
#define MT_X0 40                                 /* the first segment's left; MT_P apart, MT_W wide */
#define MT_P 8
#define MT_W 6
#define MT_Y0 32                                 /* the first row; MT_ROW apart, MT_H high (1.4.0: six parts, the
                                                  * master and the duck: a little closer) */
#define MT_ROW 12                                /* (BLN-1, 2026-12-21: 14 and 10 until the synth's row, SYN) */
#define MT_H 8
static struct {
    float db[EN_NMETER], hold[EN_NMETER];        /* each meter as shown (dB), its peak held */
    uint32_t hold_t[EN_NMETER];
    float gr;                                    /* the duck's gain reduction as shown, dB */
    float dr[3];                                 /* (1.4.0) the lanes' drum rows (the kick, the hats, the rim and clap),
                                                  * from their hits, dB */
    uint8_t clap;                                /* (the R/C row: the clap the last to hit) */
    uint32_t t, clip_t;                          /* the last frame; the master's last clip (0: none yet) */
} mt;
static float mt_db(float pk) { return pk > 1e-6f ? 6.0206f * fm_log2f(pk) : -120.0f; }
static int clip_on(uint32_t now) { return mt.clip_t && now - mt.clip_t < 1000u; }
static void meter_take(uint32_t now)             /* every frame: the engine's peaks since the last, into the meters:
                                                  * at once up, 20 dB a second down; the hold a second, then 30 dB a
                                                  * second down; the clip: the master at full scale, lit a second */
{
    const float dt = mt.t ? (float)(now - mt.t) * 0.001f : 0.0f;
    int i;
    mt.t = now;
    en_meter_on = 1;                             /* (1.4.0, the user's: the parts measured on every page now, the lanes' meters at
                                                  * the left theirs) */
    for (i = 0; i < EN_NMETER; i++) {
        const float pk = en_meter[i], d = mt_db(pk);
        en_meter[i] = 0.0f;
        if (i == EN_MT_MASTER && pk >= 1.0f)
            mt.clip_t = now | 1u;
        mt.db[i] = d > mt.db[i] ? d : fm_maxf(mt.db[i] - 20.0f * dt, -120.0f);
        if (d >= mt.hold[i]) {
            mt.hold[i] = d;
            mt.hold_t[i] = now;
        } else if (now - mt.hold_t[i] > 1000u) {
            mt.hold[i] = fm_maxf(mt.hold[i] - 30.0f * dt, mt.db[i]);
        }
    }
    {   /* (1.4.0, the user's) the lanes' drum rows, each from its own hits (the kick; the shaker and the open hat; the
         * rim and the clap): at once up, 48 dB a second down (a hit seen, then gone) */
        const float lv = (float)proj.par[P_DRUMS] * 0.01f,
                    pk[3] = {en_drum_glow[0] * lv, fm_maxf(en_drum_glow[1], en_drum_glow[2]) * lv * 0.5f,
                             fm_maxf(en_drum_glow[3], en_drum_glow[4]) * lv * 0.6f};
        for (i = 0; i < 3; i++) {
            const float d = mt_db(pk[i]);
            mt.dr[i] = d > mt.dr[i] ? d : fm_maxf(mt.dr[i] - 48.0f * dt, -120.0f);
        }
        if (en_drum_glow[3] > 0.9f || en_drum_glow[4] > 0.9f)
            mt.clap = en_drum_glow[4] > en_drum_glow[3];
    }
    {   /* the duck: on the bass while it plays (the deepest, the pump), else on the rest of the music (a few dB) */
        const float g = en_duck_lo[mt.db[EN_MT_BASS] > -60.0f ? 1 : 0], d = -mt_db(fm_maxf(g, 0.01f));
        en_duck_lo[0] = en_duck_lo[1] = 1.0f;
        mt.gr = d > mt.gr ? d : fm_maxf(mt.gr - 80.0f * dt, 0.0f);
    }
}
static int mt_lit(float db)                      /* the segments lit for a level */
{
    int n = db > -MT_DB * MT_SEG ? (int)((db + MT_DB * MT_SEG) * (1.0f / MT_DB)) + 1 : 0;
    return n > MT_SEG ? MT_SEG : n;
}
static uint16_t mt_col(int row, int i)           /* a segment's colour, lit */
{
#if EN_METER_CLASSIC
    (void)row;
    return i >= MT_SEG - 2 ? K_FROST : i >= MT_SEG - 6 ? K_ACC : RGB(200, 197, 190);
#else
    static const uint16_t C[EN_NMETER] = {K_PAD, K_BELL, K_BASS, K_PULSE, K_TEXT, K_NOISE, K_SYN, K_TEXT};
    return i == MT_SEG - 1 ? K_FROST : i == MT_SEG - 2 ? K_ACC : C[row];
#endif
}
static const char *const MT_TAG[EN_NMETER] = {"CHD", "PNG", "BAS", "KCK", "HAT", "NOI", "SYN", "MST"};
static const uint16_t MT_TAGC[EN_NMETER] = {K_PAD, K_BELL, K_BASS, K_PULSE, K_TEXT, K_NOISE, K_SYN, K_TEXT};
/* (1.4.0, the user's: six parts, as the white keys and the strips: each row its part's mute and level, OCT's tables' 0, 1, 2,
 * the Kick and the Hats strips' 5, 6, the noise's 4) */
static const int8_t MT_OCT[EN_NMETER] = {0, 1, 2, 5, 6, 4, -1, -1};   /* (SYN: no part's; its own, mt_mark, mt_state) */
static int mute_state(uint32_t m)                /* 0 heard, 1 soloed out (dimmed), 2 muted (dark): the parts m */
{
    const uint32_t eng = ui.mutes | (ui.solo ? 0x3Fu & ~ui.solo : 0u);
    return !m ? 0 : (ui.mutes & m) == m ? 2 : (eng & m) == m ? 1 : 0;
}
static int mt_state(int row)                     /* (BLN-1: SYN dimmed while the synth's off) */
{
    if (row == EN_MT_SYN)                        /* (muted: dark; off: dimmed) */
        return ui.syn_mute ? 2 : ui.syn_eng && syn_level() ? 0 : 1;
    return mute_state(MT_OCT[row] >= 0 ? LAYER_MUTE[MT_OCT[row]] : 0u);
}
static int32_t mt_y(int row)                     /* a row's top: as the white keys, the synth's after the chord's (Ugo's) */
{
    static const uint8_t AT[EN_NMETER] = {0, 2, 3, 4, 5, 6, 1, 7};   /* (EN_MT_*'s order) */
    return MT_Y0 + AT[row] * MT_ROW + (row == EN_MT_MASTER ? 4 : 0);
}
static int32_t mt_mark(int row)                  /* the level's marker: its x (-1: none, the master's on its pot) */
{
    if (row == EN_MT_SYN)                        /* (BLN-1, Ugo 2026-12-21: the synth's Level, PRESETS on the Play pages) */
        return MT_X0 + (int32_t)(((float)ui.syn[EN_SY_LEVEL] * (float)(MT_SEG * MT_P - MT_P + MT_W - 2) + 50.0f) * 0.01f);
    if (MT_OCT[row] < 0)
        return -1;
    {   /* (1.4.0, the user's: the dub mixer's ride moves it, where its level is now) */
        const float v = fm_clampf(ride_knob(row, 0, (float)proj.par[LAYER_LEVEL[MT_OCT[row]]]), 0.0f, 100.0f);
        return MT_X0 + (int32_t)((v * (float)(MT_SEG * MT_P - MT_P + MT_W - 2) + 50.0f) * 0.01f);
    }
}
static uint32_t tp_shown;                       /* the tape's TIME, in seconds: kept on every page (tape_clock) */
/* (BLN-1, Ugo's 2026-12-20) the Arrangement page's top: where the set is, and (his, 2026-12-27: "see when a noticeable
 * change in the busyness of the song is happening, e.g. before a drop, or when drums start") what comes next. A line:
 * the part (INTRO teal, MAIN light, OUTRO coral; ENDLESS, END) and its bars left; at the right the next change and its
 * bars, "DROP IN 5": grey while over 8 bars off, then orange for busier, yellow for emptier, in its last bar a tag
 * that counts the beats; nothing to come (endless): the bar and the time since PLAY. Under it the skyline (he picked it
 * of three): the bars around now, each as tall as it is busy, the next change's first four in its colour */
#define SP_Y 3                                   /* the line's top; the skyline's foot SK_Y, SK_H high */
#define SK_Y 28
#define SK_H 12
#define SK_W 7                                   /* a bar's width; SK_PAST bars behind the place */
#define SK_PAST 4
#define SK_TOP 50                                /* sp_busy's most: every part full */
static int sp_part(void) { return en_song_ph == EN_SG_INTRO ? 0 : en_song_ph == EN_SG_MAIN ? 1 : en_song_ph == EN_SG_OUTRO ? 2 : -1; }
static uint32_t sp_left(void)                    /* the bars left of the part playing */
{
    const uint32_t b = en_bars / 16u, end = en_song_ph == EN_SG_INTRO ? en_song_b0 : en_song_ph == EN_SG_MAIN ? en_song_bo : en_song_be;
    return end > b ? end - b : 0u;
}
static void mmss(uint32_t s, char *c)
{
    uint32_t k = 0;
    itoa_u(s / 60u, c);
    while (c[k])
        k++;
    c[k++] = ':', c[k++] = (char)('0' + s % 60u / 10u), c[k++] = (char)('0' + s % 10u), c[k] = 0;
}
static int sp_lay(int i, uint32_t b)             /* part i in bar b (en_ahead); muted by hand or its Level 0: out */
{
    static const uint8_t LV[EN_NPART] = {P_CHORD, P_PINGS, P_BASS, P_KLVL, P_HATSLVL, P_CRACKLE};
    return (ui.mutes >> i & 1u) || !proj.par[LV[i]] ? 0 : en_ahead(i, b);
}
static int sp_busy(uint32_t b)                   /* how busy bar b is, 0..SK_TOP: the kick weighs the most, then the bass, the hats */
{
    static const uint8_t W[EN_NPART] = {1, 1, 2, 3, 2, 1};
    int i, n = 0;
    for (i = 0; i < EN_NPART; i++)
        n += W[i] * sp_lay(i, b);
    return n;
}
enum { AH_NONE, AH_DROP, AH_BREAK, AH_DRUMS, AH_KICK, AH_BASS, AH_HATS, AH_CHORD, AH_NOKICK, AH_NOBASS, AH_NOHATS, AH_NOCHORD,
       AH_OUTRO, AH_NEXT, AH_END, AH_N };
static const char *const AH_WORD[AH_N] = {"", "DROP", "BREAK", "DRUMS IN", "KICK IN", "BASS IN", "HATS IN", "CHORD IN",
                                          "KICK OUT", "BASS OUT", "HATS OUT", "CHORD OUT", "OUTRO", "NEXT SONG", "END"};
static int ah_up(int w) { return w == AH_DROP || (w >= AH_DRUMS && w <= AH_CHORD); }   /* busier */
static struct { uint32_t sig, bar; uint8_t w; } ah;   /* the next change as last looked for: its bar, its word (AH_*) */
static uint32_t sp_heard(uint32_t b)             /* the chord, bass, kick and hats at least half there in bar b (EN_M_*) */
{
    uint32_t m = 0;
    int i;
    for (i = 0; i < 5; i++)
        if (i != 1 && sp_lay(i, b) >= 2)
            m |= 1u << i;
    return m;
}
static int sp_change(uint32_t was, uint32_t is)  /* from one bar's parts to the next's: the word that tells it the best */
{
    static const uint8_t O[4] = {3, 2, 4, 0};    /* (the kick first, the bass, the hats, the chord) */
    const uint32_t in = is & ~was, out = was & ~is;
    int k;
    if ((out & EN_M_KICK) && (out & (EN_M_BASS | EN_M_HATS)))
        return AH_BREAK;
    if ((in & (EN_M_KICK | EN_M_HATS)) == (EN_M_KICK | EN_M_HATS))
        return AH_DRUMS;
    for (k = 0; k < 4; k++)
        if (in >> O[k] & 1u)
            return AH_KICK + k;
    for (k = 0; k < 4; k++)
        if (out >> O[k] & 1u)
            return AH_NOKICK + k;
    return AH_NONE;
}
static void ah_look(void)                        /* the next noticeable change, looked for again as a bar begins or the plan changes */
{
    const uint32_t now = en_bars / 16u, land = en_ahead_land(), end = en_song_ph != EN_SG_OFF ? en_song_be : 0u;
    uint32_t h = hash(hash(hash(2166136261u, now), land | (uint32_t)en_song_ph << 24), en_song_b0 | en_song_bo << 16), b, was;
    int i;
    h = hash(hash(h, end | (uint32_t)en_mv_state << 16 | (uint32_t)en_mv_blk << 20 | (uint32_t)en_change_next << 26),
             ui.mutes | (uint32_t)en_section << 8 | (uint32_t)en_playing << 16);
    for (i = 0; i < EN_NPART; i++)
        h = hash(h, (uint32_t)sp_lay(i, now + 1u));   /* (a Level up from 0) */
    if (h == ah.sig)
        return;
    ah.sig = h, ah.w = AH_NONE, ah.bar = 0;
    if (!en_playing || en_song_ph == EN_SG_END)
        return;
    if (en_mv_state == 2 && land) {              /* (a scene playing: what it builds to, not its steps) */
        ah.w = AH_DROP, ah.bar = land;
        return;
    }
    was = sp_heard(now);
    for (b = now + 1u; end ? b <= end : b <= now + 40u; b++) {   /* (endless: a scene's length and a phrase) */
        const uint32_t is = sp_heard(b);
        if (b == land)
            ah.w = AH_DROP;
        else if (end && b == end)
            ah.w = proj.par[P_SMODE] != 1 && set_next() >= 0 ? AH_NEXT : AH_END;
        else if (end && b == en_song_bo)
            ah.w = AH_OUTRO;
        else if (!end || b + 2u < end)           /* (not the last bars' own goodbyes: the end is said) */
            ah.w = (uint8_t)sp_change(was, is);
        if (ah.w) {
            ah.bar = b;
            return;
        }
        was = is;
    }
}
/* where the song is, in bytes: what the line and the skyline are drawn from, here and on an FM-1 that is the Studio's
 * controls (the emulator's sent to it: draw_dongle):
 *   u8 the part (EN_SG_*) + 8 playing + 16 the echo held; u8 the sixteenth in the bar + 16 x the next change (AH_*);
 *   u16 the part's bars left (0xFFFF: no song), the bars to the change, the bar, the seconds since PLAY;
 *   SK_N x u8 the skyline from SK_PAST bars ago: 0 no bar, else 1 + sp_busy */
#define SK_N (224 / SK_W + 1)
#define POS_N (10 + SK_N)
static uint32_t pos_16(uint32_t v) { return v > 0xFFFEu ? 0xFFFEu : v; }
static void pos_pack(uint8_t *p)
{
    const uint32_t now = en_bars / 16u, song = sp_part() >= 0 && en_song_be > 0u;
    uint32_t i;
    ah_look();
    p[0] = (uint8_t)((uint32_t)en_song_ph | (en_playing ? 8u : 0u) | (en_frozen ? 16u : 0u));
    p[1] = (uint8_t)((en_bars & 15u) | (uint32_t)ah.w << 4);
    sxw_wr16(p + 2, song ? pos_16(sp_left()) : 0xFFFFu);
    sxw_wr16(p + 4, ah.w ? pos_16(ah.bar - now) : 0u);
    sxw_wr16(p + 6, pos_16(now + 1u));
    sxw_wr16(p + 8, pos_16(tp_shown));
    for (i = 0; i < SK_N; i++) {
        const uint32_t b = now + i - SK_PAST;
        p[10 + i] = now + i < SK_PAST || (en_song_ph != EN_SG_OFF && en_song_be && b >= en_song_be) ? 0u : (uint8_t)(1 + sp_busy(b));
    }
}
static uint32_t pos_rd(const uint8_t *p) { return p[0] | (uint32_t)p[1] << 8; }
static void draw_skyline(const uint8_t *p, int32_t foot, int32_t top)   /* (top: the tallest bar) */
{
    const int32_t px = 8 + SK_PAST * SK_W, off = (p[1] & 15) * SK_W / 16;
    const int w = p[1] >> 4, till = SK_PAST + (int)pos_rd(p + 4);
    const uint16_t hot = ah_up(w) ? K_ACC : K_PULSE;
    int i;
    for (i = 0; i < SK_N; i++) {
        int32_t x = px + (i - SK_PAST) * SK_W - off, x1 = x + SK_W - 1, h = p[10 + i];
        x = x < 8 ? 8 : x, x1 = x1 > 232 ? 232 : x1;
        if (!h || x1 <= x)
            continue;
        h = 1 + (h > SK_TOP ? SK_TOP : h - 1) * (top - 1) / SK_TOP;
        cv_rect(x, foot - h, x1 - x, h, i < SK_PAST ? mix(K_BG, K_TEXT, 4) : i == SK_PAST ? K_TEXT :
                w && i >= till ? (i < till + 4 ? hot : mix(K_BG, K_TEXT, 6)) : mix(K_BG, K_TEXT, 9));
    }
    cv_rect(px, foot - top - 1, 2, top + 2, K_TEXT);   /* (the place) */
}
static void draw_song_pos(const uint8_t *p, int32_t y, const felucca_font_t *f)
{
    const int ph = p[0] & 7, w = p[1] >> 4, on = p[0] >> 3 & 1, song = pos_rd(p + 2) != 0xFFFFu;
    const int part = ph == EN_SG_INTRO ? 0 : ph == EN_SG_MAIN ? 1 : 2;
    char n[12], t[12];
    int32_t x = cv_text(8, y, f, song ? (part == 0 ? "INTRO" : part == 1 ? "MAIN" : "OUTRO") : ph == EN_SG_END ? "END" : "ENDLESS",
                        song ? SONG_HUE[part] : K_DIM);
    if (song) {
        itoa_u(pos_rd(p + 2), n);
        cv_text(x + 6, y, f, n, K_DIM);
    }
    if (w && w < AH_N) {                         /* the next change */
        const uint32_t left = pos_rd(p + 4);
        const uint16_t c = left > 8u ? K_DIM : ah_up(w) ? K_ACC : K_PULSE, c2 = left > 8u ? K_DIM : K_TEXT;
        const int say = left > 1u && !(w >= AH_DRUMS && w <= AH_CHORD);   /* ("HATS IN 3", not "HATS IN IN 3") */
        int32_t tw;
        itoa_u(left > 1u ? left : 4u - (p[1] >> 2 & 3u), n);
        tw = text_w(f, AH_WORD[w]) + 6 + (say ? text_w(f, "IN") + 5 : 0) + text_w(f, n);
        x = 232 - tw;
        if (left > 1u) {
            x = cv_text(x, y, f, AH_WORD[w], c);
            if (say)
                x = cv_text(x + 6, y, f, "IN", c2) - 1;
            cv_text(x + 6, y, f, n, c2);
        } else {                                 /* its last bar: a tag, its beats, white on each */
            cv_round(x - 6, y - 1, tw + 10, f == &FONT_XS ? 14 : 18, 3, (p[1] & 3u) == 0u ? K_TEXT : c);
            x = cv_text(x - 1, y, f, AH_WORD[w], K_BG);
            cv_text(x + 6, y, f, n, K_BG);
        }
    } else if (!song) {                          /* BAR n . m:ss since PLAY */
        const uint16_t tc = on ? mix(K_BG, K_TEXT, 11) : K_DIM;
        mmss(pos_rd(p + 8), t);
        itoa_u(pos_rd(p + 6), n);
        x = 232 - text_w(f, t);
        cv_text(x, y, f, t, tc);
        cv_rect(x - 6, y + 6, 2, 2, tc);
        x -= 10 + text_w(f, n);
        cv_text(x, y, f, n, tc);
        cv_text(x - 4 - text_w(f, "BAR"), y, f, "BAR", tc);
    }
}
static uint32_t desk_sig(void)                   /* what the meters show, for the redraw */
{
    uint32_t h = hash(2166136261u, (uint32_t)en_song_ph | (en_bars >> 4) << 4 | en_song_be << 20);   /* (the set's place) */
    if (en_playing)                              /* (the skyline moves a pixel or so a sixteenth; the tag's beats; the plan) */
        h = hash(h, en_bars | (uint32_t)en_mv_state << 24 | (uint32_t)en_change_next << 27);
    h = hash(h, tp_shown | (uint32_t)en_playing << 24 | (uint32_t)proj.par[P_TEMPO] << 25);
    int r;
    for (r = 0; r < EN_NMETER; r++)
        h = hash(h, (uint32_t)mt_lit(mt.db[r]) | (uint32_t)mt_lit(mt.hold[r]) << 6 | (uint32_t)mt_state(r) << 12 |
                    (uint32_t)(mt_mark(r) + 1) << 16);
    return hash(h, (uint32_t)(mt.gr * (1.0f / MT_DB) + 0.5f));
}
static void draw_desk(void)
{
    uint8_t pos[POS_N];
    int r, i;
    pos_pack(pos);
    draw_song_pos(pos, SP_Y, &FONT_XS);
    if (en_playing && en_song_ph != EN_SG_END)
        draw_skyline(pos, SK_Y, SK_H);
    for (r = 0; r < EN_NMETER; r++) {
        const int32_t y = mt_y(r), mx = mt_mark(r);
        const int st = mt_state(r), n = st == 2 ? 0 : mt_lit(mt.db[r]), hs = st == 2 ? -1 : mt_lit(mt.hold[r]) - 1;
        if (ui.view == V_STRIP && r == strip_part) {   /* (1.4.0) a strip on the knobs: its part's row lit behind */
            cv_round(3, y - 2, MT_X0 + MT_SEG * MT_P - 1, MT_H + 4, 3, K_PANEL);
            cv_rect(3, y - 2, 2, MT_H + 4, MT_TAGC[r]);
        }
        cv_text(8, y - 3, &FONT_XS, MT_TAG[r], st == 2 ? K_LINE : st == 1 ? mix(K_BG, MT_TAGC[r], 8) : MT_TAGC[r]);
        for (i = 0; i < MT_SEG; i++) {
            const uint16_t c = mt_col(r, i);
            uint16_t f;
            if (st == 2)
                f = mix(K_BG, K_LINE, 5);
            else if (i < n || i == hs)
                f = st == 1 ? mix(K_BG, c, 8) : c;
            else
                f = mix(K_BG, c, st == 1 ? 2 : 3);
            cv_rect(MT_X0 + i * MT_P, y, MT_W, MT_H, f);
        }
        if (mx >= 0) {                           /* the fader's marker: a notch through the row, out above and below */
            const uint16_t mc = st == 2 ? K_DIM : K_TEXT;
            cv_rect(mx - 1, y - 2, 4, MT_H + 4, K_BG);
            cv_rect(mx, y - 2, 2, MT_H + 4, mc);
        }
    }
    {   /* under the master: the duck (its gain reduction), from the right, a segment each MT_DB; a row as the others
         * (1.4.0, the user's: named DUCK, as tall) */
        const int32_t y = mt_y(EN_MT_MASTER) + MT_ROW;
        const int g = (int)(mt.gr * (1.0f / MT_DB) + 0.5f);
        cv_text(8, y - 3, &FONT_XS, "DUCK", proj.par[P_DUCK] ? K_PULSE : K_LINE);
        for (i = 0; i < MT_SEG; i++)
            cv_rect(MT_X0 + i * MT_P, y, MT_W, MT_H, i >= MT_SEG - g ? K_PULSE : mix(K_BG, K_PULSE, 3));
    }
}

/* (1.4.0, the user's) the lanes' seven rows, top to bottom: CHD the stabs, PNG the pings, BAS the bass, KCK the kick,
 * HAT the hats, R/C the rim and the clap, NOI the noise; at each row's left a short level meter, in its colour, its
 * track dim (the chord, the pings, the bass and the noise their meters', -48..0 dB; the kick, the hats, the rim and
 * clap from their own hits); a part muted dark, soloed out dimmed. On the overview with the bar's notes; on a voice
 * page the meters alone, its own row(s) bright, the others dimmed, its lane to the right */
#define LN_ROWS 7
#define LN_Y0 94                                 /* the first row's top; LN_ROW apart, the notes LN_H high */
#define LN_ROW 7
#define LN_H 5
#define LN_X0 40                                 /* the overview's grid: step i at LN_XI(i), 12.4 px apart, the last
                                                  * ending 8 px from the right as the meters start 8 px from the left
                                                  * (1.4.0, the user's: the duck bar's old room filled) */
#define LN_XI(i) (LN_X0 + (int32_t)(i) * 186 / 15)
#define LM_X 8                                   /* the meters: LM_W wide, LM_H high, in the row's middle */
#define LM_W 22
#define LM_H 4                                   /* (1.4.0, the user's: 1 px taller) */
#define VX 50                                    /* a voice page's lane: its grid, right of the meters */
static const uint32_t LN_MUTE[LN_ROWS] = {EN_M_CHORD, EN_M_PINGS, EN_M_BASS, EN_M_KICK, EN_M_HATS, EN_M_HATS, EN_M_NOISE};
static uint16_t ln_col(int r) { static const uint16_t C[LN_ROWS] = {K_PAD, K_BELL, K_BASS, K_PULSE, K_TEXT, K_RIM, K_NOISE};
                                return r == 5 && mt.clap ? K_CLAP : C[r]; }
static int ln_own(int r)                         /* a voice page's row(s): lit (the overview: all) */
{
    static const int8_t LAY[LN_ROWS] = {0, 1, 2, 3, 3, 3, 4};
    const int l = oct_layer(ui.view);
    return l < 0 || LAY[r] == l;
}
static int lm_lit(int r)                         /* a row's meter: its pixels lit */
{
    static const int8_t MT[LN_ROWS] = {EN_MT_CHORD, EN_MT_PINGS, EN_MT_BASS, -1, -1, -1, EN_MT_NOISE};
    const float db = MT[r] >= 0 ? mt.db[MT[r]] : mt.dr[r - 3];
    return mute_state(LN_MUTE[r]) == 2 ? 0 : (int)(fm_clampf((db + 48.0f) * (1.0f / 48.0f), 0.0f, 1.0f) * LM_W + 0.5f);
}
static uint32_t lm_sig(void)                     /* what the meters show, for the redraw */
{
    uint32_t h = 2166136261u;
    int r;
    for (r = 0; r < LN_ROWS; r++)
        h = hash(h, (uint32_t)lm_lit(r) | (uint32_t)mute_state(LN_MUTE[r]) << 8);
    return hash(h, mt.clap);
}
static void draw_lmeters(void)
{
    int r;
    for (r = 0; r < LN_ROWS; r++) {
        const int32_t y = LN_Y0 + r * LN_ROW + (LN_H - LM_H) / 2, n = lm_lit(r);
        const int st = mute_state(LN_MUTE[r]), own = ln_own(r);
        const uint16_t c = ln_col(r);
        if (st == 2) {                           /* (muted: dark) */
            cv_rect(LM_X, y, LM_W, LM_H, mix(K_BG, K_LINE, 5));
            continue;
        }
        cv_rect(LM_X, y, LM_W, LM_H, mix(K_BG, c, own && st == 0 ? 4 : 2));
        if (n > 0)
            cv_rect(LM_X, y, n, LM_H, st == 1 || !own ? mix(K_BG, c, own ? 8 : 7) : c);
    }
}

/* below: the bar, a lane a layer. On a layer's page (and its sound pages) its lanes as ever, the others in grey (the
 * pings and the noise have none: all grey) */
/* (1.4.0, the user asked: "show only the line that matters, the current voice, even make it bigger") the bass's page:
 * its lane alone, large. Each note at its pitch against the root's (the fifth above or below, the octave note up), as
 * long as it holds: this bar's filled, the groove's others (left out by Density, or this bar's variant) as outlines
 * as long as they would be; a turn of Groove or Density shows at once; the playhead's column; A or B (bars 4 and 8,
 * the phrase's variant) at the left, level with the root */
#define BASS_ROOT_Y 120                          /* (the root's row; 1.3 px a semitone, up and down) */
/* (1.4.0, the user's) the phrase's two bars, A and B, a column at the lane's left: the one playing lit in the
 * layer's colour, the other grey */
static void phrase_ab(int b, uint16_t col)
{
    text_c(VX - 11, 99, &FONT_C, "A", b ? K_LINE : col);
    text_c(VX - 11, 119, &FONT_C, "B", b ? col : K_LINE);
}
static int bass_len(uint32_t notes, int i, float gate)   /* a note's length in steps: its gate, to the next note */
{
    int j, len = (int)(gate + 0.5f);
    for (j = i + 1; j < 16 && !(notes >> j & 1u); j++)
        ;
    if (len > j - i)
        len = j - i;
    return len < 1 ? 1 : len;
}
static void draw_bass_lane(void)
{
    const uint32_t bar = en_lane[5], groove = en_groove_bar(en_groove_pat(proj.par[P_GROOVE]), en_phrase_bar);   /* (format
                                                  * 43: a riff's bar as it plays) */
    const int pos = en_drum_pos[0], b = en_phrase_bar == 3 || en_phrase_bar == 7;
    const float gate = en_bass_gate;
    const int gp = en_groove_pat(proj.par[P_GROOVE]);
    int i, playing = -1;
    if (en_playing)
        cv_round(VX - 2 + pos * 11, 98, 10, 46, 2, K_PANEL);
    phrase_ab(b, K_BASS);
    for (i = 0; i < 16; i++)                     /* the beats: the grid under it */
        cv_rect(VX + i * 11 + 2, 140, 2, (i & 3) ? 2 : 4, (i & 3) ? K_LINE : K_DIM);
    for (i = 0; i < 16; i++)                     /* the note playing: the one whose length covers the playhead */
        if (bar >> i & 1u && en_playing && pos >= i && pos < i + bass_len(bar, i, gate * en_groove_gate(gp, i)))
            playing = i;
    for (i = 0; i < 16; i++) {
        const int32_t x = VX + i * 11, y = BASS_ROOT_Y - (int32_t)((float)en_bass_off[i] * 1.3f) - 5;
        if (bar >> i & 1u) {                     /* a note this bar plays */
            cv_round(x, y, bass_len(bar, i, gate * en_groove_gate(gp, i)) * 11 - 3, 10, 4,
                     i == playing ? K_BASS : mix(K_BASS_T, K_BASS, 9));   /* (format 40: Quadrant's "ands" short) */
        } else if (groove >> i & 1u) {           /* the groove's, not played this bar: an outline, as long as it'd be */
            const int32_t w = bass_len(groove, i, gate * en_groove_gate(gp, i)) * 11 - 3;
            const uint16_t c = mix(K_BG, K_BASS_T, 14);
            cv_rect(x + 2, y, w - 4, 1, c), cv_rect(x + 2, y + 9, w - 4, 1, c);
            cv_rect(x, y + 2, 1, 6, c), cv_rect(x + w - 1, y + 2, 1, 6, c);
            cv_rect(x + 1, y + 1, 1, 1, c), cv_rect(x + w - 2, y + 1, 1, 1, c);
            cv_rect(x + 1, y + 8, 1, 1, c), cv_rect(x + w - 2, y + 8, 1, 1, c);
        }
    }
}

/* (1.4.0) the chord's page: its lane alone, large. Each stab a bar as tall as it was struck (the ones still to come
 * this bar at a middle height), its tail fading for as long as it rings, its echo's repeats as rings where they land,
 * as faint as they are (a thrown one's brighter, outlined); the playhead's column */
static void draw_chord_lane(void)
{
    const uint32_t bar = en_lane[0];
    const int pos = en_drum_pos[0];
    const float step_s = proj.par[P_TEMPO] > 0 ? 15.0f / (float)proj.par[P_TEMPO] : 0.12f;
    const float tail = en_stab_t60 * 0.5f / step_s;   /* (to about -30 dB, in sixteenths) */
    float ghost[16];
    uint8_t gthr[16];
    int i, k;
    if (en_playing)
        cv_round(VX - 2 + pos * 11, 98, 10, 46, 2, K_PANEL);
    for (i = 0; i < 16; i++)                     /* the beats */
        cv_rect(VX + i * 11 + 2, 140, 2, (i & 3) ? 2 : 4, (i & 3) ? K_LINE : K_DIM);
    for (i = 0; i < 16; i++)
        ghost[i] = 0.0f, gthr[i] = 0;
    if (!en_ext && proj.par[P_TEMPO] > 0) {      /* the echo's repeats: where each lands, as faint as it is */
        const float e = en_echo_ms * (float)proj.par[P_TEMPO] * (1.0f / 15000.0f);
        for (i = 0; i < 16; i++)
            if (bar >> i & 1u) {
                const int thr = en_stab_thr >> i & 1u;
                float a = en_echo_in * (thr ? 1.6f : 1.0f);
                for (k = 1; k <= 8; k++) {
                    const int q = (int)((float)i + (float)k * e + 0.5f) % 16;
                    a *= en_echo_g;
                    if (a < 0.05f)
                        break;
                    if (a > ghost[q])
                        ghost[q] = a, gthr[q] = (uint8_t)thr;
                }
            }
    }
    for (i = 0; i < 16; i++) {                   /* the repeats first, under the stabs */
        const int32_t x = VX + i * 11;
        if (ghost[i] > 0.0f && !(bar >> i & 1u)) {
            const uint16_t c = mix(K_BG, gthr[i] ? K_TEXT : K_PAD, 6 + q16(ghost[i]) * 9 / 16);
            cv_rect(x + 1, 116, 5, 1, c), cv_rect(x + 1, 122, 5, 1, c);
            cv_rect(x, 117, 1, 5, c), cv_rect(x + 6, 117, 1, 5, c);
        }
    }
    for (i = 0; i < 16; i++) {
        const int32_t x = VX + i * 11;
        int j, len, h;
        float v;
        if (!(bar >> i & 1u))
            continue;
        v = en_stab_v[i] ? (float)en_stab_v[i] * (1.0f / 255.0f) : 0.7f;
        h = 8 + (int)(20.0f * v);
        for (j = i + 1; j < 16 && !(bar >> j & 1u); j++)
            ;
        len = (int)(tail + 0.5f);
        if (len > j - i - 1)
            len = j - i - 1;
        for (k = 1; k <= len; k++)               /* its tail, fading */
            cv_rect(x + k * 11 - 4, 119 - 1, 11, 3, mix(K_BG, K_PAD_T, 16 - k * 12 / (len + 1)));
        if (en_stab_thr >> i & 1u) {             /* thrown: the tallest, wider, a white frame two pixels round it */
            h = 30;
            cv_round(x - 3, 120 - h / 2 - 3, 13, h + 6, 4, K_TEXT);
            cv_round(x - 1, 120 - h / 2 - 1, 9, h + 2, 3, K_BG);
            cv_round(x, 120 - h / 2, 7, h, 2, en_playing && i == pos ? K_TEXT : K_PAD);
        } else {
            cv_round(x, 120 - h / 2, 7, h, 2, en_playing && i == pos ? K_TEXT : en_stab_v[i] ? K_PAD : mix(K_PAD_T, K_PAD, 8));
        }
    }
}

/* (1.4.0) the Pings page: its lane alone, large. The four loops a row each (13, 17, 23 and 29 eighths, each across
 * the lane: they drift against each other), each note a dot at its pitch (higher, higher in the row), the step each
 * loop is on lit, brighter as it sounds */
static void draw_pings_lane(void)
{
    int l, j;
    for (l = 0; l < EN_NLOOP; l++) {
        const int len = EN_LOOP_LEN[l], at = en_loop_pos[l];
        const int32_t y = 100 + l * 11;
        const float g = en_playing ? en_loop_glow[l] : 0.0f;
        cv_round(VX - 13, y + 3, 5, 4, 1, mix(K_BELL_T, K_BELL, 6 + 2 * l));
        for (j = 0; j < len; j++) {
            const int32_t x0 = VX + j * 176 / len, x1 = VX + (j + 1) * 176 / len - 2;
            const int n = en_loop_note[l][j];
            const int32_t xc = (x0 + x1) / 2;     /* (each step's middle: the same marks on every row, not stretched) */
            if (en_playing && j == at)           /* the step it's on: the same width on every row */
                cv_round(xc - 4, y - 1, 9, 11, 2, K_PANEL);
            if (n >= 0) {
                const int32_t ny = y + 4 - (n > 4 ? 4 : n);   /* (the higher the note, the higher in its row) */
                const uint16_t c = j == at && en_playing ? mix(K_BELL, K_TEXT, 4 + q16(g) * 12 / 16) : mix(K_BELL_T, K_BELL, 13);
                cv_disc(xc, ny + 2, 2, c);
            } else {
                cv_rect(xc, y + 4, 1, 1, K_LINE);
            }
        }
    }
}

/* (1.4.0) the Drums page: what its knobs move, alone, large (the whole kit is the Pattern page's): the kick, a row
 * (orange), and the hats, a row (white: the shaker filled, the open hat an outline), all the same height (a ghost
 * kick dimmer); the playhead's column; A or B at the left (bars 4 and 8, the phrase's variant) */
static void draw_drums_lane(void)
{
    const uint32_t k = en_lane[1], sh = en_lane_sh, op = en_lane_op;
    const int pos = en_drum_pos[0], b = en_phrase_bar == 3 || en_phrase_bar == 7;
    int i;
    if (en_playing)
        cv_round(VX - 2 + pos * 11, 101, 10, 40, 2, K_PANEL);
    phrase_ab(b, K_PULSE);
    for (i = 0; i < 16; i++) {
        const int32_t x = VX + i * 11;
        const int now = en_playing && i == pos;
        if (k >> i & 1u)                         /* the kick */
            cv_round(x, 106, 8, 12, 2, now ? K_TEXT : en_kick_v[i] < 160 ? mix(K_PULSE_T, K_PULSE, 7) : K_PULSE);
        else
            cv_rect(x + 3, 111, 2, 2, (i & 3) ? K_LINE : K_DIM);
        if (sh >> i & 1u) {                      /* the hats: the shaker filled */
            cv_round(x, 124, 8, 12, 2, now ? K_TEXT : mix(K_LINE, K_TEXT, 12));
        } else if (op >> i & 1u) {               /* the open hat: an outline, the same size */
            const uint16_t c = now ? K_TEXT : mix(K_LINE, K_TEXT, 12);
            cv_rect(x + 1, 124, 6, 1, c), cv_rect(x + 1, 135, 6, 1, c);
            cv_rect(x, 125, 1, 10, c), cv_rect(x + 7, 125, 1, 10, c);
        } else {
            cv_rect(x + 3, 129, 2, 2, (i & 3) ? K_LINE : K_DIM);
        }
    }
}

/* (1.4.0) the Noise pages: its groove alone, large: two bars of sixteenths, a row each (1 above 2), each hit a block
 * as strong as it is (a ghost lower), its ring a tail fading as long as it rings; 1 and 2 at the left, the bar
 * playing lit; the playhead in its row. (The dry clicks come at random: not shown) */
static void draw_noise_lane(void)
{
    const uint32_t p = ((ui.mutes & EN_M_NOISE) || !proj.par[P_CRACKLE]) ? 0u : en_nz_pat;
    const int st = en_nz_step, bar2 = st >= 16;
    const float step_s = proj.par[P_TEMPO] > 0 ? 15.0f / (float)proj.par[P_TEMPO] : 0.12f;
    const int tail = (int)(en_nz_t60 * 0.5f / step_s + 0.5f);   /* (to about -30 dB, in sixteenths) */
    int r, i, k;
    text_c(VX - 11, 99, &FONT_C, "1", bar2 ? K_LINE : K_NOISE);
    text_c(VX - 11, 119, &FONT_C, "2", bar2 ? K_NOISE : K_LINE);
    if (en_playing)                              /* (the step playing, in its bar's row) */
        cv_round(VX - 2 + (st & 15) * 11, (bar2 ? 126 : 106) - 5, 10, 20, 2, K_PANEL);
    for (r = 0; r < 2; r++) {
        const int32_t y = r ? 126 : 106;
        for (i = 0; i < 16; i++) {
            const int s = r * 16 + i;
            const int32_t x = VX + i * 11;
            if (p >> s & 1u) {
                const int h = 4 + en_nz_vel[s] * 10 / 255, now = en_playing && s == st;
                for (k = 1; k <= tail && i + k < 16 && !(p >> (s + k) & 1u); k++)   /* its ring, fading */
                    cv_rect(x + k * 11 - 4, y + 4, 11, 2, mix(K_BG, mix(K_BG, K_NOISE, 9), 16 - k * 14 / (tail + 1)));
                cv_round(x, y + 5 - h / 2, 7, h, 2, now ? K_TEXT : en_nz_vel[s] < 100 ? mix(K_BG, K_NOISE, 9) : K_NOISE);
            } else {
                cv_rect(x + 3, y + 4, 2, 2, (i & 3) ? K_LINE : K_DIM);
            }
        }
    }
}

/* (1.4.0, the user's: the LFO pages' picture across the screen, VARIETY-PLAN.md) an LFO page: its past, now and
 * future, the full width and (zzq, the user's: the knobs say the Rate, the Wave and the Target) the full height, no
 * title; now (a dot on what's heard) in the middle. Left, what it did: what's heard (the wave and the wander together,
 * en_lfo_tr) bold in the layer's colour, older fainter; the wave's part alone a thin white line, the wander's a thin
 * pink one (zzq: solid, a dotted one lost on the FM-1's screen). Right, where the wave goes (dim; the wander can't be
 * known, not drawn ahead). At one scale, the most Drift and the page's Drift reach, so it shrinks to flat with them,
 * or grows; its reach dotted. Under it the bars, the wave's cycles (or, on the wander alone, the phrases) taller. The
 * span each side: 4 bars for a 1- or 2-bar wave, 8 for 4, else 16 (two cycles where they fit). Its reach's ends in
 * its Target's units at the left edge, inside the reach on a dark patch (outside it while it's small): the chord's
 * cutoff in Hz around its knobs' own (before each stab's envelope), Reso's and Colour's and the noise's Tone and Air
 * as their knobs show them, the noise's Filter in Hz */
static void lfo_hz(float f, char *b)             /* (570 Hz, 2.3 kHz, 20 kHz) */
{
    const int hz = (int)(f + 0.5f);
    char t[12];
    int j = 0, k;
    if (hz >= 10000) {
        itoa_u((uint32_t)((hz + 500) / 1000), t);
    } else if (hz >= 1000) {
        const int h = (hz + 50) / 100;
        itoa_u((uint32_t)(h / 10), t);
        for (k = 0; t[k]; k++)
            ;
        t[k++] = '.', t[k++] = (char)('0' + h % 10), t[k] = 0;
    } else {
        itoa_u((uint32_t)(hz >= 100 ? (hz + 5) / 10 * 10 : hz), t);
    }
    for (k = 0; t[k]; k++)
        b[j++] = t[k];
    b[j++] = ' ';
    if (hz >= 1000)
        b[j++] = 'k';
    b[j++] = 'H', b[j++] = 'z', b[j] = 0;
}
static void lfo_units(int k, float re, char *hi, char *lo)   /* (its reach's ends in its Target's units) */
{
    const int dst = proj.par[k ? P_NLDEST : P_CLDEST];
    if (!k && dst == EN_CLD_CUTOFF) {
        const float b = en_chord_cut(), e = fm_exp2f(re);
        lfo_hz(fm_clampf(b * e, 90.0f, 12000.0f), hi);
        lfo_hz(fm_clampf(b / e, 90.0f, 12000.0f), lo);
    } else if (k && dst == EN_NLD_FILTER) {
        lfo_hz(20000.0f, hi);
        lfo_hz(20000.0f * fm_exp2f(-1.9f * fm_minf(2.0f * re, 2.0f)), lo);
    } else if (k && dst == EN_NLD_PAN) {         /* (format 40: the noise's place, how far to each side, the sides
                                                  * 100: amb.c's NL_PAN) */
        const int pc = (int)(fm_minf(1.5f * re, 1.0f) * 100.0f + 0.5f);
        hi[0] = 'R', lo[0] = 'L';
        itoa_u((uint32_t)pc, hi + 1);
        itoa_u((uint32_t)pc, lo + 1);
    } else {                                     /* (a knob's: as far along it, within its ends) */
        const int p = k ? (dst == EN_NLD_TONE ? P_NCOL : P_NROOM) : dst == EN_CLD_RESO ? P_CRES : P_CCOL,
                  lo0 = p == P_NROOM ? 0 : -50, hi0 = p == P_NROOM ? 100 : 50,
                  dl = (int)((k ? 25.0f * re : 50.0f * (2.0f / 5.5f) * re) + 0.5f), v = proj.par[p];
        en_param_text(p, v + dl > hi0 ? hi0 : v + dl, hi);
        en_param_text(p, v - dl < lo0 ? lo0 : v - dl, lo);
    }
}
/* (format 36, the user's) the Chord filter page's picture: the stab's filter envelope as it plays, its cutoff over
 * time (octaves over the Cutoff's, up the screen: 4 the height, Saws' own 2.5; past it, along the top), on a time line
 * in decades (1 ms .. 4 s: Env decay
 * moves the fall left and right, Env how high it starts); the stab's level faint behind it (Attack, Decay: the
 * filter closes within the ring); at the left, the cutoff at the strike and at rest, in Hz; at the right, how far it
 * opens and its half-time (a dot on the curve). The engine's own numbers (en_chord_env): the fall exp(-6.9 t / ft),
 * as the stab's filter closes it */
static void cf_ms(float s, char *b)              /* (a time: 4.6 ms, 23 ms, 1.2 s) */
{
    char t[12];
    int j = 0, k;
    const int ms10 = (int)(s * 10000.0f + 0.5f);  /* (tenths of a ms) */
    if (ms10 < 100)                               /* (under 10 ms: a tenth) */
        itoa_u((uint32_t)(ms10 / 10), t);
    else if (ms10 < 10000)
        itoa_u((uint32_t)((ms10 + 5) / 10), t);
    else
        itoa_u((uint32_t)((ms10 + 500) / 10000), t);
    for (k = 0; t[k]; k++)
        b[j++] = t[k];
    if (ms10 < 100)
        b[j++] = '.', b[j++] = (char)('0' + ms10 % 10);
    else if (ms10 >= 10000)
        b[j++] = '.', b[j++] = (char)('0' + (ms10 + 500) / 1000 % 10);
    b[j++] = ' ';
    if (ms10 < 10000)
        b[j++] = 'm';
    b[j++] = 's', b[j] = 0;
}
static void cf_cat(char *b, const char *s)       /* (a string's end, another after it) */
{
    while (*b)
        b++;
    while (*s)
        *b++ = *s++;
    *b = 0;
}
#define CF_X0 8
#define CF_X1 232
#define CF_YT 8                                  /* (4 octaves over the Cutoff) */
#define CF_YB 74                                 /* (the Cutoff, at rest) */
#define CF_OCT 11.966f                           /* (log2(4 s / 1 ms): the time line's octaves) */
static int32_t cf_x(float t)                     /* a time (s) on the line */
{
    return CF_X0 + (int32_t)(fm_log2f(fm_maxf(t, 0.001f) * 1000.0f) * (float)(CF_X1 - CF_X0) / CF_OCT + 0.5f);
}
static int32_t cf_y(float oct)                   /* octaves over the Cutoff, up the picture */
{
    return CF_YB - (int32_t)(fm_clampf(oct * 0.25f, 0.0f, 1.0f) * (float)(CF_YB - CF_YT) + 0.5f);
}
static void draw_cfilt(void)
{
    static const float TICK[3] = {0.01f, 0.1f, 1.0f};
    static const char *const TICK_S[3] = {"10 ms", "100 ms", "1 s"};
    float oct, ft, ta, t60;
    int32_t x, yp = CF_YB, k;
    char a[20], b[20];
    en_chord_env(&oct, &ft, &ta, &t60);
    for (k = 0; k < 3; k++) {                    /* (the decades: a dotted line up, the time under it) */
        int32_t y;
        x = cf_x(TICK[k]);
        for (y = CF_YT; y < CF_YB; y += 3)
            cv_rect(x, y, 1, 1, mix(K_BG, K_LINE, 10));
        text_c(x, CF_YB + 2, &FONT_XS, TICK_S[k], K_DIM);
    }
    for (x = CF_X0; x <= CF_X1; x++) {           /* (the stab's level, faint, under it: 0.6 the height) */
        const float t = 0.001f * fm_exp2f((float)(x - CF_X0) * CF_OCT / (float)(CF_X1 - CF_X0)),
                    l = (1.0f - fm_expf(-t / ta)) * fm_expf(-6.9f * t / t60);
        const int32_t h = (int32_t)(fm_clampf(l, 0.0f, 1.0f) * (float)(CF_YB - CF_YT) * 0.6f + 0.5f);
        if (h > 0)
            cv_rect(x, CF_YB - h, 1, h, mix(K_BG, K_PAD, 3));
    }
    cv_rect(CF_X0, CF_YB, CF_X1 - CF_X0 + 1, 1, K_LINE);
    for (x = CF_X0; x <= CF_X1; x++) {           /* (the cutoff: bold, the chord's colour) */
        const float t = 0.001f * fm_exp2f((float)(x - CF_X0) * CF_OCT / (float)(CF_X1 - CF_X0));
        const int32_t y = cf_y(oct * fm_expf(-6.9f * t / ft)), y0 = x == CF_X0 ? y : yp, a0 = y0 < y ? y0 : y,
                      a1 = y0 > y ? y0 : y;
        cv_rect(x, a0 - 1, 1, a1 - a0 + 2, K_PAD);
        yp = y;
    }
    {   /* (its ends in Hz at the left: the strike's over the curve's start, the rest's over the line) */
        const float cb = en_chord_cut();
        lfo_hz(fm_clampf(cb * fm_exp2f(oct), 20.0f, 20000.0f), a);
        lfo_hz(cb, b);
        if (oct >= 0.4f) {
            const int32_t y = cf_y(oct) - 15 < 0 ? 0 : cf_y(oct) - 15;
            cv_shade(CF_X0 - 2, y + 1, text_w(&FONT_XS, a) + 4, 12, 2, 12u, K_BG);
            cv_text(CF_X0, y, &FONT_XS, a, K_DIM);
        }
        cv_shade(CF_X0 - 2, CF_YB - 14, text_w(&FONT_XS, b) + 4, 12, 2, 12u, K_BG);
        cv_text(CF_X0, CF_YB - 15, &FONT_XS, b, K_DIM);
    }
    if (oct < 0.01f) {                           /* (Env at its left: no sweep) */
        text_c((CF_X0 + CF_X1) / 2, 8, &FONT_XS, "NO SWEEP", K_DIM);
        return;
    }
    {   /* (how far it opens, and its half-time, at the right; the half a dot on the curve) */
        const float half = ft * (0.6931472f / 6.9f);
        const int32_t xh = cf_x(half);
        const int o10 = (int)(oct * 10.0f + 0.5f);
        char d[2] = {0, 0};
        if (xh > CF_X0 && xh <= CF_X1)
            cv_disc(xh, cf_y(0.5f * oct), 2, K_TEXT);
        itoa_u((uint32_t)(o10 / 10), a);
        d[0] = (char)('0' + o10 % 10);
        cf_cat(a, ".");
        cf_cat(a, d);
        cf_cat(a, " oct");
        b[0] = 0;
        cf_cat(b, "half ");
        cf_ms(half, b + 5);
        cv_shade(CF_X1 - text_w(&FONT_XS, b) - 2, 3, text_w(&FONT_XS, b) + 4, 26, 2, 12u, K_BG);
        cv_text(CF_X1 - text_w(&FONT_XS, a), 2, &FONT_XS, a, K_DIM);
        cv_text(CF_X1 - text_w(&FONT_XS, b), 15, &FONT_XS, b, K_DIM);
    }
}

static void draw_lfo(int k)
{
    const int32_t xl = 4, xn = 120, xr = 236, half = xn - xl, yc = 44, rr = 36;   /* (the picture's rows, 8..80, the
                                                  * ticks under them: the lanes below kept clear; 127: rr pixels) */
    const uint16_t col = k ? K_NOISE : K_PAD, cw = mix(K_BG, K_TEXT, 14), cf = mix(K_BG, K_TEXT, 6),
                   cd = mix(K_BG, K_RIM, 14);   /* (what's heard the layer's colour; the wave white, the wander pink) */
    const uint32_t wn = en_lfo_w, n = wn < EN_LFO_N ? wn : EN_LFO_N, cur = en_bars ? en_bars - 1u : 0u;
    const float mx = k ? 2.0f : 2.2f, re = en_lfo_reach_of(k);   /* (the scale: the most either reaches, LFO_CR_MAX,
                                                  * LFO_NR_MAX; its reach now) */
    const int rate = proj.par[k ? P_NLRATE : P_CLRATE], bars = rate < 0 ? 1 : en_lfo_bars(rate),   /* (format 40: the
                                                  * noise's fast rates, a bar's ticks) */
              dw = re > 0.0f, d = dw && proj.par[k ? P_NLWAVE : P_CLWAVE] > 0, wd = dw && proj.par[k ? P_NLWAVE : P_CLWAVE] < 100,
              reach = (int)(re / mx * (float)rr + 0.5f),
              hb = !d || !bars ? 16 : bars <= 2 ? 4 : bars == 4 ? 8 : 16;
    const uint32_t span = (uint32_t)hb * 16u;   /* (sixteenths each side) */
    int32_t x, y0 = yc, yy;
    cv_rect(xl, yc, xr - xl, 1, mix(K_BG, K_LINE, 10));
    for (x = xl; x < xr; x += 4)                 /* (its reach) */
        if (reach > 0) {
            cv_rect(x, yc - reach, 1, 1, K_LINE);
            cv_rect(x, yc + reach, 1, 1, K_LINE);
        }
    for (yy = yc - rr; yy <= yc + rr; yy += 3)   /* (now) */
        cv_rect(xn, yy, 1, 1, K_LINE);
    {   /* (the bars under it: each a tick, the wave's cycles taller, or the phrases on the wander alone) */
        const int32_t yt = yc + rr + 4;
        const uint32_t cb = cur >> 4;
        int64_t sp = -1;
        for (x = xl; x < xr; x++) {
            const int64_t s = x <= xn ? (int64_t)cur - (int64_t)((uint32_t)(xn - x) * span / (uint32_t)half)
                                      : (int64_t)cur + (int64_t)((uint32_t)(x - xn) * span / (uint32_t)half);
            if (x > xl && s >= 0 && (s >> 4) != (sp >> 4)) {
                const uint32_t b = (uint32_t)(s >> 4);
                const int tall = d && bars ? b % (uint32_t)bars == 0u
                                           : ((b + 8u - cb % 8u + en_phrase_bar) & 7u) == 0u;
                cv_rect(x, tall ? yt - 1 : yt + 1, 1, tall ? 5 : 2, tall ? K_DIM : K_LINE);
            }
            sp = s;
        }
    }
    if (d)                                       /* (the wave ahead, dim, as it will go) */
        for (x = xn + 1; x < xr; x++) {
            const uint32_t s = cur + (uint32_t)(x - xn) * span / (uint32_t)half;
            const float wp = en_lfo_wave_part(k, s) / mx * (float)rr;
            int32_t a0, a1;
            yy = yc - (int32_t)(wp + (wp < 0.0f ? -0.5f : 0.5f));
            if (x == xn + 1) {
                const float w0 = en_lfo_wave_part(k, cur) / mx * (float)rr;
                y0 = yc - (int32_t)(w0 + (w0 < 0.0f ? -0.5f : 0.5f));
            }
            a0 = y0 < yy ? y0 : yy, a1 = y0 > yy ? y0 : yy;
            cv_rect(x, a0, 1, a1 - a0 + 1, cf);
            y0 = yy;
        }
    for (x = xl; x <= xn; x++) {                 /* (what was heard, bold, the oldest at the left, fainter) */
        const uint32_t age = (uint32_t)(xn - x) * span / (uint32_t)half;
        int32_t a0, a1;
        if (age >= n)                            /* (not played yet so far back) */
            continue;
        yy = yc - (int32_t)en_lfo_tr[k][(wn - 1u - age) % EN_LFO_N] * rr / 127;
        if (x == xl || age + 1u >= n)
            y0 = yy;
        a0 = y0 < yy ? y0 : yy, a1 = y0 > yy ? y0 : yy;
        cv_rect(x, a0 - 1, 1, a1 - a0 + 3, mix(K_BG, col, 6 + (int)(10u - age * 10u / span)));
        y0 = yy;
    }
    if (wd)                                      /* (the wander's part, a thin pink line over it) */
        for (x = xl; x <= xn; x++) {
            const uint32_t age = (uint32_t)(xn - x) * span / (uint32_t)half;
            int32_t a0, a1;
            if (age >= n)
                continue;
            yy = yc - (int32_t)en_lfo_wd[k][(wn - 1u - age) % EN_LFO_N] * rr / 127;
            if (x == xl || age + 1u >= n)
                y0 = yy;
            a0 = y0 < yy ? y0 : yy, a1 = y0 > yy ? y0 : yy;
            cv_rect(x, a0, 1, a1 - a0 + 1, cd);
            y0 = yy;
        }
    if (d)                                       /* (the wave's part, a thin white line over them) */
        for (x = xl; x <= xn; x++) {
            const uint32_t age = (uint32_t)(xn - x) * span / (uint32_t)half;
            int32_t a0, a1;
            if (age >= n)
                continue;
            yy = yc - (int32_t)en_lfo_wv[k][(wn - 1u - age) % EN_LFO_N] * rr / 127;
            if (x == xl || age + 1u >= n)
                y0 = yy;
            a0 = y0 < yy ? y0 : yy, a1 = y0 > yy ? y0 : yy;
            cv_rect(x, a0, 1, a1 - a0 + 1, cw);
            y0 = yy;
        }
    if (n)                                       /* (now: a dot on what's heard, in the middle) */
        cv_disc(xn, yc - (int32_t)en_lfo_tr[k][(wn - 1u) % EN_LFO_N] * rr / 127, 4, en_playing ? K_TEXT : col);
    if (dw) {                                    /* (its reach's ends, in its Target's units, at the left edge: inside
                                                  * the reach on a dark patch, over the oldest past; outside it while the
                                                  * reach is too small for two; FONT_XS's glyphs its cell's rows 1..12) */
        char hi[12], lo[12];
        const int in = reach >= 16;
        const int32_t yh = in ? yc - reach + 1 : yc - reach - 13, yl = in ? yc + reach - 13 : yc + reach + 1;
        lfo_units(k, re, hi, lo);
        cv_shade(xl - 2, yh + 1, text_w(&FONT_XS, hi) + 4, 12, 2, 12u, K_BG);
        cv_shade(xl - 2, yl + 1, text_w(&FONT_XS, lo) + 4, 12, 2, 12u, K_BG);
        cv_text(xl, yh, &FONT_XS, hi, K_DIM);
        cv_text(xl, yl, &FONT_XS, lo, K_DIM);
    }
}

/* (1.6.0, format 41, the user's) a glide page's picture, as the LFO page's in its rows: the song across (the intro and
 * the outro a band in the accent over it, the main in grey, as the Song page draws them), its target's knob up the
 * picture (its range, the piece's own a dotted line), the glide's path on it (the piece's own till its Span starts, a
 * straight line to the end value, held after: the way played bright, the rest dim), where the song is (a line down)
 * with a dot on what's heard now; the start and end values at the ends of its span, the knob now at the top right. In
 * Endless the same dimmed (the song it would be), "ONLY IN SONG AND SET" over it */
static struct { float lo, hi, kx; } gp;          /* (the picture's scales: the knob's range, pixels a bar) */
__attribute__((noinline)) static int32_t gp_x(float t) { return 4 + (int32_t)(t * gp.kx + 0.5f); }
__attribute__((noinline)) static int32_t gp_y(float v) { return 70 - (int32_t)((fm_clampf(v, gp.lo, gp.hi) - gp.lo) / (gp.hi - gp.lo) * 52.0f + 0.5f); }
static void gp_text(int32_t x, int32_t y, const char *t)   /* (a value, on a dark patch) */
{
    cv_shade(x - 2, y + 1, text_w(&FONT_XS, t) + 4, 12, 2, 12u, K_BG);
    cv_text(x, y, &FONT_XS, t, K_DIM);
}
/* (the user's, 2026-11-25) a Wander's picture: three Periods across (the two before and the one it's in: the places it
 * went through, the one it's going to), the knob up as the glide's; the piece's own dotted, the band it wanders in
 * (Amount either way, no further than the knob's nearer end) two dim lines; its way an S from place to place: played
 * bright, ahead dim; where it is now a line down, a dot on what's heard, NOW at the top right; the band's ends written,
 * "WANDER 16 BARS" under it. Endless too. Stopped, the way from the piece's own to its first place */
static void draw_wander(int k)
{
    const int p = en_glide_par(k, proj.par[k ? P_NGTGT : P_CGTGT]), amt = proj.par[k ? P_NGAMT : P_CGAMT],
              sp = proj.par[k ? P_NGSPAN : P_CGSPAN];
    const uint16_t col = k ? K_NOISE : K_PAD;
    const float v0 = (float)proj.par[p];
    float w[4], ph, a, at;
    int32_t x, yp = 0;
    char t[24];
    en_glide_walk(k, w, &ph);
    gp.lo = (float)en_param_info(p)->lo, gp.hi = (float)en_param_info(p)->hi, gp.kx = 232.0f / 3.0f;
    a = fm_maxf(fm_minf((float)amt, fm_minf(v0 - gp.lo, gp.hi - v0)), 0.0f);
    at = 2.0f + (en_playing ? ph : 0.0f);
    cv_rect(4, 72, 232, 1, mix(K_BG, K_LINE, 10));
    for (x = 4; x < 236; x++) {
        const float u = (float)(x - 4) / gp.kx;
        const int s = u < 1.0f ? 0 : u < 2.0f ? 1 : 2;
        const float f = u - (float)s, sm = f * f * (3.0f - 2.0f * f);
        const int32_t y = gp_y(v0 + a * (w[s] + (w[s + 1] - w[s]) * sm)), y0 = x == 4 ? y : yp;
        if (x % 3 == 1) {
            cv_rect(x, gp_y(v0), 1, 1, K_LINE);
            if (a > 0.0f)
                cv_rect(x, gp_y(v0 + a), 1, 1, mix(K_BG, K_LINE, 8)), cv_rect(x, gp_y(v0 - a), 1, 1, mix(K_BG, K_LINE, 8));
        }
        cv_rect(x, (y0 < y ? y0 : y) - 1, 1, (y0 > y ? y0 - y : y - y0) + 2, u <= at ? col : mix(K_BG, col, 8));
        yp = y;
    }
    if (a > 0.0f) {                              /* (the band's ends) */
        en_param_text(p, (int)(v0 + a), t);
        gp_text(6, gp_y(v0 + a) < 27 ? gp_y(v0 + a) + 3 : gp_y(v0 + a) - 15, t);
        en_param_text(p, (int)(v0 - a), t);
        gp_text(6, gp_y(v0 - a) + 3 > 58 ? gp_y(v0 - a) - 15 : gp_y(v0 - a) + 3, t);
    }
    knob_text(k ? P_NGSPAN : P_CGSPAN, t + 7);
    t[0] = 'W', t[1] = 'A', t[2] = 'N', t[3] = 'D', t[4] = 'E', t[5] = 'R', t[6] = ' ';
    caps(t, t, sizeof t);
    text_c(120, 73, &FONT_XS, t, K_DIM);
    (void)sp;
    if (!amt)
        text_c(120, 36, &FONT_XS, "AMOUNT 0: NO GLIDE", K_DIM);
    if (en_playing) {                            /* (where it is, and what's heard on the knob now) */
        const float vn = fm_clampf(v0 + en_glide_o[k], gp.lo, gp.hi);
        cv_rect(gp_x(at), 6, 1, 66, mix(K_BG, K_TEXT, 10));
        cv_disc(gp_x(at), gp_y(vn), 3, K_TEXT);
        t[0] = 'N', t[1] = 'O', t[2] = 'W', t[3] = ' ';
        en_param_text(p, (int)(vn + (vn < 0.0f ? -0.5f : 0.5f)), t + 4);
        gp_text(236 - text_w(&FONT_XS, t), 12, t);
    }
}
static void draw_glide(int k)
{
    if (glide_wander(k ? V_NGLIDE : V_CGLIDE)) {
        draw_wander(k);
        return;
    }
    const int on = proj.par[P_SMODE] != 0, live = on && en_song_ph != EN_SG_OFF && en_song_be > 0u,
              p = en_glide_par(k, proj.par[k ? P_NGTGT : P_CGTGT]), amt = proj.par[k ? P_NGAMT : P_CGAMT],
              sp = proj.par[k ? P_NGSPAN : P_CGSPAN];
    const uint16_t col = k ? K_NOISE : K_PAD;
    const float b0 = live ? (float)en_song_b0 : 8.0f * (float)proj.par[P_SINTRO],
                bo = live ? (float)en_song_bo : b0 + 8.0f * (float)proj.par[P_SMAIN],
                be = fm_maxf(live ? (float)en_song_be : bo + 8.0f * (float)proj.par[P_SOUTRO], bo + 1.0f),
                mid = 0.5f * (b0 + bo), ws = sp == EN_GS_SECOND ? mid : b0,
                we = sp == EN_GS_END ? be : sp == EN_GS_FIRST ? mid : bo,
                v0 = (float)proj.par[p], d = proj.par[k ? P_NGDIR : P_CGDIR] ? 0.01f * (float)amt * ((float)en_param_info(p)->hi - v0)
                                                                            : -0.01f * (float)amt * (v0 - (float)en_param_info(p)->lo),
                at = live ? fm_minf((float)en_bars * (1.0f / 16.0f), be) : -1.0f;
    int32_t x, yp = 0;
    char a[16];
    gp.lo = (float)en_param_info(p)->lo, gp.hi = (float)en_param_info(p)->hi, gp.kx = 232.0f / be;
    cv_rect(4, 8, gp_x(b0) - 4, 3, mix(K_BG, K_ACC, on ? 10 : 5));   /* (the song: intro, main, outro) */
    cv_rect(gp_x(b0), 8, gp_x(bo) - gp_x(b0), 3, mix(K_BG, K_LINE, on ? 14 : 8));
    cv_rect(gp_x(bo), 8, 236 - gp_x(bo), 3, mix(K_BG, K_ACC, on ? 10 : 5));
    cv_rect(4, 72, 232, 1, mix(K_BG, K_LINE, 10));
    for (x = 4; x < 236; x++) {                  /* (the piece's own, dotted; the path: played bright, ahead dim) */
        const float t = (float)(x - 4) / gp.kx, u = t <= ws ? 0.0f : t >= we ? 1.0f : (t - ws) / (we - ws);
        const int32_t y = gp_y(v0 + d * u), y0 = x == 4 ? y : yp;
        if (x % 3 == 1)
            cv_rect(x, gp_y(v0), 1, 1, K_LINE);
        cv_rect(x, (y0 < y ? y0 : y) - 1, 1, (y0 > y ? y0 - y : y - y0) + 2,
                !on ? mix(K_BG, col, 5) : t <= at ? col : mix(K_BG, col, 8));
        yp = y;
    }
    en_param_text(p, (int)v0, a);                /* (the piece's own where the glide starts, the end where it ends) */
    gp_text(gp_x(ws), gp_y(v0) < 27 ? gp_y(v0) + 3 : gp_y(v0) - 15, a);
    if (amt) {
        en_param_text(p, (int)fm_clampf(v0 + d + (d < 0.0f ? -0.5f : 0.5f), gp.lo, gp.hi), a);   /* (the end value as
                                                  * reached, rounded: Decay 25, Fall 50, 12) */
        gp_text(gp_x(we) - text_w(&FONT_XS, a), gp_y(v0 + d) + (d < 0.0f ? 3 : -15), a);
    }
    text_c(gp_x(mid), 73, &FONT_XS, "MAIN", on ? K_DIM : K_LINE);
    if (!on || !amt)
        text_c(120, 36, &FONT_XS, on ? "AMOUNT 0: NO GLIDE" : "ONLY IN SONG AND SET", K_DIM);
    if (live) {                                  /* (where the song is, and what's heard on the knob now) */
        const float vn = fm_clampf(v0 + en_glide_o[k], gp.lo, gp.hi);
        cv_rect(gp_x(at), 6, 1, 66, en_song_ph == EN_SG_END ? K_DIM : mix(K_BG, K_TEXT, 10));
        cv_disc(gp_x(at), gp_y(vn), 3, K_TEXT);
        a[0] = 'N', a[1] = 'O', a[2] = 'W', a[3] = ' ';
        en_param_text(p, (int)(vn + (vn < 0.0f ? -0.5f : 0.5f)), a + 4);
        gp_text(236 - text_w(&FONT_XS, a), 12, a);
    }
}

/* (1.4.0, the user's: song structure) the Song pages' picture, in the lanes' place: the song as set, its intro,
 * main and outro in proportion (a band over the rows, the intro and the outro in the accent), each part's row from
 * where it comes in to where it leaves, in its colour (the Kind's order; brighter once in, fading out), and while a
 * song plays, where it is; in Endless the same, dimmed (the song it would be) */
static void draw_song_lane(void)
{
    static const int8_t PART[LN_ROWS] = {0, 1, 2, 3, 4, 4, 5};   /* (R/C: the hats' part) */
    const int kind = proj.par[P_SKIND] != 0, on = proj.par[P_SMODE] != 0,
              live = en_song_ph != EN_SG_OFF && en_song_be > 0u;
    const float b0 = live ? (float)en_song_b0 : 8.0f * (float)proj.par[P_SINTRO],
                bo = live ? (float)en_song_bo : b0 + 8.0f * (float)proj.par[P_SMAIN],
                be = live ? (float)en_song_be : bo + 8.0f * (float)proj.par[P_SOUTRO], w = (float)(232 - LN_X0),
                k = w / fm_maxf(be, 1.0f);
    int r;
#define SGX(b) (LN_X0 + (int32_t)((b) * k + 0.5f))
    cv_rect(SGX(0.0f), LN_Y0 - 7, SGX(b0) - SGX(0.0f), 3, mix(K_BG, K_ACC, on ? 10 : 5));
    cv_rect(SGX(b0), LN_Y0 - 7, SGX(bo) - SGX(b0), 3, mix(K_BG, K_LINE, on ? 14 : 8));
    cv_rect(SGX(bo), LN_Y0 - 7, SGX(be) - SGX(bo), 3, mix(K_BG, K_ACC, on ? 10 : 5));
    for (r = 0; r < LN_ROWS; r++) {
        const int pt = PART[r];
        const int32_t y = LN_Y0 + r * LN_ROW;
        const float in = en_song_in(kind, pt) * b0, out = bo + en_song_out(pt) * (be - bo);
        const uint16_t c = ln_col(r);
        const int32_t x1 = SGX(in), x2 = SGX(fm_minf(in + 3.0f, bo)), x3 = SGX(out), x4 = SGX(fm_minf(out + 0.2f * (be - bo), be));
        cv_rect(x1, y + 1, x2 - x1, LN_H - 2, mix(K_BG, c, on ? 7 : 4));   /* (fading in) */
        cv_rect(x2, y, x3 - x2, LN_H, mix(K_BG, c, on ? 13 : 6));
        cv_rect(x3, y + 1, x4 - x3, LN_H - 2, mix(K_BG, c, on ? 7 : 4));   /* (leaving) */
    }
    if (live) {                                  /* (where the song is: a white line down through it, on top; the user's,
                                                  * over a grey column: easier to see) */
        const float at = fm_minf((float)en_bars * (1.0f / 16.0f), be);
        cv_rect(SGX(at), LN_Y0 - 9, 1, LN_ROWS * LN_ROW + 9, en_song_ph == EN_SG_END ? K_DIM : K_TEXT);
    }
#undef SGX
}
static void draw_lanes(void)
{
    draw_lmeters();                              /* (1.4.0, the user's: the meters at the left, on every page with lanes) */
    if (ui.view == V_SONG) {                     /* (1.4.0) the Song page: the song's shape (1.5.0: the Set page its
                                                  * own screen, the pieces) */
        draw_song_lane();
        return;
    }
    if (noise_page(ui.view)) {   /* (1.4.0) the Noise pages: its groove alone */
        draw_noise_lane();
        return;
    }
    if (oct_layer(ui.view) == 3 && ui.view != V_PAT) {   /* (1.4.0) the drums' pages: their lanes alone */
        draw_drums_lane();
        return;
    }
    if (oct_layer(ui.view) == 1) {               /* (1.4.0) the pings' pages: its lane alone */
        draw_pings_lane();
        return;
    }
    if (oct_layer(ui.view) == 0) {               /* (1.4.0) the chord's pages: its lane alone */
        draw_chord_lane();
        return;
    }
    if (oct_layer(ui.view) == 2) {               /* (1.4.0) the bass's pages: its lane alone */
        draw_bass_lane();
        return;
    }
    {
        static const uint16_t C[8] = {K_PAD, K_BELL, K_BASS, K_PULSE, K_TEXT, K_RIM, K_NOISE, K_CLAP},
                              T[8] = {K_PAD_T, K_BELL_T, K_BASS_T, K_PULSE_T, K_LINE, K_RIM_T, RGB(86, 82, 76), K_CLAP_T};
        static const int8_t DR[8] = {-1, -1, -1, 0, 1, 3, -1, 4};   /* each row's drum (its chance); the clap the 8th */
        const int pos = en_drum_pos[0], nz2 = en_nz_step >= 16;
        const uint32_t nz = (ui.mutes & EN_M_NOISE) || !proj.par[P_CRACKLE] ? 0u : (en_nz_pat >> (nz2 ? 16 : 0)) & 0xFFFFu;
        float ghost[16];
        int l, i, k;
        if (en_playing)                          /* the step playing: a column */
            cv_round(LN_XI(pos) - 2, LN_Y0 - 2, 10, LN_ROWS * LN_ROW + 2, 2, K_PANEL);
        for (i = 0; i < 16; i++)
            ghost[i] = 0.0f;
        if (!en_ext && proj.par[P_TEMPO] > 0) {  /* the stabs' echoes: where each repeat lands, as faint as it is */
            float e = en_echo_ms * (float)proj.par[P_TEMPO] * (1.0f / 15000.0f), g = en_echo_in;   /* (in sixteenths) */
            for (i = 0; i < 16; i++)
                if (en_lane[0] >> i & 1u) {
                    float a = g;
                    for (k = 1; k <= 6; k++) {
                        int q = (int)((float)i + (float)k * e + 0.5f) % 16;
                        a *= en_echo_g;
                        if (a < 0.06f)
                            break;
                        if (a > ghost[q])
                            ghost[q] = a;
                    }
                }
        }
        for (l = 0; l < LN_ROWS; l++) {
            const int32_t y = LN_Y0 + l * LN_ROW;
            const uint32_t p = l == 0 ? en_lane[0] : l == 1 ? en_lane_png : l == 2 ? en_lane[5] : l == 3 ? en_lane[1]
                             : l == 4 ? en_lane[2] : l == 5 ? en_lane[3] : nz, p2 = l == 5 ? en_lane[4] : 0u;
            for (i = 0; i < 16; i++) {
                const int32_t x = LN_XI(i);
                const int now = en_playing && i == pos, two = (p >> i & 1u) && (p2 >> i & 1u);
                int h;
                if (!((p | p2) >> i & 1u)) {
                    if (l == 0 && ghost[i] > 0.0f) {   /* an echo's repeat: a ring; as the playhead hits it, a flash */
                        if (now) {
                            cv_round(x - 1, y - 1, 8, LN_H + 2, 2, K_TEXT);
                        } else {
                            const uint16_t c = mix(K_BG, K_PAD, 9 + q16(ghost[i]) * 7 / 16);
                            cv_rect(x + 1, y, 4, 1, c), cv_rect(x + 1, y + LN_H - 1, 4, 1, c);
                            cv_rect(x, y + 1, 1, LN_H - 2, c), cv_rect(x + 5, y + 1, 1, LN_H - 2, c);
                        }
                    } else {
                        cv_rect(x + 2, y + 2, 2, 1, (i & 3) ? mix(K_BG, K_LINE, 12) : K_DIM);
                    }
                    continue;
                }
                for (h = 0; h < 2; h++) {        /* (the R/C row: the rim, then the clap; both on a step, side by side) */
                    const int c8 = h ? 7 : l, d = DR[c8];
                    const int32_t xx = two && h ? x + 3 : x, w = two ? 3 : 6;
                    const int maybe = d >= 0 && (proj.par[P_DMODE] ? proj.par[P_DCH0 + d] < 50 : d == 4);
                    if (!((h ? p2 : p) >> i & 1u))
                        continue;
                    if (maybe && !(now && en_drum_glow[d] > 0.5f)) {   /* a hit that only sometimes comes: a ring;
                                                  * filled when it does */
                        const uint16_t c = mix(T[c8], C[c8], 11);
                        cv_rect(xx + 1, y, w - 2, 1, c), cv_rect(xx + 1, y + LN_H - 1, w - 2, 1, c);
                        cv_rect(xx, y + 1, 1, LN_H - 2, c), cv_rect(xx + w - 1, y + 1, 1, LN_H - 2, c);
                    } else if (maybe) {
                        cv_round(xx - (two ? 0 : 1), y - 1, w + (two ? 0 : 2), LN_H + 2, 2, K_TEXT);
                    } else {
                        const uint16_t c = now ? (l == 4 ? K_TEXT : mix(C[c8], K_TEXT, 6))
                                         : l == 6 && en_nz_vel[(nz2 ? 16 : 0) + i] < 100 ? mix(T[c8], C[c8], 6)
                                         : mix(T[c8], C[c8], 11);
                        cv_round(xx, y, w, LN_H, two ? 1 : 2, c);
                    }
                }
            }
        }
    }
}


/* (1.5.0, step 4) the set protocol's question (setwire.c), the whole screen till it's answered: STORE SET n? (one sent
 * from the computer, to keep), LOAD SET n? (into the slots) or DELETE SET n?, the set's name, GLO yes, anything else
 * no, and the time left (30 s, then no) */
#define ASK_SIG 0x41534B21u                      /* ("ASK!") */
static void ask_cat(char *t, uint32_t *k, const char *s, uint32_t max)   /* s after t's *k characters (max at most) */
{
    while (s && *s && *k < max)
        t[(*k)++] = *s++;
    t[*k] = 0;
}
static void ask_title(char *t, int op, int q)    /* "LOAD SET 3" (q: and "?") */
{
    uint32_t k = 0;
    const char n[2] = {(char)('1' + sxw.index), 0};
    if (op == SXW_RESTORE) {                     /* (Decisions 4: a whole backup, one question) */
        ask_cat(t, &k, "RESTORE BACKUP", 30);
    } else {
        if (op == SXW_APPLY && sxw_again && q) { /* (beta2: the set just stored into the set loaded) */
            ask_cat(t, &k, "LOAD IT NOW", 30);
        } else {
            ask_cat(t, &k, op == SXW_COMMIT ? "STORE SET " : op == SXW_APPLY ? "LOAD SET " : "DELETE SET ", 30);
            ask_cat(t, &k, n, 30);
        }
    }
    ask_cat(t, &k, q ? "?" : 0, 30);
}
/* (Decisions 4) RESTORE's what: "3 sets + the pieces" (w 0), "into sets 1 3 5, the pieces replaced" (w 1) */
static void ask_restore(char *t, int w, uint32_t max)
{
    uint32_t k = 0, i;
    const char n[2] = {(char)('0' + sxw.npieces), 0};
    t[0] = 0;
    if (!w) {
        if (sxw.npieces) {
            ask_cat(t, &k, n, max);
            ask_cat(t, &k, sxw.npieces == 1 ? " set" : " sets", max);
        }
        if (sxw.kind == FS_WORK)
            ask_cat(t, &k, sxw.npieces ? " + the pieces" : "the pieces", max);
        return;
    }
    if (sxw.npieces) {
        ask_cat(t, &k, sxw.npieces == 1 ? "into set" : "into sets", max);
        for (i = 0; i < SXW_NSETS; i++)
            if (sxw.index >> i & 1u) {
                const char d[3] = {' ', (char)('1' + i), 0};
                ask_cat(t, &k, d, max);
            }
    }
    if (sxw.kind == FS_WORK)
        ask_cat(t, &k, sxw.npieces ? ", the pieces replaced" : "the pieces now replaced", max);
}
/* (the user's, 1.5.0-beta1: bigger) the largest face s fits 228 px in: FONT_L, else f */
static const felucca_font_t *ask_face(const char *s, const felucca_font_t *f)
{
    return text_w(&FONT_L, s) <= 228 ? &FONT_L : f;
}
/* a time bar: 10 px, rounded, the accent on a visible track; frac of w lit */
static void ask_bar(int32_t x, int32_t y, int32_t w, uint32_t lit, uint32_t of, uint16_t c)
{
    const int32_t f = (int32_t)((uint32_t)w * lit / of);
    cv_round(x, y, w, 10, 5, K_LINE);
    if (f > 0)
        cv_round(x, y, f, 10, f / 2 < 5 ? f / 2 : 5, c);
}
/* the question, one 120-px band of it: the title (FONT_L, or FONT_M if wider: RESTORE BACKUP?), the set's name
 * (FONT_L: the widest name, 87 px in the header's face, is under 200 here), its pieces (FONT_C), GLO: YES on its
 * button (FONT_L), the rest's no (FONT_S), the time bar and its seconds */
static void ask_band(int32_t oy, uint32_t left)
{
    char t[48];
    const int op = sxw.op;
    uint32_t k = 0;
    char n[2] = {(char)('0' + sxw.npieces), 0};
    cv_begin(240, 120, K_BG);
    ask_title(t, op, 1);
    text_c(120, 8 - oy, text_w(&FONT_L, t) <= 228 ? &FONT_L : &FONT_M, t, op == SXW_DELETE ? K_FROST : K_ACC);
    if (op == SXW_RESTORE) {
        char *b = 0;
        uint32_t i;
        ask_restore(t, 0, 46);
        text_c(120, 46 - oy, ask_face(t, &FONT_C), t, K_TEXT);
        ask_restore(t, 1, 46);
        if (text_w(&FONT_C, t) > 228)            /* ("into sets 1 2 3 4 5 6 7 8" / "the pieces replaced") */
            for (i = 0; t[i] && !b; i++)
                if (t[i] == ',' && t[i + 1] == ' ')
                    t[i] = 0, b = t + i + 2;
        text_c(120, b ? 82 - oy : 86 - oy, &FONT_C, t, K_TEXT);
        if (b)
            text_c(120, 103 - oy, &FONT_C, b, K_TEXT);
    } else {
        if (sxw.name[0])
            text_c(120, 46 - oy, ask_face(sxw.name, &FONT_C), sxw.name, K_TEXT);
        else
            text_c(120, 52 - oy, &FONT_C, "no name", K_DIM);
        t[0] = 0;
        if (sxw.npieces) {                       /* "8 pieces, into slots 1 to 8" */
            ask_cat(t, &k, n, 38);
            ask_cat(t, &k, sxw.npieces == 1 ? " piece" : " pieces", 38);
            if (op == SXW_APPLY)
                ask_cat(t, &k, sxw.npieces == 1 ? ", into slot 1" : ", into slots 1 to ", 38);
            if (op == SXW_APPLY && sxw.npieces > 1)
                ask_cat(t, &k, n, 38);
        }
        if (op == SXW_COMMIT && sxw_local && sxw_repl) {   /* (2026-11-23, the Set page's Store, into a set used:
                                                  * "8 pieces, replaces Night Set"; smaller if it's wider) */
            ask_cat(t, &k, ", replaces ", 46);
            ask_cat(t, &k, sxw_rname[0] ? sxw_rname : "a set", 46);
        }
        text_c(120, 86 - oy, text_w(&FONT_C, t) <= 228 ? &FONT_C : &FONT_S, t, K_TEXT);
    }
    cv_round(55, 132 - oy, 130, 42, 6, K_ACC);
    text_c(120, 137 - oy, &FONT_L, "GLO: YES", K_BG);
    text_c(120, 184 - oy, &FONT_S, "any other button, key or knob: no", K_TEXT);
    ask_bar(20, 214 - oy, 168, left, SXW_ASK_MS, K_ACC);   /* (the time left, and its seconds) */
    itoa_u((left + 999u) / 1000u, t);
    for (k = 0; t[k]; k++)
        ;
    ask_cat(t, &k, " s", 8);
    cv_text(196, 211 - oy, &FONT_B, t, K_TEXT);
    cv_blit(0, (uint32_t)oy);
}
static void draw_ask(void)
{
    const uint32_t now = plat_ms(), gone = now - sxw.t, left = gone < SXW_ASK_MS ? SXW_ASK_MS - gone : 0u;
    const uint32_t h = hash(hash(ASK_SIG, (uint32_t)sxw.op | (uint32_t)sxw.index << 8), left / 500u);
    if (h == ui.sig[1] && ui.sig[0] == ASK_SIG)
        return;
    ui.sig[0] = ui.sig[2] = ASK_SIG;             /* (the header and the knobs drawn again after) */
    ui.sig[1] = h;
    ask_band(0, left);
    ask_band(120, left);
}

/* (the user's: the header's 1.3 s couldn't be read) the outcome, the whole screen for OUT_SHOW: what was asked (FONT_C),
 * the outcome big in its colour (FONT_L, or FONT_M if wider), a line under it (FONT_C: why not, or what more), the
 * set's name (FONT_L, or FONT_C if wider), and its time going (out_show; ask_input takes it away early) */
#define OUT_SIG 0x4F555421u                      /* ("OUT!") */
static void out_band(int32_t oy, uint32_t left)
{
    int32_t y = 112;
    cv_begin(240, 120, K_BG);
    text_c(120, 26 - oy, &FONT_C, ui.out_head, K_DIM);
    text_c(120, 64 - oy, text_w(&FONT_L, ui.out_word) <= 228 ? &FONT_L : &FONT_M, ui.out_word, ui.out_col);
    if (ui.out_sub[0]) {
        text_c(120, y - oy, &FONT_C, ui.out_sub, ui.out_scol);
        y += 32;
    }
    if (ui.out_name[0])
        text_c(120, y + 2 - oy, ask_face(ui.out_name, &FONT_C), ui.out_name, K_TEXT);
    ask_bar(40, 214 - oy, 160, left, OUT_SHOW, ui.out_col);
    cv_blit(0, (uint32_t)oy);
}
static void draw_out(void)
{
    const uint32_t now = plat_ms(), left = out_on(now) ? ui.out_until - now : 0u;
    const uint32_t h = hash(hash(OUT_SIG, ui.out_t0), left / 100u);
    if (h == ui.sig[1] && ui.sig[0] == OUT_SIG)
        return;
    ui.sig[0] = ui.sig[2] = OUT_SIG;
    ui.sig[1] = h;
    out_band(0, left);
    out_band(120, left);
}

#ifdef EN_HOST                                   /* (the browser's emulator: what DONGLE takes to an FM-1's screen) */
static uint32_t sxw_show(uint8_t *d)
{
    float lev[SP_NB];
    int b;
    pos_pack(d);
    spec_levels(lev);
    for (b = 0; b < SP_NB; b++)
        d[POS_N + b] = (uint8_t)(lev[b] * 255.0f + 0.5f);
    return DG_SHOW;
}
#endif

/* the dongle's screen (Ugo 2026-12-28: "in dongle mode I would like to see the wave graph and the bars timeline of the SEL
 * screen"): while the Studio plays, the song's line and skyline over the spectrum, as SEL's and larger, 20 times a second.
 * Else (his, 2026-12-27) the launch screen, played once as the FM-1 is taken over (or after a question), then its last frame */
#define DG_SIG 0x444F4E47u                       /* ("DONG") */
typedef char dg_show_is[DG_SHOW == POS_N + SP_NB ? 1 : -1];
static void draw_dongle(void)
{
    static uint32_t t0, t1;
    const uint32_t now = plat_ms();
    uint32_t f;
    int32_t oy;
    if (ui.sig[0] != DG_SIG)
        t0 = now, ui.sig[0] = ui.sig[2] = DG_SIG, ui.sig[1] = ~0u;
    if (dg.shown && (dg.show[0] & 8u)) {
        float lev[SP_NB];
        if (now - t1 < 50u && ui.sig[1] == DG_SIG)
            return;
        t1 = now, ui.sig[1] = DG_SIG;
        for (f = 0; f < SP_NB; f++)
            lev[f] = (float)dg.show[POS_N + f] * (1.0f / 255.0f);
        spec_move(lev);
        for (oy = 0; oy < 240; oy += 120) {
            cv_begin(240, 120, K_BG);
            cv_oy = -oy;
            draw_song_pos(dg.show, 10, &FONT_B);
            if ((dg.show[0] & 7u) != EN_SG_END)
                draw_skyline(dg.show, 72, 36);
            spec_draw(230, 7, dg.show[0] >> 4 & 1);
            cv_blit(0, (uint32_t)oy);
        }
        return;
    }
    f = (now - t0) / 55u;
    if (f >= UI_SPLASH_N)
        f = UI_SPLASH_N - 1u;
    if (f != ui.sig[1])
        ui.sig[1] = f, ui_splash((int)f);
}

/* the question come or gone (every frame): said when it comes; gone without an answer (30 s, or the music started from
 * MIDI): said so, and shown (NOT DONE, why); the screen drawn again after */
static void ask_watch(void)
{
    const int op = sxw_asking();
    char t[48];
    if (op && !ui.ask_op) {                      /* (to a screen reader, whole: "LOAD SET 3? Winter. GLO yes, anything
                                                  * else no") */
        char q[ANN_MAX + 1];
        uint32_t k = 0;
        ui.ask_op = (uint8_t)op;
        ui.out_until = 0;                        /* (an outcome still up: the question over it) */
        ui.again = 0;                            /* (another question first: LOAD IT NOW? not asked after it) */
        ask_title(t, op, 1);
        ask_cat(q, &k, t, ANN_MAX);
        ask_cat(q, &k, " ", ANN_MAX);
        if (op == SXW_RESTORE) {                 /* ("RESTORE BACKUP? 3 sets + the pieces. GLO yes, ...") */
            char w[48];
            ask_restore(w, 0, 46);
            ask_cat(q, &k, w, ANN_MAX);
        } else
            ask_cat(q, &k, sxw.name[0] ? sxw.name : "no name", ANN_MAX);
        if (op == SXW_COMMIT && sxw_local && sxw_repl) {   /* (the Set page's Store: "STORE SET 3? Winter Set, replaces
                                                  * Night Set. GLO yes, ...") */
            ask_cat(q, &k, ", replaces ", ANN_MAX);
            ask_cat(q, &k, sxw_rname[0] ? sxw_rname : "a set without a name", ANN_MAX);
        }
        ask_cat(q, &k, ". GLO yes, anything else no", ANN_MAX);
        if (ann_on()) {
            ann_say(q, 0, ANN_NOW | ANN_KEEP);
            sp_said = 1;
        }
    } else if (!op && ui.ask_op) {
        char w[48];
        const int playing = sxw.state == SXW_S_PLAYING;
        ui.ask_op = 0;
        ui.sig[0] = ui.sig[1] = ui.sig[2] = 0;
        ask_title(t, sxw.op, 0);
        warn(t, playing ? "NOT DONE: PLAYING" : "NOT DONE: NO ANSWER");
        if (sxw.op == SXW_RESTORE)
            ask_restore(w, 0, 46);
        out_show(t, "NOT DONE", K_WARN, playing ? "the music started" : sxw.state == SXW_S_TIMEOUT ? "no answer in 30 s" :
                 "the computer cancelled", K_TEXT,
                 sxw.op == SXW_RESTORE ? w : sxw.name);
    }
}
/* answered (ask_input): done or not, said and shown; a set loaded: the engine takes the new piece */
static void ask_done(int st)
{
    char t[40], w[48];
    const int op = sxw.op;
    ui.ask_op = 0;
    ui.sig[0] = ui.sig[1] = ui.sig[2] = 0;
    ask_title(t, op, 0);
    if (st == SXW_S_YES && op == SXW_APPLY) {
        project_apply();
        ui.tlive = 0;                            /* (BLN-1: the piece's own tempo again) */
        en_regrow();
        ui.prog_from = en_queue_w();
        ui.cue_from = -1;
        if (sxw.unsaved)
            mark_dirty();
        else
            ui.dirty = 0;
    }
    if (op == SXW_RESTORE) {                     /* (yes: the computer sends them now, kept as they come) */
        ask_restore(w, 0, 46);
        if (st == SXW_S_YES) {
            say(t, "YES, RESTORING");
            out_show(t, "RESTORING", K_ACC, "from the computer", K_TEXT, w);
        } else {
            say(t, "NOT RESTORED");
            out_show(t, "NOT RESTORED", K_WARN, 0, 0, w);
        }
    } else if (st == SXW_S_YES) {
        static const char *const W[3] = {"STORED", "LOADED", "DELETED"};
        const char *s = W[op == SXW_COMMIT ? 0 : op == SXW_APPLY ? 1 : 2];
        const int unsaved = op == SXW_APPLY && sxw.unsaved;
        say(t, s);
        out_show(t, s, op == SXW_DELETE ? K_FROST : K_ACC, unsaved ? "NOT SAVED: FLASH ERROR" : 0, K_FROST, sxw.name);
        if (unsaved)
            warn("NOT SAVED", "FLASH ERROR");
        if (op == SXW_COMMIT && sxw_stlive)      /* (the set loaded: LOAD IT NOW? once this is over) */
            ui.again = (uint8_t)(sxw.index + 1u);
        if (op == SXW_COMMIT && sxw_local) {     /* (2026-11-23, the Set page's Store: the set loaded now; the pieces
                                                  * take its name, "SET 3" with none loaded before, and are saved) */
            uint32_t i;
            for (i = 0; sxw.name[i] && sxw.name[i] == proj.name[i]; i++)
                ;
            if (sxw.name[i] != proj.name[i]) {
                for (i = 0; i < PROJ_NAME && sxw.name[i]; i++)
                    proj.name[i] = sxw.name[i];
                proj.name[i] = 0;
                if (project_save() == 0)
                    ui.dirty = 0;
                else
                    mark_dirty();
            }
        }
    } else if (st == SXW_S_NO) {
        const char *s = op == SXW_COMMIT ? "NOT STORED" : op == SXW_APPLY ? "NOT LOADED" : "NOT DELETED";
        say(t, s);
        out_show(t, s, K_WARN, op == SXW_APPLY && sxw_again ? "the pieces as they were" : 0, K_TEXT, sxw.name);
    } else {
        warn(t, "FLASH ERROR");
        out_show(t, "FLASH ERROR", K_FROST, op == SXW_COMMIT ? "not stored" : op == SXW_APPLY ? "not loaded" : "not deleted",
                 K_TEXT, sxw.name);
    }
}

/* (Decisions 4) a restore's yes, then each set or the pieces kept as it comes: said, and the outcome's screen
 * (RESTORE BACKUP: RESTORED SET 3, its name) for OUT_SHOW from it; the pieces taken by the engine; its end said and
 * shown (all came, or not) */
static void restore_watch(void)
{
    char t[32];
    uint32_t k = 0;
    const uint32_t note = sxw.rs_note, end = sxw.rs_end;
    if (sxw.took) {
        sxw.took = 0;
        project_apply();
        ui.tlive = 0;                            /* (BLN-1: the piece's own tempo again) */
        en_regrow();
        ui.prog_from = en_queue_w();
        ui.cue_from = -1;
        if (sxw.unsaved)
            mark_dirty();
        else
            ui.dirty = 0;
    }
    sxw.rs_note = sxw.rs_end = 0;
    if (note == 1u) {
        const char n[2] = {(char)('1' + sxw.index), 0};
        ask_cat(t, &k, "RESTORED SET ", 22);
        ask_cat(t, &k, n, 22);
    } else if (note == 2u || note == 3u) {
        ask_cat(t, &k, "RESTORED THE PIECES", 22);
    }
    if (note >= 1u && note <= 3u) {
        out_show("RESTORE BACKUP", t, K_ACC, note == 3u ? "NOT SAVED: FLASH ERROR" : 0, K_FROST, sxw.name);
        if (!end)
            say(t, sxw.name);
    }
    if (note == 3u) {
        warn("NOT SAVED", "FLASH ERROR");
    } else if (note == 4u && end != 3u) {
        warn("RESTORE", "FLASH ERROR");
        out_show("RESTORE BACKUP", "FLASH ERROR", K_FROST, 0, 0, 0);
    }
    if (end == 1u || end == 2u) {                /* ("RESTORE DONE", "4 kept") */
        itoa_u(sxw.rs_done, t);
        k = 0;
        while (t[k])
            k++;
        ask_cat(t, &k, " kept", 22);
        if (end == 1u)
            say("RESTORE DONE", t);
        else
            warn("RESTORE", "NOT ALL CAME");
        out_show("RESTORE BACKUP", end == 1u ? "RESTORE DONE" : "NOT ALL CAME", end == 1u ? K_ACC : K_WARN, t, K_TEXT, 0);
    } else if (end == 3u) {                      /* (Decisions 5: stopped at the first that failed on the flash; which
                                                  * failed and which were kept on the screen, both said:
                                                  * "RESTORE STOPPED. SET 3 FAILED ON THE FLASH. KEPT: SETS 1 2") */
        char f[24], q[ANN_MAX + 1];
        uint32_t i, m = 0, kq = 0;
        const char n[2] = {(char)('1' + sxw.rs_fix), 0};
        k = 0;
        ask_cat(f, &k, sxw.rs_fkind == FS_WORK ? "THE PIECES" : "SET ", 22);
        ask_cat(f, &k, sxw.rs_fkind == FS_WORK ? 0 : n, 22);
        ask_cat(f, &k, " FAILED", 22);
        k = 0;
        t[0] = 0;
        for (i = 0; i < SXW_NSETS; i++)
            m += sxw.rs_kept >> i & 1u;
        ask_cat(t, &k, m ? (m == 1u ? "kept: set" : "kept: sets") : "nothing kept", 30);
        for (i = 0; i < SXW_NSETS; i++)
            if (sxw.rs_kept >> i & 1u) {
                const char d[3] = {' ', (char)('1' + i), 0};
                ask_cat(t, &k, d, 30);
            }
        say_as("RESTORE STOPPED", f, 0);
        out_show("RESTORE BACKUP", "RESTORE STOPPED", K_FROST, f, K_TEXT, t);
        if (ann_on()) {
            ask_cat(q, &kq, "RESTORE STOPPED. ", ANN_MAX);
            ask_cat(q, &kq, f, ANN_MAX);
            ask_cat(q, &kq, " ON THE FLASH. ", ANN_MAX);
            ask_cat(q, &kq, t, ANN_MAX);
            ann_say(q, 0, ANN_NOW | ANN_KEEP);
            sp_said = 1;
        }
    }
}

/* the Pattern page: the five lanes, sixteen steps each, the lane edited lit, the accents taller, the step playing a
 * column. (Format 38) a step with its own pitch drawn higher or lower (a pixel a few semitones: the walk seen, its
 * value the big ring's), one with its own sound a tick under it, one that only sometimes plays a ring (its own chance,
 * else the lane's, under half); a step's key held (V_STEP): that step framed, its knobs below */
static int step_dy(int f, int acc)               /* (format 38) a step's pitch as pixels up (-) or down: 1 px a
                                                  * semitone to 2, then 3 to 7, 4 from 8 (2 at most for an accent: taller,
                                                  * its lane's room) */
{
    static const uint8_t PX[EN_DS_PMAX + 1] = {0, 1, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 4};
    const int p = EN_DS_PITCH(f), a = p < 0 ? -p : p, m = acc ? 2 : 4;
    int y = PX[a > EN_DS_PMAX ? EN_DS_PMAX : a];
    y = y > m ? m : y;
    return p > 0 ? -y : y;
}
static void draw_pattern(void)
{
    static const uint16_t C[EN_NDRUM] = {K_PULSE, K_TEXT, K_DIM, K_RIM, K_CLAP};
    static const char *const SH[EN_NDRUM] = {"KICK", "SHKR", "OPEN", "RIM", "CLAP"};
    int l, i, pos = en_drum_pos[0];
    const int held = ui.view == V_STEP ? step_at() : -1;
    if (held >= 0) {                             /* ("KICK STEP 5: ITS OWN KNOBS") */
        char t[32];
        const char *n = step_name();
        int k = 0;
        for (; *n && k < 20; n++)
            t[k++] = (char)(*n >= 'a' && *n <= 'z' ? *n - 32 : *n);
        for (n = ": ITS OWN KNOBS"; *n; n++)
            t[k++] = *n;
        t[k] = 0;
        text_c(120, MAIN_SHIFT - 1, &FONT_XS, t, K_ACC);
    } else {
        char t[24] = "PLAY: 1 BAR";
        if (EN_DBARS(proj.par[P_DMODE]) > 1) {   /* (format 47) "BAR 2/4  OCT: BARS" */
            const char *n = "  OCT: BARS";
            int k = 7;
            t[0] = 'B', t[1] = 'A', t[2] = 'R', t[3] = ' ', t[4] = (char)('1' + pat_bar()), t[5] = '/';
            t[6] = (char)('0' + EN_DBARS(proj.par[P_DMODE]));
            for (; *n; n++)
                t[k++] = *n;
            t[k] = 0;
        }
        text_c(120, MAIN_SHIFT - 1, &FONT_XS, proj.par[P_DMODE] ? t : "PLAY: AUTO (A KEY TAKES IT OVER)",
               proj.par[P_DMODE] ? K_ACC : K_DIM);
    }
    if (en_playing && (!proj.par[P_DMODE] || en_dbar == pat_bar()))   /* (format 47: the bar shown playing) */
        cv_round(37 + pos * 12, 15, 11, 86, 2, K_PANEL);   /* (five lanes, 17 px apart) */
    for (l = 0; l < EN_NDRUM; l++) {
        uint32_t p = lane_steps(l), a = proj.par[P_DMODE] ? (uint32_t)(uint16_t)proj.par[P_DACC0 + l] : 0u;
        int32_t y = 17 + l * 17, sel = l == ui.lane;
        if (sel)
            cv_round(2, y - 2, 236, 17, 4, mix(K_BG, K_PANEL, 10));
        if (sel && held >= 0)
            cv_round(37 + held * 12, y - 4, 11, 21, 3, K_LINE);   /* (the step held: framed) */
        cv_text(5, y + 1, &FONT_XS, SH[l], sel ? K_TEXT : K_DIM);
        for (i = 0; i < 16; i++) {
            int32_t x = 38 + i * 12;
            if (p >> i & 1u) {
                const int f = proj.par[P_DMODE] ? en_dstep(proj.par, l, i) : 0, cn = EN_DS_CHN(f);
                const int ch = cn ? EN_DS_CH[cn] : proj.par[P_DCH0 + l];
                int ac = (int)(a >> i & 1u);
                int maybe = proj.par[P_DMODE] ? ch < 50 : l == 4;   /* (a chance under half: rings) */
                uint16_t c = en_playing && i == pos && (!proj.par[P_DMODE] || en_dbar == pat_bar()) ? K_TEXT
                           : sel ? C[l] : mix(K_BG, C[l], 9);
                int32_t yy = (ac ? y : y + 3) + step_dy(f, ac), hh = ac ? 13 : 7;
                if (maybe) {                     /* a step that only sometimes plays: a ring */
                    cv_rect(x + 1, yy, 7, 1, c), cv_rect(x + 1, yy + hh - 1, 7, 1, c);
                    cv_rect(x, yy + 1, 1, hh - 2, c), cv_rect(x + 8, yy + 1, 1, hh - 2, c);
                } else {
                    cv_round(x, yy, 9, hh, 2, c);
                }
                if (EN_DS_SND(f))                /* (its own sound: a tick under it) */
                    cv_rect(x + 3, yy + hh + 1, 3, 1, c);
            } else {
                cv_rect(x + 4, y + 6, 2, 2, (i & 3) ? K_LINE : K_DIM);
            }
        }
    }
    if (held >= 0) {
        text_c(120, 104, &FONT_XS, "THE KNOBS: THIS STEP'S OWN", K_DIM);
        text_c(120, 118, &FONT_XS, "LET GO: THE LANE'S AGAIN", K_DIM);
    } else {
        text_c(120, 104, &FONT_XS, "WHITE: STEPS   HELD: THE STEP'S OWN KNOBS", K_DIM);
        text_c(120, 118, &FONT_XS, "BLACK + WHITE: ACCENT", K_DIM);
    }
}

/* (1.5.0, the user's: "info on the current set, such as the list of songs") the Set page (GLO): the eight pieces
 * by name, a row each: the next mark (an arrow: the piece it goes on to), its number, its name in the header's face
 * (FONT_B; one past its column cut there, Ugo's), its chord as HOME writes it ("Dm"), its Mode, its tempo (BPM). The piece playing (or chosen, resting) lit: a panel behind it, in
 * the accent; the pieces past the set's end (setlen: Set mode stops before them) dimmed. The song's shape is the
 * Song page's (HOME again).
 * (BLN-1, Ugo's) the set's name a title over the list (none loaded: THE PIECES, grey). The one playing at another
 * tempo than its own (carried from a faster piece, gliding, a MIDI clock's): both, "128 > 130". The Mode each song's
 * own (format 49): at its end a Set song goes on to the next, a Song stops, an Endless one plays till its outro is
 * called, then goes on */
#define SL_TITLE 4                               /* the title's top (the canvas's) */
#define SL_Y0 22                                 /* the first row's top (the canvas's: shown from MAIN_SHIFT) */
#define SL_ROW 15                                /* rows apart */
#define SL_H 15                                  /* a row's panel */
#define SL_MARK 6                                /* the next mark's x in the column (4 px wide) */
#define SL_NUM 14                                /* the number's */
#define SL_NAME 27                               /* the name's, to SL_KEY - 4: a longer one cut there */
#define SL_KEY 109                               /* its chord's */
#define SL_MODE 150                              /* its Mode's */
#define SL_END 236                               /* its tempo's end */
#define SL_PAD 3                                 /* the panel's inset from the column's sides */
static int set_last(void) { return proj.setlen ? proj.setlen : NPIECES; }   /* (the set's pieces: 0 .. it - 1) */
static int set_next(void)                        /* the piece it goes on to (-1: none): from a Set song; from an Endless
                                                  * one (BLN-1) once its outro is called */
{
    const int m = proj.par[P_SMODE];
    return (m == 2 || (!m && en_playing && en_song_be > 0u)) && proj.piece + 1 < set_last() ? proj.piece + 1 : -1;
}
static int set_cued(void)                        /* (BLN-1) the piece PRESETS chose, not in yet (-1: none) */
{
    return ui.pk_to >= 0 ? ui.pk_to : ui.bl_nx >= 0 ? ui.bl_nx : ui.bl_st == BL_CUED || ui.bl_st == BL_DRUMS ? ui.bl_to : -1;
}
static int set_mark(void)                        /* the row the arrow is at: the piece chosen by hand, else the set's next */
{
    const int c = set_cued();
    return c >= 0 ? c : set_next();
}
static void sl_num(int v, char *d)               /* a tempo's digits (0..999) */
{
    int k = 0;
    if (v >= 100)
        d[k++] = (char)('0' + v / 100 % 10);
    if (v >= 10)
        d[k++] = (char)('0' + v / 10 % 10);
    d[k++] = (char)('0' + v % 10), d[k] = 0;
}
static int sl_bpm(int i)                         /* piece i's own tempo (the one chosen: as it is now) */
{
    return i == proj.piece ? proj.par[P_TEMPO] : proj.slot[i].par[P_TEMPO];
}
static int sl_now(void)                          /* the tempo heard, if it isn't the playing piece's own (else 0) */
{
    const int b = en_playing && en_bpm > 0.0f ? (int)(en_bpm + 0.5f) : 0;
    return b == proj.par[P_TEMPO] ? 0 : b;
}
static const int16_t *sl_par(int i) { return i == proj.piece ? proj.par : proj.slot[i].par; }
static int sl_mode(int i) { return sl_par(i)[P_SMODE]; }   /* its own Mode */
static uint16_t sl_pool(int i) { return i == proj.piece ? proj.pool : proj.slot[i].pool; }
static int sl_own(const int16_t *p)              /* (its slots in turn, or held, slot 1 written: that chord) */
{
    return p[P_PMODE] & (EN_PLOOP | EN_PHOLD) && p[P_CR0] && p[P_CQ0];
}
static const char *sl_chord(int i, char *nm)     /* its chord, as HOME writes the one playing ("Dm"): its first, written, or
                                                  * (it walks) its scale's own */
{
    const int16_t *p = sl_par(i);
    int pcs[EN_NPAD + 1], iv[4], t[4], k;
    if (sl_own(p))
        return en_chord_label(p[P_CR0], p[P_CQ0], p[P_CX0], nm);
    en_chord_tones(sl_pool(i), p[P_ROOT], 0, t);
    en_voicing(sl_pool(i), 0, 0, iv);
    pcs[0] = t[0];
    for (k = 0; k < EN_NPAD; k++)
        pcs[k + 1] = (t[0] + iv[k]) % 12;
    return en_chord_name(pcs, EN_NPAD + 1, nm);
}
static uint32_t setlist_sig(uint32_t h)
{
    int i;
    const char *n;
    h = hash(h, proj.piece | (uint32_t)proj.setlen << 4 | (uint32_t)(set_mark() + 1) << 8 | (uint32_t)en_playing << 12 |
             (uint32_t)(set_cued() >= 0) << 13);
    for (i = 0; i < PROJ_NAME && proj.name[i]; i++)
        h = hash(h, (uint8_t)proj.name[i]);
    for (i = 0; i < NPIECES; i++) {
        for (n = piece_name(i); *n; n++)
            h = hash(h, (uint8_t)*n);
        h = hash(h, (uint32_t)sl_bpm(i) | (uint32_t)sl_mode(i) << 9 | (uint32_t)sl_pool(i) << 11 | (uint32_t)sl_par(i)[P_ROOT] << 23);
        if (sl_own(sl_par(i)))
            h = hash(h, (uint32_t)sl_par(i)[P_CR0] | (uint32_t)sl_par(i)[P_CQ0] << 8 | (uint32_t)sl_par(i)[P_CX0] << 16);
    }
    return hash(h, (uint32_t)sl_now());
}
static void draw_setlist(void)
{
    const int last = set_last(), nx = set_mark(), cued = set_cued(), live = sl_now();
    int i;
    char t[PROJ_NAME + 1];
    caps(t, proj.name[0] ? proj.name : "The pieces", sizeof t);
    cv_text(6, SL_TITLE, &FONT_B, t, proj.name[0] ? K_TEXT : K_DIM);
    for (i = 0; i < NPIECES; i++) {
        const int32_t y = SL_Y0 + i * SL_ROW;
        const int cur = i == proj.piece, out = i >= last;
        const uint16_t cd = cur ? K_ACC : out ? K_LINE : K_DIM, cn = i == cued ? K_ACC : cur || out ? cd : K_TEXT;   /* (chosen
                                                  * by hand: its name in the accent, as the header's tag) */
        char d[4], nm[16];
        if (cur)
            cv_round(SL_PAD, y, 240 - 2 * SL_PAD, SL_H, 4, K_PANEL);
        if (i == nx) {                           /* (next: a small arrow, pointing at the number) */
            int32_t j;
            for (j = 0; j < 4; j++)
                cv_rect(SL_MARK + j, y + SL_H / 2 - 3 + j, 1, 7 - 2 * j, K_ACC);
        }
        d[0] = (char)('1' + i), d[1] = 0;
        cv_text(SL_NUM, y, &FONT_XS, d, cd);
        if (cv_text(SL_NAME, y - 1, &FONT_B, piece_name(i), cn) > SL_KEY - 4)   /* (a long name: cut at its column) */
            cv_rect(SL_KEY - 4, y, 14, SL_H, cur ? K_PANEL : K_BG);
        cv_text(SL_KEY, y, &FONT_XS, sl_chord(i, nm), cd);
        cv_text(SL_MODE, y, &FONT_XS, EN_SMODE_NAME[sl_mode(i) % EN_NSMODE], cur ? K_TEXT : cd);
        sl_num(sl_bpm(i), d);
        if (cur && live) {                       /* (its own, an arrow, the one heard) */
            char l[4];
            int32_t bx;
            sl_num(live, l);
            bx = cv_text(SL_END - text_w(&FONT_XS, d) - text_w(&FONT_XS, l) - 8, y, &FONT_XS, d, cd);
            cv_rect(bx + 2, y + 7, 4, 1, cd);
            cv_rect(bx + 4, y + 6, 1, 3, cd);
            cv_text(bx + 8, y, &FONT_XS, l, K_TEXT);
        } else {
            cv_text(SL_END - text_w(&FONT_XS, d), y, &FONT_XS, d, cd);
        }
    }
}

/* the Chords page: the eight slots, the one edited outlined, the one playing lit; an empty slot inside the
 * progression shows that the chord before it goes on */
static void draw_slots(void)
{
    int i, loop = (proj.par[P_PMODE] & EN_PLOOP) != 0, n = loop ? prog_count() : EN_NPROG;
    char nm[16];
    /* (1.4.0, the user's: no mode line on top; the walk's character on ALGORITHM's ring, the Walk page and the reader) */
    for (i = 0; i < EN_NPROG; i++) {
        int32_t x = 12 + (i & 3) * 55, y = 30 + (i >> 2) * 46;   /* (the two rows in the middle) */
        int filled = !slot_is_gap(i), now = en_playing && i == en_prog_pos && n, sel = i == ui.slot;
        if (sel)
            cv_round(x - 2, y - 2, 54, 38, 5, K_ACC);
        cv_round(x, y, 50, 34, 4, now ? K_PAD : filled ? K_PANEL : mix(K_BG, K_PANEL, 6));
        {
            char d[2];
            d[0] = (char)('1' + i), d[1] = 0;
            cv_text(x + 3, y + 1, &FONT_XS, d, now ? K_BG : K_DIM);
        }
        if (filled) {                            /* (yours in white; the walk's in the scale's teal) */
            const char *t = slot_label(i, nm);
            text_c(x + 25, y + 11, text_w(&FONT_B, t) <= 46 ? &FONT_B : &FONT_XS, t,
                   now ? K_BG : slot_is_walk(i) ? K_PAD : K_TEXT);
        } else if (i < n) {
            text_c(x + 25, y + 13, &FONT_XS, "(HOLDS)", now ? K_BG : K_DIM);
        }
    }
    {   /* (1.4.0, the user's) under the slots: a keyboard, C3 to G5, the notes of the chord the cursor is on lit as the
         * stabs voice it (yours in white, the walk's in teal, as their names), its root marked; a gap: the chord it
         * holds, dimmer; none before it: the keys alone */
        static const int8_t WK[7] = {0, 2, 4, 5, 7, 9, 11};
        int nt[4], held, nn = slot_notes(ui.slot, nt, &held), k, w;
        uint16_t c = K_TEXT;
        const int32_t X0 = 15, Y0 = 116, WW = 11, WH = 24, BW = 7, BH = 14;
        {
            int j = ui.slot;
            while (j >= 0 && slot_is_gap(j))
                j--;
            c = j >= 0 && slot_is_walk(j) ? K_PAD : K_TEXT;
        }
        if (held)
            c = mix(K_BG, c, 9);
        for (w = 0; w < 19; w++) {               /* the white keys */
            const int note = 48 + 12 * (w / 7) + WK[w % 7];
            int lit = 0, root = 0;
            for (k = 0; k < nn; k++)
                if (nt[k] == note)
                    lit = 1, root |= k == 0;
            cv_rect(X0 + w * WW, Y0, WW - 1, WH, lit ? c : mix(K_BG, K_DIM, 6));
            if (root)
                cv_disc(X0 + w * WW + (WW - 1) / 2, Y0 + WH - 5, 2, K_BG);
        }
        for (w = 0; w < 18; w++) {               /* the black keys, over the gaps (none after E and B) */
            const int pc = WK[w % 7] + 1, note = 48 + 12 * (w / 7) + pc;
            int lit = 0, root = 0;
            if (w % 7 == 2 || w % 7 == 6)
                continue;
            for (k = 0; k < nn; k++)
                if (nt[k] == note)
                    lit = 1, root |= k == 0;
            cv_rect(X0 + (w + 1) * WW - 2 - BW / 2, Y0, BW + 2, BH + 1, K_BG);   /* (a dark rim round it) */
            cv_rect(X0 + (w + 1) * WW - 1 - BW / 2, Y0, BW, BH, lit ? c : mix(K_BG, K_PANEL, 10));
            if (root)
                cv_disc(X0 + (w + 1) * WW - 1, Y0 + BH - 4, 1, K_BG);
        }
    }
}

/* the level ring (OCT- / OCT+ on a layer's page): over the middle, the layer's level as a big knob in its colour, the
 * number inside, its name under; the arc glides to the level, a step a brief brightening; muted, grey; it fades out
 * OCT_SHOW after the last press */
#define BIG_R 40                                 /* (1.4.0) the big rings' radius (the level's, a knob's) */
#define BIG_CY 64                                /* (1.4.0, the user's: their name over them, large; the ring a little
                                                  * lower for it, the help under it) */
/* (format 31) a zone's name round the big ring: outside it, at the middle of its arc (pushed off the ring's top to a
 * side, the knob's name over it there), left of the ring to its left, right to its right; its top-left and width */
static void zone_label_at(int k, const zone_t *z, int n, int i, int32_t cy, int32_t r, const char *t, int32_t *x0,
                          int32_t *y0, int32_t *w)
{
    const float f0 = zone_frac(k, z[i].at), f1 = i + 1 < n ? zone_frac(k, z[i + 1].at) : 1.0f;
    float a = (0.375f + 0.75f * 0.5f * (f0 + f1)) * FM_TWO_PI, c = fm_cosf(a), sn = fm_sinf(a);
    float rr = (float)r + 7.0f;
    if (fm_fabsf(c) > 0.85f)                     /* (beside the ring: clear of its handle) */
        rr += 3.0f;
    if (sn < 0.0f && fm_fabsf(c) < 0.7f) {       /* (near the top: to the side it leans to, 45 degrees up) */
        c = c < 0.0f ? -0.7071f : 0.7071f;
        sn = -0.7071f;
    }
    *w = text_w(&FONT_XS, t);
    *y0 = cy + (int32_t)(sn * rr) - 7;
    *x0 = c < -0.3f ? CX + (int32_t)(c * rr) - *w : c > 0.3f ? CX + (int32_t)(c * rr) : CX + (int32_t)(c * rr) - *w / 2;
    if (*x0 < 4)
        *x0 = 4;
    if (*x0 + *w > 236)
        *x0 = 236 - *w;
}
/* over a big ring: its name, large */
static void big_title(const char *name, uint16_t col)
{
    char t[24];
    caps(t, name, sizeof t);
    text_c(CX, 0, &FONT_C, t, col);   /* (1.4.0, the user's: 2 px of air under the panel's top) */
}
/* (1.4.0, the user's: the big ring more conspicuous) a panel behind a big ring, its name and its help: a rounded
 * rectangle, what's behind it darkened to a quarter (f: the ring's fade, 16 shown), a thin edge in its colour; as wide
 * as the widest of the three (wmax: the help's), as tall as they go (y1: its bottom) */
static void big_panel(const char *name, int32_t wmax, int32_t y1, uint16_t col, int f)
{
    char t[24];
    int32_t w, x0;
    caps(t, name, sizeof t);
    w = text_w(&FONT_C, t) + 20;
    if (w < 2 * BIG_R + 24)
        w = 2 * BIG_R + 24;
    if (w < wmax + 16)
        w = wmax + 16;
    if (w > 236)
        w = 236;
    x0 = CX - w / 2;
    cv_shade(x0, 0, w, y1, 6, (uint32_t)(f * 12 / 16), K_BG);
    if (f > 0)
        cv_round_edge(x0, 0, w, y1, 6, mix(K_BG, col, f * 7 / 16));
}
#define HELP_W 232                               /* (the help under the big ring: two lines at most, this wide) */
/* a help line in one line or two, split at the space that keeps the wider of the two narrowest: the lines' count
 * (0: it doesn't fit) */
static int help_lines(const char *h, char *a, char *b, int n)
{
    int i, best = -1, bw = 1 << 30, len = 0;
    while (h[len])
        len++;
    if (len >= n)
        return 0;
    for (i = 0; i <= len; i++)
        a[i] = h[i];
    b[0] = 0;
    if (text_w(&FONT_S, a) <= HELP_W)
        return 1;
    for (i = 1; i < len; i++)
        if (h[i] == ' ') {
            int w1, w2, j;
            for (j = 0; j < i; j++)
                a[j] = h[j];
            a[i] = 0;
            w1 = text_w(&FONT_S, a);
            w2 = text_w(&FONT_S, h + i + 1);
            if ((w1 > w2 ? w1 : w2) < bw)
                bw = w1 > w2 ? w1 : w2, best = i;
        }
    if (best < 0 || bw > HELP_W)
        return 0;
    for (i = 0; i < best; i++)
        a[i] = h[i];
    a[best] = 0;
    for (i = best + 1; i <= len; i++)
        b[i - best - 1] = h[i];
    return 2;
}
static void draw_oct_at(uint32_t now)
{
    static const uint16_t C[NOCT] = {K_PAD, K_BELL, K_BASS, K_PULSE, K_NOISE, K_PULSE, K_TEXT};
    const int32_t r = BIG_R, cy = BIG_CY;   /* (1.4.0: as large as the big ring, and as high) */
    int l = oct_ring_on(now) - 1, f;
    int32_t f2;
    uint16_t c, tr, tx;
    float v;
    char t[8];
    if (l < 0)
        return;
    v = (float)proj.par[LAYER_LEVEL[l]] * 0.01f;
    ui.oct_v += (v - ui.oct_v) * 0.55f;          /* (20 frames a second: there in ~100 ms) */
    if (fm_fabsf(v - ui.oct_v) < 0.004f)
        ui.oct_v = v;
    f = now < ui.oct_until ? 16 : 16 - (int)((now - ui.oct_until) * 16u / OCT_FADE);   /* the fade, 16 .. 0 */
    c = (ui.mutes & LAYER_MUTE[l]) == LAYER_MUTE[l] ? K_DIM : C[l];
    if (now - ui.oct_pulse < 160u)               /* a step: brighter for a moment */
        c = mix(c, K_TEXT, 7 - (int)((now - ui.oct_pulse) * 7u / 160u));
    tr = mix(K_BG, K_LINE, f);
    tx = mix(K_BG, K_TEXT, f);
    big_panel(LAYER_NAME[l], 0, cy + r + 9, C[l], f);   /* (1.4.0, the user's: on its panel, as the big ring) */
    c = mix(K_BG, c, f);
    for (f2 = -(r + 7); f2 <= r + 7; f2++) {     /* (a disc behind it, the middle hidden) */
        int32_t w = (int32_t)fm_sqrtf((float)((r + 7) * (r + 7) - f2 * f2));
        cv_rect(CX - w, cy + f2, 2 * w + 1, 1, K_BG);
    }
    arc_th(CX, cy, r, 6.0f, ui.oct_v, tr, c, K_BG, 0);
    if ((ui.mutes & LAYER_MUTE[l]) == LAYER_MUTE[l]) {
        text_c(CX, cy - 11, &FONT_C, "MUTED", tx);
    } else {
        itoa_u((uint32_t)proj.par[LAYER_LEVEL[l]], t);
        text_c(CX, cy - 16, &FONT_L, t, tx);   /* (the level, in the ring's middle) */
    }
    big_title(LAYER_NAME[l], c);                 /* (its name over the ring, large) */
}

/* (1.4.0) the big ring: a knob turning (or SELECT's filter) over the middle, its value large inside (the filter: the
 * amount, Shut or Open under it), its name under the ring; a 0..100 knob an arc from the start, a centred one from
 * the top, a switch its place; Motion's regions marked; it fades out OCT_SHOW after the last click */
static void draw_big_at(uint32_t now)
{
    const int32_t r = BIG_R, cy = BIG_CY;        /* (1.4.0: its name over it now; a little lower for it) */
    int k = ui.big_k, v, f, lo, hi, zn = 0, za = 0, i;
    int32_t f2;
    uint16_t c, tr, tx;
    char t[16];
    const char *under, *help = ui.big_help;
    const zone_t *zs = 0;
    const felucca_font_t *fn;
    if (!big_on(now))
        return;
    f = now < ui.big_until ? 16 : 16 - (int)((now - ui.big_until) * 16u / OCT_FADE);
    if (ui.big_txt[0]) {                         /* (no knob's: the screen's view) */
        lo = 0, hi = 1, v = 1;
    } else {
        knob_range(k, &lo, &hi);
        v = knob_get(k);
    }
    {
        const float tf = ui.big_txt[0] ? ui.big_tf : big_frac(k);
        ui.big_v += (tf - ui.big_v) * 0.55f;     /* (it glides, ~100 ms) */
        if (fm_fabsf(tf - ui.big_v) < 0.003f)
            ui.big_v = tf;
    }
    c = mix(K_BG, (lo < 0 && !v) ? K_DIM : ui.big_col, f);
    tr = mix(K_BG, K_LINE, f);
    tx = mix(K_BG, K_TEXT, f);
    if (!ui.big_txt[0] && k < P_NPARAMS && (zn = knob_zones(k, &zs)) > 0) {   /* (format 31: a knob's zones: the one
                                                  * it's in, its sentence the help) */
        za = zone_at(k, v);
        help = zone_help(&zs[za], v);
    }
    {   /* (1.4.0, the user's) the panel behind it all: the ring, its name, its help */
        int32_t hw = 0, y1 = cy + r + 6;
        if (help) {
            char a[48], b[48];
            const int nl = help_lines(help, a, b, (int)sizeof a);
            if (nl) {
                hw = text_w(&FONT_S, a);
                if (nl == 2 && text_w(&FONT_S, b) > hw)
                    hw = text_w(&FONT_S, b);
                y1 = cy + r + 3 + nl * 14 + 4;
            }
        }
        for (i = 0; i < zn; i++) {               /* (the zones' names round the ring: the panel wide enough) */
            int32_t x0, y0, w;
            char zt[16];
            caps(zt, zs[i].name, sizeof zt);
            zone_label_at(k, zs, zn, i, cy, r, zt, &x0, &y0, &w);
            if (2 * (CX - x0) - 12 > hw)
                hw = 2 * (CX - x0) - 12;
            if (2 * (x0 + w - CX) - 12 > hw)
                hw = 2 * (x0 + w - CX) - 12;
        }
        big_panel(k == K_FILTER ? "Filter" : ui.big_name, hw, y1, ui.big_col, f);
    }
    for (f2 = -(r + 4); f2 <= r + 4; f2++) {     /* (a disc behind it, the middle hidden) */
        int32_t w = (int32_t)fm_sqrtf((float)((r + 4) * (r + 4) - f2 * f2));
        cv_rect(CX - w, cy + f2, 2 * w + 1, 1, K_BG);
    }
    arc_th(CX, cy, r, 6.0f, ui.big_v, tr, c, K_BG, centred(k, lo, hi));
    arc_org = 0.5f;
    if (zn) {                                    /* (format 31: the zones, the ring in segments, the names round it: the
                                                  * one it's in in the ring's colour) */
        arc_zones_th(CX, cy, r, 6.0f, k, v, mix(K_BG, mix(K_LINE, ui.big_col, 4), f), K_BG);
        for (i = 0; i < zn; i++) {
            int32_t x0, y0, w;
            char zt[16];
            caps(zt, zs[i].name, sizeof zt);
            zone_label_at(k, zs, zn, i, cy, r, zt, &x0, &y0, &w);
            cv_text(x0, y0, &FONT_XS, zt, i == za ? c : mix(K_BG, K_DIM, f));
        }
    }
    under = ui.big_name;
    if (k == K_FILTER) {                         /* (the filter: the amount large, Shut or Open under it) */
        if (!v) {
            t[0] = 'O', t[1] = 'f', t[2] = 'f', t[3] = 0;
        } else {
            itoa_u((uint32_t)(v < 0 ? -2 * v : 2 * v), t);
        }
        under = v < 0 ? "SHUT" : v > 0 ? "OPEN" : "FILTER";
    } else if (ui.big_txt[0]) {
        int q;
        for (q = 0; ui.big_txt[q] && q < 15; q++)
            t[q] = ui.big_txt[q];
        t[q] = 0;
    } else {
        knob_text(k, t);
    }
    fn = text_w(&FONT_L, t) <= 2 * r - 12 ? &FONT_L : text_w(&FONT_C, t) <= 2 * r - 10 ? &FONT_C : &FONT_B;
    text_c(CX, cy - (fn == &FONT_L ? 16 : fn == &FONT_C ? 11 : 8) - ((k == K_FILTER && v) || zn ? 5 : 0), fn, t, tx);
    if (k == K_FILTER && v)                      /* (the filter: Shut or Open under its amount) */
        text_c(CX, cy + 12, &FONT_XS, under, c);
    if (zn) {                                    /* (format 31: the zone's name under the value, as the filter's) */
        char zt[16];
        caps(zt, zs[za].name, sizeof zt);
        text_c(CX, cy + 12, &FONT_XS, zt, c);
    }
    big_title(k == K_FILTER ? "Filter" : ui.big_name, c);   /* (1.4.0, the user's: the name over the ring, large;
                                                  * the header the piece's alone) */
    if (help) {                                  /* what it does, under the name: one line or two, centred */
        char a[48], b[48];
        int nl = help_lines(help, a, b, (int)sizeof a);
        if (nl) {
            const int32_t y0 = cy + r + 3;
            uint16_t hc = mix(K_BG, mix(K_DIM, K_TEXT, 7), f);   /* (a light grey, under the ring) */
            int32_t w = text_w(&FONT_S, a), w2 = nl == 2 ? text_w(&FONT_S, b) : 0;
            if (w2 > w)
                w = w2;
            text_c(CX, y0, &FONT_S, a, hc);
            if (nl == 2)
                text_c(CX, y0 + 14, &FONT_S, b, hc);
        }
    }
}

/* a nudge's card: a rounded panel in the middle, outlined amber (a nudge) or red (a shake), the layer and its move
 * and what changed; it fades out CARD_SHOW after */
/* (1.4.0) the big rings over the main screen stay where they were on the screen, the 4 px it lost taken from below:
 * drawn without main_begin's shift (their names at the canvas's top) */
static void draw_oct(uint32_t now)
{
    const int32_t oy = cv_oy;
    cv_oy = 0;
    draw_oct_at(now);
    cv_oy = oy;
}
static void draw_big(uint32_t now)
{
    const int32_t oy = cv_oy;
    cv_oy = 0;
    draw_big_at(now);
    cv_oy = oy;
}
static void draw_card(uint32_t now)
{
    const int32_t w = 196, h = 50, x = CX - w / 2, y = 34;
    int f;
    uint16_t edge, hc, tc;
    if (!card_on(now))
        return;
    f = now < ui.card_until ? 16 : 16 - (int)((now - ui.card_until) * 16u / CARD_FADE);
    if (now - ui.card_t0 < 120u)                 /* (it comes in brighter, for a moment) */
        f = 16;
    edge = mix(K_BG, ui.card_col, f);
    hc = mix(K_BG, ui.card_col, f);
    tc = mix(K_BG, K_TEXT, f);
    cv_round(x - 2, y - 2, w + 4, h + 4, 6, edge);
    cv_round(x, y, w, h, 5, mix(K_BG, K_PANEL, f / 2));
    text_c(CX, y + 4, &FONT_B, ui.card_head, hc);
    text_c(CX, y + 28, &FONT_XS, ui.card_text, tc);
}

static void draw_where(uint32_t now)           /* (1.4.0, the user's: the main area's corners free for the pictures:
                                                  * the section, its bars and the song in the header; the page's name and
                                                  * its place on the knobs' rule; hold, lock and SOLO in the header) */
{
    (void)now;
}
static uint32_t where_sig(uint32_t h)            /* (what they show, for a redraw) */
{
    h = hash(h, (uint32_t)en_song_ph | (en_bars >> 4) << 4 | en_song_be << 20);   /* (1.4.0: the song line) */
    return hash(h, (uint32_t)(en_drift * 40.0f) | en_section << 8 | (uint32_t)en_phrase_bar << 12 | (uint32_t)en_playing << 16 |
                       ui.solo << 20 | (uint32_t)ui.lock << 28 | (uint32_t)en_frozen << 29 | (uint32_t)ui.view << 30);
}

/* HOME's screen views, on ALGORITHM: the ripples, the scope, the spectrum and (1.4.0) the tape. (1.4.0's echo trail
 * and fifths gone, the user's: the fifths now the Walk page's picture; their numbers, 3 and 4, kept out of use, so a
 * save on one comes back on the ripples: ui_screen_ok) */

/* (1.4.0, the user's) the Walk page's picture: the root's journey round the circle of fifths (C at the top, a fifth
 * a step clockwise): the notes named round it, the key's bright, the rest faint; the chord's root a single dot, white
 * with the kick; when the chord changes, an arrow from the root before to the new one, fading over four bars (a
 * neighbour on the circle: close; across it: far); round the outside, the way to the next chord (Change). No chord
 * shape, no slots, no trail (the user's: too crowded, "every chord change the whole figure changes"). At the left,
 * under the section's bars: the chord's name, the walk's character (or Loop and where it is), and the slots in order,
 * the one playing lit (a gap: the chord before holds) */
#define WK_X 166
#define WK_Y 82
#define WK_R 42
static void fq_xy(int pc, int32_t r, int32_t *x, int32_t *y)
{
    const float a = (float)((pc * 7) % 12) * (6.2831853f / 12.0f) - 1.5707963f;
    *x = WK_X + (int32_t)((float)r * fm_cosf(a) + (fm_cosf(a) < 0.0f ? -0.5f : 0.5f));
    *y = WK_Y + (int32_t)((float)r * fm_sinf(a) + (fm_sinf(a) < 0.0f ? -0.5f : 0.5f));
}
static int8_t wk_from = -1, wk_to = -1;        /* the arrow: the root before, the root now (-1: none yet) */
static uint32_t wk_t0;                           /* (when it changed) */
static uint32_t wk_fade_ms(void) { return proj.par[P_TEMPO] > 0 ? 960000u / (uint32_t)proj.par[P_TEMPO] : 8000u; }   /* (4 bars) */
static int walk_fading(uint32_t now) { return wk_from >= 0 && now - wk_t0 < wk_fade_ms(); }
static void wk_root_seen(uint32_t now)           /* (every frame: a new root starts the arrow) */
{
    const int r = en_chord_root % 12;
    if (r != wk_to) {
        wk_from = wk_to, wk_to = (int8_t)r, wk_t0 = now;
    }
}
static void draw_walk(void)
{
    int steps[12], ns = en_scale(proj.pool, steps), i, j, inkey[12] = {0};
    int sr[EN_NPROG], loop = (proj.par[P_PMODE] & EN_PLOOP) != 0, cnt = prog_count();
    int32_t x, y, x0, y0;
    const float kg = en_playing ? en_drum_glow[0] : 0.0f;
    char nm[16];
    for (i = 0; i < ns; i++)
        inkey[(proj.par[P_ROOT] + steps[i]) % 12] = 1;
    circle(WK_X, WK_Y, WK_R, mix(K_BG, K_LINE, 9));   /* the circle */
    if (!en_frozen && en_drift_bars(proj.par[P_DRIFT]))   /* the way to the next chord, clockwise from the top */
        for (j = 0; j < (int)(en_drift * 96.0f + 0.5f); j++) {
            const float a = (float)j * (6.2831853f / 96.0f) - 1.5707963f;
            cv_rect(WK_X + (int32_t)((float)(WK_R + 5) * fm_cosf(a)), WK_Y + (int32_t)((float)(WK_R + 5) * fm_sinf(a)), 2, 2,
                    mix(K_BG, K_PAD, 8));
        }
    for (i = 0; i < 12; i++) {                    /* the notes: named round it, the key's bright; a dot on the circle */
        fq_xy(i, WK_R + 15, &x, &y);
        text_c(x, y - 7, &FONT_XS, EN_NOTE_NAME[i], inkey[i] ? K_DIM : mix(K_BG, K_LINE, 10));
        fq_xy(i, WK_R, &x, &y);
        if (inkey[i])
            cv_disc(x, y, 2, K_DIM);
        else
            cv_disc(x, y, 1, K_LINE);
    }
    for (i = 0; i < EN_NPROG; i++) {              /* the slots' chords, for the list at the left */
        int rr = -1, q, xx;
        if (!slot_is_gap(i) && (!loop || i < cnt)) {
            rr = proj.par[P_CR0 + i] % 12;
            if (slot_is_walk(i))
                walk_written(i, &rr, &q, &xx);
            rr %= 12;
        }
        sr[i] = rr;
    }
    if (walk_fading(plat_ms()) && wk_from != wk_to) {   /* the arrow from the root before, fading */
        const float f = 1.0f - (float)(plat_ms() - wk_t0) / (float)wk_fade_ms();
        const uint16_t c = mix(K_BG, K_ACC, 2 + q16(f * 0.85f));
        float dx, dy, l, ux, uy;
        fq_xy(wk_from, WK_R, &x0, &y0);
        fq_xy(wk_to, WK_R, &x, &y);
        dx = (float)(x - x0), dy = (float)(y - y0), l = fm_maxf(fm_sqrtf(dx * dx + dy * dy), 1.0f);
        ux = dx / l, uy = dy / l;
        {   /* (from the old dot's edge to just short of the new one's; the head two strokes back from its tip) */
            const int32_t xa = x0 + (int32_t)(ux * 4.0f), ya = y0 + (int32_t)(uy * 4.0f),
                          xb = x - (int32_t)(ux * 9.0f), yb = y - (int32_t)(uy * 9.0f);
            line(xa, ya, xb, yb, c);
            line(xa + (int32_t)(-uy), ya + (int32_t)(ux), xb + (int32_t)(-uy), yb + (int32_t)(ux), c);
            line(xb, yb, xb - (int32_t)(ux * 6.0f - uy * 4.0f), yb - (int32_t)(uy * 6.0f + ux * 4.0f), c);
            line(xb, yb, xb - (int32_t)(ux * 6.0f + uy * 4.0f), yb - (int32_t)(uy * 6.0f - ux * 4.0f), c);
        }
        cv_disc(x0, y0, 3, mix(K_BG, K_ACC, 2 + q16(f * 0.6f)));   /* (where it was, fading too) */
    }
    fq_xy(en_chord_root, WK_R, &x, &y);           /* its root */
    cv_disc(x, y, 6, en_frozen ? K_FROST : mix(K_ACC, K_TEXT, q16(kg * 1.4f)));
    chord_now(nm);                                /* at the left: the chord, how it moves, the slots in order */
    if (text_w(&FONT_C, nm) <= 92)
        cv_text(8, 40, &FONT_C, nm, en_frozen ? K_FROST : mix(K_TEXT, K_ACC, 16 - q16(kg * 1.4f)));
    else
        cv_text(8, 44, &FONT_B, nm, en_frozen ? K_FROST : K_TEXT);
    if (loop && cnt) {
        char t[12] = "LOOP ";
        t[5] = (char)('1' + (en_prog_pos >= 0 ? en_prog_pos : 0)), t[6] = '/', t[7] = (char)('0' + cnt), t[8] = 0;
        cv_text(8, 66, &FONT_XS, t, K_DIM);
    } else {
        char t[12];
        caps(t, EN_WALK_NAME[(proj.par[P_PMODE] & 3) % EN_NWALK], sizeof t);
        cv_text(8, 66, &FONT_XS, t, K_DIM);
    }
    for (i = 0; i < EN_NPROG; i++) {              /* the slots, two columns of four: their chords, the one playing lit */
        const int32_t x = 8 + (i >> 2) * 46, y = 82 + (i & 3) * 14;   /* (clear of the notes' names) */
        const int on = loop && en_playing && i == en_prog_pos;
        char d[2], cn[16];
        d[0] = (char)('1' + i), d[1] = 0;
        if (on)
            cv_round(x - 2, y + 1, 44, 13, 3, K_PAD);
        cv_text(x, y, &FONT_XS, d, on ? K_BG : K_LINE);
        if (sr[i] >= 0) {
            const char *l = slot_label(i, cn);
            cv_text(x + 9, y, &FONT_XS, l, on ? K_BG : slot_is_walk(i) ? K_PAD : K_DIM);
        } else {
            cv_text(x + 9, y, &FONT_XS, "-", K_LINE);
        }
    }
}

static void tape_clock(uint32_t now)             /* each frame: from PLAY, a Set's next piece from its own start (before,
                                                  * kept only while the tape was seen: wrong if PLAY came elsewhere) */
{
    static uint32_t t0, last_b;
    static uint8_t was;
    const uint32_t b = en_bars / 16u;
    if ((en_playing && !was) || (en_playing && b < last_b))
        t0 = now;
    was = en_playing, last_b = b;
    if (en_playing)
        tp_shown = (now - t0) / 1000u;
}

/* (BLN-1, Ugo 2026-12-21) the Play pages' loop: a cell a step (lit where a note starts), the step playing in the
 * accent; red while recording, blinking armed */
static void draw_loop(void)
{
    const int n = en_syn_len ? en_syn_len : 32, y = 22, x0 = 12, w = 216;   /* (over the bars' tops, under the chord) */
    const int rec = en_syn_loop == EN_SL_REC || en_syn_loop == EN_SL_DUB || (en_syn_loop == EN_SL_ARMED && (plat_ms() / 125u) & 1u);
    int i;
    cv_round(x0 - 3, y - 3, w + 6, 18, 3, rec ? K_FROST : K_PANEL);
    cv_round(x0 - 1, y - 1, w + 2, 14, 2, K_BG);
    for (i = 0; i < n; i++) {
        const int x = x0 + i * w / n, cw = (i + 1) * w / n - i * w / n - (n > 32 ? 0 : 1);
        const int on = en_syn_steps[i >> 3] >> (i & 7) & 1;
        const uint16_t c = en_syn_loop != EN_SL_ARMED && i == en_syn_step ? K_ACC : on ? K_TEXT : (i & 3) ? K_PANEL : K_LINE;
        cv_round(x, y + 1, cw > 1 ? cw : 1, 10, 0, c);
    }
}

static void draw_main(void)
{
    uint32_t now = plat_ms(), h = hash(2166136261u, (uint32_t)en_frozen << 16 | proj.piece << 24 | (uint32_t)en_playing << 17), i;
    static uint8_t moving;
    en_view_layer = (uint8_t)(scr_layer(ui.view) + 1);   /* (the scope and spectrum: this page's layer, or the whole) */
    meter_take(now);                             /* (the meters too, and the clip light) */
    wk_root_seen(now);                           /* (the Walk page's arrow: the root's changes, on any page) */
    if (ui.frame % 3u)                           /* 20 frames a second is plenty */
        return;
    if (ui.view == V_PAT || ui.view == V_STEP) {   /* the Pattern page: the steps (format 38: a step's held, the same) */
        h = hash(hash(0x50415454u, ui.lane | (uint32_t)proj.par[P_DMODE] << 4 | (uint32_t)en_drum_pos[0] << 8 |
                      (uint32_t)(ui.view == V_STEP ? ui.step_key : 0u) << 16 | (uint32_t)pat_bar() << 24 |
                      (uint32_t)en_dbar << 28), en_playing);
        for (i = 0; i < EN_NDRUM; i++)
            h = hash(hash(h, lane_steps((int)i)), (uint32_t)(uint16_t)proj.par[P_DACC0 + i] | (uint32_t)proj.par[P_DCH0 + i] << 16);
        for (i = 0; i <= EN_DSTEP_W; i++)        /* (the lanes' sounds and the steps' own) */
            h = hash(h, (uint32_t)(uint16_t)proj.par[P_DSND + i]);
        h = hash(h, (uint32_t)oct_ring_on(now) | (uint32_t)big_on(now) << 8);
        if (h != ui.sig[1] || oct_ring_on(now) || big_on(now)) {
            ui.sig[1] = h;
            main_begin(K_BG);
            draw_pattern();
            draw_oct(now);
            draw_big(now);
            cv_blit(0, MAIN_Y);
        }
        return;
    }
    if (ui.view == V_CHORDS) {                   /* the Chords page: the slots */
        h = hash(hash(0x43484F52u, ui.slot | (uint32_t)proj.par[P_PMODE] << 4), (uint32_t)en_prog_pos + 1u);
        for (i = 0; i < EN_NPROG; i++)
            h = hash(h, (uint32_t)proj.par[P_CR0 + i] | (uint32_t)proj.par[P_CQ0 + i] << 4 | (uint32_t)proj.par[P_CX0 + i] << 8);
        if (h != ui.sig[1] || big_on(now)) {
            ui.sig[1] = h;
            main_begin(K_BG);
            draw_slots();
            draw_big(now);
            cv_blit(0, MAIN_Y);
        }
        return;
    }
    if (ui.view == V_SMODE) {                    /* (1.5.0, the user's) the Set page: the pieces by name */
        h = hash(setlist_sig(0x53455420u), (uint32_t)big_on(now));   /* (once more as the big ring goes: the list
                                                  * whole again) */
        if (h != ui.sig[1] || big_on(now)) {
            ui.sig[1] = h;
            main_begin(K_BG);
            draw_setlist();
            draw_big(now);
            cv_blit(0, MAIN_Y);
        }
        return;
    }
    if (ui.view == V_WALK) {                     /* (1.4.0) the Walk page: the circle of fifths, the slots' path */
        h = hash(hash(0x57414C4Bu, ui.slot | (uint32_t)proj.par[P_PMODE] << 4), (uint32_t)en_prog_pos + 1u);
        for (i = 0; i < EN_NPROG; i++)
            h = hash(h, (uint32_t)proj.par[P_CR0 + i] | (uint32_t)proj.par[P_CQ0 + i] << 4 | (uint32_t)proj.par[P_CX0 + i] << 8);
        h = hash(where_sig(h), (uint32_t)en_chord_root | (uint32_t)(en_drift * 96.0f) << 4 | (uint32_t)en_frozen << 12 |
                 (uint32_t)proj.par[P_ROOT] << 13 | (uint32_t)proj.par[P_MODE] << 17 | (uint32_t)proj.par[P_DRIFT] << 22);
        for (i = 0; i < EN_NPAD; i++)
            h = hash(h, en_chord[i]);
        if (h != ui.sig[1] || big_on(now) || (en_playing && en_drum_glow[0] > 0.01f) || walk_fading(now)) {   /* (the root
                                                  * white with the kick; the arrow fading) */
            ui.sig[1] = h;
            main_begin(K_BG);
            draw_walk();
            draw_where(now);
            draw_big(now);
            cv_blit(0, MAIN_Y);
        }
        return;
    }
    if (ui.view == V_PERF || ui.view == V_STRIP || ui.view == V_SIREN) {   /* (1.4.0) the Arrangement page: the meters */
        h = hash(where_sig(hash(desk_sig(), ui.view)), (uint32_t)card_on(now) | (uint32_t)big_on(now) << 1 |
                 (en_phrase_bar == 7 && en_change_next ? (now / 200u & 1u) << 2 : 0u) | (uint32_t)en_drift_bars(proj.par[P_DRIFT]) << 3);
        if (h != ui.sig[1] || big_on(now) || card_on(now)) {
            ui.sig[1] = h;
            main_begin(K_BG);
            draw_desk();
            draw_where(now);
            draw_big(now);
            draw_card(now);
            cv_blit(0, MAIN_Y);
        }
        return;
    }
    for (i = 0; i < EN_NPAD; i++)
        h = hash(h, en_chord[i]);
    for (i = 0; i < 6; i++)
        h = hash(h, en_lane[i] | (uint32_t)proj.par[i < 4 ? i : 0] << 16);
    h = hash(h, en_drum_pos[0]);                 /* (1.4.0: the duck meter gone; the lanes' meters at the left, their lit
                                                  * lengths; the pings' and the noise's rows) */
    h = hash(h, lm_sig());
    h = hash(hash(h, en_lane_png), en_nz_pat ^ (uint32_t)(en_nz_step >> 4) << 31 ^ (uint32_t)proj.par[P_CRACKLE] << 24);
    h = hash(h, (uint32_t)(en_prog_pos + 1) << 12);
    h = hash(h, (uint32_t)(en_drift * 40.0f) | en_section << 8 | (uint32_t)en_phrase_bar << 12 | (uint32_t)ui.perf << 16 | ui.solo << 20 |
                (uint32_t)ui.lock << 28);
    for (i = 0; i < EN_NLOOP; i++)
        h = hash(h, (uint32_t)q16(en_loop_glow[i]) | (uint32_t)en_loop_pos[i] << 8);
    for (i = 0; i < EN_NDRUM; i++)
        h = hash(h, (uint32_t)q16(en_drum_glow[i]));
    h = hash(h, ui.view | (uint32_t)oct_ring_on(now) << 8 | (uint32_t)strip_part << 12);
    if (lfo_page(ui.view))                       /* (the LFO pages: the trace, a sixteenth at a time) */
        h = hash(h, en_lfo_w);
    if (glide_page(ui.view)) {                   /* (format 41: the glide pages, their knobs and the knob as heard) */
        const int k = ui.view == V_NGLIDE;
        for (i = 0; i < 4; i++)
            h = hash(h, (uint32_t)proj.par[(k ? P_NGTGT : P_CGTGT) + i] + 64u);
        h = hash(h, (uint32_t)proj.par[en_glide_par(k, proj.par[k ? P_NGTGT : P_CGTGT])] + 64u);
        h = hash(h, (uint32_t)(int32_t)(en_glide_o[k] * 4.0f) + 512u);
        if (glide_wander(ui.view)) {             /* (a Wander's: where it is between its places, a pixel's worth) */
            float w4[4], ph;
            en_glide_walk(k, w4, &ph);
            h = hash(h, (uint32_t)(ph * 78.0f) | (uint32_t)(int32_t)(w4[3] * 64.0f) << 8 | (uint32_t)en_playing << 20);
        }
    }
    h = hash(h, (uint32_t)en_song_ph | en_song_be << 4 | (uint32_t)(proj.par[P_SINTRO] | proj.par[P_SMAIN] << 5 |
                                                                     proj.par[P_SOUTRO] << 12 | proj.par[P_SKIND] << 17 |
                                                                     proj.par[P_SMODE] << 18) << 4);   /* (1.4.0: the
                                                  * song line, the Song pages) */
    h = hash(h, en_bars / 16u);                  /* (their playhead, a bar at a time) */
    if (ui.view == V_SETUP) {                    /* (1.4.0: the audio's stages, every ~2 s) */
        uint32_t pk[PLAT_NPROF], mn[PLAT_NPROF], k;
        plat_prof(pk, mn);
        for (k = 0; k < PLAT_NPROF; k++)
            h = hash(h, pk[k] ^ mn[k] << 16);
    }
    if (parent_of(ui.view) >= 0) {               /* a sound or FM page: redrawn as its values move */
        for (i = 0; i < 4; i++)
            h = hash(h, (uint32_t)(knob_get(vknob(ui.view, i)) + 64));   /* (1.4.0: K_NONE's too, no parameter) */
        h = hash(h, (uint32_t)proj.par[view_voice(ui.view)] | (uint32_t)proj.par[P_DECAY] << 8 | (uint32_t)proj.par[P_GROOVE] << 16 |
                    (uint32_t)(proj.par[P_CLDEST] | proj.par[P_NLDEST] << 2) << 24);   /* (1.4.0: the LFO pages'
                                                  * Destinations) */
    }
    h = hash(h, (uint32_t)card_on(now) | (en_phrase_bar == 7 && en_change_next ? (now / 200u & 1u) << 1 : 0u) |
                (uint32_t)big_on(now) << 2);     /* (once more as the big ring goes: the picture whole again) */
    if (h == ui.sig[1] && !moving && !oct_ring_on(now) && !card_on(now) && !big_on(now))
        return;                                  /* (1.5.0, the user's: the big ring drawn while it's up, though
                                                  * nothing else moves: stopped, the Key page's Tempo and Swing, a
                                                  * knob the picture doesn't show, had none) */
    ui.sig[1] = h;
    main_begin(K_BG);
    if (ui.view >= V_CFM && ui.view <= V_BFM) {  /* an FM page: the algorithm */
        draw_alg(layer_of(ui.view));
        moving = 0;
    } else if (ui.view == V_CFILT) {            /* (format 36) the Chord filter page: the stab's filter envelope */
        draw_cfilt();
        moving = 0;
    } else if (lfo_page(ui.view)) {              /* (1.4.0) an LFO page: its path */
        draw_lfo(ui.view == V_NLFO);
        moving = 0;
    } else if (glide_page(ui.view)) {            /* (format 41) a glide page: its path across the song */
        draw_glide(ui.view == V_NGLIDE);
        moving = 0;
    } else {                                     /* (BLN-1, Ugo's 2026-12-16) the spectrum, always: ALGORITHM no longer
                                                  * picks the view (the ripples, the scope, the tape gone) */
        draw_spec();
        if (syn_page(ui.view) && en_syn_loop != EN_SL_EMPTY)
            draw_loop();                         /* (BLN-1: the Play pages' loop, under the spectrum) */
        moving = 1;
    }
    const int named = (parent_of(ui.view) < 0 || scr_layer(ui.view) >= 0) && !lfo_page(ui.view) && !glide_page(ui.view);   /* (a sound page:
                                                  * as its layer's; the LFO pages: the trace there) */
    static char ch_last[16];
    static uint32_t ch_t;
    char nm[16];
    uint32_t ch_age;
    uint16_t ch_c;
    chord_now(nm);
    if (!str_begins(nm, ch_last) || !str_begins(ch_last, nm)) {                   /* (1.3.0) a new chord: it comes in big and teal, then settles */
        if (ch_last[0])
            ch_t = now | 1u;
        if (card_on(now) && str_begins(ui.card_head, "NEXT CHORD") && now < ui.card_until)
            ui.card_until = now - CARD_FADE;     /* (the next chord's card gone at once, for it) */
        memcpy(ch_last, nm, sizeof ch_last);
    }
    ch_age = ch_t ? now - ch_t : 1000u;
    ch_c = en_frozen ? K_FROST : ch_age < 900u ? mix(K_ACC, K_TEXT, (int)(ch_age * 16u / 900u)) : K_TEXT;
    if (!en_frozen && ch_age >= 900u) {          /* (1.4.0, the user's: the kick, on every page that names the chord:
                                                  * its name a soft grey, white with each kick, as strong as it is) */
        const float kg = en_playing ? en_drum_glow[0] : 0.0f;
        ch_c = mix(K_DIM, K_TEXT, q16(kg * 1.4f));
        if (kg > 0.01f)
            moving = 1;
    }
    if (ch_age < 900u)
        moving = 1;
    if (named) {                                 /* the chord: over the spectrum, small */
        text_c(CX, MAIN_SHIFT + 1, &FONT_S, nm, ch_c);   /* (where it was: the canvas's top) */
    } else if (named) {                          /* the chord, in the middle */
        if ((ch_age < 200u || (ch_age >= 400u && ch_age < 600u)) && text_w(&FONT_L, nm) <= 96) {   /* (big, small, big,
                                                                                         * small: a ping-pong) */
            int32_t w = text_w(&FONT_L, nm);
            cv_round(CX - w / 2 - 4, CY - 15, w + 8, 30, 6, K_BG);
            text_c(CX, CY - 16, &FONT_L, nm, ch_c);
        } else if (text_w(&FONT_C, nm) <= 66) {  /* (the bigger face, the rings behind it; a long name, smaller) */
            int32_t w = text_w(&FONT_C, nm);
            cv_round(CX - w / 2 - 3, CY - 9, w + 6, 19, 5, K_BG);
            text_c(CX, CY - 11, &FONT_C, nm, ch_c);
        } else if (text_w(&FONT_B, nm) <= 72) {
            int32_t w = text_w(&FONT_B, nm);
            cv_round(CX - w / 2 - 3, CY - 7, w + 6, 15, 4, K_BG);
            text_c(CX, CY - 8, &FONT_B, nm, ch_c);
        }
        else
            text_c(CX, CY - 6, &FONT_XS, nm, ch_c);
        if ((proj.par[P_PMODE] & EN_PLOOP) && en_prog_pos >= 0 && prog_count()) {   /* Loop: where it is ("2/4") */
            char t[8];
            t[0] = (char)('1' + en_prog_pos), t[1] = '/', t[2] = (char)('0' + prog_count()), t[3] = 0;
            text_c(CX, CY + 11, &FONT_XS, t, K_DIM);
        }
    }
    draw_where(now);
    draw_lanes();
    if (ui.view == V_SETUP) {                    /* (1.4.0) Setup: the CPU's clock, measured, and its registers */
        static const char HX[] = "0123456789ABCDEF";
        uint32_t r[3], m = plat_clock_mhz(), i, j, k = 0;
        char t[40];
        plat_clock_regs(r);
        const int stock = r[0] == 6u && r[1] == 0x0940022Bu && r[2] == 0x0750310Cu;   /* (M-VAVE's bootloader's: 360 MHz) */
        if (m) {                                 /* (measured, if the core's cycle counter runs: it doesn't on the
                                                  * user's FM-1) */
            itoa_u(m, t);
            for (k = 0; t[k]; k++)
                ;
            t[k++] = ' ', t[k++] = 'M', t[k++] = 'H', t[k++] = 'z', t[k] = 0;
        } else {                                 /* (else from the registers: the stock words, or not) */
            const char *w = stock ? "360 MHz (stock)" : "OTHER";
            for (k = 0; w[k]; k++)
                t[k] = w[k];
            t[k] = 0;
        }
        /* (the user's: the lines over the moving picture hard to read; the picture kept, it's part of the load) a
         * see-through panel under them, the picture a fifth through */
        cv_shade(4, MAIN_SHIFT + 1, text_w(&FONT_XS, "PEAK 9.9 DRN9.9 BAS9.9 PNG9.9 DRM9.9") + 8, 72, 5, 13u, K_BG);
        cv_text(8, MAIN_SHIFT + 4, &FONT_XS, "CLOCK", K_DIM);
        cv_text(48, MAIN_SHIFT + 4, &FONT_XS, t, (m ? m >= 350u : stock) ? K_PAD : K_CLAP);
        k = 0;
        for (i = 0; i < 3; i++) {
            for (j = 0; j < 8; j++)
                t[k++] = HX[r[i] >> (28u - 4u * j) & 15u];
            t[k++] = ' ';
        }
        t[k - 1] = 0;
        cv_text(8, MAIN_SHIFT + 18, &FONT_XS, t, mix(K_BG, K_DIM, 12));
        cv_text(8, MAIN_SHIFT + 32, &FONT_XS, "BUILD " EN_BUILD, mix(K_BG, K_DIM, 12));   /* (which build runs) */
        {   /* (1.4.0, the FM-1's peaks) the audio's time by stage, in ms: the heaviest block of the last ~2 s and the
             * window's mean, each its total and its four biggest stages */
            static const char *const SN[PLAT_NPROF] = {"DRN", "CTL", "FAD", "STB", "BAS", "PNG", "WID", "DRM", "NOI",
                                                       "FX", "RMB", "MIX", "EVT"};
            uint32_t pk[PLAT_NPROF], mn[PLAT_NPROF], *v, row;
            plat_prof(pk, mn);
            for (row = 0; row < 2; row++) {
                uint32_t tot = 0, used = 0, n;
                v = row ? mn : pk;
                for (i = 0; i < PLAT_NPROF; i++)
                    tot += v[i];
                k = 0;
                {
                    const char *h = row ? "MEAN " : "PEAK ";
                    for (j = 0; h[j]; j++)
                        t[k++] = h[j];
                }
                for (n = 0; n < 5; n++) {        /* (the total first, then the four biggest) */
                    uint32_t x = tot, b = 0, best = PLAT_NPROF;
                    if (n) {
                        for (i = 0; i < PLAT_NPROF; i++)
                            if (!(used >> i & 1u) && v[i] >= b)
                                b = v[i], best = i;
                        if (best == PLAT_NPROF || !b)
                            break;
                        used |= 1u << best;
                        x = b;
                        for (j = 0; SN[best][j]; j++)
                            t[k++] = SN[best][j];
                    }
                    x = (x + 50u) / 100u;        /* (tenths of a ms) */
                    t[k++] = (char)('0' + x / 10u % 10u);
                    t[k++] = '.';
                    t[k++] = (char)('0' + x % 10u);
                    t[k++] = ' ';
                    if (k > 34)
                        break;
                }
                t[k ? k - 1 : 0] = 0;
                cv_text(8, MAIN_SHIFT + 46 + 14 * (int32_t)row, &FONT_XS, t, K_DIM);
            }
        }
    }
    draw_oct(now);
    draw_big(now);
    draw_card(now);
    cv_blit(0, MAIN_Y);
}

/* the knob strip (X0X's): a rule with the page's name and five page dots at its right end; under
 * it a cell a knob: its name, a ring (or pips, for a switch of a few positions), the value. The
 * knob being turned is drawn on a tint. Only redrawn when what it shows changes (the rings cost a
 * square root and an arctangent per pixel). */
static int ride_on_knob(int k, float *at)        /* a strip's knob the mixer is riding: where it is now (knob units) */
{
    int w;
    if (ui.view != V_STRIP || strip_part >= SP_SYN)   /* (format 30: the rides Drift's, the moves the Mixer's; BLN-1: the
                                                  * synth's and the EQ's knobs, no parameters, none) */
        return 0;
    for (w = 0; w < 3; w++)
        if (STRIP_PAR[strip_part][w] == k) {
            float v = (float)proj.par[k], ga, gb, gn;
            if (glide_on_knob(k, &ga, &gb, &gn))   /* (format 41: a glide on it too, the chord's or the noise's
                                                  * Level, the noise's Filter: the ride from where the glide has it) */
                v = gn;
            *at = fm_clampf(ride_knob(strip_part, w, v), 0.0f, 100.0f);
            return fm_fabsf(*at - v) >= 0.5f;
        }
    return 0;
}
/* (1.4.0, the user's: the knobs without their numbers; then the room they freed used) the strip's geometry: a ring's
 * centre, radius and thickness (16 and 5, filling the strip where the numbers were; 14 and 4.2 before, 12 and 3.4 at
 * first), the names' line, the numbers' peek as a page opens and its fade */
#define KNB_CY 46
#define KNB_R 16
#define KNB_TH 5.0f
#define KNB_NAME_Y 13
#define KNB_FADE 300u
static int text_is_number(const char *t)         /* a value that's a number alone ("55", "+20", "-5", "100%"): the ring
                                                  * says it; a word or a unit kept ("Wander", "64 bars", "LP 800 Hz") */
{
    int n = 0;
    for (; *t; t++, n++)
        if (!((*t >= '0' && *t <= '9') || *t == '+' || *t == '-' || *t == '%' || *t == '.'))
            return 0;
    return n > 0;
}
static int text_has_digit(const char *t)
{
    for (; *t; t++)
        if (*t >= '0' && *t <= '9')
            return 1;
    return 0;
}
/* (1.4.0, the user's) the three kinds of knob, each drawn for what it is: a ring alone (a number: its peek inside it),
 * a ring with its unit inside (the strip's Filter's "LP 2.6k", the song's "32 bars", the Feedback's seconds), or a
 * selector (a word: the word large where the ring would be, a dot an option under it). A selector: a few positions
 * (under ten: the old switches, the Slot, the LFO's rate, Change), or named values (a voice, the Root, the Mode);
 * judged by the knob's ends, not its value now (the Filter's "Off" at 0 stays a unit) */
enum { KK_RING, KK_UNIT, KK_SEL };
static void knob_text(int k, char *b);
static int vary_trim(int k)                      /* (format 29: a layer's Vary trim; 30: an LFO's Trim) */
{
    return k == P_CVARY || (k >= P_PVARY && k <= P_NVARY) || k == P_CLTRIM || k == P_NLTRIM;
}
static int knob_kind(int k, int lo, int hi)
{
    char a[16], z[16];
    if (k == K_CPU || vary_trim(k) || (k >= K_EQLO && k <= K_EQHI))   /* (a layer's Vary trim: a centred ring, Hold
                                                  * its far left; the EQ's: Kill its far left) */
        return KK_RING;
    if (hi - lo < 10)
        return KK_SEL;
    if (k < P_NPARAMS) {
        en_param_text(k, lo, a);
        en_param_text(k, hi, z);
        if (!text_has_digit(a) && !text_has_digit(z))
            return KK_SEL;
        return text_is_number(a) && text_is_number(z) ? KK_RING : KK_UNIT;
    }
    knob_text(k, a);
    return !text_has_digit(a) ? KK_SEL : text_is_number(a) ? KK_RING : KK_UNIT;
}
static void knob_label(int32_t cx, const char *t, uint16_t c)   /* a knob's name: a size up where it fits its cell */
{
    text_c(cx, KNB_NAME_Y, text_w(&FONT_S, t) <= 56 ? &FONT_S : &FONT_XS, t, c);
}
static const felucca_font_t *knob_font(const char *t, int32_t w)   /* the biggest face that fits w */
{
    return text_w(&FONT_B, t) <= w ? &FONT_B : text_w(&FONT_S, t) <= w ? &FONT_S : &FONT_XS;
}
static void draw_knobs(void)
{
    uint32_t h = hash(2166136261u, ui.view | (uint32_t)ui.touched << 8), i;
    int peek;
    if (view_voice(ui.view) >= 0)
        h = hash(h, (uint32_t)proj.par[view_voice(ui.view)]);
    if (ui.view == V_PAT || ui.view == V_STEP)   /* (format 38: the lane's sound, its name) */
        h = hash(h, (uint32_t)proj.par[P_DSND] | (uint32_t)ui.lane << 16 | (uint32_t)ui.step_key << 20);
    if (ui.view == V_CHORDS || ui.view == V_WALK)
        h = hash(h, (uint32_t)proj.par[P_PMODE]);
    if (noise_page(ui.view))
        h = hash(h, (uint32_t)proj.par[P_NCHAR]);
    h = hash(h, (uint32_t)proj.par[P_CLDEST] | (uint32_t)proj.par[P_NLDEST] << 4);   /* (1.4.0: the LFOs' knobs, and the
                                                  * LFO pages' rule) */
    if (glide_page(ui.view))                     /* (format 41: the glide pages' rule, their greyed knobs) */
        h = hash(h, (uint32_t)proj.par[P_CGTGT] | (uint32_t)proj.par[P_NGTGT] << 4 | (uint32_t)proj.par[P_SMODE] << 8);
    if (ui.view == V_STRIP)
        h = hash(h, strip_part);
    if (ui.view == V_SIREN)
        h = hash(h, sir_page);
    if (ui.view == V_PERF)                       /* (BLN-1: the EQ's tag on the rule) */
        h = hash(h, (uint32_t)(ui.eq[0] | ui.eq[1] | ui.eq[2]) & 0xFFu);
    if (ui.view == V_SMODE) {                    /* (1.5.0) Load: the sets stored, grey while playing */
        h = hash(h, load_mask() | (uint32_t)en_playing << 8 | (uint32_t)ui.ld << 9);
    }
    int now_touch = plat_ms() < ui.touch_until;
    for (i = 0; i < 4; i++) {
        h = hash(h, (uint32_t)knob_get(vknob(ui.view, i)));
        float ln, lr;
        if (lfo_on_knob(vknob(ui.view, i), &ln, &lr))   /* (an LFO moving its knob: redrawn as it moves) */
            h = hash(h, (uint32_t)(int32_t)(ln * 440.0f) ^ (uint32_t)(int32_t)(lr * 440.0f) << 12);
        if (ride_on_knob(vknob(ui.view, i), &ln))   /* (the dub mixer riding it: the same) */
            h = hash(h, (uint32_t)(int32_t)(ln * 4.0f));
        {   /* (format 41: a glide on it, its band and where it is: the same) */
            float ga, gb, gn;
            if (glide_on_knob(vknob(ui.view, i), &ga, &gb, &gn))
                h = hash(h, (uint32_t)(int32_t)(gn * 4.0f) ^ (uint32_t)(int32_t)(ga * 4.0f) << 11 ^
                            (uint32_t)(int32_t)(gb * 4.0f) << 21 ^ (uint32_t)en_playing << 31);
        }
    }
    {   /* (1.4.0) the numbers' peek: 16 shown, fading over its last KNB_FADE ms, 0 gone; always with Setup's Values */
        const uint32_t now = plat_ms();
        peek = (proj.values & 1u) ? 16 : now >= ui.peek_until ? 0 : ui.peek_until - now >= KNB_FADE ? 16
             : (int)((ui.peek_until - now) * 16u / KNB_FADE);
    }
    h = hash(h, (uint32_t)now_touch | (uint32_t)peek << 4);
    if (h == ui.sig[2])
        return;
    ui.sig[2] = h;
    cv_begin(240, KNB_H, K_BG);
    {   /* the rule (1.4.0, the user's): at its left, where you are: the page's name in the accent and its place in
         * grey ("CHORD VOICE 2/4"); at its right, the page's voice (the kit, the noise's character, the walk, the
         * LFO's destination; the Set page's set: its list's title); always (the user's: a knob's help
         * line is the big ring's, in the middle) */
        char t[PROJ_NAME + 1], pn[20];
        int32_t xl, xr = 234;
        int n, m;
        caps(pn, view_name(ui.view), sizeof pn);
        t[0] = 0;
        if (view_voice(ui.view) >= 0 || ui.view == V_CHORDS || noise_page(ui.view)) {   /* a layer's page: its voice; the
                                                  * Chords page: the walk's; Noise: its character */
            char vn[12];
            if (ui.view == V_CHORDS || noise_page(ui.view) || ui.view == V_CLFO || ui.view == V_CGLIDE) {
                const char *w = ui.view == V_CLFO ? EN_CLDEST_NAME[proj.par[P_CLDEST] % EN_NCLDEST]
                              : ui.view == V_NLFO ? EN_NLDEST_NAME[proj.par[P_NLDEST] % EN_NNLDEST]
                              : ui.view == V_CGLIDE ? EN_CGT_NAME[proj.par[P_CGTGT] % EN_NCGT]   /* (format 41) */
                              : ui.view == V_NGLIDE ? EN_NGT_NAME[proj.par[P_NGTGT] % EN_NNGT]
                              : ui.view != V_CHORDS ? EN_NCHAR_NAME[proj.par[P_NCHAR] % EN_NNCHAR]
                                                    : EN_WALK_NAME[(proj.par[P_PMODE] & 3) % EN_NWALK];
                int j = 0;
                if (lfo_page(ui.view) || glide_page(ui.view))   /* (1.4.0: ALGORITHM's there, the LFO's Destination: "TO
                                                  * RESO", "TO AIR") */
                    vn[j++] = 'T', vn[j++] = 'o', vn[j++] = ' ';
                for (; j < 11 && *w; j++)
                    vn[j] = *w++;
                vn[j] = 0;
            } else if (ui.view == V_PAT || ui.view == V_STEP) {   /* (format 38: the lane's sound, ALGORITHM's) */
                const char *w = EN_KIT_NAME[en_dlane_kit(proj.par, ui.lane)];
                int j;
                for (j = 0; j < 11 && *w; j++)
                    vn[j] = *w++;
                vn[j] = 0;
            } else {
                en_param_text(view_voice(ui.view), proj.par[view_voice(ui.view)], vn);
            }
            caps(t, vn, sizeof t);
        }
        if (ui.view == V_SIREN) {                /* (format 34, the user's: "SIREN · WAIL", the dot drawn: the font has
                                                  * none) */
            caps(pn, EN_SIR_NAME[sir_page % EN_NSIR], sizeof pn);
            xl = cv_text(6, 1, &FONT_XS, en_sir_user(sir_page) ? "SOUND KEY" : "SIREN", K_ACC);   /* (BLN-1: U1-U3's) */
            cv_rect(xl + 3, 6, 2, 2, K_ACC);
            xl = cv_text(xl + 8, 1, &FONT_XS, pn, K_ACC) + 5;
            cv_rect(xl, 7, 234 - xl, 1, K_LINE);
        } else {
            xl = cv_text(6, 1, &FONT_XS, pn, K_ACC);   /* (1.4.0, the user's: 2 px more above and below) */
            page_pos(ui.view, &n, &m);
            if (m > 1) {
                char d[6];
                d[0] = (char)('0' + n), d[1] = '/', d[2] = (char)('0' + m), d[3] = 0;
                xl = cv_text(xl + 5, 1, &FONT_XS, d, K_DIM);
            }
            xl += 5;
            if (ui.view == V_PERF && (ui.eq[0] | ui.eq[1] | ui.eq[2])) {   /* (BLN-1, Ugo's: the master EQ off flat,
                                                  * white 8's: a tag at the rule's right, a kill not forgotten) */
                const int32_t tw = text_w(&FONT_XS, "EQ");
                xr = 234 - tw - 6;
                cv_round(xr, 1, tw + 6, 13, 2, K_PAD);
                cv_text(xr + 3, 1, &FONT_XS, "EQ", K_BG);
                xr -= 5;
            }
            if (t[0]) {                           /* (the voice at the right, if it fits: else left out) */
                const int32_t tw = text_w(&FONT_XS, t);
                if (234 - tw - 10 >= xl) {
                    xr = 234 - tw;
                    cv_text(xr, 1, &FONT_XS, t, K_DIM);
                    xr -= 5;
                }
            }
            if (xr > xl)
                cv_rect(xl, 7, xr - xl, 1, K_LINE);
        }
    }
    cv_oy = 4;                                   /* (the knobs under it 4 px lower: the strip 72 px, the rule's room) */
    for (i = 0; i < 4; i++) {
        const int off = fm_knob_off(ui.view, (int)i);   /* (a voice not FM: all grey; Ratio on two ops) */
        int k = vknob(ui.view, i), lo, hi, v, hot = now_touch && ui.touched == (int)i && !off, kind;
        int32_t x = (int32_t)i * 60, cx = x + 30;
        char t[16];
        static const uint16_t STC[NSTRIP] = {K_PAD, K_BELL, K_BASS, K_PULSE, K_TEXT, K_NOISE, K_SYN, K_PAD};   /* (a strip: its part's) */
        uint16_t bg = hot ? K_PANEL : K_BG, fill = off ? K_LINE : ui.view == V_STRIP ? STC[strip_part] : ui.view == V_SIREN ? K_FROST
                                                                                                   : hot ? K_ACC : K_PAD;
        if (k == K_NONE && klabel(ui.view, (int)i)[0]) {   /* (1.4.0: a knob to come: its name greyed, its ring empty) */
            caps(t, klabel(ui.view, (int)i), sizeof t);
            if (i)
                cv_rect(x, 16, 1, 50, K_LINE);
            knob_label(cx, t, K_LINE);
            arc_th(cx, KNB_CY, KNB_R, KNB_TH, 0.0f, mix(K_BG, K_LINE, 10), K_LINE, K_BG, 0);
            continue;
        }
        if (k == K_NONE)
            continue;
        if (i)
            cv_rect(x, 16, 1, 50, K_LINE);
        if (hot)
            cv_round(x + 3, 10, 54, 58, 6, K_PANEL);
        knob_range(k, &lo, &hi);
        v = off && !glide_page(ui.view) ? 0 : knob_get(k);   /* (format 41: a glide page's in Endless, greyed, its
                                                  * values as kept) */
        caps(t, klabel(ui.view, (int)i), sizeof t);
        knob_label(cx, t, off ? K_DIM : K_TEXT);   /* (1.4.0, the user's: the names brighter, a size up, 2 px lower) */
        if (off && k < P_NPARAMS && !glide_page(ui.view))
            en_param_text(k, 0, t);
        else
            knob_text(k, t);
        kind = k == K_LOAD || k == K_STORE ? KK_SEL : knob_kind(k, lo, hi);
        if (k == K_LOAD) {                       /* (the Set page's Load: the sets stored, "3 sets", and the eight numbers
                                                  * as dots under it: a stored one lit, the one chosen last its mark;
                                                  * grey while playing) */
            const uint32_t m = load_mask();
            int j;
            text_c(cx, KNB_CY - 12, knob_font(t, 56), t, off || !m ? K_DIM : hot ? K_ACC : K_TEXT);
            for (j = 0; j < (int)SXW_NSETS; j++) {
                const int32_t dx = cx - 21 + j * 6;
                if (ui.ld == j + 1 && (m >> j & 1u))
                    cv_round(dx - 2, KNB_CY + 9, 5, 5, 2, fill);
                else if (m >> j & 1u)
                    cv_rect(dx - 1, KNB_CY + 10, 3, 3, off ? K_LINE : K_DIM);
                else
                    cv_rect(dx, KNB_CY + 11, 1, 1, K_LINE);
            }
        } else if (k == K_STORE) {               /* (2026-11-23, the Set page's Store: the set it would store into,
                                                  * "Set 3", and the eight numbers as dots under it: a stored one lit,
                                                  * that one its mark; grey while playing) */
            const uint32_t m = load_mask();
            const int at = knob_get(k);
            int j;
            text_c(cx, KNB_CY - 12, knob_font(t, 56), t, off ? K_DIM : hot ? K_ACC : K_TEXT);
            for (j = 0; j < (int)SXW_NSETS; j++) {
                const int32_t dx = cx - 21 + j * 6;
                if (j == at)
                    cv_round(dx - 2, KNB_CY + 9, 5, 5, 2, off ? K_DIM : fill);
                else if (m >> j & 1u)
                    cv_rect(dx - 1, KNB_CY + 10, 3, 3, off ? K_LINE : K_DIM);
                else
                    cv_rect(dx, KNB_CY + 11, 1, 1, K_LINE);
            }
        } else if (kind == KK_SEL) {             /* a selector: the word large, where a ring would be; its options as dots
                                                  * under it (a thin bar with its place, past twelve) */
            const int n = hi - lo + 1, at = v - lo;
            const felucca_font_t *f = knob_font(t, 56);
            text_c(cx, KNB_CY - (f == &FONT_XS ? 10 : 12), f, t, off ? K_DIM : hot ? K_ACC : K_TEXT);
            if (n <= 12) {
                const int32_t gap = n > 8 ? 4 : 6, w0 = (n - 1) * gap;
                int j;
                for (j = 0; j < n; j++) {
                    const int32_t dx = cx - w0 / 2 + j * gap;
                    if (j == at)
                        cv_round(dx - 2, KNB_CY + 9, 5, 5, 2, fill);
                    else
                        cv_rect(dx, KNB_CY + 11, 1, 1, K_DIM);
                }
            } else {
                const int32_t w0 = 40, px = cx - w0 / 2 + (n > 1 ? at * (w0 - 4) / (n - 1) : 0);
                cv_rect(cx - w0 / 2, KNB_CY + 11, w0, 1, K_LINE);
                cv_round(px, KNB_CY + 9, 5, 5, 2, fill);
            }
        } else {
            float nw, rr;
            float ra;
            float ga, gb, gn;
            const int lfo_on = lfo_on_knob(k, &nw, &rr) && !off, ride = !lfo_on && ride_on_knob(k, &ra) && hi > lo,   /* (an
                                                  * LFO on it: its dot the one; the dub mixer riding it, as alike) */
                      glide = !off && hi > lo && glide_on_knob(k, &ga, &gb, &gn);   /* (format 41: a glide on it) */
            if (lo < 0 && lo == -hi)             /* (a centred knob: its 0 marked over the ring's top) */
                cv_rect(cx, KNB_CY - KNB_R - 3, 1, 2, K_DIM);
            arc_th(cx, KNB_CY, KNB_R, KNB_TH, hi > lo ? (float)(v - lo) / (float)(hi - lo) : 0.0f, K_LINE, fill, bg,
                   centred(k, lo, hi) | (lfo_on || ride || glide ? 2 : 0));
            arc_org = 0.5f;
            if (glide) {                         /* (format 41, the user's, 2026-11-26) the glide on it, as an LFO's: the
                                                  * band it moves in (a Wander's reach either way; Rise and Fall from the
                                                  * piece's value to the end value) a brighter teal, a dot where it is
                                                  * now. With an LFO or a ride on it as well (they add): the band
                                                  * dimmer, no dot of its own; theirs ride on it from where the glide
                                                  * has it, their dot what's heard */
                const float s = 1.0f / (float)(hi - lo);
                const uint16_t col = mix(fill, K_TEXT, lfo_on || ride ? 6 : 11);
                arc_span_w(cx, KNB_CY, KNB_R, (ga - (float)lo) * s, (gb - (float)lo) * s, (gn - (float)lo) * s, col,
                           en_playing ? K_TEXT : col, lfo_on || ride ? 2 : 0);
            }
            if (ride) {                          /* (1.4.0, the user's: the dub mixer) from the knob's value to where the
                                                  * ride has it now, a dot there (the LFO's look) */
                const float c = glide ? (gn - (float)lo) / (float)(hi - lo) : (float)(v - lo) / (float)(hi - lo),
                            r = (ra - (float)lo) / (float)(hi - lo);
                /* (the user's: brighter and thicker, a ride of a few dB read at a glance: the band near white, over 3
                 * px outside the ring and inside it, the dot bigger on a dark rim) */
                arc_span_w(cx, KNB_CY, KNB_R, fm_minf(c, r), fm_maxf(c, r), r, mix(fill, K_TEXT, 14), K_TEXT, 1);
            }
            if (lfo_on) {   /* (1.4.0, the user's) the chord's LFO and drift on it (its Destination's knob):
                                                  * their reach a brighter teal, a dot where it is now (the Cutoff a
                                                  * step of 0.055 octave; Reso and Colour as far along theirs) */
                const float c = glide ? (gn - (float)lo) / (float)(hi - lo) : (float)(v - lo) / (float)(hi - lo);
                arc_span(cx, KNB_CY, KNB_R, c - rr, c + rr, c + nw, mix(fill, K_TEXT, 11), en_playing ? K_TEXT : mix(fill, K_TEXT, 11));
            }
            if (vary_trim(k))                    /* (1.4.0, format 29: a Vary trim's far left, Hold, marked) */
                arc_mark_th(cx, KNB_CY, KNB_R, KNB_TH, 0.0f, K_TEXT);
            if (!off)                            /* (format 31: a knob's zones, its ring in segments: Motion's) */
                arc_zones_th(cx, KNB_CY, KNB_R, KNB_TH, k, v, mix(K_LINE, fill, 3), bg);
            {   /* (1.4.0, the user's) inside the ring: a unit's value always, small ("LP 2.6k", "32 bars"); a number only
                 * a moment as the page opens (or always, Setup's Values), as big as fits */
                const int32_t in = 2 * (KNB_R - (int32_t)KNB_TH) - 2;
                const int f = kind == KK_UNIT || (vary_trim(k) && v <= lo) ? 16 : peek;   /* (Hold: said always) */
                if (f > 0) {
                    const felucca_font_t *fn = kind == KK_UNIT ? &FONT_XS : knob_font(t, in);
                    if (kind == KK_UNIT && (text_w(&FONT_XS, t) > in + 6 || k == P_KPUNCH)) {   /* (too wide: the
                                                  * unit's word dropped, the figure kept: "LP 2.6k" as "2.6k", "32 bars"
                                                  * as "32"; the user's, beta4: Punch's Soft ms always the figure alone,
                                                  * "9 ms" and "12" side by side looked odd; the big ring says ms) */
                        char *sp = t;
                        while (*sp && *sp != ' ')
                            sp++;
                        if (*sp == ' ' && sp == t + 2 && t[0] >= 'A' && t[0] <= 'Z') {   /* ("LP 2.6k": the figure) */
                            char *d = t, *q = sp + 1;
                            while ((*d++ = *q++))
                                ;
                        } else if (*sp == ' ') {     /* ("32 bars": the figure alone) */
                            *sp = 0;
                        }
                    }
                    text_c(cx, KNB_CY - (fn == &FONT_XS ? 8 : 9), fn, t, mix(K_BG, off ? K_DIM : hot ? K_ACC : K_TEXT, f));
                }
            }
        }
    }
    cv_blit(0, KNB_Y);
}

static void leds(void)
{
    uint32_t b = 0, k = 0, i, ap = pool_abs();
    if (VIEW_BTN[page_of(ui.view)] != B_NONE && ((parent_of(ui.view) < 0 && ui.view != V_KEY && ui.view != V_ESND &&
                                                  (!noise_page(ui.view) || ui.view == V_NSND)) || (plat_ms() / 300u) & 1u))
        b |= 1u << VIEW_BTN[page_of(ui.view)];   /* (a sound page, or Key: its button blinks) */
    if (en_playing)
        b |= 1u << B_PLAY;
    if (en_frozen)
        b |= 1u << B_REC;
    if ((ui.view == V_PAT || ui.view == V_STEP) && !ui.perf) {   /* the Pattern page: the lane's steps on
                                                  * the white keys */
        uint32_t p = lane_steps(ui.lane);
        for (i = 0; i < 16; i++)
            if (p >> i & 1u)
                k |= 1u << STEP_KEY[i];
    } else if (ui.view == V_CHORDS && !ui.perf) {   /* the Chords page: the slot's root (if it has one) */
        if (!slot_is_gap(ui.slot)) {
            int r = proj.par[P_CR0 + ui.slot], q, x;
            if (slot_is_walk(ui.slot))
                walk_written(ui.slot, &r, &q, &x);
            for (i = 0; i < NKEYS; i++)
                if ((5u + i) % 12u == (uint32_t)r)
                    k |= 1u << i;
        }
    } else if (syn_page(ui.view)) {              /* (BLN-1) the Play pages: SEL blinking, the chord's keys lit (Ugo's
                                                  * 2026-12-21: the notes of the chord playing now, following its
                                                  * changes; the scale lit nearly every white key), a key dark while
                                                  * held; REC the loop's: blinking fast armed, lit recording, blinking
                                                  * slowly looping */
        const uint32_t t = plat_ms();
        ap = 0;
        for (i = 0; i < EN_NPAD; i++)
            ap |= 1u << (en_chord[i] % 12u);
        if ((t / 500u) & 1u)
            b |= 1u << B_SEL;
        b &= ~(1u << B_REC);
        if ((en_syn_loop == EN_SL_ARMED && (t / 125u) & 1u) || en_syn_loop == EN_SL_REC || en_syn_loop == EN_SL_DUB ||
            (en_syn_loop == EN_SL_LOOP && (t / 500u) & 1u))
            b |= 1u << B_REC;
        for (i = 0; i < NKEYS; i++)
            if ((ap >> ((5u + i) % 12u) & 1u) && !(ui.syn_keys >> i & 1u))
                k |= 1u << i;
    } else if (ui.perf) {                        /* PERFORM: the layers heard, the solos, the moves (dark while held) */
        const int blink = (plat_ms() / 250u) & 1u;
        b |= 1u << B_SEL;
        for (i = 0; i < PERF_NP; i++)
            if (perf_sounds((int)i))
                k |= 1u << PERF_KEY[i];
        if (ui.strip_key != SP_EQ + 1)
            k |= 1u << PERF_EQKEY;               /* (BLN-1: white 8, the EQ: lit; dark held) */
        if (!ui.syn_mute && (!ui.solo || ui.solo & 1u))
            k |= 1u << PERF_SYNKEY;              /* (BLN-1: white 2, the synth: dark while muted, as a part) */
        for (i = 0; i < PERF_NM; i++)            /* ((step 7) a cue's held too) */
            if (!((ui.moves | cue.moves) & PERF_MBIT[i]))
                k |= 1u << PERF_KEY[PERF_NP + i];
        for (i = 0; i < PERF_NF; i++)
            if (!((ui.pfx | cue.fx) >> PERF_FX[i] & 1u))
                k |= 1u << PERF_KEY[PERF_F0 + i];
        for (i = 0; i < PERF_NB; i++)            /* (a throw: dark while held; a solo: blinking) */
            if (!((ui.moves | cue.moves) & PERF_BTHR[i]) && (!(ui.solo >> PERF_BPART[i] & 1u) || blink))
                k |= 1u << PERF_KEY[PERF_B0 + i];
        for (i = 0; i < PERF_NS; i++)            /* (BLN-1, a sound key: dark while it sounds, blinking while armed) */
            if (!(en_uk_on >> i & 1u) && (!(en_uk_armed >> i & 1u) || blink))
                k |= 1u << PERF_SKEY[i];
        for (i = 0; i < PERF_NMK; i++) {         /* (BLN-1, movements: a scene key lit; blinking armed or playing, dark the
                                                  * bar it lands) */
            const int st = ui.mv_key == i + 1 ? mkey_state() : 0;
            if (st == 0 || ((st == 1 || st == 2) && blink))
                k |= 1u << PERF_MKEY[i];
        }

    } else if (proj.leds) {
        for (i = 0; i < NKEYS; i++)
            if (ap >> ((5u + i) % 12u) & 1u)
                k |= 1u << i;
    }
    plat_glow(proj.leds == 1);
    plat_leds(b, k);
    mir.lb = b, mir.lk = k;
}

/* AUTOSAVE: a few seconds after a change, while resting and quiet, nothing touched (a flash erase
 * silences the audio for a moment: never while the garden grows; SAVE saves then) */
#define AUTOSAVE_QUIET 4000u
static void autosave(void)
{
    uint32_t now = plat_ms();
    if (en_playing || ui.btn || ui.keys || now - ui.act_t < AUTOSAVE_QUIET || en_pad_level > 0.01f)
        return;
    if (!ui.dirty) {                             /* (1.5.0) resting, saved: the frame store erases ahead, for saves while
                                                  * playing (nothing once two frames are ready) */
        project_idle();
        return;
    }
    if (project_save() == 0) {
        ui.dirty = 0;
        ui.saved_t = now;
    }
}

/* ------------------------------------------------------ screen reader --- */
/* The screen as text for a screen reader on the computer (announce.c; fm1-reader): a page once it settles,
 * with its knobs; a knob's value as it turns; the chord as it moves (queued: the
 * garden moves it by itself, every 20 s at the quickest); growing and resting from MIDI, and a MIDI clock
 * arriving or going; what a button did (say). WHERE (the reader asks, or it has just started listening) is
 * the whole screen in two: the page, its knobs and the header, then the garden (the chord, the scale).
 * Nothing is built while no reader listens. */
static struct {
    uint8_t view, ext, started;
    int16_t val[4];
    uint32_t chord;                            /* the chord's name, hashed */
} sp;
static char sp_buf[ANN_MAX + 1];
static uint32_t sp_n;
/* the chord names (en_chord_name's, after the root) in words: "m" and "M7" differ only in capitals, which
 * the words file ignores */
static const char *const CHORD_Q[][2] = {
    {"", "major"}, {"m", "minor"}, {"7", "7"}, {"M7", "major 7"}, {"m7", "minor 7"}, {"6", "6"},
    {"m6", "minor 6"}, {"add9", "add 9"}, {"madd9", "minor add 9"}, {"aug", "augmented"}, {"dim", "diminished"},
    {"dim7", "diminished 7"}, {"m7b5", "half diminished"}, {"mM7", "minor major 7"}, {"sus2", "suspended 2"},
    {"sus4", "suspended 4"}, {"7sus4", "7 suspended 4"}, {"5", "5"},
};
#define NCHORD_Q (sizeof CHORD_Q / sizeof CHORD_Q[0])

static void sp_cat(const char *s)
{
    while (*s && sp_n < ANN_MAX)
        sp_buf[sp_n++] = *s++;
    sp_buf[sp_n] = 0;
}
static void sp_int(uint32_t v)
{
    char t[12];
    itoa_u(v, t);
    sp_cat(t);
}
static int sp_same(const char *a, const char *b)
{
    while (*a && *a == *b)
        a++, b++;
    return *a == *b;
}

/* a value as it is said: as shown */
static void sp_value(int k)
{
    char t[16];
    knob_text(k, t);
    sp_cat(t);
}
static void sp_knob(int view, int i)           /* "Stabs 30": the name the page gives it, then its value (format 31: and
                                                  * its zone, "Motion 30, Breathes") */
{
    const zone_t *z;
    const int k = vknob(view, i);
    sp_cat(klabel(view, i));
    if (k == K_LOAD) {                           /* ("Load, 3 sets stored"; its turns say the set: load_turn) */
        const uint32_t n = load_count();
        sp_cat(", ");
        if (n)
            sp_int(n);
        sp_cat(!n ? "no sets stored" : n == 1u ? " set stored" : " sets stored");
        return;
    }
    if (k == K_STORE) {                          /* ("Store, set 3"; its turns say what is there: store_turn) */
        sp_cat(", set ");
        sp_int((uint32_t)knob_get(k) + 1u);
        return;
    }
    sp_cat(" ");
    sp_value(k);
    if (k < P_NPARAMS && knob_zones(k, &z) && !(k == P_KPUNCH && knob_get(k) >= EN_KSOFT)) {
        sp_cat(", ");                            /* (format 42: Punch's own zone not said again: "Punch 0", "Punch 12
                                                  * ms, Soft") */
        sp_cat(z[zone_at(k, knob_get(k))].name);
    }
}

static void sp_chord_q(int root, const char *q)   /* "E minor 7" */
{
    uint32_t i;
    sp_cat(EN_NOTE_NAME[root % 12]);
    sp_cat(" ");
    for (i = 0; i < NCHORD_Q; i++)
        if (sp_same(q, CHORD_Q[i][0])) {
            sp_cat(CHORD_Q[i][1]);
            return;
        }
    sp_cat(q);
}
static void sp_chord(void)                     /* the chord in the middle of the garden */
{
    char nm[16];
    const char *q = chord_now(nm), *r = EN_NOTE_NAME[en_chord_root % 12u];
    while (*r && *q == *r)
        q++, r++;
    sp_chord_q(en_chord_root % 12u, q);
}

/* the page: its name and its knobs; all: the header too (the piece, its key, the tempo, playing or resting) */
static void sp_page(int all)
{
    int i;
    sp_n = 0;
    sp_buf[0] = 0;
    sp_cat(view_name(ui.view));
    sp_cat(" page");
    if (glide_page(ui.view)) {                   /* (format 41: its Target a knob, said with them) */
    } else if (ui.view == V_NLFO) {              /* (1.4.0: ALGORITHM's there, where the noise's LFO goes) */
        sp_cat(", destination ");
        sp_cat(EN_NLDEST_NAME[proj.par[P_NLDEST] % EN_NNLDEST]);
    } else if (noise_page(ui.view)) {
        sp_cat(", character ");
        sp_cat(EN_NCHAR_NAME[proj.par[P_NCHAR] % EN_NNCHAR]);
    } else if (ui.view == V_CLFO) {              /* (1.4.0: ALGORITHM's there, where the LFO goes) */
        sp_cat(", destination ");
        sp_cat(EN_CLDEST_NAME[proj.par[P_CLDEST] % EN_NCLDEST]);
    } else if (ui.view == V_PAT) {               /* (format 38: the lane's sound, ALGORITHM's there: "Kick sound Tight") */
        sp_cat(", ");
        sp_cat(LANE_NAME[ui.lane % EN_NDRUM]);
        sp_cat(" sound ");
        sp_cat(EN_KIT_NAME[en_dlane_kit(proj.par, ui.lane)]);
    } else if (view_voice(ui.view) >= 0 && ui.view != V_STEP) {
        char vn[12];
        en_param_text(view_voice(ui.view), proj.par[view_voice(ui.view)], vn);
        sp_cat(view_voice(ui.view) == P_KIT ? ", kit " : ", voice ");
        sp_cat(vn);
        if (fm_off(ui.view))                     /* (1.4.0: the FM page on a voice not FM: its knobs grey, but the
                                                  * chord's Colour) */
            sp_cat(", not FM");
    }
    if (ui.view == V_SONG) {                     /* (1.4.0: the Song mode it plays in) */
        sp_cat(", ");
        sp_cat(EN_SMODE_NAME[proj.par[P_SMODE] % EN_NSMODE]);
    }
    if (ui.view == V_SMODE) {                    /* (1.5.0, Decisions 3: the set loaded, as the page shows it; the user's:
                                                  * its pieces, "Set page, Echo Set, playing 3 of 5, Haze, next Fog") */
        const int last = set_last(), nx = set_mark();
        sp_cat(", ");
        sp_cat(proj.name[0] ? proj.name : "the pieces");
        sp_cat(sp_tp.playing ? ", playing " : ", ");
        sp_int((uint32_t)proj.piece + 1u);
        if (proj.piece < last) {
            sp_cat(" of ");
            sp_int((uint32_t)last);
        } else {
            sp_cat(", after the set");
        }
        sp_cat(", ");
        sp_cat(piece_name(proj.piece));
        if (nx >= 0) {
            sp_cat(", next ");
            sp_cat(piece_name(nx));
        }
    }
    if (ui.view == V_CHORDS || ui.view == V_WALK) {
        sp_cat(", walk ");
        sp_cat(EN_WALK_NAME[(proj.par[P_PMODE] & 3) % EN_NWALK]);
    }
    {
        int first = 1;
        for (i = 0; i < 4; i++) {
            const int toff = (vknob(ui.view, i) == K_LOAD || vknob(ui.view, i) == K_STORE ||
                              glide_page(ui.view)) && fm_knob_off(ui.view, i);
            if (vknob(ui.view, i) == K_NONE || (fm_knob_off(ui.view, i) && !toff))
                continue;
            sp_cat(first ? ": " : ", ");
            first = 0;
            sp_knob(ui.view, i);
            if (toff && !glide_page(ui.view))
                sp_cat(", only when stopped");
        }
        if (glide_page(ui.view) && fm_knob_off(ui.view, 0))
            sp_cat(", only in Song and Set");   /* (format 41: Endless has no main to cross; a Wander needs none) */
    }
    if (!all)
        return;
    sp_cat(". Piece ");
    sp_cat(piece_name(proj.piece));
    sp_cat(", ");
    sp_cat(EN_NOTE_NAME[proj.par[P_ROOT]]);
    sp_cat(" ");
    sp_cat(mode_name());
    if (en_ext) {
        sp_cat(", tempo EXT");
    } else if (ui.view != V_KEY) {             /* (the Key page's first knob says it) */
        sp_cat(", tempo ");
        sp_int((uint32_t)proj.par[P_TEMPO]);
    }
    sp_cat(sp_tp.playing ? ", playing" : ", resting");
    if (ui.dirty)
        sp_cat(", not saved yet");
    if (ui.view == V_SETUP) {
        sp_cat(". CPU ");
        sp_int(plat_cpu_pct());
        sp_cat("%, peak ");
        sp_int(plat_cpu_peak());
        sp_cat("%");
        if (plat_usb_power()) {
            sp_cat(", on USB power");
        } else if (plat_battery() >= 0) {
            sp_cat(", battery about ");
            sp_int((uint32_t)batt_pct());
            sp_cat("%");
        }
        if (plat_xruns()) {
            sp_cat(", ");
            sp_int(plat_xruns());
            sp_cat(" dropouts");
        }
    }
}

/* the main screen: the chord and how far to the next, the section, the scale from the root up ("F and F
 * sharp": one letter's two notes joined, so they are heard as two) */
static void sp_garden(void)
{
    uint32_t ap = pool_abs();
    int i, last = -1;
    sp_n = 0;
    sp_buf[0] = 0;
    sp_cat("Chord ");
    sp_chord();
    if (en_frozen) {
        sp_cat(", dub hold");
    } else if (en_drift_bars(proj.par[P_DRIFT])) {
        sp_cat(", next chord ");
        sp_int((uint32_t)(fm_clampf(en_drift, 0.0f, 1.0f) * 100.0f + 0.5f));
        sp_cat("% of the way");
    } else {
        sp_cat(", held");
    }
    sp_cat(". Section ");
    sp_cat(EN_SEC_NAME[en_section]);
    sp_cat(", bar ");
    sp_int((uint32_t)en_phrase_bar + 1u);
    sp_cat(". Scale");
    for (i = 0; i < 12; i++) {
        int pc = (proj.par[P_ROOT] + i) % 12;
        if (ap >> pc & 1u) {
            sp_cat(last < 0 ? " " : EN_NOTE_NAME[last][0] == EN_NOTE_NAME[pc][0] ? " and " : ", ");
            sp_cat(EN_NOTE_NAME[pc]);
            last = pc;
        }
    }
    if (en_pulse_rest && proj.par[P_DRUMS])
        sp_cat(". Kick out");
}


static void sp_piece_text(void)                /* "PIECE Chamber, A Aeolian, tempo 118" */
{
    sp_n = 0;
    sp_buf[0] = 0;
    sp_cat("PIECE ");
    sp_cat(piece_name(proj.piece));
    sp_cat(", ");
    sp_cat(EN_NOTE_NAME[proj.par[P_ROOT]]);
    sp_cat(" ");
    sp_cat(mode_name());
    sp_cat(", tempo ");
    sp_int((uint32_t)proj.par[P_TEMPO]);
}
static void sp_piece(void)
{
    if (!ann_on())
        return;
    sp_piece_text();
    ann_say(sp_buf, 0, ANN_NOW);
    sp_said = 1;
}

static uint32_t sp_chord_sig(void)
{
    char nm[16];
    const char *s = chord_now(nm);
    uint32_t h = 2166136261u;
    while (*s)
        h = hash(h, (uint8_t)*s++);
    return h;
}
static void sp_snap(void)
{
    int i;
    for (i = 0; i < 4; i++)
        sp.val[i] = (int16_t)knob_get(vknob(ui.view, i));
    sp.view = ui.view;
    sp.ext = en_ext;
    sp.chord = sp_chord_sig();
}

static void speak(void)
{
    uint32_t now = plat_ms(), c;
    int where = ann_where(), i, changed = -1;
    if (!ann_on()) {
        sp.started = 0;
        sp_said = 0;
        return;
    }
    if (!sp.started || where) {                       /* everything on the screen, in two */
        sp.started = 1;
        sp_snap();
        sp_page(1);
        ann_say(sp_buf, 0, ANN_NOW);
        sp_garden();
        ann_say(sp_buf, 0, 0);
        sp_said = 0;
        return;
    }
    if (sp_said) {                                    /* a button said what it did (and what it changed) */
        sp_said = 0;
        sp_snap();
        return;
    }
    if (en_playing != sp_tp.playing && now - sp_tp.play_t > 150u) {   /* MIDI start / stop */
        sp_tp.playing = en_playing;
        ann_say(en_playing ? "PLAYING" : "RESTING", 0, 0);
    }
    if (en_ext != sp.ext) {                           /* a MIDI clock arrived, or stopped */
        sp.ext = en_ext;
        sp_n = 0;
        sp_cat("Tempo ");
        if (en_ext)
            sp_cat("EXT");
        else
            sp_int((uint32_t)(en_bpm > 0.0f ? (int)(en_bpm + 0.5f) : proj.par[P_TEMPO]));   /* (the clock's, kept) */
        ann_say(sp_buf, 0, 0);
    }
    if (ui.view != sp.view) {                         /* a new page: said when it settles */
        sp_snap();
        sp_page(0);
        ann_later(sp_buf, ANN_NOW, 200u, now);
        return;
    }
    for (i = 0; i < 4; i++) {                         /* a knob turning */
        int v = knob_get(vknob(ui.view, i));
        if (v != sp.val[i]) {
            sp.val[i] = (int16_t)v;
            if (changed < 0)
                changed = i;
        }
    }
    if (changed >= 0) {
        sp_n = 0;
        sp_knob(ui.view, changed);
        ann_later(sp_buf, ANN_NOW, 120u, now);
    }
    c = sp_chord_sig();
    if (c != sp.chord) {                              /* the chord moved: queued, after what is being said */
        sp.chord = c;
        sp_n = 0;
        sp_cat("Chord ");
        sp_chord();
        ann_say(sp_buf, 0, 0);
    }
}

#ifdef EN_HOST
/* every page, knob value, chord and message as a screen reader gets them (the "speakdump"
 * command): KIND <tab> the text sent (fm1-reader/tools/audit.mjs puts it in words with web/words/ and checks it) */
static void sp_print(const char *kind, const char *t) { printf("%s\t%s\n", kind, t); }
static void speak_dump(void)
{
    static const char *const MSG[][2] = {{"UPDATE MODE IN", "3.."}, {"UPDATE MODE", "CANCELLED"},
                                         {"NEXT CHORD", "ON THE BAR"}, {"NEXT CHORD", 0}, {"RESTING", 0},
                                         {"PLAYING", 0}, {"DUB HOLD", "ON"}, {"DUB HOLD", "OFF"}, {"SAVED", 0},
                                         {"ARRANGEMENT", "ON"}, {"ARRANGEMENT", "OFF"}};
    static const char *const WARN[][2] = {{"THE ROOT STAYS", "(SETUP)"}, {"3 NOTES", "AT LEAST"},
                                          {"NOT SAVED", "FLASH ERROR"}, {"NOT SAVED YET", "SAVES WHEN STOPPED"},
                                          {"OLDER SAVE LOADED", 0}, {"SAVE NOT LOADED", 0}};
    project_t keep = proj;
    uint8_t keep_view = ui.view, keep_dirty = ui.dirty, keep_play = sp_tp.playing;
    uint8_t keep_ext = en_ext, keep_frozen = en_frozen, keep_rest = en_pulse_rest, keep_sec = en_section;
    int v, i, x, lo, hi;
    char t[48];
    for (v = 0; v < NVIEWS + EN_NSIR - 1; v++) {   /* (the siren page once a siren: past NVIEWS, the others) */
        ui.view = (uint8_t)(v < NVIEWS ? v : V_SIREN);
        sir_page = (uint8_t)(v < NVIEWS ? 0 : v - NVIEWS + 1);
        sp_page(0);
        sp_print("SCREEN", sp_buf);
        for (i = 0; i < 4; i++) {
            int k = vknob(ui.view, i);
            if (k == K_NONE)
                continue;
            knob_range(k, &lo, &hi);
            if (k == K_LOAD || k == K_STORE)     /* (said as the sets stored, the set offered: once) */
                hi = lo;
            for (x = lo; x <= hi; x++) {
                if (k == K_LOAD || k == K_STORE)
                    ;
                else if (k >= K_SPITCH && k <= K_SECHO)
                    proj.sir[sir_page][k - K_SPITCH] = (int8_t)x;
                else if (k < P_NPARAMS)
                    proj.par[k] = (int16_t)x;
                else if (k == K_SLOT)
                    ui.slot = (uint8_t)x;
                else if (k == K_CQ || k == K_CX)
                    proj.par[(k == K_CQ ? P_CQ0 : P_CX0) + ui.slot] = (int16_t)x;
                else if (k == K_LANE)
                    ui.lane = (uint8_t)x;
                else if (k == K_LCH)
                    proj.par[P_DCH0 + ui.lane] = (int16_t)x;
                else if (k >= K_DACC && k <= K_DSND)
                    step_put(k, x, 0);
                else if (k == K_VALUES)
                    proj.values = (uint8_t)((proj.values & 2u) | (x ? 1u : 0u));
                else if (k == K_PAGES)
                    proj.values = (uint8_t)((proj.values & 1u) | (x ? 2u : 0u));
                else if (k == K_TRANS)
                    proj.trans = (uint8_t)x;
                else if (k == K_CUES)
                    proj.cues_off = (uint8_t)!x;
                else
                    proj.leds = (uint8_t)x;
                sp_n = 0;
                sp_knob(ui.view, i);
                sp_print("KNOB", sp_buf);
            }
            proj = keep;
        }
    }
    for (x = 0; x < 8; x++) {                         /* WHERE: playing, resting, unsaved, a clock, held, custom */
        ui.view = (uint8_t)(x * 3 % NPAGES);
        sp_tp.playing = (uint8_t)(x & 1);
        ui.dirty = (uint8_t)(x >> 1 & 1);
        en_ext = (uint8_t)(x == 3);
        en_frozen = (uint8_t)(x == 5);
        en_pulse_rest = (uint8_t)(x == 2);
        en_section = (uint8_t)(x % EN_NSEC);
        proj.pool = x == 6 ? 0xFFFu : x == 7 ? 0x91u : keep.pool;
        proj.par[P_ROOT] = (int16_t)(x * 5 % 12);
        sp_page(1);
        sp_print("WHERE", sp_buf);
        sp_garden();
        sp_print("WHERE", sp_buf);
    }
    proj = keep;
    sir_page = 0;
    ui.dirty = keep_dirty;
    sp_tp.playing = keep_play;
    en_ext = keep_ext;
    en_frozen = keep_frozen;
    en_pulse_rest = keep_rest;
    en_section = keep_sec;
    ui.view = keep_view;
    for (x = 0; x < 12; x++)
        for (i = 0; i < (int)NCHORD_Q; i++) {
            sp_n = 0;
            sp_cat("Chord ");
            sp_chord_q(x, CHORD_Q[i][0]);
            sp_print("CHORD", sp_buf);
        }
    for (i = 0; i < (int)(sizeof MSG / sizeof MSG[0]); i++) {
        msg_text(MSG[i][0], MSG[i][1], t);
        sp_print("MSG", t);
    }
    for (i = 0; i < (int)(sizeof WARN / sizeof WARN[0]); i++) {
        msg_text(WARN[i][0], WARN[i][1], t);
        sp_print("WARN", t);
    }
    for (x = 0; x < 12; x++) {
        msg_text("ADDED", EN_NOTE_NAME[x], t);
        sp_print("MSG", t);
        msg_text("REMOVED", EN_NOTE_NAME[x], t);
        sp_print("MSG", t);
    }
    for (x = PERF_B0; x < PERF_N; x++) {
        msg_text("SOLO", PERF_NAME[x], t);
        sp_print("MSG", t);
        msg_text(PERF_NAME[x], "SOLO OFF", t);
        sp_print("MSG", t);
        msg_text(PERF_THRNAME[x - PERF_B0], 0, t);
        sp_print("MSG", t);
    }
    msg_text("SOLO", "OFF", t);
    sp_print("MSG", t);
    for (x = 0; x < EN_NSIR; x++) {
        msg_text(PERF_SNAME[x], 0, t);
        sp_print("MSG", t);
        msg_text(PERF_SNAME[x], "HELD", t);
        sp_print("MSG", t);
    }
    for (x = 0; x < PERF_B0; x++) {
        msg_text(PERF_NAME[x], x < PERF_NP ? "OFF" : 0, t);
        sp_print("MSG", t);
        if (x < PERF_NP) {
            msg_text(PERF_NAME[x], "ON", t);
            sp_print("MSG", t);
        }
    }
    for (x = 0; x < EN_NMODES; x++) {
        msg_text("MODE", EN_MODE_NAME[MODE_ORDER[x]], t);
        sp_print("MSG", t);
    }
    for (x = 0; x < NLAYER; x++) {                    /* OCT- / OCT+: a level, a mute */
        msg_text(LAYER_NAME[x], "55", t);
        sp_print("MSG", t);
        msg_text(LAYER_NAME[x], "MUTED", t);
        sp_print("MSG", t);
        msg_text(LAYER_NAME[x], "ON", t);
        sp_print("MSG", t);
    }
    for (x = 90; x <= 140; x += 25) {
        char o[8];
        itoa_u((uint32_t)x, o);
        msg_text("TEMPO", o, t);
        sp_print("MSG", t);
    }
    for (x = 0; x < NPIECES; x++) {
        project_piece(x);
        sp_piece_text();
        sp_print("MSG", sp_buf);
        msg_text("RESET", piece_name(x), t);
        sp_print("MSG", t);
    }
    proj = keep;
    sp_print("MSG", "Tempo EXT");
    sp_print("MSG", "Tempo 122");
}
#endif

void ui_init(void)
{
    memset(&ui, 0, sizeof ui);
    ui.syn[EN_SY_CUT] = 60, ui.syn[EN_SY_RES] = 30, ui.syn[EN_SY_LEVEL] = 60, ui.syn[EN_SY_LOOP] = 1;
    ui.syn[EN_SY_ENV] = 50, ui.syn[EN_SY_ATT] = 21, ui.syn[EN_SY_DEC] = 57, ui.syn[EN_SY_SUS] = 70, ui.syn[EN_SY_REL] = 62;   /* (Ugo's
                                                  * 2026-12-27: Low-pass, Env 2.5 octaves; 5 ms, 0.3 s, 70, 0.4 s) */   /* (BLN-1: the Play page's synth, as the engine starts it) */
    ui.cue_from = -1;
    ui.bl_to = ui.bl_nx = ui.pk_to = -1;
    memset(&cue, 0, sizeof cue);                 /* (step 7) the player: the playing piece's list read at its first pass */
    cue.slot = -1;
    ui.touched = -1;
    lcd_fill(0, 0, 240, 240, K_BG);
    if (!en_playing)
        en_play(1);                              /* it plays from the start */
    sp_tp.playing = 1;
    sp_tp.play_t = plat_ms();
    {
        const char *n = project_note();          /* (1.5.0) the boot took an older save (after a failed boot): said once */
        if (n)
            warn(n, 0);
    }
}

/* (1.4.0, the user's) Set: a song over, the next piece from its intro as the tails die (6 s on); after the last
 * piece, it rests. Transition (the Set page's KNOB 2): LP that; Segue and Mix the engine's, told the next
 * piece's tempo and echo time; at its cue (the outro's last bar, the old parts gone) the next piece set, and the go:
 * it starts on the next downbeat, without a stop. (1.5.0) A set of fewer than eight (proj.setlen) ends at its last;
 * a piece after it, chosen by hand, plays alone. (BLN-1, Ugo's, format 49) each piece its own Mode: Song stops; Set
 * goes on; Endless plays till its outro is called, then goes on */
static void set_tick(void)
{
    static uint32_t end_t;
    static uint8_t cued, end_p, by_hand;
    static int16_t sent = -1;
    const uint32_t now = plat_ms();
    const int last = proj.setlen ? proj.setlen : NPIECES;   /* (1.5.0, step 4) a set of fewer than eight: its last */
    {
        const int nx = proj.piece + 1 < last && proj.par[P_SMODE] != 1 && proj.trans < EN_NTRANS && proj.trans;
        const int m = nx ? proj.trans : 0, tp = nx ? tempo_carry(proj.piece + 1) : 0,
                  et = nx ? proj.slot[proj.piece + 1].par[P_ETIME] : 0, sig = m | tp << 2 | et << 10;
        if (!en_tr_cue) {
            cued = 0;
            ui.cue_from = -1;
            if (sig != sent) {                   /* (the engine told, as it changes) */
                sent = (int16_t)sig;
                en_trans(m, tp, et);
            }
        } else if (!cued) {                      /* (the cue: the next piece now, under the old one's last bar) */
            cued = 1;
            sent = -1;                           /* (told again once it has started: the piece after) */
            if (nx && en_playing) {
                ui.cue_from = (int8_t)proj.piece;
                {
                    const int to = ui.bl_st == BL_CUED ? ui.bl_to : proj.piece + 1;   /* (BLN-1: one cued by hand: that) */
                    if (ui.bl_st == BL_CUED)
                        bl_off();
                    set_piece(to);
                }
                en_trans_go();
                sp_tp.play_t = now;
                card_show("SET", piece_name(proj.piece), K_ACC, 0);
            }
        }
    }
    if (proj.par[P_SMODE] == 1 || en_song_ph != EN_SG_END || en_playing) {
        end_t = 0;
        end_p = proj.piece, by_hand = 0;
        return;
    }
    if (proj.piece != end_p)                     /* (a piece chosen by hand, resting after a song: the set left
                                                  * there, till PLAY) */
        by_hand = 1;
    if (by_hand)
        return;
    if (!end_t) {
        end_t = now | 1u;
    } else if (now - end_t >= 6000u && proj.piece + 1 < last) {
        end_t = 0;
        set_piece(proj.piece + 1);
        sp_tp.playing = 1;
        sp_tp.play_t = now;
        en_play(1);
        card_show("SET", piece_name(proj.piece), K_ACC, 0);
    }
}

void ui_frame(void)
{
    if (en_queue_drops() != ui.q_drops && !en_queue_left()) {   /* (1.4.1: PRESETS spun fast filled the engine's queue
                                                  * and the piece arrived at lost its last commands, playing with
                                                  * the ones it passed through: all of it again, now there's room) */
        ui.q_drops = en_queue_drops();
        project_apply();
        if (ui.tlive)
            en_set(P_TEMPO, ui.tlive);
        en_regrow();
        ui.prog_from = en_queue_w();
    }
    if (dg.on) {                                 /* (the Studio's controls: nothing here goes on, nothing is saved) */
        input();
        sxw_tick(plat_ms());
        ask_watch();
        if (ui.out_until && !out_on(plat_ms()))
            out_end(0);
        if (sxw_asking())
            draw_ask();
        else if (ui.out_until)
            draw_out();
        else if (dg.on)
            draw_dongle();
        plat_leds(dg.lb, dg.lk);
        ann_tick(plat_ms());
        ui.frame++;
        return;
    }
    prog_take();
    groove_tick();
    input();
    load_tick();                                 /* (the Set page's Load: rested on a set, its question) */
    store_tick();                                /* (2026-11-23: its Store, the same) */
    again_tick();                                /* (beta2) a set stored into the set loaded: LOAD IT NOW? */
    set_tick();
    pick_tick();
    blend_tick();                                /* (BLN-1) PRESETS while playing: the blend */
    cue_tick();                                  /* (1.5.0, step 7) the cues, after the Set's next piece is set */
    tape_clock(plat_ms());
    sxw_tick(plat_ms());                         /* (1.5.0, step 4) the set protocol's question: its time */
    studio_live();                               /* (BLN-1) BLN Web Studio's Live: its values on the piece playing */
    ask_watch();
    restore_watch();                             /* (Decisions 4) a restore's sets and pieces as they come */
    autosave();
    if (ui.out_until && !out_on(plat_ms()))
        out_end(0);
    if (sxw_asking()) {                          /* (a set's question: the whole screen) */
        draw_ask();
    } else if (ui.out_until) {                   /* (its outcome after it: the whole screen, 3 s) */
        draw_out();
    } else {
        draw_header();
        draw_main();
        draw_knobs();
    }
    leds();
    speak();
    ann_tick(plat_ms());
    ui.frame++;
}

void ui_input_only(void)
{
    input();
    if (dg.on)
        return;
    cue_tick();                                  /* (step 7: between the frames too, so a cue lands on its step) */
}

/* the launch screen, while the FM-1 starts (BLN-1): industrial, as the site. Hazard stripes at the top and the
 * bottom, two corner marks, the name at twice FONT_L's size over its stencil shadow, an orange rule drawn out
 * under it, TECHNO STATION spread to the rule's width, then the version and the machine. Frame f of UI_SPLASH_N,
 * drawn whole (two bands of 240 x 120) */
static void cv_text2(int32_t x, int32_t y, const felucca_font_t *f, const char *s, uint16_t c)
{                                                /* FONT_L doubled, its coverage cut at half: a blocky stencil */
    for (; *s; s++) {
        uint32_t gi = glyph(f, (uint8_t)*s), gx, gy, w = f->bw[gi], bpr = (w + 1u) / 2u;
        const uint8_t *gd = f->data + f->off[gi];
        for (gy = 0; gy < f->h; gy++)
            for (gx = 0; gx < w; gx++) {
                uint32_t a = gd[gy * bpr + gx / 2u];
                a = (gx & 1u) ? (a & 15u) : (a >> 4);
                if (a >= 8u)
                    cv_rect(x + 2 * ((int32_t)gx - f->pad), y + 2 * (int32_t)gy, 2, 2, c);
            }
        x += 2 * f->adv[gi];
    }
}

static void splash_hazard(int32_t y, int32_t oy, uint16_t c)   /* a band of diagonal stripes, 10 px tall */
{
    int32_t i, j;
    for (j = 0; j < 10; j++)
        for (i = 0; i < 240; i++)
            if (((i + j) / 7) & 1)
                cv_pset(i, y + j - oy, c);
}

static void splash_band(int f, int32_t oy)
{
    static const char TAG[] = "TECHNO STATION";
    int32_t wn = 2 * text_w(&FONT_L, "BLN-1"), xn = (240 - wn) / 2, k, sum = 0, gap, x;
    if (xn > 17)
        xn = 17;
    cv_begin(240, 120, K_BG);
    if (f >= 1) {                                /* the stripes and the corner marks */
        splash_hazard(0, oy, K_ACC);
        splash_hazard(230, oy, K_ACC);
        cv_rect(17, 24 - oy, 9, 2, K_LINE); cv_rect(17, 24 - oy, 2, 9, K_LINE);
        cv_rect(214, 24 - oy, 9, 2, K_LINE); cv_rect(221, 24 - oy, 2, 9, K_LINE);
    }
    if (f >= 4)                                  /* the stencil shadow, then the name, struck */
        cv_text2(xn + 5, 58 - oy, &FONT_L, "BLN-1", mix(K_BG, K_PANEL, f >= 6 ? 16 : (f - 3) * 5));
    if (f >= 2)
        cv_text2(xn, 53 - oy, &FONT_L, "BLN-1", mix(K_BG, K_TEXT, f >= 4 ? 16 : (f - 1) * 6));
    if (f >= 7) {                                /* the rule, drawn out left to right */
        int32_t w = f >= 13 ? 206 : (f - 6) * 30;
        cv_rect(17, 131 - oy, w > 206 ? 206 : w, 5, K_ACC);
    }
    if (f >= 14) {                               /* TECHNO STATION, its letters spread to the rule's width */
        uint16_t c = mix(K_BG, K_TEXT, f >= 17 ? 16 : (f - 13) * 5);
        char one[2] = {0, 0};
        for (k = 0; TAG[k]; k++) {
            one[0] = TAG[k];
            sum += TAG[k] == ' ' ? 0 : text_w(&FONT_B, one);
        }
        gap = (206 - sum) / ((int32_t)sizeof TAG - 2);
        for (k = 0, x = 17; TAG[k]; k++) {
            one[0] = TAG[k];
            if (TAG[k] != ' ')
                x = cv_text(x, 146 - oy, &FONT_B, one, c);
            x += gap;
        }
    }
    if (f >= 20) {                               /* the version, the machine */
        uint16_t c = mix(K_BG, K_DIM, f >= 23 ? 16 : (f - 19) * 4);
        cv_text(17, 202 - oy, &FONT_S, "BLN-1  " EN_VERSION, c);   /* (two spaces: FONT_S's one reads as none) */
        cv_text(223 - text_w(&FONT_S, "FM-1"), 202 - oy, &FONT_S, "FM-1", c);
    }
    cv_blit(0, (uint32_t)oy);
}

void ui_splash(int f)
{
    splash_band(f, 0);
    splash_band(f, 120);
}
