/* ==========================================================================
 * tm_premium.inc — kodla cizilen ana ekranlar (0 Ufuk, 1 Teknik Cizim, 2 Hibrit, 3 Karbon, 4 Blok, 11-13 tm_sehir.inc)
 *
 * Agir zemin (pm_base_*) bir kez cizilir ve sc_base'e saklanir; her karede
 * yalniz yazi, ikon, mola gostergesi ve basili vurgu cizilir (pm_live_*).
 * Karbon orgu: pm_carbon(x,y,w,h,r,...) istenen her alana basilabilir, JPG yok.
 * ========================================================================== */
#define PM_FG  (T.night ? 0xFFF6F8FAu : 0xFF0C1016u)
#define PM_MU  (T.night ? 0xFFADB6C3u : 0xFF434D5Au)
#define PM_W   0xFFFFFFFFu
#define PM_K   0xFF000000u

static float pm_c01(float v) { return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v); }

/* 4x4 dither esigi, 0..4095: koyu gecislerde bant izi kalmaz */
static inline int pm_dth(int x, int y)
{
    static const uint8_t B[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 };
    return B[(y & 3) * 4 + (x & 3)] * 256 + 128;
}

/* a -> b gecis rengi (t 0..1), sabit noktali */
static inline uint32_t pm_mix(uint32_t a, uint32_t b, float t, int x, int y)
{
    int k = t <= 0.0f ? 0 : (t >= 1.0f ? 4096 : (int)(t * 4096.0f)), d = pm_dth(x, y);
    int r = (a >> 16) & 255, g = (a >> 8) & 255, l = a & 255;
    r = (r * 4096 + ((int)((b >> 16) & 255) - r) * k + d) >> 12;
    g = (g * 4096 + ((int)((b >> 8) & 255) - g) * k + d) >> 12;
    l = (l * 4096 + ((int)(b & 255) - l) * k + d) >> 12;
    return 0xFF000000u | ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)l;
}

static inline void pm_px(int x, int y, uint32_t c, float a)
{
    uint32_t *p;
    if (a <= 0.002f || x < 0 || y < 0 || x >= CW || y >= CH) return;
    p = cv + (size_t)y * CW + x;
    *p = a >= 0.998f ? c : pm_mix(*p, c, a, x, y);
}

/* Yuvarlak dikdortgen isaretli uzakligi (iceride eksi) */
static float pm_sd(float X, float Y, float x, float y, float w, float h, float r)
{
    float qx = fabsf(X - x - w * 0.5f) - w * 0.5f + r, qy = fabsf(Y - y - h * 0.5f) - h * 0.5f + r;
    if (qx <= 0.0f || qy <= 0.0f) return (qx > qy ? qx : qy) - r;
    return sqrtf(qx * qx + qy * qy) - r;
}

static float pm_cut_x, pm_cut_y, pm_cut_r;   /* r > 0: pm_panel bu daireyle oyulur */

/* Panel: yumusak golge + gecisli dolgu + ustten isik alan ince kenar */
static void pm_panel(int x, int y, int w, int h, int r, uint32_t ct, uint32_t cb, float alpha, float rim, float sh)
{
    const int R = sh > 0.0f ? 18 : 1;
    int i, j;
    for (j = y - R; j < y + h + R + 5; j++) {
        float gy = pm_c01((float)(j - y) / h);
        if (j < 0 || j >= CH) continue;
        for (i = x - R; i < x + w + R; i++) {
            float X = i + 0.5f, Y = j + 0.5f, d, cov;
            if (i < 0 || i >= CW) continue;
            if (pm_cut_r <= 0.0f && i >= x + 3 && i < x + w - 3 && j >= y + 3 && j < y + h - 3 &&
                ((i >= x + r && i < x + w - r) || (j >= y + r && j < y + h - r))) {   /* ic bolge: kenar hesabi gereksiz */
                pm_px(i, j, pm_mix(ct, cb, gy, i, j), alpha);
                continue;
            }
            d = pm_sd(X, Y, x, y, w, h, r);
            if (pm_cut_r > 0.0f) {
                float dc = pm_cut_r - sqrtf((X - pm_cut_x) * (X - pm_cut_x) + (Y - pm_cut_y) * (Y - pm_cut_y));
                if (dc > d) d = dc;
            }
            cov = pm_c01(0.5f - d);
            if (sh > 0.0f && cov < 1.0f) {
                float u = 1.0f - (pm_sd(X, Y - 4, x, y, w, h, r) + 1.0f) / R;
                if (u > 0.0f) pm_px(i, j, PM_K, (u > 1.0f ? 1.0f : u * u) * sh * (1.0f - cov));
            }
            if (cov <= 0.0f) continue;
            pm_px(i, j, pm_mix(ct, cb, gy, i, j), cov * alpha);
            if (rim > 0.0f && d > -2.2f) pm_px(i, j, PM_W, pm_c01(1.1f - fabsf(d + 1.0f)) * cov * rim * (1.0f - 0.88f * gy));
        }
    }
}

/* Karbon fiber 2x2 twill: x,y,w,h alanina r kose yaricapiyla basilir; vig>0 kenarlari karartir */
static void pm_carbon(int x, int y, int w, int h, int r, uint32_t lo, uint32_t hi, float vig)
{
    enum { TW = 8, P = TW * 4 };
    static float tile[P * P];
    int i, j;
    if (tile[0] == 0.0f)
        for (j = 0; j < P; j++) for (i = 0; i < P; i++) {
            int warp = ((i / TW + j / TW) & 3) < 2;
            float s = sinf(3.14159f * ((warp ? i : j) % TW + 0.5f) / TW);
            tile[j * P + i] = (warp ? 0.60f : 0.26f) + 0.34f * s + ((warp ? i : j) & 1 ? 0.025f : -0.025f);
        }
    for (j = y < 0 ? 0 : y; j < y + h && j < CH; j++)
        for (i = x < 0 ? 0 : x; i < x + w && i < CW; i++) {
            float b = tile[(j % P) * P + i % P], c = r > 0 ? pm_c01(0.5f - pm_sd(i + 0.5f, j + 0.5f, x, y, w, h, r)) : 1.0f;
            if (vig > 0.0f) {
                float dx = (i - x - w * 0.5f) / (w * 0.62f), dy = (j - y - h * 0.42f) / (h * 0.78f);
                b *= 1.0f - vig * pm_c01(dx * dx + dy * dy);
            }
            pm_px(i, j, pm_mix(lo, hi, b, i, j), c);
        }
}

static void pm_glow(float cx, float cy, float R, uint32_t c, float a)
{
    int i, j;
    for (j = (int)(cy - R); j <= (int)(cy + R); j++) for (i = (int)(cx - R); i <= (int)(cx + R); i++) {
        float dx = i + 0.5f - cx, dy = j + 0.5f - cy, u = 1.0f - sqrtf(dx * dx + dy * dy) / R;
        if (u > 0.0f) pm_px(i, j, c, u * u * a);
    }
}

static void pm_disc(float cx, float cy, float r, uint32_t c, float a)
{
    int i, j;
    for (j = (int)(cy - r - 1); j <= (int)(cy + r + 1); j++) for (i = (int)(cx - r - 1); i <= (int)(cx + r + 1); i++) {
        float dx = i + 0.5f - cx, dy = j + 0.5f - cy;
        pm_px(i, j, c, pm_c01(r + 0.5f - sqrtf(dx * dx + dy * dy)) * a);
    }
}

/* Uclari yuvarlak cizgi (w = kalinlik) */
static void pm_line(float x0, float y0, float x1, float y1, float w, uint32_t c, float a)
{
    float vx = x1 - x0, vy = y1 - y0, l2 = vx * vx + vy * vy;
    int i, j, xa = (int)((x0 < x1 ? x0 : x1) - w - 1), xb = (int)((x0 > x1 ? x0 : x1) + w + 1);
    int ya = (int)((y0 < y1 ? y0 : y1) - w - 1), yb = (int)((y0 > y1 ? y0 : y1) + w + 1);
    for (j = ya; j <= yb; j++) for (i = xa; i <= xb; i++) {
        float px = i + 0.5f - x0, py = j + 0.5f - y0, t = l2 > 0.0f ? pm_c01((px * vx + py * vy) / l2) : 0.0f;
        float dx = px - vx * t, dy = py - vy * t;
        pm_px(i, j, c, pm_c01(w * 0.5f + 0.5f - sqrtf(dx * dx + dy * dy)) * a);
    }
}

/* Yay: a0 derece (0 = ust, saat yonu), sw = acilim; glow > 0 ise dis parilti */
static void pm_arc(float cx, float cy, float r, float hw, float a0, float sw, uint32_t c, float glow)
{
    const float GR = 11.0f, D2R = 0.0174533f;
    float ex[2], ey[2], m = r + hw + (glow > 0.0f ? GR : 1.0f), n = r - hw - (glow > 0.0f ? GR : 1.0f);
    int i, j, k;
    for (k = 0; k < 2; k++) { ex[k] = cx + r * sinf((a0 + k * sw) * D2R); ey[k] = cy - r * cosf((a0 + k * sw) * D2R); }
    for (j = (int)(cy - m); j <= (int)(cy + m); j++) for (i = (int)(cx - m); i <= (int)(cx + m); i++) {
        float dx = i + 0.5f - cx, dy = j + 0.5f - cy, q = dx * dx + dy * dy, d, an;
        if (q > m * m || q < n * n) continue;
        an = atan2f(dx, -dy) / D2R - a0;
        while (an < 0.0f) an += 360.0f;
        if (an <= sw) d = fabsf(sqrtf(q) - r) - hw;
        else {
            float d0 = hypotf(i + 0.5f - ex[0], j + 0.5f - ey[0]), d1 = hypotf(i + 0.5f - ex[1], j + 0.5f - ey[1]);
            d = (d0 < d1 ? d0 : d1) - hw;
        }
        if (glow > 0.0f && d > 0.0f && d < GR) pm_px(i, j, c, (1.0f - d / GR) * (1.0f - d / GR) * glow);
        pm_px(i, j, c, pm_c01(0.5f - d));
    }
}

/* ------------------------------------------------------------------ Yazi */
/* Buyuk rakam: F_S220 alan ortalamasiyla H yuksekligine iner; ':' iki nokta. x = sol kenar, donus = genislik */
static float pm_num(float x, float cy, float H, const char *s, uint32_t c, uint32_t cc, int draw)
{
    const ui_font_t *f = &F_S220;
    const ui_glyph_t *g0 = fglyph(f, '0'), *g;
    float k = H / g0->h, x0 = x;
    for (; *s; s++) {
        int i, j, u, v;
        float X, Y;
        if (*s == ':') {
            if (draw) for (i = -1; i <= 1; i += 2) pm_disc(x + H * 0.17f, cy + i * H * 0.19f, H * 0.082f, cc, 1.0f);
            x += H * 0.34f;
            continue;
        }
        g = fglyph(f, *s);
        if (!g) continue;
        X = x + g->xoff * k; Y = cy - H * 0.5f + (g->yoff - g0->yoff) * k;
        if (draw) for (j = (int)Y; j <= (int)(Y + g->h * k); j++) for (i = (int)X; i <= (int)(X + g->w * k); i++) {
            float ua = (i - X) / k, ub = (i + 1 - X) / k, va = (j - Y) / k, vb = (j + 1 - Y) / k, sum = 0.0f;
            for (v = va < 0 ? 0 : (int)va; v < g->h && v < vb; v++) {
                float wy = (v + 1 < vb ? v + 1 : vb) - (v > va ? v : va);
                for (u = ua < 0 ? 0 : (int)ua; u < g->w && u < ub; u++)
                    sum += wy * ((u + 1 < ub ? u + 1 : ub) - (u > ua ? u : ua)) * f->data[g->off + v * g->w + u];
            }
            pm_px(i, j, c, sum * k * k / 255.0f);
        }
        x += g->adv * k;
    }
    return x - x0;
}

/* Genislige sigan en buyuk font (0=B34 .. 5=B14) */
static const ui_font_t *pm_fit(int from, int maxw, const char *s)
{
    static const ui_font_t * const FN[6] = { &F_B34, &F_B28, &F_B24, &F_B22, &F_B18, &F_B14 };
    while (from < 5 && ftext_w(FN[from], s) > maxw) from++;
    return FN[from];
}

/* cy = buyuk harf ortasi; al: 0 sol, 1 orta, 2 sag */
static void pm_t(int from, int maxw, int x, int cy, int al, const char *s, uint32_t c)
{
    const ui_font_t *f = pm_fit(from, maxw, s);
    ftext(f, x - ftext_w(f, s) * al / 2, cy - (f->size * 65 + 50) / 100, s, c);
}

static void pm_ic(const ui_icon_t *ic, int cx, int cy, uint32_t c) { icon(ic, cx - ic->w / 2, cy - ic->h / 2, c); }

/* ------------------------------------------------------------------ Ortak parcalar */
static void pm_hr(int id, int x, int y, int w, int h) { HR[id][0] = x; HR[id][1] = y; HR[id][2] = w; HR[id][3] = h; }

/* Dokunma alani + basiliyken parlama */
static void pm_btn(int id, int x, int y, int w, int h, int r)
{
    pm_hr(id, x, y, w, h);
    if (press == id) pm_panel(x, y, w, h, r, T.accent, T.accent, T.night ? 0.22f : 0.18f, 0.0f, 0.0f);
}

static void pm_top(void)
{
    int lw = ftext_w(&F_B24, "Trip Mate");
    icon(&IC_wifi_28, 26, 18, engine_ok ? T.good : PM_MU);
    icon(&IC_bt_28, 64, 18, engine_ok ? T.good : PM_MU);
    ftext(&F_B24, CW - 24 - lw, 18, "Trip Mate", PM_FG);
    logo(CW - 24 - lw - 8 - UI_LOGO_W, 12);
}

static const char *pm_link(uint32_t *dot)
{
    *dot = g_link_connected ? T.good : (engine_ok ? T.accent : PM_MU);
    return TR(g_link_connected ? "Ba\xC4\x9Fl\xC4\xB1" : (engine_ok ? "Haz\xC4\xB1r" : "Ba\xC5\x9Flat\xC4\xB1l\xC4\xB1yor"));
}

static float pm_mola_pct(void)
{
    int tot = BREAK_MINS[g_break_idx];
    return tot > 0 ? pm_c01((float)g_break_rem_min / tot) : 0.0f;
}

/* Ortali mola degeri: "65 dk" veya KAPALI */
static void pm_mola_val(int cx, int cy, int H, int maxw)
{
    char b[12];
    uint32_t c = g_break_due ? T.red : PM_FG;
    if (BREAK_MINS[g_break_idx] == 0) { pm_t(1, maxw, cx, cy, 1, TR("KAPALI"), PM_MU); return; }
    snprintf(b, sizeof b, "%d", g_break_rem_min);
    {
        int nw = (int)pm_num(0, 0, H, b, 0, 0, 0), dw = ftext_w(&F_B24, TR("dk")), x = cx - (nw + 8 + dw) / 2;
        pm_num(x, cy, H, b, c, c, 1);
        ftext(&F_B24, x + nw + 8, cy + H / 2 - 24, TR("dk"), PM_MU);
    }
}

static const char *pm_mola_lbl(void) { return g_break_due ? TR("MOLA ZAMANI") : TR("MOLA SAYACI"); }

/* Gorunum karti icerigi (TPMS aciksa lastik) */
static void pm_view(int cx, int yi, int yv, int yl, int maxw)
{
    if (g_tpms_enabled) {
        pm_ic(&IC_lastik_36, cx, yi, T.accent);
        pm_t(0, maxw, cx, yv, 1, "-- / --", PM_FG);
        pm_t(4, maxw, cx, yl, 1, TR("LAST\xC4\xB0K BASINCI"), PM_MU);
    } else {
        pm_ic(T.night ? &IC_gece_36 : &IC_gunduz_36, cx, yi, T.accent);
        pm_t(0, maxw, cx, yv, 1, theme_mode_lbl(), PM_FG);
        pm_t(4, maxw, cx, yl, 1, TR("G\xC3\x96R\xC3\x9CN\xC3\x9CM"), PM_MU);
    }
}

/* 3'lu alt cubuk: 22..832, y 404..466 */
static void pm_dock_base(uint32_t ct, uint32_t cb)
{
    pm_panel(22, 404, 810, 62, 20, ct, cb, 1.0f, T.night ? 0.30f : 0.9f, T.night ? 0.5f : 0.20f);
    pm_line(292, 420, 292, 450, 1, PM_MU, 0.35f);
    pm_line(562, 420, 562, 450, 1, PM_MU, 0.35f);
}

static void pm_dock3(void)
{
    static const int ID[3] = { H_BRI, H_FOCUS, H_SET };
    const ui_icon_t *ic[3] = { &IC_gunduz_36, &IC_odak_36, &IC_ayar_36 };
    const char *lb[3];
    char b[32];
    int i;
    snprintf(b, sizeof b, TR("I\xC5\x9EIK %%%d"), bri_now());
    lb[0] = b; lb[1] = TR("ODAK"); lb[2] = TR("AYARLAR");
    for (i = 0; i < 3; i++) {
        int x = 22 + i * 270, w = ftext_w(pm_fit(3, 200, lb[i]), lb[i]), x0 = x + (270 - 46 - w) / 2;
        pm_btn(ID[i], x + 5, 409, 260, 52, 15);
        pm_ic(ic[i], x0 + 18, 435, T.accent);
        pm_t(3, 200, x0 + 46, 435, 0, lb[i], PM_FG);
    }
}

/* 4'lu alt cubuk (ikon ustte, yazi altta) */
static void pm_dock4(int x, int y, int w, int h, int r, const char *mola)
{
    static const int ID[4] = { H_BRI, H_MOLA, H_FOCUS, H_SET };
    const ui_icon_t *ic[4] = { &IC_gunduz_36, &IC_mola_30, &IC_odak_36, &IC_ayar_36 };
    static const char * const LB[4] = { "PARLAKLIK", "MOLA", "ODAK", "AYARLAR" };
    int i, cw = w / 4;
    for (i = 0; i < 4; i++) {
        pm_btn(ID[i], x + i * cw + 5, y + 5, cw - 10, h - 10, r);
        pm_ic(ic[i], x + i * cw + cw / 2, y + h / 2 - 12, T.accent);
        pm_t(4, cw - 14, x + i * cw + cw / 2, y + h - 17, 1, i == 1 && mola ? mola : TR(LB[i]), i == 1 && mola && g_break_due ? T.red : PM_FG);
    }
}

static void pm_bar(int x, int y, int w, int h)
{
    float p = pm_mola_pct();
    uint32_t c = g_break_due ? T.red : T.accent;
    pm_panel(x, y, w, h, h / 2, PM_FG, PM_FG, 0.16f, 0.0f, 0.0f);
    if (p * w >= h) pm_panel(x, y, (int)(p * w), h, h / 2, hz_shade(c, 24), hz_shade(c, -10), 1.0f, 0.0f, 0.0f);
}

static char pm_hm[8], pm_date[64], pm_mola_s[40];

static void pm_strings(void)
{
    static const char * const DAYS_TR[7] = {
        "Pazar", "Pazartesi", "Sal\xC4\xB1", "\xC3\x87" "ar\xC5\x9F" "amba",
        "Per\xC5\x9F" "embe", "Cuma", "Cumartesi"
    };
    static const char * const MONS_TR[12] = {
        "Ocak", "\xC5\x9E" "ubat", "Mart", "Nisan", "May\xC4\xB1s", "Haziran",
        "Temmuz", "A\xC4\x9Fustos", "Eyl\xC3\xBCl", "Ekim", "Kas\xC4\xB1m", "Aral\xC4\xB1k"
    };
    time_t now = time(NULL);
    struct tm *lt = localtime(&now);
    pm_date[0] = 0;
    snprintf(pm_hm, sizeof pm_hm, "%02d:%02d", lt ? lt->tm_hour % 24 : 0, lt ? lt->tm_min % 60 : 0);
    if (lt) snprintf(pm_date, sizeof pm_date, TR("%s \xC2\xB7 %d %s"),
                     TR(DAYS_TR[lt->tm_wday % 7]), lt->tm_mday, TR(MONS_TR[lt->tm_mon % 12]));
    snprintf(pm_mola_s, sizeof pm_mola_s, "%s", mola_lbl(0));
}

/* ------------------------------------------------------------------ Metal halka + kadran */
static uint32_t pm_metal(float deg, int x, int y)
{
    static const uint32_t PN[8] = {0xFF8B95A3u,0xFFF2F5F8u,0xFF7A8492u,0xFF39414Du,0xFF9AA4B1u,0xFFEEF2F6u,0xFF66707Eu,0xFF8B95A3u};
    static const uint32_t PD[8] = {0xFFB4BCC7u,0xFFFFFFFFu,0xFFAEB7C2u,0xFF7C8694u,0xFFCBD2DAu,0xFFFFFFFFu,0xFF9BA4B0u,0xFFB4BCC7u};
    static const float ST[8] = {0, 40, 90, 140, 200, 235, 300, 360};
    const uint32_t *P = T.night ? PN : PD;
    int k = 0;
    while (k < 6 && deg > ST[k + 1]) k++;
    return pm_mix(P[k], P[k + 1], (deg - ST[k]) / (ST[k + 1] - ST[k]), x, y);
}

/* Metal cerceveli cam yuz; ticks: 60 cizgi */
static void pm_dial(float cx, float cy, float R, float bez, int ticks)
{
    uint32_t f0 = T.night ? 0xFF1C2129u : 0xFFFFFFFFu, f1 = T.night ? 0xFF06080Bu : 0xFFDDE2E8u;
    int i, j, m = (int)R + 26;
    for (j = (int)cy - m; j <= (int)cy + m; j++) for (i = (int)cx - m; i <= (int)cx + m; i++) {
        float dx = i + 0.5f - cx, dy = j + 0.5f - cy, D = sqrtf(dx * dx + dy * dy);
        float u = 1.0f - (sqrtf(dx * dx + (dy - 6) * (dy - 6)) - R) / 20.0f;
        if (D > R - 1.0f && u > 0.0f) pm_px(i, j, PM_K, (u > 1.0f ? 1.0f : u * u) * (T.night ? 0.7f : 0.33f));
        if (D > R + 1.0f) continue;
        if (D > R - bez - 2.0f) {
            float an = atan2f(dx, -dy) * 57.29578f;
            if (an < 0.0f) an += 360.0f;
            pm_px(i, j, pm_metal(an, i, j), pm_c01(R - D + 0.5f));
            pm_px(i, j, PM_W, pm_c01(1.0f - fabsf(D - R + 1.0f)) * 0.5f);
            pm_px(i, j, PM_K, pm_c01(R - bez + 2.0f - D + 0.5f) * 0.55f);
        }
        pm_px(i, j, pm_mix(f0, f1, sqrtf(dx * dx + (dy + R * 0.3f) * (dy + R * 0.3f)) / (R * 1.25f), i, j), pm_c01(R - bez - D + 0.5f));
        if (ticks && D < R - bez - 4 && D > R - bez - 20) {
            float an = atan2f(dx, -dy) * 57.29578f / 6.0f;
            int k = (int)floorf(an + 0.5f), maj = (k % 5) == 0;
            float off = fabsf(sinf((an - k) * 0.1047198f)) * D, len = R - bez - 5 - (maj ? 12 : 7);
            if (D > len) pm_px(i, j, PM_MU, pm_c01((maj ? 1.1f : 0.55f) + 0.5f - off) * (maj ? 0.95f : 0.5f));
        }
    }
}

/* ================================================================== 3 KARBON */
static void pm_base_karbon(void)
{
    int n = T.night;
    uint32_t a = n ? 0xFF1B2028u : 0xFFFBFCFDu, b = n ? 0xFF0C0F14u : 0xFFE1E5EAu;
    pm_carbon(0, 0, CW, CH, 0, n ? 0xFF07090Cu : 0xFFB2BAC4u, n ? 0xFF2A3038u : 0xFFDDE1E6u, n ? 0.72f : 0.22f);
    pm_glow(427, 214, 330, T.accent, n ? 0.10f : 0.05f);
    pm_cut_x = 427; pm_cut_y = 214; pm_cut_r = 172;
    pm_panel(22, 84, 272, 280, 26, a, b, 1.0f, n ? 0.40f : 0.9f, n ? 0.55f : 0.22f);
    pm_panel(560, 84, 272, 280, 26, a, b, 1.0f, n ? 0.40f : 0.9f, n ? 0.55f : 0.22f);
    pm_cut_r = 0;
    pm_dial(427, 214, 160, 12, 1);
    pm_dock_base(a, b);
}

static void pm_live_karbon(void)
{
    uint32_t dot, ac = g_break_due ? T.red : T.accent;
    const char *st = pm_link(&dot);
    float p = pm_mola_pct(), w = pm_num(0, 0, 58, pm_hm, 0, 0, 0);
    int lw, x;
    pm_hr(H_ACT, 268, 54, 318, 320);
    pm_btn(H_MOLA, 22, 84, 232, 280, 26);
    pm_btn(H_BADGE, 600, 84, 232, 280, 26);
    pm_arc(427, 214, 122, 3.5f, 225, 270, T.night ? 0xFF2A313Bu : 0xFFC3CAD3u, 0);
    if (p > 0.01f) pm_arc(427, 214, 122, 3.5f, 225, 270 * p, ac, T.night ? 0.36f : 0.14f);
    pm_num(427 - w / 2, 170, 58, pm_hm, PM_FG, T.accent, 1);
    {   /* dar yer: sigmazsa haftanin gunu atilir */
        const char *d = strstr(pm_date, "\xC2\xB7 ");
        pm_t(3, 206, 427, 226, 1, d && ftext_w(&F_B18, pm_date) > 206 ? d + 3 : pm_date, PM_MU);
    }
    /* Ride Play dugmesi */
    pm_glow(427, 275, 92, T.accent, T.night ? 0.22f : 0.12f);
    pm_panel(349, 252, 156, 46, 23, hz_shade(T.accent, press == H_ACT ? -20 : 26), hz_shade(T.accent, press == H_ACT ? -46 : -20), 1.0f, 0.45f, 0);
    lw = ftext_w(&F_B24, "Ride Play"); x = 427 - (lw + 24) / 2;
    { int k; for (k = 0; k < 15; k++) pm_line(x + k, 267 + k * 0.53f, x + k, 283 - k * 0.53f, 1.2f, T.on_accent, 1); }
    pm_t(2, 130, x + 24, 275, 0, "Ride Play", T.on_accent);
    lw = ftext_w(pm_fit(4, 110, st), st);
    pm_disc(427 - lw / 2 - 5, 315, 4, dot, 1);
    pm_t(4, 110, 427 + 6, 315, 1, st, PM_MU);
    pm_ic(&IC_mola_30, 138, 138, ac);
    pm_mola_val(138, 220, 58, 210);
    pm_t(4, 212, 138, 300, 1, pm_mola_lbl(), PM_MU);
    pm_view(716, 138, 220, 300, 212);
    pm_dock3();
}

/* ================================================================== 2 HIBRIT */
static void pm_base_hibrit(void)
{
    int n = T.night, i, j;
    uint32_t a = n ? 0xFF1D232Cu : 0xFFFFFFFFu, b = n ? 0xFF0D1117u : 0xFFE6EAEFu;
    for (j = 0; j < CH; j++) for (i = 0; i < CW; i++)
        cv[(size_t)j * CW + i] = n ? pm_mix(0xFF161B23u, 0xFF040507u, (j * 0.8f + i * 0.25f) / 520.0f, i, j)
                                   : pm_mix(0xFFF0F3F6u, 0xFFB9C1CBu, (j * 0.8f + i * 0.25f) / 560.0f, i, j);
    pm_glow(640, 190, 420, T.accent, n ? 0.20f : 0.12f);
    pm_panel(438, 74, 394, 222, 28, a, b, 1.0f, n ? 0.45f : 1.0f, n ? 0.6f : 0.24f);
    pm_glow(540, 185, 118, T.accent, n ? 0.26f : 0.16f);
    pm_dial(540, 185, 74, 8, 0);
    pm_arc(540, 185, 60, 1.6f, 0, 359.9f, T.accent, n ? 0.30f : 0.10f);
    pm_panel(22, 316, 560, 70, 22, a, b, 1.0f, n ? 0.35f : 1.0f, n ? 0.5f : 0.20f);
    pm_panel(600, 316, 232, 70, 22, a, b, 1.0f, n ? 0.35f : 1.0f, n ? 0.5f : 0.20f);
    pm_dock_base(a, b);
}

static void pm_live_hibrit(void)
{
    uint32_t dot, ac = g_break_due ? T.red : T.accent;
    const char *st = pm_link(&dot), *vw = g_tpms_enabled ? "-- / --" : theme_mode_lbl();
    int w;
    pm_btn(H_ACT, 438, 74, 394, 222, 28);
    pm_num(34, 162, 104, pm_hm, PM_FG, T.accent, 1);
    pm_t(1, 380, 36, 252, 0, pm_date, PM_MU);
    pm_ic(&IC_cast_48, 540, 185, T.accent);
    pm_t(0, 178, 634, 152, 0, "Ride Play", PM_FG);
    pm_t(4, 184, 634, 188, 0, TR("Kablosuz Yans\xC4\xB1tma"), PM_MU);
    pm_disc(641, 224, 5, dot, 1);
    pm_t(3, 168, 654, 224, 0, st, PM_FG);
    /* mola seridi */
    pm_btn(H_MOLA, 22, 316, 560, 70, 22);
    pm_ic(&IC_mola_30, 56, 350, ac);
    pm_t(3, 200, 84, 351, 0, pm_mola_s, g_break_due ? T.red : PM_FG);
    pm_bar(300, 345, 258, 12);
    /* gorunum */
    pm_btn(H_BADGE, 600, 316, 232, 70, 22);
    w = ftext_w(pm_fit(2, 160, vw), vw);
    pm_ic(g_tpms_enabled ? &IC_lastik_36 : (T.night ? &IC_gece_36 : &IC_gunduz_36), 716 - (w + 10) / 2, 351, T.accent);
    pm_t(2, 160, 716 - (w + 10) / 2 + 28, 351, 0, vw, PM_FG);
    pm_dock3();
}

/* ================================================================== 4 BLOK */
static void pm_base_blok(void)
{
    static const int BX[5][2] = { {22, 226}, {262, 131}, {407, 131}, {552, 131}, {697, 135} };
    int n = T.night, i, j;
    uint32_t a = n ? 0xFF1C2027u : 0xFFFFFFFFu, b = n ? 0xFF14171Du : 0xFFF3F5F8u;
    float sh = n ? 0.0f : 0.16f, rim = n ? 0.14f : 0.0f;
    rect(0, 0, CW, CH, n ? 0xFF07080Au : 0xFFD3D8DEu);
    pm_panel(22, 72, 468, 226, 30, a, b, 1.0f, rim, sh);
    pm_panel(504, 72, 328, 226, 30, hz_shade(T.accent, 22), hz_shade(T.accent, -22), 1.0f, 0.30f, sh);
    /* vurgu blogunda yayilan sinyal halkalari */
    for (j = 72; j < 298; j++) for (i = 504; i < 832; i++) {
        float d = hypotf(i + 0.5f - 832, j + 0.5f - 72), s = pm_c01(0.5f - pm_sd(i + 0.5f, j + 0.5f, 504, 72, 328, 226, 30));
        int k;
        for (k = 0; k < 4; k++) pm_px(i, j, PM_W, pm_c01(9.5f - fabsf(d - 62 - k * 46)) * s * (0.16f - k * 0.034f));
    }
    for (i = 0; i < 5; i++) pm_panel(BX[i][0], 312, BX[i][1], 148, 26, a, b, 1.0f, rim, sh);
}

static void pm_live_blok(void)
{
    static const int ID[4] = { H_BADGE, H_BRI, H_FOCUS, H_SET }, BX[4] = { 262, 407, 552, 697 };
    const ui_icon_t *ic[4] = { g_tpms_enabled ? &IC_lastik_36 : (T.night ? &IC_gece_36 : &IC_tema_36), &IC_gunduz_36, &IC_odak_36, &IC_ayar_36 };
    const char *lb[4];
    uint32_t dot;
    const char *st = pm_link(&dot);
    float w = pm_num(0, 0, 118, pm_hm, 0, 0, 0);
    char b[12];
    int i;
    pm_num(256 - w / 2, 158, 118, pm_hm, PM_FG, T.accent, 1);
    pm_t(1, 420, 256, 258, 1, pm_date, PM_MU);
    pm_hr(H_ACT, 504, 72, 328, 226);
    if (press == H_ACT) pm_panel(504, 72, 328, 226, 30, PM_K, PM_K, 0.18f, 0, 0);
    icon(&IC_cast_48, 532, 98, T.on_accent);
    pm_t(0, 270, 534, 206, 0, "Ride Play", T.on_accent);
    pm_t(3, 270, 534, 252, 0, st, T.on_accent);
    pm_ic(&IC_ileri_30, 796, 206, T.on_accent);
    pm_btn(H_MOLA, 22, 312, 226, 148, 26);
    pm_ic(&IC_mola_30, 54, 342, g_break_due ? T.red : T.accent);
    pm_t(4, 156, 76, 342, 0, pm_mola_lbl(), PM_MU);
    pm_mola_val(135, 392, 46, 200);
    pm_bar(44, 434, 182, 8);
    snprintf(b, sizeof b, TR("%%%d"), bri_now());
    lb[0] = g_tpms_enabled ? "TPMS" : theme_mode_lbl(); lb[1] = b; lb[2] = TR("ODAK"); lb[3] = TR("AYARLAR");
    for (i = 0; i < 4; i++) {
        pm_btn(ID[i], BX[i], 312, i == 3 ? 135 : 131, 148, 26);
        pm_ic(ic[i], BX[i] + 66, 366, T.accent);
        pm_t(3, 119, BX[i] + 66, 424, 1, lb[i], PM_FG);
    }
}

/* ================================================================== 0 UFUK */
static float pm_n1(int k) { uint32_t h = (uint32_t)k * 2654435761u; h ^= h >> 15; h *= 2246822519u; h ^= h >> 13; return (float)(h & 0xFFFF) / 65535.0f; }

static float pm_ridge(float x, int seed)
{
    float s = 0.0f, a = 0.5f, f = 1.0f / 190.0f;
    int o;
    for (o = 0; o < 6; o++) {
        float t = x * f, u;
        int k = (int)floorf(t);
        t -= k; u = t * t * (3 - 2 * t);
        u = pm_n1(seed + k + o * 977) * (1 - u) + pm_n1(seed + k + 1 + o * 977) * u;
        s += a * (o < 3 ? 1.0f - fabsf(2 * u - 1) : u);
        a *= 0.5f; f *= 2.1f;
    }
    return s;
}

/* Buzlu cam: alani bulaniklastir, sonra yari saydam panel */
static void pm_glass(int x, int y, int w, int h, int r)
{
    static uint32_t ln[CW];
    int p, i, j, s, k;
    for (p = 0; p < 4; p++) {
        int hor = p & 1, n = hor ? w : h, m = hor ? h : w, st = hor ? 1 : CW;
        for (j = 0; j < m; j++) {
            uint32_t *q = cv + (hor ? (size_t)(y + j) * CW + x : (size_t)y * CW + x + j);
            for (i = 0; i < n; i++) ln[i] = q[(size_t)i * st];
            for (s = 0; s < 24; s += 8) {
                int sum = 0;
                for (k = -9; k <= 9; k++) sum += (ln[k < 0 ? 0 : (k >= n ? n - 1 : k)] >> s) & 255;
                for (i = 0; i < n; i++) {
                    int o = i - 9 < 0 ? 0 : i - 9, e = i + 10 >= n ? n - 1 : i + 10;
                    /* koseler: panel disinda kalan pikseller bulaniklasmaz */
                    float X = (hor ? i : j) + x + 0.5f, Y = (hor ? j : i) + y + 0.5f;
                    if ((i >= r && i < n - r) || (j >= r && j < m - r) || pm_sd(X, Y, x, y, w, h, r) < 0.0f)
                        q[(size_t)i * st] = (q[(size_t)i * st] & ~(255u << s)) | ((uint32_t)(sum / 19) << s);
                    sum += (int)((ln[e] >> s) & 255) - (int)((ln[o] >> s) & 255);
                }
            }
        }
    }
    if (T.night) pm_panel(x, y, w, h, r, 0xFF2A3547u, 0xFF0E1420u, 0.58f, 0.42f, 0.35f);
    else         pm_panel(x, y, w, h, r, 0xFFFFFFFFu, 0xFFF1F5F9u, 0.66f, 1.0f, 0.15f);
}

static void pm_base_ufuk(void)
{
    /* katman: taban y, yukseklik, tohum, tepe rengi, dip (sis) rengi */
    static const struct { int y, h, seed; uint32_t n0, n1, d0, d1; } LY[4] = {
        { 352, 130, 11,  0xFF4A4460u, 0xFF9A6456u, 0xFF9DBAD4u, 0xFFDCE8F1u },
        { 388, 118, 401, 0xFF2E3049u, 0xFF6B4A50u, 0xFF7E9FBDu, 0xFFC9DAE7u },
        { 424, 100, 907, 0xFF1A2033u, 0xFF3A3040u, 0xFF5D7F9Eu, 0xFFA9C2D5u },
        { 462, 84,  1733,0xFF0A0E18u, 0xFF120F18u, 0xFF3C5B78u, 0xFF6F8EA9u },
    };
    static const uint32_t SN[4] = { 0xFF070C1Au, 0xFF16233Fu, 0xFF5A4458u, 0xFFE08A52u };
    static const uint32_t SD[4] = { 0xFF8FC1EAu, 0xFFBFDDF3u, 0xFFE9F1F6u, 0xFFFFEBD0u };
    static const float SY[4] = { 0, 150, 272, 372 };
    int n = T.night, i, j, k;
    const uint32_t *S = n ? SN : SD;
    for (j = 0; j < 400; j++) {
        k = j < 150 ? 0 : (j < 272 ? 1 : 2);
        for (i = 0; i < CW; i++) cv[(size_t)j * CW + i] = pm_mix(S[k], S[k + 1], (j - SY[k]) / (SY[k + 1] - SY[k]), i, j);
    }
    if (n) for (k = 0; k < 130; k++) {
        float sx = pm_n1(k * 3 + 5000) * CW, sy = pm_n1(k * 3 + 5001) * 230, b = pm_n1(k * 3 + 5002);
        pm_disc(sx, sy, 0.4f + b * b * 0.9f, PM_W, (0.25f + 0.6f * b) * (1.0f - sy / 250));
    }
    pm_glow(300, 356, 330, n ? 0xFFFFA45Cu : 0xFFFFF3D6u, n ? 0.55f : 0.75f);
    for (i = 0; i < CW; i++) {
        float tp[4];
        for (k = 0; k < 4; k++) tp[k] = LY[k].y - LY[k].h * (pm_ridge((float)i * (1.0f + k * 0.18f), LY[k].seed) - 0.30f);
        for (k = 0; k < 4; k++) {
            int e = CH, q;   /* ondeki katmanin altinda kalan cizilmez */
            for (q = k + 1; q < 4; q++) if ((int)tp[q] + 1 < e) e = (int)tp[q] + 1;
            for (j = (int)tp[k]; j < e; j++) {
                float t = (j - tp[k]) / (LY[k].y + 34 - tp[k]);
                pm_px(i, j, pm_mix(n ? LY[k].n0 : LY[k].d0, n ? LY[k].n1 : LY[k].d1, t * t, i, j), pm_c01(j + 1 - tp[k]));
            }
        }
    }
    pm_glass(440, 80, 384, 232, 28);
    pm_glass(30, 254, 380, 58, 20);
    pm_glass(30, 384, 794, 78, 26);
    pm_glow(502, 146, 74, T.accent, n ? 0.30f : 0.18f);
    pm_disc(502, 146, 36, T.accent, 1);
}

static void pm_live_ufuk(void)
{
    uint32_t dot;
    const char *st = pm_link(&dot);
    pm_btn(H_ACT, 440, 80, 384, 232, 28);
    pm_num(32, 138, 104, pm_hm, PM_FG, T.accent, 1);
    pm_t(1, 380, 34, 222, 0, pm_date, PM_FG);
    pm_t(3, 170, 50, 284, 0, pm_mola_s, g_break_due ? T.red : PM_FG);
    pm_bar(236, 278, 154, 11);
    pm_ic(&IC_cast_48, 502, 146, T.on_accent);
    pm_disc(562, 146, 5, dot, 1);
    pm_t(3, 220, 576, 146, 0, st, PM_FG);
    pm_t(0, 300, 466, 224, 0, "Ride Play", PM_FG);
    pm_t(3, 300, 466, 266, 0, TR("Kablosuz Yans\xC4\xB1tma"), PM_MU);
    pm_ic(&IC_ileri_30, 790, 224, PM_FG);
    pm_dock4(30, 384, 794, 78, 20, NULL);
}

/* ================================================================== 1 TEKNIK CIZIM */
#define PM_INK (T.night ? 0xFFB9D6F2u : 0xFF173A63u)

static void pm_arrow(float x, float y, int dir, uint32_t c)
{
    int k;
    for (k = 0; k < 11; k++) pm_line(x + dir * k, y - k * 0.27f, x + dir * k, y + k * 0.27f, 1.0f, c, 1);
}

static void pm_box(int x, int y, int w, int h, float lw, uint32_t c, float a)
{
    pm_line(x, y, x + w, y, lw, c, a); pm_line(x, y + h, x + w, y + h, lw, c, a);
    pm_line(x, y, x, y + h, lw, c, a); pm_line(x + w, y, x + w, y + h, lw, c, a);
}

/* Yuvarlak koseli kontur */
static void pm_rline(int x, int y, int w, int h, int r, float lw, uint32_t c, float a)
{
    int i, j;
    for (j = y - 2; j < y + h + 2; j++) for (i = x - 2; i < x + w + 2; i++)
        pm_px(i, j, c, pm_c01(lw * 0.5f + 0.5f - fabsf(pm_sd(i + 0.5f, j + 0.5f, x, y, w, h, r))) * a);
}

static void pm_base_teknik(void)
{
    int n = T.night, i, j;
    uint32_t ink = PM_INK, sh = n ? 0xFF0C2A4Cu : 0xFFFFFFFFu;
    float X;
    for (j = 0; j < CH; j++) for (i = 0; i < CW; i++) {
        float d = hypotf((i - 427) / 560.0f, (j - 220) / 360.0f);
        cv[(size_t)j * CW + i] = n ? pm_mix(0xFF0E2F55u, 0xFF061830u, d, i, j) : pm_mix(0xFFFBFCFEu, 0xFFE4EBF3u, d, i, j);
        /* milimetrik kagit: ince 12, kalin 60 */
        if ((i - 7) % 12 == 0 || j % 12 == 0) pm_px(i, j, ink, ((i - 7) % 60 == 0 || j % 60 == 0) ? 0.13f : 0.045f);
    }
    /* pafta cercevesi */
    pm_box(10, 64, 834, 408, 2.0f, ink, 0.75f);
    for (i = 1; i < 6; i++) { pm_line(10 + i * 139, 64, 10 + i * 139, 71, 1.4f, ink, 0.7f); }
    /* cihaz on gorunusu */
    pm_panel(440, 84, 388, 292, 6, sh, sh, n ? 0.72f : 0.9f, 0, 0);
    pm_box(440, 84, 388, 292, 2.0f, ink, 0.95f);
    pm_rline(494, 108, 212, 126, 16, 2.4f, ink, 1);
    pm_rline(504, 118, 192, 106, 7, 1.2f, ink, 0.8f);
    for (i = 0; i < 9; i++) pm_line(478 + i * 28, 171, 494 + i * 28, 171, 1, T.accent, 0.8f), pm_line(486 + i * 28 + 14, 171, 487 + i * 28 + 14, 171, 1, T.accent, 0.8f);
    for (j = 0; j < 6; j++) pm_line(600, 98 + j * 26, 600, 112 + j * 26, 1, T.accent, 0.8f);
    /* olcu: dikey ve yatay */
    pm_line(494, 240, 494, 258, 1, ink, 0.8f); pm_line(706, 240, 706, 258, 1, ink, 0.8f);
    pm_line(494, 251, 706, 251, 1, ink, 0.9f); pm_arrow(495, 251, 1, ink); pm_arrow(705, 251, -1, ink);
    pm_line(712, 108, 734, 108, 1, ink, 0.8f); pm_line(712, 234, 734, 234, 1, ink, 0.8f);
    pm_line(727, 108, 727, 234, 1, ink, 0.9f);
    for (X = 0; X < 10; X++) { pm_line(727 - X * 0.27f, 109 + X, 727 + X * 0.27f, 109 + X, 1, ink, 1); pm_line(727 - X * 0.27f, 233 - X, 727 + X * 0.27f, 233 - X, 1, ink, 1); }
    pm_line(440, 270, 828, 270, 1.2f, ink, 0.6f);
    /* antet (alt dugmeler) */
    pm_panel(26, 392, 802, 68, 4, sh, sh, n ? 0.72f : 0.9f, 0, 0);
    pm_box(26, 392, 802, 68, 2.0f, ink, 0.95f);
    for (i = 1; i < 4; i++) pm_line(26 + i * 200.5f, 392, 26 + i * 200.5f, 460, 1.2f, ink, 0.6f);
}

static void pm_live_teknik(void)
{
    uint32_t dot, ink = PM_INK, ac = g_break_due ? T.red : T.accent;
    const char *st = pm_link(&dot);
    float w = pm_num(0, 0, 100, pm_hm, 0, 0, 0), x0 = 40, x1 = 40 + w, p = pm_mola_pct();
    int dw = ftext_w(pm_fit(3, 250, pm_date), pm_date), i, mx = (int)(x0 + x1) / 2;
    pm_btn(H_ACT, 440, 84, 388, 292, 6);
    pm_num(x0, 146, 100, pm_hm, PM_FG, T.accent, 1);
    /* saatin olcu cizgisi: tarih ortada */
    pm_line(x0, 206, x0, 240, 1, ink, 0.8f); pm_line(x1, 206, x1, 240, 1, ink, 0.8f);
    pm_line(x0, 226, mx - dw / 2 - 12, 226, 1, ink, 0.9f); pm_line(mx + dw / 2 + 12, 226, x1, 226, 1, ink, 0.9f);
    pm_arrow(x0 + 1, 226, 1, ink); pm_arrow(x1 - 1, 226, -1, ink);
    pm_t(3, 250, mx, 226, 1, pm_date, PM_FG);
    /* mola cetveli */
    pm_t(3, 370, 40, 288, 0, pm_mola_s, g_break_due ? T.red : PM_FG);
    pm_line(40, 350, 400, 350, 1.4f, ink, 0.9f);
    for (i = 0; i <= 36; i++) {
        int on = p > 0.0f && i <= (int)(p * 36 + 0.5f), maj = i % 6 == 0;
        pm_line(40 + i * 10, 350, 40 + i * 10, maj ? 326 : 336, on ? 3.0f : 1.0f, on ? ac : ink, on ? 1 : 0.6f);
    }
    /* cihaz ekrani + yazi */
    pm_ic(&IC_cast_48, 600, 171, PM_FG);
    pm_t(0, 220, 462, 302, 0, "Ride Play", PM_FG);
    pm_t(4, 220, 462, 342, 0, TR("Kablosuz Yans\xC4\xB1tma"), PM_MU);
    i = ftext_w(pm_fit(3, 116, st), st);
    pm_disc(806 - i - 14, 302, 5, dot, 1);
    pm_t(3, 116, 806, 302, 2, st, PM_FG);
    pm_dock4(26, 392, 802, 68, 4, NULL);
}

#include "tm_sehir.inc"

/* ------------------------------------------------------------------ Giris */
static void draw_menu_premium(int d)
{
    static void (* const BASE[8])(void) = { pm_base_ufuk, pm_base_teknik, pm_base_hibrit, pm_base_karbon, pm_base_blok,
                                             pm_base_istanbul, pm_base_metropol, pm_base_kapadokya };
    static void (* const LIVE[8])(void) = { pm_live_ufuk, pm_live_teknik, pm_live_hibrit, pm_live_karbon, pm_live_blok,
                                             pm_live_sehir, pm_live_sehir, pm_live_sehir };
    const size_t n = (size_t)CW * CH * 4;
    int key = T.night | (g_theme_color << 1);
    d = d >= 11 && d <= 13 ? d - 6 : (d < 0 || d > 4 ? 0 : d);   /* 5-10 gorseli yoksa Ufuk */
    if (!sc_base) sc_base = (uint32_t *)malloc(n);
    if (sc_base && sc_cur_scene == 100 + d && sc_cur_light == key) memcpy(cv, sc_base, n);
    else {
        BASE[d]();
        if (sc_base) {
            memcpy(sc_base, cv, n);
            sc_cur_scene = 100 + d; sc_cur_light = key; sc_sky_i = -1;
        }
    }
    memset(HR, 0, sizeof HR);
    pm_strings();
    pm_top();
    LIVE[d]();
}
