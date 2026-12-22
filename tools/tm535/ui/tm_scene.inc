/* ==========================================================================
 * tm_scene.inc — M535 Yasayan Manzara Temalari (6: Kanyon, 7: Sahil, 8: Orman, 9: Otoyol, 10: Uydu)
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

static const sc_pt_t OTOYOL_MOTOR[101] = {
    {441,387},{440,386},{438,385},{435,383},{433,381},{430,379},{428,377},{425,376},{423,374},{421,372},
    {419,370},{417,368},{415,366},{413,364},{411,362},{410,361},{408,359},{406,357},{405,355},{403,354},
    {402,352},{400,350},{399,349},{397,347},{396,346},{395,344},{393,343},{392,341},{391,340},{390,338},
    {389,337},{388,335},{387,334},{386,333},{385,331},{384,330},{384,329},{383,327},{382,326},{382,325},
    {381,324},{380,323},{380,321},{379,320},{379,319},{378,318},{378,317},{378,316},{377,315},{377,314},
    {377,313},{377,312},{376,311},{376,310},{376,309},{376,308},{376,307},{376,306},{376,305},{376,305},
    {376,304},{376,303},{377,302},{377,301},{377,300},{377,300},{377,299},{378,298},{378,297},{378,297},
    {379,296},{379,295},{379,295},{380,294},{380,293},{381,293},{381,292},{382,291},{382,291},{383,290},
    {384,290},{384,289},{385,289},{386,288},{386,288},{387,287},{388,287},{388,286},{389,286},{390,285},
    {391,285},{392,284},{392,284},{393,283},{394,283},{395,283},{396,282},{397,282},{398,282},{399,282},
    {399,282}
};

typedef struct {
    const char *sub;          /* /usr/share/tmos/<sub>/ */
    int on_per_light;         /* 1: <isik>_on.png, 0: maske_on.png */
    int has_su;
    uint32_t post, edge, fill, fill_prs, fg;
    const sc_pt_t *motor;
} sc_def_t;

#define SC_DEF_BASE 6
#define SC_DEF_CNT  5
static const sc_def_t SC_DEFS[SC_DEF_CNT] = {
    { "kanyon", 0, 0, 0xFF8B8F90u, 0xFFFFFFFFu, 0xFF6B3A1Eu, 0xFF4E2A15u, 0xFFFFFFFFu, KANYON_MOTOR }, /* 6 */
    { "sahil",  0, 1, 0xFF7D868Cu, 0xFFFFFFFFu, 0xFF0F55B0u, 0xFF0A3D82u, 0xFFFFFFFFu, SAHIL_MOTOR  }, /* 7 */
    { "orman",  0, 0, 0xFF5D4A38u, 0xFF14181Au, 0xFFFFFFFFu, 0xFFD5DAD8u, 0xFF14181Au, ORMAN_MOTOR  }, /* 8 */
    { "otoyol", 0, 0, 0xFF8B9296u, 0xFFFFFFFFu, 0xFF0A7A3Du, 0xFF07592Cu, 0xFFFFFFFFu, OTOYOL_MOTOR }, /* 9 */
    { "uydu",   0, 0, 0,           0,           0,           0,           0,           NULL         }, /* 10 */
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

/* Gokyuzu alt siniri: sutun = x / 2, deger = gokyuzunun bittigi satir */
static const uint8_t SC_SKY[4][427] = {
    { /* kanyon (6) */
        52,52,52,49,32,32,27,25,25,25,25,25,25,25,26,26,26,29,29,29,
        29,36,38,40,40,44,45,46,51,51,52,52,53,53,54,54,54,54,54,54,
        54,54,54,54,54,54,54,54,54,54,54,54,54,54,54,54,54,54,53,53,
        53,53,53,53,53,53,53,53,53,52,52,52,52,51,51,51,50,50,50,50,
        50,50,50,50,50,50,50,50,50,50,50,50,50,50,50,50,50,50,51,52,
        52,52,52,52,52,56,58,64,70,70,70,70,70,70,70,70,70,70,70,70,
        71,71,71,71,71,71,72,72,75,76,81,86,87,87,92,93,97,97,98,98,
        98,98,98,97,97,96,96,96,96,96,96,96,96,97,97,97,98,99,99,100,
        100,101,104,104,105,105,110,111,112,112,113,113,113,113,113,113,112,112,112,111,
        110,109,109,108,108,108,108,108,108,108,108,108,112,113,119,120,120,121,128,128,
        128,128,128,128,128,128,128,128,128,128,129,130,131,146,146,146,146,146,146,146,
        146,146,146,146,146,146,146,146,146,146,147,147,147,147,147,147,146,146,146,146,
        146,146,146,145,145,143,141,140,140,140,140,139,139,138,137,137,136,136,136,136,
        135,135,135,135,135,135,136,136,136,136,136,136,137,137,137,137,137,137,137,137,
        137,137,137,128,112,108,108,107,107,107,107,107,110,110,110,110,110,110,109,109,
        109,109,90,88,74,74,74,74,78,78,78,78,80,80,80,80,80,78,77,77,
        77,77,76,76,73,72,72,72,72,70,70,68,68,67,66,66,66,66,65,65,
        65,64,64,64,64,64,64,64,65,65,65,65,65,65,66,67,67,68,69,70,
        71,72,73,76,80,81,81,81,82,83,83,83,83,83,83,83,83,82,81,81,
        80,77,77,76,75,75,75,75,76,76,78,80,96,97,98,98,98,98,98,97,
        97,97,97,97,98,98,98,99,109,110,111,111,111,111,111,110,109,108,108,107,
        107,107,107,107,107,105,105
    },
    { /* sahil (7) */
        251,251,251,251,251,251,251,251,251,251,251,251,251,251,251,251,251,251,251,251,
        251,251,251,251,251,251,251,251,251,251,251,251,251,251,251,251,251,251,251,251,
        251,251,251,251,251,251,251,251,251,251,251,251,251,251,251,251,251,251,251,251,
        251,251,251,251,251,251,251,251,251,251,251,251,251,251,251,251,251,251,251,251,
        251,251,251,251,251,251,251,251,251,251,251,251,251,251,251,251,251,251,251,251,
        251,251,251,251,251,251,251,251,251,251,251,251,251,251,251,251,251,251,251,251,
        251,251,251,251,251,251,251,251,251,251,251,251,251,251,251,251,251,251,251,251,
        251,251,251,251,251,251,251,251,251,251,251,251,251,251,251,251,251,251,251,251,
        251,251,251,251,251,251,251,251,251,251,251,251,251,251,251,251,251,251,251,251,
        251,251,251,251,251,251,251,251,251,251,251,251,251,251,251,251,251,251,251,251,
        251,251,251,251,251,251,251,251,251,251,251,251,251,251,251,251,249,248,244,244,
        239,237,232,230,221,219,217,213,208,207,200,200,200,200,200,192,192,176,168,165,
        160,160,158,154,151,146,146,146,146,149,150,151,154,157,160,164,164,165,166,166,
        168,168,169,170,170,172,173,177,178,179,180,181,183,183,183,183,182,180,176,176,
        173,171,170,168,166,160,160,157,157,156,156,153,153,152,151,148,145,145,144,144,
        144,144,144,144,141,141,139,136,136,136,136,136,136,136,128,128,124,123,123,119,
        118,116,113,112,103,101,96,93,91,91,91,91,94,96,96,107,113,114,116,118,
        118,118,118,118,117,116,113,112,110,105,100,100,95,92,88,88,88,88,88,90,
        90,90,90,92,93,94,97,99,100,100,103,106,107,107,107,107,104,102,100,100,
        99,97,97,97,84,84,82,82,82,69,67,64,58,57,50,47,45,45,44,42,
        30,29,29,28,27,26,25,25,25,25,25,22,22,22,20,20,18,18,18,18,
        20,20,20,21,21,21,22
    },
    { /* orman (8) */
        20,20,24,24,24,25,26,26,27,32,32,32,32,32,36,36,36,37,43,44,
        44,44,44,48,48,48,48,48,48,48,52,52,56,58,59,59,60,63,63,63,
        63,64,64,64,59,59,59,58,58,58,58,58,58,58,58,58,58,57,57,57,
        56,56,56,56,56,56,54,53,48,48,48,42,42,42,41,40,41,40,40,41,
        41,41,41,48,48,48,48,48,48,48,54,56,56,56,56,56,56,58,56,56,
        58,58,59,60,60,60,60,60,58,58,58,58,58,56,58,58,64,64,64,64,
        64,64,68,68,68,68,68,68,68,68,68,68,68,68,70,70,70,70,70,70,
        70,72,72,74,74,75,76,77,80,80,80,80,80,80,80,80,80,80,80,80,
        80,80,80,80,80,84,84,84,86,87,88,90,92,96,96,96,96,96,102,102,
        104,104,107,108,108,112,112,112,117,117,118,119,122,122,122,123,124,124,124,124,
        124,124,124,124,124,124,124,125,125,126,126,126,126,126,126,126,126,126,124,123,
        122,121,120,120,120,120,122,127,128,133,134,136,138,139,140,140,141,142,142,142,
        144,144,144,144,144,144,144,144,144,144,144,144,144,144,144,145,148,149,149,149,
        149,149,149,149,145,145,145,145,145,145,145,144,142,142,142,141,141,141,138,138,
        138,138,141,142,142,142,142,142,144,144,144,144,144,142,141,140,138,138,138,138,
        138,138,138,138,138,138,138,138,138,140,141,141,141,141,141,141,144,144,144,145,
        145,149,151,151,152,156,156,158,158,158,158,158,158,158,159,160,160,160,160,160,
        160,160,159,159,159,158,158,158,156,156,153,153,153,154,153,153,153,152,152,152,
        152,152,152,152,152,152,152,152,152,152,150,150,149,149,148,148,147,147,147,146,
        145,145,144,144,142,142,144,144,144,144,144,144,145,145,144,144,144,142,140,138,
        138,136,136,136,136,136,133,132,128,128,128,128,132,134,134,134,134,132,132,128,
        128,128,128,128,128,128,128
    },
    { /* otoyol (9) */
        164,164,168,168,169,169,169,169,168,168,168,168,168,168,169,169,169,169,169,169,
        171,171,171,171,170,168,164,164,164,161,161,161,161,160,159,159,158,157,156,155,
        153,152,152,151,149,148,147,144,142,139,138,136,136,136,136,136,136,136,136,136,
        136,136,135,135,135,133,130,129,128,127,125,124,121,120,114,114,114,113,113,113,
        110,110,109,109,109,109,110,113,117,118,119,120,121,122,123,123,125,127,128,128,
        129,129,129,129,129,129,129,131,132,136,136,137,137,137,139,140,141,142,143,143,
        144,145,145,145,145,145,145,145,146,146,146,146,147,147,147,147,147,147,146,146,
        145,144,143,141,139,136,134,133,131,131,131,131,131,131,131,128,126,126,126,126,
        128,128,128,134,136,137,139,141,144,144,147,150,156,157,157,157,157,157,157,157,
        160,160,162,162,164,164,164,164,172,172,173,173,174,176,176,176,176,176,176,176,
        176,176,176,176,176,179,181,184,186,189,191,194,196,199,201,204,206,206,206,206,
        206,206,206,207,207,207,207,207,207,207,207,207,207,207,207,207,207,208,208,208,
        208,208,208,208,208,208,208,208,208,208,208,209,209,209,209,209,209,209,209,209,
        209,209,209,209,209,210,210,210,210,210,210,210,210,209,208,206,205,204,203,202,
        201,199,198,197,197,193,193,193,191,190,189,183,179,177,177,177,176,176,176,161,
        160,160,158,156,156,156,155,153,153,143,139,138,137,136,136,130,129,128,128,128,
        126,124,124,123,122,122,122,122,134,138,144,144,147,147,152,154,158,160,160,161,
        161,161,161,161,160,160,160,160,160,160,160,160,160,160,158,156,156,156,156,156,
        156,159,160,160,160,164,166,166,168,168,169,172,172,176,176,176,176,176,176,181,
        188,189,189,192,192,192,197,199,200,201,202,204,204,205,206,208,209,209,211,211,
        213,214,215,217,218,219,220,221,222,222,222,222,222,222,222,222,222,225,225,226,
        226,226,225,226,226,225,225
    }
};
static const int16_t SC_DUSK_X[4] = { 700, 700, 690, 640 };   /* gunesin battigi x */
#define SC_DAWN_X 120                                          /* gunesin dogdugu x */

static int sc_sky_i = -1;      /* 0..3 = sahne - SC_DEF_BASE, uydu = -1 */

/* Sabah (0) / gun batimi (2) rengi: gokyuzu yeniden boyanir, yer isiga gore carpilir */
static void sc_tint_sky(int light)
{
    const uint8_t *sky;
    uint32_t top = light ? 0xFF3E3F7Eu : 0xFF4A6A9Eu;
    uint32_t bot = light ? 0xFFF0805Cu : 0xFFF6B98Au;
    int sa = light ? 215 : 190;
    int gr = light ? 238 : 245, gg = light ? 160 : 205, gb = light ? 140 : 180;
    int x, y, hz = 1;

    if (sc_sky_i < 0) return;
    sky = SC_SKY[sc_sky_i];
    for (x = 0; x < 427; x++) if (sky[x] > hz) hz = sky[x];
    for (y = 0; y < CH; y++) {
        uint32_t *dst = sc_base + (size_t)y * CW;
        int k = y * 255 / hz;
        uint32_t sc = mix(top, bot, k > 255 ? 255 : k);
        for (x = 0; x < CW; x++) {
            uint32_t p = dst[x];
            if (y < sky[x >> 1]) dst[x] = mix(p, sc, sa);
            else dst[x] = 0xFF000000u
                        | ((((p >> 16) & 255) * (uint32_t)gr / 255) << 16)
                        | ((((p >> 8) & 255) * (uint32_t)gg / 255) << 8)
                        | ((p & 255) * (uint32_t)gb / 255);
        }
    }
}

/* Gunduz yayi: el = gun dogumundan beri gecen dakika */
static void sc_day_pos(int el, int dur, int *cx, int *cy)
{
    float t = (float)el / (float)dur;
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    *cx = 185 + (int)(t * 484.0f + 0.5f);
    *cy = 128 - (int)(sinf(t * 3.14159265f) * 82.0f + 0.5f);
}

/* Eski sc_draw_celestial()'in yerine */
static void sc_draw_celestial(int light, int cm)
{
    /* sira: sabah, gunduz, gun batimi, gece */
    static const uint32_t HCOL[4] = { 0xFFFFD79Au, 0xFFFFF1C4u, 0xFFFFB070u, 0xFFA8C4F0u };
    static const uint32_t CIN[4]  = { 0xFFFFF4D0u, 0xFFFFFBE8u, 0xFFFFE7A8u, 0xFFEEF3FFu };
    static const uint32_t COUT[4] = { 0xFFFFC460u, 0xFFFFDF78u, 0xFFFF9440u, 0xFFC5D4EEu };
    static const int HR_[4] = { 110, 72, 120, 64 }, DR_[4] = { 26, 22, 26, 19 }, HA_[4] = { 125, 72, 140, 52 };
    int ns = g_night_start, ne = g_night_end;
    int cm15 = (cm / 15) * 15, dur, cx, cy, x, y, x0, x1, y0, y1;
    int halo_r = HR_[light], disk_r = DR_[light];
    const uint8_t *sky;

    if (sc_sky_i < 0) return;
    sky = SC_SKY[sc_sky_i];
    night_bounds(&ns, &ne);
    dur = (ns - ne + 1440) % 1440;
    if (dur <= 0) dur = 720;

    if (light == 0 || light == 2) {
        /* Ufuk cizgisinden gunduz yayina (ya da tersi) duz gecis: 120 dk */
        int sx = light ? SC_DUSK_X[sc_sky_i] : SC_DAWN_X, sy = sky[sx >> 1], ex, ey;
        float t = (float)(light ? (ns - cm15 + 1440) % 1440 : (cm15 - ne + 1440) % 1440) / 120.0f;
        if (t > 1.0f) t = (t > 6.0f) ? 0.0f : 1.0f;   /* 15 dk yuvarlama siniri asarsa ufukta kal */
        sc_day_pos(light ? dur - 120 : 120, dur, &ex, &ey);
        cx = sx + (int)((float)(ex - sx) * t);
        cy = sy + (int)((float)(ey - sy) * t);
    } else if (light == 1) {
        int el = (cm15 - ne + 1440) % 1440;
        if (el > dur) el = dur / 2;                       /* Hep gunduz, gece saatinde: tepede */
        sc_day_pos(el, dur, &cx, &cy);
    } else {
        int nd = 1440 - dur, el = (cm15 - ns + 1440) % 1440;
        float t;
        if (el >= 1425) el = 0;                           /* 15 dk yuvarlama batimin gerisine dustu */
        if (el > nd) el = nd / 2;                         /* Hep gece, gunduz saatinde: tepede */
        t = (float)el / (float)nd;
        cx = 110 + (int)(t * 634.0f + 0.5f);
        cy = 148 - (int)(sinf(t * 3.14159265f) * 102.0f + 0.5f);
    }

    x0 = cx - halo_r; if (x0 < 0) x0 = 0;
    x1 = cx + halo_r; if (x1 >= CW) x1 = CW - 1;
    y0 = cy - halo_r; if (y0 < 0) y0 = 0;
    y1 = cy + halo_r; if (y1 >= CH) y1 = CH - 1;

    for (y = y0; y <= y1; y++) {
        uint32_t *dst = cv + (size_t)y * CW;
        const uint8_t *om = sc_on + (size_t)y * CW;
        for (x = x0; x <= x1; x++) {
            int e = sky[x >> 1], vis, a;
            float dx, dy, d, k;
            if (y > e) continue;                          /* dagin / denizin arkasi */
            vis = 255 - om[x];
            if (y >= e - 1) vis = vis * 120 / 255;
            if (!vis) continue;
            dx = (float)(x - cx); dy = (float)(y - cy);
            d = sqrtf(dx * dx + dy * dy);
            if (d > (float)halo_r) continue;
            k = 1.0f - d / (float)halo_r;
            a = (int)(k * k * (float)HA_[light] * (float)vis / 255.0f);
            if (a > 0) dst[x] = mix(dst[x], HCOL[light], a);
            k = ((float)disk_r + 1.0f - d) * 0.65f;
            if (k > 1.0f) k = 1.0f;
            if (k > 0.0f) {
                int rt = (int)(d * 255.0f / (float)disk_r);
                uint32_t col = mix(CIN[light], COUT[light], rt > 255 ? 255 : rt);
                if (light == 3) {                         /* ay kraterleri (v1.2.8'deki) */
                    float c1 = (dx + 6.0f) * (dx + 6.0f) + (dy + 4.0f) * (dy + 4.0f);
                    float c2 = (dx - 5.0f) * (dx - 5.0f) + (dy - 6.0f) * (dy - 6.0f);
                    float c3 = (dx + 2.0f) * (dx + 2.0f) + (dy - 9.0f) * (dy - 9.0f);
                    if (c1 < 25.0f) col = mix(col, 0xFF9FB2D2u, 70);
                    else if (c2 < 16.0f) col = mix(col, 0xFF9FB2D2u, 55);
                    else if (c3 < 9.0f) col = mix(col, 0xFF9FB2D2u, 50);
                }
                a = (int)(k * (float)vis);
                if (a > 0) dst[x] = mix(dst[x], col, a);
            }
        }
    }
}

static int sc_load_base(const char *sub, int light, uint32_t post_col, int add_chrome)
{
    char fn[32], p[160];
    int w = 0, h = 0, ch = 0, x, y;
    uint8_t *raw;
    long t0 = now_ms();

    snprintf(fn, sizeof fn, "%s_taban.jpg", (light == 3) ? "gece" : "gunduz");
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

    if (light == 0 || light == 2) sc_tint_sky(light);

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

    if (sahne < SC_DEF_BASE || sahne >= 10) return -1;
    def = &SC_DEFS[sahne - SC_DEF_BASE];
    sc_sky_i = sahne - SC_DEF_BASE;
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

    /* 1b) Hareketli Gunes / Ay (15 dk adim, maske_on ve saat arkasinda) */
    sc_draw_celestial(light, cm);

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

/* ---------------------------------------------------------------- Uydu (g_dash = 10) */
#define UY_PI 3.14159265f
#define UY_PX 427
#define UY_PY 440
#define UY_RT 385.0f
#define UY_RS 258.0f
#define UY_RD 86.0f

typedef struct {
    uint32_t d0, d1, num, a0, a1, ink, hot, sh;
    int sa;
} uy_pal_t;

static const uy_pal_t UY_PAL[2] = {
    { 0xFF1D5445u, 0xFF0C2F26u, 0xFFF3F6EEu, 0xFFFBFCFAu, 0xFF8F9C96u, 0xFF14261Fu, 0xFFD8400Fu, 0xFF0C201Au, 107 }, /* gunduz */
    { 0xFFEAF8D2u, 0xFFB4D79Au, 0xFF0B2219u, 0xFF5E7F73u, 0xFF20392Fu, 0xFFDCEFD6u, 0xFFFF6433u, 0xFF000000u, 153 }  /* gece */
};

static float uy_c01(float v) { return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v); }

static void uy_px(int x, int y, uint32_t c, int a)
{
    if (x < 0 || y < 0 || x >= CW || y >= CH) return;
    px_blend(x, y, c, a * (255 - sc_on[y * CW + x]) / 255);
}

static void uy_poly(const float p[][2], int n, float soft, int alpha,
                    uint32_t c0, uint32_t c1, float ca, float sa)
{
    float e[4][4], fx0 = 1e9f, fy0 = 1e9f, fx1 = -1e9f, fy1 = -1e9f;
    int i, x, y, x0, y0, x1, y1;
    for (i = 0; i < n; i++) {
        const float *a = p[i], *b = p[(i + 1) % n];
        float dx = b[0] - a[0], dy = b[1] - a[1], l = sqrtf(dx * dx + dy * dy);
        e[i][0] = -dy / l; e[i][1] = dx / l; e[i][2] = a[0]; e[i][3] = a[1];
        fx0 = fminf(fx0, a[0]); fx1 = fmaxf(fx1, a[0]);
        fy0 = fminf(fy0, a[1]); fy1 = fmaxf(fy1, a[1]);
    }
    x0 = (int)fmaxf(0, fx0 - soft); x1 = (int)fminf(CW - 1, fx1 + soft + 1);
    y0 = (int)fmaxf(0, fy0 - soft); y1 = (int)fminf(CH - 1, fy1 + soft + 1);
    for (y = y0; y <= y1; y++)
        for (x = x0; x <= x1; x++) {
            float d = 1e9f, k;
            uint32_t c = c0;
            for (i = 0; i < n; i++)
                d = fminf(d, (x + 0.5f - e[i][2]) * e[i][0] + (y + 0.5f - e[i][3]) * e[i][1]);
            k = d / soft + 0.5f;
            if (k <= 0.0f) continue;
            if (c1) c = mix(c0, c1, (int)(255 * uy_c01(((x - UY_PX) * ca + (y - UY_PY) * sa + 24.0f) / 48.0f)));
            uy_px(x, y, c, (int)(uy_c01(k) * alpha));
        }
}

static void uy_rot(const float q[][2], float p[][2], int n, float ca, float sa, float ox, float oy)
{
    int i;
    for (i = 0; i < n; i++) {
        p[i][0] = UY_PX + q[i][0] * ca - q[i][1] * sa + ox;
        p[i][1] = UY_PY + q[i][0] * sa + q[i][1] * ca + oy;
    }
}

static void uy_disk(float cx, float cy, const uy_pal_t *p)
{
    int x, y;
    for (y = (int)(cy - UY_RD - 8); y < cy + UY_RD + 26; y++)
        for (x = (int)(cx - UY_RD - 12); x < cx + UY_RD + 22; x++) {
            float dx = x + 0.5f - cx, dy = y + 0.5f - cy, r = sqrtf(dx * dx + dy * dy);
            if (r > UY_RD - 1) {
                float rs = sqrtf((dx - 5) * (dx - 5) + (dy - 9) * (dy - 9));
                float k = (UY_RD - rs) / 20.0f + 0.5f;
                if (k > 0) uy_px(x, y, p->sh, (int)(uy_c01(k) * p->sa));
            }
            if (r < UY_RD + 0.5f) {
                int t = (int)(255 * uy_c01(((dx + 50) * 100 + (dy + UY_RD) * 2 * UY_RD) / (10000 + 4 * UY_RD * UY_RD)));
                float rim = r - (UY_RD - 4) + 0.5f;
                uint32_t c = mix(p->d0, p->d1, t);
                if (rim > 0) c = mix(c, mix(p->a0, p->a1, t), (int)(255 * uy_c01(rim)));
                uy_px(x, y, c, (int)(255 * uy_c01(UY_RD - r + 0.5f)));
            }
        }
}

static void uy_num(const ui_font_t *f, int cx, int ybase, const char *s, uint32_t c)
{
    int x = cx - ftext_w(f, s) / 2, xx, yy;
    while (*s) {
        const ui_glyph_t *g = fglyph(f, u8next(&s));
        if (!g) continue;
        for (yy = 0; yy < g->h; yy++)
            for (xx = 0; xx < g->w; xx++)
                uy_px(x + g->xoff + xx, ybase + g->yoff + yy, c, f->data[g->off + yy * g->w + xx]);
        x += g->adv;
    }
}

static void uy_arc(float brk, uint32_t c)
{
    const float q0 = -0.97f * UY_PI, q1 = q0 + 0.94f * UY_PI * brk;
    const float ax = 100 * cosf(q0), ay = 100 * sinf(q0), bx = 100 * cosf(q1), by = 100 * sinf(q1);
    int x, y;
    for (y = UY_PY - 106; y < CH; y++)
        for (x = UY_PX - 106; x <= UY_PX + 106; x++) {
            float dx = x + 0.5f - UY_PX, dy = y + 0.5f - UY_PY;
            float r = sqrtf(dx * dx + dy * dy), d = fabsf(r - 100), a;
            if (d > 5.0f) continue;
            a = atan2f(dy, dx);
            if (a > UY_PI / 2) a -= 2 * UY_PI;
            if (a < q0 || a > q1)
                d = fminf(sqrtf((dx - ax) * (dx - ax) + (dy - ay) * (dy - ay)),
                          sqrtf((dx - bx) * (dx - bx) + (dy - by) * (dy - by)));
            if (d < 5.0f) px_blend(x, y, c, (int)(255 * uy_c01(5.0f - d)));
        }
}

static void uy_draw_moving(const uy_pal_t *p, int hh, int mm, float brk)
{
    static const float ARM[4][2] = { {-26, 0}, {-13, -258}, {13, -258}, {26, 0} };
    static const float TRI[3][2] = { {-15, -336}, {0, -363}, {15, -336} };
    static const int ORDER[3] = { 1, -1, 0 };
    const float rad = UY_PI / 180.0f, base = mm * 2.0f - 60.0f;
    float q[4][2];
    char b[4];
    int i, tx, ty;

    for (i = 0; i < 3; i++) {
        int j = ORDER[i];
        float a = (base + j * 120) * rad, ca = cosf(a), sa = sinf(a);
        float x = UY_PX + UY_RS * sa, y = UY_PY - UY_RS * ca;
        if (y > CH + UY_RD) continue;
        uy_rot(ARM, q, 4, ca, sa, 5, 9);  uy_poly(q, 4, 16, p->sa, p->sh, 0, 0, 0);
        uy_rot(ARM, q, 4, ca, sa, 0, 0);  uy_poly(q, 4, 1, 255, p->a0, p->a1, ca, sa);
        if (j == 0) {
            uy_rot(TRI, q, 3, ca, sa, 2, 3);  uy_poly(q, 3, 5, p->sa, p->sh, 0, 0, 0);
            uy_rot(TRI, q, 3, ca, sa, 0, 0);  uy_poly(q, 3, 1, 255, p->hot, 0, 0, 0);
        }
        uy_disk(x, y, p);
        snprintf(b, sizeof b, "%02d", (hh - j + 24) % 24);
        uy_num(&F_S116, (int)(x + 0.5f), (int)(y + 0.5f) + 41, b, p->num);
    }

    tx = (int)(UY_PX + UY_RT * sinf(base * rad) + 0.5f);
    ty = (int)(UY_PY - UY_RT * cosf(base * rad) + 0.5f);
    rrect(tx - 36, ty - 26, 72, 58, 15, mix(p->hot, p->sh, 90), mix(p->hot, p->sh, 90), 0, 0);
    rrect(tx - 36, ty - 29, 72, 58, 15, p->hot, p->hot, 0, 0);
    snprintf(b, sizeof b, "%02d", mm);
    ftext_c(&F_S46, tx, ty + 16 - F_S46.ascent, b, 0xFFFFFFFFu);

    uy_arc(uy_c01(brk), p->hot);
}

static int draw_menu_uydu(void)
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
    int is_night = night_now() ? 1 : 0;
    int light = is_night ? 3 : 1; /* gece / gunduz */
    const uy_pal_t *pal = &UY_PAL[is_night];
    float brk = 0.0f;
    char sday[24], sdate[32];
    int i;

    if (!sc_alloc_bufs(0)) return -1;
    if (sc_cur_scene != 10 || sc_cur_light != light) {
        sc_cur_scene = -1;
        sc_cur_light = -1;
        sc_sky_i = -1;
        if (sc_load_mask("uydu", "maske_on.png", sc_on) != 0) return -1;
        if (sc_load_base("uydu", light, 0, 0) != 0) return -1; /* alt karartma & direk YOK */
        sc_cur_scene = 10;
        sc_cur_light = light;
    }
    clock_min = cm;

    memcpy(cv, sc_base, (size_t)CW * CH * 4);
    if (BREAK_MINS[g_break_idx] > 0) {
        brk = (float)(BREAK_MINS[g_break_idx] - g_break_rem_min) / (float)BREAK_MINS[g_break_idx];
        brk = uy_c01(brk);
    }
    uy_draw_moving(pal, hh, mm, brk);

    /* Gobek (Ride Play) basili efekti + yazi */
    if (press == H_CP) {
        int rx, ry;
        for (ry = 328; ry < CH; ry++)
            for (rx = 315; rx < 539; rx++) {
                float dx = rx + 0.5f - UY_PX, dy = ry + 0.5f - UY_PY;
                if (dx * dx + dy * dy <= 86.0f * 86.0f) px_blend(rx, ry, pal->ink, 36);
            }
    }
    ftext_c(&F_B24, 427, 462 - F_B24.ascent, "Ride Play", pal->num);
    HR[H_CP][0] = 315; HR[H_CP][1] = 328; HR[H_CP][2] = 224; HR[H_CP][3] = 152;

    /* Sol ust: gun + tarih + 3 baglanti isareti (x <= 285) */
    if (lt) {
        snprintf(sday, sizeof sday, "%s", DAYS_TR[lt->tm_wday % 7]);
        snprintf(sdate, sizeof sdate, "%d %s", lt->tm_mday, MONS_TR[lt->tm_mon % 12]);
    } else {
        snprintf(sday, sizeof sday, "Trip Mate");
        sdate[0] = 0;
    }
    ftext(&F_B28, 26, 42 - F_B28.ascent, sday, pal->ink);
    if (sdate[0]) ftext(&F_B22, 26, 70 - F_B22.ascent, sdate, pal->ink);
    {
        int ix = 26 + ftext_w(&F_B28, sday) + 12;
        if (ix + 96 <= 285) {
            icon(&IC_sdyok_28, ix, 18, T.accent);
            icon(&IC_wifi_28, ix + 34, 18, engine_ok ? T.good : T.mute);
            icon(&IC_bt_28, ix + 68, 18, engine_ok ? T.good : T.mute);
        }
    }
    /* Sag ust: Trip Mate + logo (golgesiz) */
    {
        int lw = ftext_w(&F_B24, "Trip Mate");
        ftext(&F_B24, CW - 24 - lw, 20, "Trip Mate", pal->ink);
        logo(CW - 24 - lw - 8 - UI_LOGO_W, 14);
    }

    /* Alt 4 dugme */
    {
        static const int BX[4] = { 18, 134, 612, 728 };
        static const int ID[4] = { H_BRI, H_MOLA, H_FOCUS, H_SET };
        static const char * const LB[4] = { "PARLAKLIK", "MOLA", "ODAK", "AYARLAR" };
        const ui_icon_t *IC[4] = { &IC_gunduz_36, &IC_mola_30, &IC_odak_36, &IC_ayar_36 };
        for (i = 0; i < 4; i++) {
            int bx = BX[i], by = 398, bw = 108, bh = 78;
            if (press == ID[i]) {
                int rx, ry;
                for (ry = by; ry < by + bh; ry++)
                    for (rx = bx; rx < bx + bw; rx++)
                        px_blend(rx, ry, pal->ink, 36);
            }
            icon(IC[i], bx + (bw - IC[i]->w) / 2, 426 - IC[i]->h / 2, pal->ink);
            ftext_c(&F_B14, bx + bw / 2, 465 - F_B14.ascent, TR(LB[i]), pal->ink);
            HR[ID[i]][0] = bx; HR[ID[i]][1] = by; HR[ID[i]][2] = bw; HR[ID[i]][3] = bh;
        }
        HR[H_ACT][0] = HR[H_ACT][2] = 0;
        HR[H_BADGE][0] = HR[H_BADGE][2] = 0;
        HR[H_MODE][0] = HR[H_MODE][2] = 0;
    }
    return 0;
}

#endif /* TM_SCENE_INC */
