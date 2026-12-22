/* ==========================================================================
 * tm_scene.inc — M535 Yasayan Manzara Temalari (6: Kanyon, 7: Sahil Yolu, 8: Cam Ormani)
 *
 * Katmanli cizim:
 *   1) sc_base (854x480 ARGB) : <isik>_taban.jpg + alt karartma + tabela direkleri
 *   2) sc_shd  (854x270 A8)   : bulanik rakam golgesi * (1 - sc_on)
 *   3) sc_dig  (854x270 A8)   : F_S274 saat rakamlari + iki nokta * (1 - sc_on)
 *   4) motor.png (32x32 RGBA) : molaya kalan sureye gore 101 konum (anchor 16,26)
 *   5) Ust bar (tarih + mevcut baglanti isaretleri + Trip Mate logo)
 *   6) Ride Play tabelasi + 4 alt dugme (mevcut HR[] alanlari) + draw_toast()
 *
 * NOT: stb_image.h kullanici onayiyla tools/tm535/ui/stb_image.h olarak
 *      eklenecektir (STBI_ONLY_JPEG + STBI_ONLY_PNG).
 * ========================================================================== */
#ifndef TM_SCENE_INC
#define TM_SCENE_INC

#define STBI_ONLY_JPEG
#define STBI_ONLY_PNG
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#define SC_DIG_Y0 60
#define SC_DIG_H  270

typedef struct {
    uint32_t rakam;
    uint32_t golge;
} sc_pal_t;

typedef struct {
    int16_t x;
    int16_t y;
} sc_pt_t;

/* 3_kanyon/veri.json -> C tablosu (0:sabah, 1:gunduz, 2:gunbatimi, 3:gece) */
static const sc_pal_t KANYON_PAL[4] = {
    { 0xFFFFFEFEu, 0xFF1F3757u }, /* sabah */
    { 0xFFFFFFFFu, 0xFF1C4972u }, /* gunduz */
    { 0xFFFFFBF8u, 0xFF22284Du }, /* gunbatimi */
    { 0xFFFFECD6u, 0xFF040712u }  /* gece */
};

static const sc_pt_t KANYON_MOTOR[101] = {
    {546,388},{544,387},{542,386},{539,385},{537,383},{534,382},{531,381},{528,379},{525,378},{522,377},
    {519,375},{516,374},{513,372},{510,371},{506,370},{503,368},{500,367},{497,365},{494,364},{490,362},
    {487,361},{484,360},{481,358},{478,357},{475,356},{472,354},{469,353},{466,352},{464,350},{461,349},
    {459,348},{457,346},{455,345},{453,344},{452,343},{450,341},{449,340},{448,339},{446,338},{446,337},
    {445,336},{444,335},{444,333},{443,332},{443,331},{443,330},{443,329},{443,328},{443,327},{444,326},
    {444,325},{445,324},{445,323},{446,322},{447,321},{448,321},{449,320},{450,319},{451,318},{452,317},
    {454,316},{455,315},{456,315},{458,314},{459,313},{460,312},{462,312},{463,311},{465,310},{466,309},
    {467,309},{469,308},{470,307},{471,307},{472,306},{474,305},{475,305},{476,304},{477,303},{478,303},
    {479,302},{479,302},{480,301},{481,301},{481,300},{482,300},{482,299},{482,299},{482,298},{482,298},
    {482,297},{482,297},{482,296},{481,296},{481,295},{480,295},{480,294},{479,294},{478,294},{477,293},
    {476,293}
};

static const sc_pt_t SAHIL_MOTOR[101] = {
    {458,387},{456,386},{452,384},{449,381},{445,379},{440,376},{435,374},{430,371},{425,368},{419,366},
    {414,364},{408,361},{403,359},{398,357},{393,354},{388,352},{384,350},{379,348},{376,347},{372,345},
    {369,343},{366,341},{363,340},{361,338},{359,337},{358,336},{357,334},{356,333},{355,332},{355,331},
    {355,330},{355,329},{355,328},{356,327},{357,327},{358,326},{359,325},{361,324},{363,324},{365,323},
    {367,323},{369,322},{371,322},{373,321},{376,321},{378,321},{381,320},{384,320},{386,320},{389,320},
    {392,319},{395,319},{398,319},{401,319},{404,319},{407,319},{410,319},{413,318},{416,318},{420,318},
    {423,318},{426,318},{430,318},{433,318},{437,318},{440,318},{444,318},{448,318},{452,318},{456,317},
    {460,317},{464,317},{468,317},{472,317},{476,317},{480,317},{484,317},{488,316},{492,316},{497,316},
    {501,316},{504,316},{508,315},{512,315},{516,315},{519,314},{522,314},{525,314},{528,313},{531,313},
    {533,313},{535,312},{537,312},{538,311},{539,311},{540,310},{541,310},{541,309},{541,309},{541,308},
    {541,308}
};

static const sc_pt_t ORMAN_MOTOR[101] = {
    {251,387},{251,386},{250,385},{250,384},{249,382},{249,381},{249,380},{249,378},{249,377},{249,375},
    {250,373},{250,372},{251,370},{252,369},{254,367},{255,365},{257,364},{259,362},{261,361},{264,359},
    {266,357},{269,356},{272,354},{276,353},{279,351},{283,349},{287,348},{291,346},{295,345},{299,343},
    {304,342},{308,340},{313,339},{318,337},{323,336},{328,335},{333,333},{339,332},{344,330},{349,329},
    {355,328},{360,326},{365,325},{370,324},{376,322},{381,321},{386,320},{391,319},{396,317},{401,316},
    {406,315},{410,314},{415,313},{419,311},{423,310},{427,309},{431,308},{434,307},{437,306},{440,305},
    {443,304},{446,303},{448,302},{450,301},{452,300},{454,299},{455,298},{456,297},{457,296},{457,296},
    {458,295},{458,294},{458,293},{457,292},{456,291},{455,291},{454,290},{453,289},{451,289},{450,288},
    {448,287},{445,286},{443,286},{441,285},{438,285},{435,284},{433,283},{430,283},{427,282},{424,282},
    {421,281},{417,281},{414,280},{411,280},{408,279},{405,279},{402,279},{399,278},{396,278},{394,277},
    {391,277}
};

typedef struct {
    const char *sub;          /* /usr/share/tmos/<sub>/ */
    int on_per_light;         /* 1: <isik>_on.png, 0: maske_on.png */
    int has_su;
    uint32_t post, edge, fill, fill_prs, fg;
    const sc_pt_t *motor;
} sc_def_t;

#define SC_DEF_BASE 6
#define SC_DEF_CNT  3
static const sc_def_t SC_DEFS[SC_DEF_CNT] = {
    { "kanyon", 0, 0, 0xFF8B8F90u, 0xFFFFFFFFu, 0xFF6B3A1Eu, 0xFF4E2A15u, 0xFFFFFFFFu, KANYON_MOTOR }, /* 6 */
    { "sahil",  0, 1, 0xFF7D868Cu, 0xFFFFFFFFu, 0xFF0F55B0u, 0xFF0A3D82u, 0xFFFFFFFFu, SAHIL_MOTOR  }, /* 7 */
    { "orman",  0, 0, 0xFF5D4A38u, 0xFF14181Au, 0xFFFFFFFFu, 0xFFD5DAD8u, 0xFF14181Au, ORMAN_MOTOR  }, /* 8 */
};

static const char * const SC_LIGHT_NAME[4] = { "sabah", "gunduz", "gunbatimi", "gece" };

/* Onbellek tamponlari (yalniz sahne temasi secilince ayrilir) */
static uint32_t *sc_base = NULL;   /* 854x480x4 = 1.64 MB */
static uint8_t  *sc_on   = NULL;   /* 854x480x1 = 0.41 MB */
static uint8_t  *sc_su   = NULL;   /* 854x480x1 = 0.41 MB (yalniz Sahil) */
static uint8_t  *sc_dig  = NULL;   /* 854x270x1 = 0.23 MB */
static uint8_t  *sc_shd  = NULL;   /* 854x270x1 = 0.23 MB */
static uint8_t  *sc_tmp  = NULL;   /* 854x270x1 bulaniklik gecici */
static uint8_t  *sc_mot  = NULL;   /* 32x32x4 RGBA */
static int sc_mot_w = 0, sc_mot_h = 0, sc_mot_tried = 0;

static int sc_cur_scene = -1;
static int sc_cur_light = -1;
static int sc_cur_min   = -1;

static void sc_asset_path(char *out, size_t cap, const char *sub, const char *file)
{
#ifndef TM_PROD
    /* Test derlemesi: once SD kart kontrolu */
    snprintf(out, cap, "/mnt/extsd/tm535/sahne/%s%s%s",
             (sub && sub[0]) ? sub : "", (sub && sub[0]) ? "/" : "", file);
    if (access(out, R_OK) == 0) return;
#endif
    snprintf(out, cap, "/usr/share/tmos/%s%s%s",
             (sub && sub[0]) ? sub : "", (sub && sub[0]) ? "/" : "", file);
}

static int scene_avail(int dash_idx)
{
    char p1[160], p2[160];
    const sc_def_t *d;
    if (dash_idx < SC_DEF_BASE || dash_idx >= SC_DEF_BASE + SC_DEF_CNT) return 0;
    d = &SC_DEFS[dash_idx - SC_DEF_BASE];
    sc_asset_path(p1, sizeof p1, d->sub, d->on_per_light ? "gece_on.png" : "maske_on.png");
    sc_asset_path(p2, sizeof p2, d->sub, "gece_taban.jpg");
    if (access(p1, R_OK) != 0 || access(p2, R_OK) != 0) return 0;
    if (d->has_su) {
        sc_asset_path(p1, sizeof p1, d->sub, "maske_su.png");
        if (access(p1, R_OK) != 0) return 0;
    }
    return 1;
}

static int sc_light_now(int clock_m)
{
    int ns = g_night_start, ne = g_night_end;
    night_bounds(&ns, &ne);
    if (night_now()) return 3;             /* gece */
    if (g_theme_mode == 2) return 1;       /* Hep Gunduz */
    if (((clock_m - ne + 1440) % 1440) < 120) return 0;   /* sabah */
    if (((ns - clock_m + 1440) % 1440) < 120) return 2;   /* gunbatimi */
    return 1;                              /* gunduz */
}

static int sc_alloc_bufs(int need_su)
{
    if (!sc_base) sc_base = (uint32_t *)malloc((size_t)CW * CH * 4);
    if (!sc_on)   sc_on   = (uint8_t *)malloc((size_t)CW * CH);
    if (need_su && !sc_su) sc_su = (uint8_t *)malloc((size_t)CW * CH);
    if (!sc_dig)  sc_dig  = (uint8_t *)malloc((size_t)CW * SC_DIG_H);
    if (!sc_shd)  sc_shd  = (uint8_t *)malloc((size_t)CW * SC_DIG_H);
    if (!sc_tmp)  sc_tmp  = (uint8_t *)malloc((size_t)CW * SC_DIG_H);
    return (sc_base && sc_on && (!need_su || sc_su) && sc_dig && sc_shd && sc_tmp);
}

static void sc_load_motor(void)
{
    char p[160];
    int w = 0, h = 0, ch = 0;
    uint8_t *raw;
    if (sc_mot_tried) return;
    sc_mot_tried = 1;
    sc_asset_path(p, sizeof p, NULL, "motor.png");
    raw = stbi_load(p, &w, &h, &ch, 4);
    if (!raw || w <= 0 || h <= 0) {
        if (raw) stbi_image_free(raw);
        L("SCENE motor load fail: %s", p);
        return;
    }
    sc_mot = (uint8_t *)malloc((size_t)w * h * 4);
    if (sc_mot) {
        memcpy(sc_mot, raw, (size_t)w * h * 4);
        sc_mot_w = w;
        sc_mot_h = h;
    }
    stbi_image_free(raw);
}

static int sc_load_mask(const char *sub, const char *file, uint8_t *dst)
{
    char p[160];
    int w = 0, h = 0, ch = 0;
    uint8_t *raw;
    sc_asset_path(p, sizeof p, sub, file);
    raw = stbi_load(p, &w, &h, &ch, 1);
    if (!raw || w != CW || h != CH) {
        if (raw) stbi_image_free(raw);
        L("SCENE mask load fail: %s (%dx%d)", p, w, h);
        return -1;
    }
    memcpy(dst, raw, (size_t)CW * CH);
    stbi_image_free(raw);
    return 0;
}

static int sc_load_base(const char *sub, int light, uint32_t post_col, int add_chrome)
{
    char fn[32], p[160];
    int w = 0, h = 0, ch = 0, x, y;
    uint8_t *raw;
    long t0 = now_ms();

    snprintf(fn, sizeof fn, "%s_taban.jpg", SC_LIGHT_NAME[light]);
    sc_asset_path(p, sizeof p, sub, fn);
    raw = stbi_load(p, &w, &h, &ch, 3);
    if (!raw || w != CW || h != CH) {
        if (raw) stbi_image_free(raw);
        L("SCENE base load fail: %s (%dx%d)", p, w, h);
        return -1;
    }
    for (y = 0; y < CH; y++) {
        uint32_t *dst = sc_base + (size_t)y * CW;
        const uint8_t *sr = raw + (size_t)y * CW * 3;
        for (x = 0; x < CW; x++) {
            dst[x] = 0xFF000000u | ((uint32_t)sr[x * 3] << 16) |
                     ((uint32_t)sr[x * 3 + 1] << 8) | sr[x * 3 + 2];
        }
    }
    stbi_image_free(raw);

    if (add_chrome) {
        /* 1) Alt karartma: (6,12,14), y=376->0, y=423->0.72, y=480->0.90 */
        for (y = 376; y < CH; y++) {
            int a;
            if (y <= 423) a = (y - 376) * 184 / 47;
            else a = 184 + (y - 423) * (230 - 184) / (CH - 423);
            if (a > 255) a = 255;
            uint32_t *dst = sc_base + (size_t)y * CW;
            for (x = 0; x < CW; x++) dst[x] = mix(dst[x], 0xFF060C0Eu, a);
        }

        /* 2) Tabela direkleri: x=674 ve x=785, y=378, 7x40 */
        for (y = 378; y < 378 + 40 && y < CH; y++) {
            uint32_t *dst = sc_base + (size_t)y * CW;
            for (x = 674; x < 674 + 7; x++) dst[x] = post_col;
            for (x = 785; x < 785 + 7; x++) dst[x] = post_col;
        }
    }

    L("SCENE load=%ld ms file=%s", now_ms() - t0, fn);
    return 0;
}

static void sc_blit_glyph_a8(const ui_font_t *f, int x, int y_base, const char *s)
{
    while (*s) {
        const ui_glyph_t *g = fglyph(f, u8next(&s));
        int xx, yy;
        if (!g) continue;
        for (yy = 0; yy < g->h; yy++) {
            int dy = (y_base + g->yoff + yy) - SC_DIG_Y0;
            if (dy < 0 || dy >= SC_DIG_H) continue;
            for (xx = 0; xx < g->w; xx++) {
                int dx = x + g->xoff + xx;
                uint8_t a = f->data[g->off + yy * g->w + xx];
                if (dx >= 0 && dx < CW && a > sc_dig[dy * CW + dx])
                    sc_dig[dy * CW + dx] = a;
            }
        }
        x += g->adv;
    }
}

static void sc_disc_a8(int cx, int cy, int r)
{
    int xx, yy;
    for (yy = cy - r - 1; yy <= cy + r + 1; yy++) {
        int dy_buf = yy - SC_DIG_Y0;
        if (dy_buf < 0 || dy_buf >= SC_DIG_H) continue;
        for (xx = cx - r - 1; xx <= cx + r + 1; xx++) {
            long dx = (xx - cx) * 2, dy = (yy - cy) * 2, d2 = dx * dx + dy * dy;
            long R2 = (long)(2 * r) * (2 * r);
            int cov;
            if (xx < 0 || xx >= CW || d2 > R2 + 4L * r) continue;
            cov = (d2 > R2) ? (int)(255 - 255 * (d2 - R2) / (4L * r)) : 255;
            if (cov > sc_dig[dy_buf * CW + xx]) sc_dig[dy_buf * CW + xx] = (uint8_t)cov;
        }
    }
}

static void sc_box_blur_pass(const uint8_t *src, uint8_t *dst, int r)
{
    int x, y, k = r * 2 + 1;
    /* Yatay */
    for (y = 0; y < SC_DIG_H; y++) {
        const uint8_t *sr = src + (size_t)y * CW;
        uint8_t *tr = sc_tmp + (size_t)y * CW;
        int sum = sr[0] * (r + 1);
        for (x = 1; x <= r && x < CW; x++) sum += sr[x];
        for (x = 0; x < CW; x++) {
            tr[x] = (uint8_t)(sum / k);
            int x_out = x - r, x_in = x + r + 1;
            sum -= sr[x_out < 0 ? 0 : x_out];
            sum += sr[x_in >= CW ? CW - 1 : x_in];
        }
    }
    /* Dikey */
    for (x = 0; x < CW; x++) {
        int sum = sc_tmp[x] * (r + 1);
        for (y = 1; y <= r && y < SC_DIG_H; y++) sum += sc_tmp[y * CW + x];
        for (y = 0; y < SC_DIG_H; y++) {
            dst[y * CW + x] = (uint8_t)(sum / k);
            int y_out = y - r, y_in = y + r + 1;
            sum -= sc_tmp[(y_out < 0 ? 0 : y_out) * CW + x];
            sum += sc_tmp[(y_in >= SC_DIG_H ? SC_DIG_H - 1 : y_in) * CW + x];
        }
    }
}

static void sc_build_digits(int hh, int mm)
{
    char shh[4], smm[4];
    int wh;
    snprintf(shh, sizeof shh, "%02d", hh);
    snprintf(smm, sizeof smm, "%02d", mm);
    memset(sc_dig, 0, (size_t)CW * SC_DIG_H);

    wh = ftext_w(&F_S220, shh);
    sc_blit_glyph_a8(&F_S220, 404 - wh, 292, shh);
    sc_blit_glyph_a8(&F_S220, 450, 292, smm);
    sc_disc_a8(427, 186, 11);
    sc_disc_a8(427, 240, 11);

    /* ~12 px sigma icin 3 gecisli kutu bulanikligi (yaricap=7 -> sigma ~7.3*sqrt(3)=12.6) */
    sc_box_blur_pass(sc_dig, sc_shd, 7);
    sc_box_blur_pass(sc_shd, sc_shd, 7);
    sc_box_blur_pass(sc_shd, sc_shd, 7);
}

static void sc_draw_motor(int x_anchor, int y_anchor)
{
    int x, y;
    if (!sc_mot) return;
    for (y = 0; y < sc_mot_h; y++) {
        int dy = y_anchor - 26 + y;
        if (dy < 0 || dy >= CH) continue;
        for (x = 0; x < sc_mot_w; x++) {
            int dx = x_anchor - 16 + x;
            const uint8_t *p;
            uint8_t a;
            if (dx < 0 || dx >= CW) continue;
            p = sc_mot + (size_t)(y * sc_mot_w + x) * 4;
            a = p[3];
            if (a) {
                uint32_t col = 0xFF000000u | ((uint32_t)p[0] << 16) | ((uint32_t)p[1] << 8) | p[2];
                px_blend(dx, dy, col, a);
            }
        }
    }
}

static void sc_draw_triangle(int x0, int y_mid, int w, int h, uint32_t col)
{
    int y, hh = h / 2;
    for (y = -hh; y <= hh; y++) {
        int span = w * (hh - abs(y)) / (hh ? hh : 1);
        int x;
        for (x = 0; x < span; x++) px_blend(x0 + x, y_mid + y, col, 255);
    }
}

static int draw_menu_scene(int sahne)
{
    static const char * const DAYS_TR[7] = {
        "Pazar", "Pazartesi", "Sal\xC4\xB1", "\xC3\x87" "ar\xC5\x9F" "amba",
        "Per\xC5\x9F" "embe", "Cuma", "Cumartesi"
    };
    static const char * const MONS_TR[12] = {
        "Ocak", "\xC5\x9E" "ubat", "Mart", "Nisan", "May\xC4\xB1s", "Haziran",
        "Temmuz", "A\xC4\x9Fustos", "Eyl\xC3\xBCl", "Ekim", "Kas\xC4\xB1m", "Aral\xC4\xB1k"
    };
    time_t tt = time(NULL);
    struct tm *lt = localtime(&tt);
    int hh = lt ? lt->tm_hour : 12, mm = lt ? lt->tm_min : 0;
    int cm = hh * 60 + mm;
    int light = sc_light_now(cm);
    const sc_pal_t *pal = &KANYON_PAL[light];
    int x, y, i;
    char sdate[48];

    const sc_def_t *def;
    int need_scene, need_light;

    if (sahne < SC_DEF_BASE || sahne >= SC_DEF_BASE + SC_DEF_CNT) return -1;
    def = &SC_DEFS[sahne - SC_DEF_BASE];
    if (!sc_alloc_bufs(def->has_su)) return -1;

    need_scene = (sc_cur_scene != sahne);
    need_light = need_scene || (sc_cur_light != light);
    if (need_scene || need_light) {
        sc_cur_scene = -1;
        sc_cur_light = -1;
        if (need_scene) {
            if (!def->on_per_light && sc_load_mask(def->sub, "maske_on.png", sc_on) != 0) return -1;
            if (def->has_su && sc_load_mask(def->sub, "maske_su.png", sc_su) != 0) return -1;
            sc_load_motor();
        }
        if (def->on_per_light) {
            char mfn[32];
            snprintf(mfn, sizeof mfn, "%s_on.png", SC_LIGHT_NAME[light]);
            if (sc_load_mask(def->sub, mfn, sc_on) != 0) return -1;
        }
        if (sc_load_base(def->sub, light, def->post, 1) != 0) return -1;
        sc_cur_scene = sahne;
        sc_cur_light = light;
    }
    if (sc_cur_min != cm) {
        sc_build_digits(hh, mm);
        sc_cur_min = cm;
    }

    clock_min = cm;

    /* 1) Zemin -> cv */
    memcpy(cv, sc_base, (size_t)CW * CH * 4);

    /* 2-3) Golge + Rakam (maske_on arkasinda) */
    for (y = 0; y < SC_DIG_H; y++) {
        int cy = SC_DIG_Y0 + y;
        uint32_t *dst = cv + (size_t)cy * CW;
        const uint8_t *om = sc_on + (size_t)cy * CW;
        const uint8_t *sh = sc_shd + (size_t)y * CW;
        const uint8_t *dg = sc_dig + (size_t)y * CW;
        for (x = 0; x < CW; x++) {
            int vis = 255 - om[x];
            if (!vis) continue;
            if (sh[x]) {
                int sa = (sh[x] * vis * 230) / (255 * 255); /* 0.90 */
                if (sa) dst[x] = mix(dst[x], pal->golge, sa);
            }
            if (dg[x]) {
                int da = (dg[x] * vis) / 255;
                if (da) dst[x] = mix(dst[x], pal->rakam, da);
            }
        }
    }

    /* 3b) Yalniz has_su (Sahil): suya hareketsiz dalgali yansima */
    if (def->has_su && sc_su) {
        for (y = 292; y <= 401; y++) {
            int v = y - 292;
            int sy_abs = 291 - (int)(1.45f * (float)v);
            int sy, dxi;
            float dx, wave;
            uint32_t *dst;
            const uint8_t *su, *dg;
            if (sy_abs < 90) break;
            sy = sy_abs - SC_DIG_Y0;
            if (sy < 0 || sy >= SC_DIG_H) break;
            dx = sinf((float)v * 0.62f) * (float)v * 0.045f + sinf((float)v * 0.23f + 1.0f) * (float)v * 0.05f;
            dxi = (int)(dx >= 0.0f ? dx + 0.5f : dx - 0.5f);
            wave = 0.62f * (1.0f - (float)v / 112.0f) * (0.72f + 0.28f * sinf((float)v * 1.1f + sinf((float)v * 0.37f) * 2.0f));
            if (wave <= 0.0f) continue;
            dst = cv + (size_t)y * CW;
            su  = sc_su + (size_t)y * CW;
            dg  = sc_dig + (size_t)sy * CW;
            for (x = 0; x < CW; x++) {
                int sx = x - dxi;
                int a;
                if (sx < 0 || sx >= CW || !su[x] || !dg[sx]) continue;
                a = (int)(wave * (float)dg[sx] * (float)su[x] / 255.0f);
                if (a > 0) dst[x] = mix(dst[x], pal->rakam, a > 255 ? 255 : a);
            }
        }
    }

    /* 4) Motor = molaya kalan sure */
    {
        int toplam = BREAK_MINS[g_break_idx];
        int idx = 0;
        if (toplam > 0) {
            idx = (toplam - g_break_rem_min) * 100 / toplam;
            if (idx < 0) idx = 0;
            if (idx > 100) idx = 100;
        }
        sc_draw_motor(def->motor[idx].x, def->motor[idx].y);
    }

    /* 5) Sol ust tarih + mevcut baglanti uyarilari + sag ust logo */
    if (lt) snprintf(sdate, sizeof sdate, "%s, %d %s", DAYS_TR[lt->tm_wday % 7], lt->tm_mday, MONS_TR[lt->tm_mon % 12]);
    else snprintf(sdate, sizeof sdate, "Trip Mate");
    ftext(&F_B22, 27, 25, sdate, 0xFF060C0Eu);
    ftext(&F_B22, 26, 24, sdate, 0xFFFFFFFFu);

    /* Mevcut baglanti isaretleri (draw_topbar() uyarilari kaybolmasin) */
    {
        int ix = 26 + ftext_w(&F_B22, sdate) + 18;
        icon(&IC_sdyok_28, ix, 22, T.accent);
        icon(&IC_wifi_28, ix + 34, 22, engine_ok ? T.good : T.mute);
        icon(&IC_bt_28, ix + 68, 22, engine_ok ? T.good : T.mute);
    }
    {
        int lw = ftext_w(&F_B24, "Trip Mate");
        ftext(&F_B24, CW - 24 - lw + 1, 21, "Trip Mate", 0xFF060C0Eu);
        ftext(&F_B24, CW - 24 - lw, 20, "Trip Mate", 0xFFFFFFFFu);
        logo(CW - 24 - lw - 8 - UI_LOGO_W, 14);
    }

    /* 6) Ride Play tabelasi (640, 304, 186, 74) — renkler SC_DEFS tablosundan */
    {
        int prs = (press == H_CP);
        uint32_t fill = prs ? def->fill_prs : def->fill;
        rrect(640, 304, 186, 74, 11, def->edge, def->edge, 0, 0);
        rrect(644, 308, 178, 66, 8, fill, fill, 0, 0);
        sc_draw_triangle(662, 341, 18, 22, def->fg);
        ftext(&F_B28, 688, 326, "Ride Play", def->fg);
        HR[H_CP][0] = 640; HR[H_CP][1] = 304; HR[H_CP][2] = 186; HR[H_CP][3] = 74;
    }

    /* 7) Alt 4 dugme — mevcut HR alanlari */
    {
        static const int BX[4] = { 18, 224, 430, 636 };
        static const int ID[4] = { H_BRI, H_MOLA, H_FOCUS, H_SET };
        static const char * const LB[4] = { "PARLAKLIK", "MOLA", "ODAK", "AYARLAR" };
        const ui_icon_t *IC[4] = { &IC_gunduz_36, &IC_mola_30, &IC_odak_36, &IC_ayar_36 };
        for (i = 0; i < 4; i++) {
            int bx = BX[i], by = 402, bw = 200, bh = 74;
            const char *lbl = TR(LB[i]);
            const ui_font_t *fn = &F_B18;
            int iw = IC[i]->w, tw, total_w, sx;
            if (press == ID[i]) {
                int rx, ry;
                for (ry = by; ry < by + bh; ry++)
                    for (rx = bx; rx < bx + bw; rx++)
                        px_blend(rx, ry, 0xFFFFFFFFu, 41); /* ~16% */
                rrect(bx, by, bw, bh, 12, 0x00000000u, 0x00000000u, 0xFFFFFFFFu, 0);
            }
            tw = ftext_w(fn, lbl);
            if (iw + 10 + tw > bw - 12) { fn = &F_B14; tw = ftext_w(fn, lbl); }
            total_w = iw + 10 + tw;
            sx = bx + (bw - total_w) / 2;
            icon(IC[i], sx, by + (bh - IC[i]->h) / 2, 0xFFFFFFFFu);
            ftext(fn, sx + iw + 10, by + (bh - fn->size) / 2 - 2, lbl, 0xFFFFFFFFu);
            HR[ID[i]][0] = bx; HR[ID[i]][1] = by; HR[ID[i]][2] = bw; HR[ID[i]][3] = bh;
        }
        HR[H_ACT][0] = HR[H_ACT][2] = 0;
        HR[H_BADGE][0] = HR[H_BADGE][2] = 0;
        HR[H_MODE][0] = HR[H_MODE][2] = 0;
    }

    return 0;
}

#endif /* TM_SCENE_INC */
