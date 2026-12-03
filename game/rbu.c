/* Rock Band Unplugged on the AntStation Toolkit's PSP layer: what is this game's alone. Moved here unchanged from
   rbu-native 15ead87 (runtime/settings.c lag calibration and PC Settings button, ge.c Xbox prompts, disp.c test aids);
   see rbu-native DESIGN.md sections 6 and 7. */
#define _GNU_SOURCE
#include "kernel.h"
#include "ui.h"
#include <math.h>
#include <stdlib.h>

const PspGame g_game = {
    .name = "Rock Band Unplugged",
    .share_dir = "rbu-native",
    .env_prefix = "RBU_",
    .app_id = "rbu",
    .module_name = "rockband",
};

/* ---- lag calibration (PATCH_AFTER hooks in config/patches.py; PC Settings rows "Audio lag" and "Video lag") */
/* Lag calibration. Each frame the game's poll (f_08af608c) loads the song time from the audio (0x08b7cf70, at 0x08af6e94)
   and hands it to the note judging (f_08a9f600), the phrase and bar tracking (f_08af5ab4 -> f_08a9f040) and the song
   seconds at +0x284 (x 0.001); the gems are drawn from another time (0x08b7ba50, from +0x658) [verified: disassembly;
   RAM diffs, run t3]. Here that time is taken g_lag_ms back, so all the judging runs that much later against the music
   and the picture, as a screen (and sound through it) delays them. Only shifting the judging call's argument left the
   phrase logic on the old time: a missed song then failed 189 frames later for 500 ms, not 30 [verified: runs lagb]. */
#define LAG_STEP 5
#define LAG_MIN (-200)
#define LAG_MAX 400
float g_lag_ms, g_draw_ms; u64 g_song_vblank;
/* Video lag: the gems are drawn from the song time at 0x08af6cec (into 0x08b7ba50), moved ahead by video lag minus audio
   lag, so a gem reaches the line on the screen as its note reaches the ear. Equal lags draw as the original. */
void rbu_draw_time(CPU *c) {
    static long long from = -1; if (from < 0) { const char *e = genv("LAG_FROM"); from = e ? atoll(e) : 0; }
    if ((long long)g_vblanks >= from) c->f[3] += g_draw_ms;
}
/* the same for the song seconds the highway is drawn from (the poll's time x 0.001, stored at +0x284) */
void rbu_draw_secs(CPU *c) {
    static long long from = -1; if (from < 0) { const char *e = genv("LAG_FROM"); from = e ? atoll(e) : 0; }
    if ((long long)g_vblanks >= from) c->f[5] += g_draw_ms * 0.001f;
}
float g_song_ms_raw;
void rbu_judge_time(CPU *c) {
    static long long from = -1; if (from < 0) { const char *e = genv("LAG_FROM"); from = e ? atoll(e) : 0; }   /* tests: from this vblank on */
    g_song_ms_raw = c->f[12];
    if ((long long)g_vblanks >= from) c->f[12] -= g_lag_ms;
    g_song_vblank = g_vblanks;
}
/* ---- Colour-matched buttons: an optional layout, put in the game's own Customize preset
   The game's five presets are applied by its UI script (a native "set setting" called per button with values from the
   UI data), so a sixth preset would mean editing script data [verified: entry probe on f_088a7fa0, called from the
   script natives' dispatcher at 0x088a0108]. Instead this fills Customize and selects it, in the live settings save
   (*0x08b77424, the 27,128-byte SETTING.SAV image: +0x69c4 the preset, 4 = Customize, +0x69c8 its ten actions) and in the
   active table (settings keys 3-12 at 0x08b5a500). Buttons in the game's order: LB, RB, Y, B, A, X, right, down, left,
   up; actions 0 red, 1 yellow, 2 green, 3 blue, 4 track switch left, 5 right, 6 overdrive, 7 unassigned
   [verified: RAM dumps of each preset, runs pre/pre4; SETTING.SAV of a customised save]. The Controls page then shows it
   as Customize, the strike line shows each lane's own button, and LB/RB there go back to the other presets. */
static const u32 COLOUR_LAYOUT[10] = {4, 5, 1, 0, 2, 3, 5, 6, 4, 6};   /* B red, Y yellow, A green, X blue; D-pad left/right
                                                                          and LB/RB switch tracks; D-pad up/down overdrive */
static u32 settings_save_buf(void) {
    u32 b = RD32(0x08b77424);
    if (b < 0x08800000 || b >= 0x0a000000 - 0x6a00 || RD32(b + 0x69c4) > 4) return 0;
    return b;
}
static int colour_layout_in_use(void) {
    u32 b = settings_save_buf();
    if (!b || RD32(b + 0x69c4) != 4) return 0;
    for (int i = 0; i < 10; i++) if (RD32(b + 0x69c8 + i * 4) != COLOUR_LAYOUT[i]) return 0;
    return 1;
}
static void colour_layout_apply(void) {
    u32 b = settings_save_buf();
    if (!b) { LOG("colour-matched buttons: the game's settings aren't loaded yet"); return; }
    WR32(b + 0x69c4, 4);
    for (int i = 0; i < 10; i++) { WR32(b + 0x69c8 + i * 4, COLOUR_LAYOUT[i]); WR32(0x08b5a500 + i * 4, COLOUR_LAYOUT[i]); }
    LOG("colour-matched buttons put in Customize");
}

static int s_lag, s_vlag;
int game_settings_count(void) { return 3; }
void game_settings_row(int i, char *out, int n) {
    /* how late the player hears the music and sees the picture, as Rock Band's own calibration asks */
    if (i == 0) snprintf(out, n, "Audio lag: %d ms%s", s_lag, s_lag ? "" : ", the original");
    else if (i == 1) snprintf(out, n, "Video lag: %d ms%s", s_vlag, s_vlag ? "" : ", the original");
    else if (colour_layout_in_use()) snprintf(out, n, "Colour-matched buttons: in use (Controls, Customize)");
    else snprintf(out, n, "Colour-matched buttons: press to use (fills Controls, Customize)");
}
void game_settings_change(int i, int dir) {
    if (i == 0) { s_lag += dir * LAG_STEP; if (s_lag < LAG_MIN) s_lag = LAG_MIN; if (s_lag > LAG_MAX) s_lag = LAG_MAX; }
    else if (i == 1) { s_vlag += dir * LAG_STEP; if (s_vlag < LAG_MIN) s_vlag = LAG_MIN; if (s_vlag > LAG_MAX) s_vlag = LAG_MAX; }
    else colour_layout_apply();
}
void game_settings_load(const char *l) {
    int v;
    if (sscanf(l, "lag=%d", &v) == 1 && v >= LAG_MIN && v <= LAG_MAX) s_lag = v / LAG_STEP * LAG_STEP;
    if (sscanf(l, "vlag=%d", &v) == 1 && v >= LAG_MIN && v <= LAG_MAX) s_vlag = v / LAG_STEP * LAG_STEP;
}
void game_settings_store(FILE *f) { fprintf(f, "lag=%d\nvlag=%d\n", s_lag, s_vlag); }
void game_settings_apply(void) {
    g_lag_ms = (float)s_lag;
    { const char *e = genv("LAG_MS"); if (e) g_lag_ms = (float)atof(e); }   /* test runs */
    { float v = (float)s_vlag; const char *e = genv("VLAG_MS"); if (e) v = (float)atof(e); g_draw_ms = v - g_lag_ms; }
}

/* ---- PC SETTINGS, a row in the game's Options menu
   The Options screen is a scene loaded whole from UI_1.STR as a memory image (no code builds it: write watches on its row
   count and text fields saw nothing [verified: runs opt3, opt5]). Its data has four text rows, CONTROLS, AUDIO SETTINGS,
   OTHER OPTIONS and CREDITS (72 px down, string 607), and four row components option01-04, but its list of rows holds 3
   (room for 4): the US game hides CREDITS (credits are in Extras). So the hidden row becomes PC SETTINGS: shown while the
   screen is, its text pointed at our string, and option04 added to the list as its fourth row, so the game's own cursor,
   highlight and sounds move onto it. X on it opens the settings page instead of the credits [verified: RAM dumps of the
   screen with the cursor on each row, runs opt/opt4].
   Finding the screen: *0x08b76284 is the table of loaded scenes, whose roots (class 0x08b35008) follow at +0x80; a root
   holds its objects from *(root+0x164) to *(root+0x168), named at +0x10, and that end pointer is the screen's list
   state: +4 the rows vector {count, capacity, stride, data}, +0xc the cursor; root+0x3bc is 1.0 while it shows. A text
   element: +0x64 and +0x100 flags (0x802 in +0x64 and 0x2 in +0x100 make a row visible), +0x170 characters + 1,
   +0x194 width, +0x198 the text. */
static int obj_name_is(u32 o, const char *name) {
    for (int i = 0; ; i++) { u8 ch = RD8(o + 16 + i); if (ch != (u8)name[i]) return 0; if (!ch) return 1; if (i > 30) return 0; }
}
static u32 scene_obj(u32 root, const char *name) {
    u32 b = RD32(root + 0x164), e = RD32(root + 0x168);
    if (b < 0x08800000 || e < b || e - b > 0x800) return 0;
    for (u32 p = b; p < e; p += 4) { u32 o = RD32(p); if (o >= 0x08800000 && o < 0x0a000000 && obj_name_is(o, name)) return o; }
    return 0;
}
static u32 options_root(void) {
    u32 t = RD32(0x08b76284);
    if (t < 0x08800000 || t >= 0x0a000000) return 0;
    for (u32 a = t + 0x80; a < t + 0x100; a += 4) {
        u32 r = RD32(a);
        if (r < 0x08800000 || r >= 0x0a000000 || RD32(r) != 0x08b35008) continue;
        if (scene_obj(r, "Credits") && scene_obj(r, "AudioSettings") && scene_obj(r, "OtherOptions") && scene_obj(r, "option04")) return r;
    }
    return 0;
}
static u32 pc_list;          /* the Options list state while the screen shows, else 0 */
static void options_row_tick(void) {
    static u32 done_root, text;
    pc_list = 0;
    u32 root = options_root();
    if (!root) return;
    u32 ctl = scene_obj(root, "Controls"), cred = scene_obj(root, "Credits"), opt4 = scene_obj(root, "option04"), list = RD32(root + 0x168);
    /* showing: the scene's float at root+0x3bc is 1.0 only while the screen is up (0 before and after; the rows' 0x4000
       flag stays set after leaving, and X on the main menu then opened this page) [verified: RAM diffs, run opt9] */
    if (!ctl || !cred || !opt4 || RD32(root + 0x3bc) != 0x3f800000u) return;
    u32 rows = RD32(list + 4);
    if (rows < 0x08800000 || rows >= 0x0a000000) return;
    if (!text) { static const char t[] = "PC SETTINGS"; text = k_alloc(32, 1, "pc-row"); for (u32 i = 0; i < sizeof t; i++) WR8(text + i, t[i]); }
    /* the fourth row: {count 1, capacity 1, stride 4, data} -> [entry] -> {component, 1}, as the game's own rows */
    if (RD32(rows) == 3 && RD32(rows + 4) >= 4 && RD32(rows + 8) == 4) {
        u32 rec = k_alloc(32, 1, "pc-row-rec");
        WR32(rec + 16, opt4); WR32(rec + 20, 1);              /* entry */
        WR32(rec + 24, rec + 16);                             /* data: one entry */
        WR32(rec, 1); WR32(rec + 4, 1); WR32(rec + 8, 4); WR32(rec + 12, rec + 24);
        WR32(RD32(rows + 12) + 12, rec);
        WR32(rows, 4);
        if (done_root != root) { done_root = root; LOG("PC SETTINGS row added to the Options menu"); }
    }
    WR32(cred + 0x64, RD32(ctl + 0x64)); WR32(cred + 0x100, RD32(ctl + 0x100));
    WR32(cred + 0x198, text); WR32(cred + 0x170, 12); WR32(cred + 0x194, 0x42f20000u);   /* 121.0 wide, as the other rows' letters */
    pc_list = list;
}

/* Buttons the game reads: X on the PC SETTINGS row opens the page; Select / Back also opens it anywhere (the game doesn't
   use that button) [guess: no Select prompt anywhere in its screens]. The game keeps running under the page. */
u32 game_buttons(u32 b) {
    static u32 was;
    u32 press = b & ~was; was = b;
    if (ui_active() || genv("MONKEY")) return b;
    if ((press & (0x4000 | 0x8)) && pc_list && RD32(pc_list + 12) == 3) { LOG("PC Settings opened from the Options menu"); ui_settings("PC Settings"); return b & ~0x4008u; }   /* X or Start */
    if (press & 1) { LOG("PC Settings opened"); ui_settings("PC Settings"); return b & ~1u; }
    return b;
}

/* ---- test aids, each vblank */

/* The write watch (RBU_WATCHW=addr,vblank) began here and is now the toolkit's psp/runtime/watch.c (v0.2.2). */
void game_vblank(void) {
    options_row_tick();
    /* RBU_MISS_LOG: each change of the notes-missed count (object at *0x08b7d5a8, +0x214) with the song time from the audio */
    { static int on = -1; static u32 last; if (on < 0) on = genv("MISS_LOG") != NULL;
      if (on) { u32 o = RD32(0x08b7d5a8); if (o >= 0x08800000 && o < 0x0a000000) { u32 v = RD32(o + 0x214); extern float g_song_ms_raw;
        if (v != last && v < 1000) { LOG("miss count %u at song ms %.0f (vblank %llu)", v, g_song_ms_raw, (unsigned long long)g_vblanks); last = v; } } } }
    /* the note judging stopped (song over, failed or quit): logged once per song, for tests */
    { extern u64 g_song_vblank; static u64 logged; if (genv("MISS_LOG") && g_song_vblank && g_song_vblank != logged && g_vblanks == g_song_vblank + 60) { logged = g_song_vblank; LOG("song judging stopped at vblank %llu", (unsigned long long)g_song_vblank); } }
    /* RBU_RAMDUMP=dir: guest RAM at vblanks 3600 and 3660, for finding values that run with the song */
    { static const char *e; static int init; if (!init) { e = genv("RAMDUMP"); init = 1; }
      static const char *at; static int ai; if (!ai) { at = genv("RAMDUMP_AT"); ai = 1; }   /* RBU_RAMDUMP_AT=v1,v2,...: those vblanks instead */
      int due = 0;
      if (at) { for (const char *q = at; *q; ) { char *n; unsigned long long v = strtoull(q, &n, 10); if (n == q) break; if (v == g_vblanks) due = 1; q = *n == ',' ? n + 1 : n; } }
      else due = g_vblanks >= 3600 && g_vblanks <= 4200 && g_vblanks % 60 == 0;
      if (e && due) { char fn[600]; snprintf(fn, sizeof fn, "%s/ram%llu.bin", e, (unsigned long long)g_vblanks); FILE *f = fopen(fn, "wb"); if (f) { fwrite(HP(0x08800000), 1, 0x01800000, f); fclose(f); } } }
}

/* ---- Xbox button prompts (PC Settings "Button prompts"), redrawn on the game's own button sheet as it loads */
/* Xbox prompts. Every PSP button icon the game shows (menu prompts, the highway's strike line) comes from one 128x64 sheet,
   hash 0x9e01a74dcc198a70: START, up, down, cross, circle, square on the top row; triangle, left, right, R, L below
   [verified: texture dump through menus and a song, run tex; boxes from the sheet's own colours]. Each face button is
   redrawn in the sheet's own style (grey ground, light rim, dark disc) with the Xbox letter in its colour; R and L get
   RB and LB on their own shapes. START and the D-pad stay: the Xbox pad has the same. */
#define RB_BG 0x00606060u            /* the sheet's ground: 96 grey, clear (the dump writes every pixel opaque) */
#define RB_RIM 0xff868686u           /* 134 grey: the icons' outer rim */
#define RB_DISC 0xff2d2223u          /* (35, 34, 45): a face button's disc */
#define RB_BAR 0xff3b2e2eu           /* (46, 46, 59): the shoulder shapes' fill */
#define RB_INK 0xc6b8b0u             /* (176, 184, 198): the sheet's light ink */
static void rb_face(u32 *t, int tw, int x0, int y0, int w, int h, const char *s, u32 col, int f) {
    int X = x0 * f, Y = y0 * f, W = w * f, H = h * f;
    for (int y = Y; y < Y + H; y++) for (int x = X; x < X + W; x++) t[y * tw + x] = RB_BG;
    float cx = X + W / 2.f, cy = Y + H / 2.f, r = (W < H ? W : H) / 2.f, rim = (float)f;
    for (int y = Y; y < Y + H; y++) for (int x = X; x < X + W; x++) {
        float d = hypotf(x + .5f - cx, y + .5f - cy);
        px_blend(t + y * tw + x, RB_RIM, clamp01(r - d + .5f));
        px_blend(t + y * tw + x, RB_DISC, clamp01(r - rim - d + .5f));
    }
    int bw = (int)(r * 1.05f), bh = (int)(r * 1.0f);
    paint_text(t, tw, s, (int)(cx - bw / 2.f), (int)(cy - bh / 2.f), bw, bh, col);
}
static void rb_shoulder(u32 *t, int tw, int x0, int y0, int w, int h, const char *s, int f) {
    int X = x0 * f, Y = y0 * f, W = w * f, H = h * f;
    for (int y = Y; y < Y + H; y++) for (int x = X; x < X + W; x++) t[y * tw + x] = RB_BAR;
    paint_text(t, tw, s, X + f, Y + f, W - 2 * f, H - 2 * f, RB_INK);
}
void game_texture(u64 hs, u32 *t, int w, int h, int f) {
    if (!g_xbox_prompts || hs != 0x9e01a74dcc198a70ull || w != 128 || h != 64) return;
    int tw = w * f;
    rb_face(t, tw, 74, 2, 16, 16, "A", XB_GREEN, f);
    rb_face(t, tw, 92, 2, 16, 16, "B", XB_RED, f);
    rb_face(t, tw, 110, 2, 16, 16, "X", XB_BLUE, f);
    rb_face(t, tw, 2, 21, 16, 16, "Y", XB_YELLOW, f);
    rb_shoulder(t, tw, 63, 23, 22, 8, "RB", f);     /* inside the R shape (58, 21, 32x12), clear of its slanted ends */
    rb_shoulder(t, tw, 97, 23, 21, 8, "LB", f);     /* inside the L shape (92, 21, 30x12) */
}

