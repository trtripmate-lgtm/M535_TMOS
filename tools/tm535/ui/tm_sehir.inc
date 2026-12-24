/* tm_sehir.inc — kodla cizilen sehir manzaralari (11 Istanbul, 12 Metropol, 13 Kapadokya)
 * Siluet = sekil tablosundan yukseklik egrisi; su, ufkun ustunu dalgali yansitir. tm_premium.inc icinden alinir. */
typedef struct { char t; float x, hw, y0, h; } sh_t;   /* R kutu, D kubbe, C koni; y0 = ufuktan taban yuksekligi */
#define HY 350

static float sk_top(const sh_t *s, int n, float x)
{
    float m = -1.0f;
    for (; n--; s++) {
        float d = fabsf(x - s->x), h;
        if (d > s->hw) continue;
        d /= s->hw;
        h = s->y0 + (s->t == 'R' ? s->h : s->t == 'D' ? s->h * sqrtf(1 - d * d) : s->h * (1 - d));
        if (h > m) m = h;
    }
    return m;
}
static void sk_draw(const sh_t *s, int n, uint32_t ct, uint32_t cb, float span)
{
    int i, j, k;
    for (i = 0; i < CW; i++) {
        float t[4], mx = -1;
        for (k = 0; k < 4; k++) { t[k] = sk_top(s, n, i + 0.125f + k * 0.25f); if (t[k] > mx) mx = t[k]; }
        for (j = (int)(HY - mx) - 1; j < HY; j++) {
            float c = 0;
            for (k = 0; k < 4; k++) c += pm_c01(j + 1 - (HY - t[k])) * 0.25f * (t[k] >= 0);
            pm_px(i, j, pm_mix(ct, cb, pm_c01(1.0f - (HY - j) / span), i, j), c);
        }
    }
}
static void sk_sky(const uint32_t *S)
{
    static const float SY[4] = { 0, 130, 250, HY };
    int i, j, k;
    for (j = 0; j < HY; j++) { k = j < 130 ? 0 : (j < 250 ? 1 : 2); for (i = 0; i < CW; i++) cv[j * CW + i] = pm_mix(S[k], S[k + 1], (j - SY[k]) / (SY[k + 1] - SY[k]), i, j); }
}
static void sk_stars(int cnt)
{
    int k;
    for (k = 0; k < cnt; k++) { float b = pm_n1(k * 3 + 5002), y = pm_n1(k * 3 + 5001) * 210; pm_disc(pm_n1(k * 3 + 5000) * CW, y, 0.4f + b * b * 0.8f, PM_W, (0.2f + 0.55f * b) * (1 - y / 235)); }
}
static void sk_moon(float x, float y, float r)
{
    int i, j;
    pm_glow(x, y, r * 4.5f, 0xFFFFE9C8u, 0.30f);
    for (j = y - r - 1; j <= y + r + 1; j++) for (i = x - r - 1; i <= x + r + 1; i++)
        pm_px(i, j, 0xFFFFF3DCu, pm_c01(r + .5f - hypotf(i + .5f - x, j + .5f - y)) * (1 - pm_c01(r * .86f + .5f - hypotf(i + .5f - x - r * .42f, j + .5f - y + r * .10f))));
}
/* Su: ufkun ustunu dalgali yansitir */
static void sk_water(uint32_t w0, uint32_t w1, float mixv)
{
    int i, j, sh = 0;
    for (j = HY; j < CH; j++) {
        float d = j - HY, a = 1.0f + d * 0.10f;
        int sy = HY - 1 - (int)(d * 1.15f);
        if (sy < 0) sy = 0;
        for (i = 0; i < CW; i++) {
            int sx;
            if ((i & 3) == 0) sh = (int)(a * sinf(j * 1.15f + i * 0.021f) + a * 0.6f * sinf(j * 0.47f - i * 0.05f));
            sx = i + sh;
            if (sx < 0) sx = 0;
            if (sx >= CW) sx = CW - 1;
            cv[j * CW + i] = pm_mix(cv[sy * CW + sx], pm_mix(w0, w1, d / (CH - HY), i, j), mixv + d * 0.0016f, i, j);
        }
    }
    for (j = 0; j < 90; j++) {
        float y = HY + 3 + pm_n1(j + 800) * 120, x = pm_n1(j + 900) * CW;
        pm_line(x, y, x + 6 + pm_n1(j + 950) * 26, y, 1, PM_W, T.night ? 0.07f : 0.20f);
    }
}
static int sk_minaret(sh_t *s, float x, float w, float h)
{
    sh_t q[3] = { {'R', x, w, 0, h * .80f}, {'C', x, w + .8f, h * .80f, h * .17f}, {'R', x, .5f, 0, h} };
    memcpy(s, q, sizeof q); return 3;
}
static void sk_balcony(float x, float w, float h, uint32_t c) { rect((int)(x - w - 2), HY - (int)(h * .56f), (int)(2 * w + 4), 2, c); if (h > 105) rect((int)(x - w - 2), HY - (int)(h * .70f), (int)(2 * w + 4), 2, c); }
static int sk_blocks(sh_t *s, float x0, float x1, float h0, float h1, int seed)
{
    int n = 0;
    while (x0 < x1 && n < 90) {
        float w = 5 + pm_n1(seed + n) * 7, h = h0 + (h1 - h0) * pm_n1(seed + n + 500);
        s[n++] = (sh_t){ 'R', x0 + w, w + .5f, 0, h };
        if (n % 5 == 2 && n < 89) { s[n] = (sh_t){ 'C', x0 + w, w + .5f, h, 5 }; n++; }
        x0 += 2 * w;
    }
    return n;
}
/* Pencere isiklari: yalniz siluetin icine duser */
static void sk_win(const sh_t *s, int n, int x0, int x1, int dx, int dy, float prob, uint32_t c, int seed)
{
    int x, y;
    for (x = x0; x < x1; x += dx) {
        float a = sk_top(s, n, x - 1), b = sk_top(s, n, x + 3);
        int hm = (int)(a < b ? a : b) - 5;
        for (y = 6; y < hm; y += dy) if (pm_n1(seed + x * 131 + y * 17) < prob) { float v = 0.35f + 0.6f * pm_n1(seed + x * 7 + y * 71); pm_px(x, HY - y, c, v); pm_px(x + 1, HY - y, c, v); pm_px(x, HY - y + 1, c, v); pm_px(x + 1, HY - y + 1, c, v); }
    }
}
static void sk_boat(float x, float y, float s, uint32_t c, int lights)
{
    int k;
    for (k = 0; k < 8 * s; k++) pm_line(x - 40 * s + k * .9f, y + k, x + 40 * s - k * 1.3f, y + k, 1.3f, c, 1);
    pm_panel(x - 30 * s, y - 8 * s, 56 * s, 9 * s, 2, c, c, 1, 0, 0); pm_panel(x - 20 * s, y - 15 * s, 36 * s, 8 * s, 2, c, c, 1, 0, 0);
    pm_panel(x - 2 * s, y - 25 * s, 6 * s, 11 * s, 1, c, c, 1, 0, 0);
    if (lights) for (k = 0; k < 9; k++) pm_disc(x - 26 * s + k * 6 * s, y - 4 * s, 1.0f, 0xFFFFD890u, .95f);
}
static void sk_gull(float x, float y, float s, uint32_t c) { pm_line(x - 7 * s, y - 2 * s, x - 3 * s, y - 4 * s, 1.5f, c, .9f); pm_line(x - 3 * s, y - 4 * s, x, y, 1.5f, c, .9f); pm_line(x, y, x + 3 * s, y - 4 * s, 1.5f, c, .9f); pm_line(x + 3 * s, y - 4 * s, x + 7 * s, y - 2 * s, 1.5f, c, .9f); }

static sh_t G[260];

static void sk_istanbul(void)
{
    static const uint32_t SN[4] = { 0xFF0A1030u, 0xFF2B2557u, 0xFF95486Au, 0xFFF7A35Eu }, SD[4] = { 0xFF6DB3E8u, 0xFFA5D4F2u, 0xFFDFEFF8u, 0xFFFFE8C8u };
    int n = T.night, k, c;
    uint32_t f0 = n ? 0xFF100D20u : 0xFF2C5677u, f1 = n ? 0xFF2D1B38u : 0xFF5E8BA8u;
    float x;
    sk_sky(n ? SN : SD); if (n) { sk_stars(110); }
    pm_glow(300, HY, 330, n ? 0xFFFFC07Au : 0xFFFFF6DEu, n ? .55f : .8f);
    if (n) sk_moon(424, 92, 19);
    c = sk_blocks(G, 0, CW, 12, 30, 40);
    for (k = 0; k < 40; k++) G[c++] = (sh_t){ 'R', k * 22.0f, 11.5f, 0, 16 + 34 * pm_ridge(k * 22 + 300, 71) };
    sk_draw(G, c, n ? 0xFF6B4166u : 0xFF93B7D1u, n ? 0xFFC0705Eu : 0xFFCFE0EAu, 60);
    /* Bogaz koprusu: orta ve yan acikliklarda halat yay cizer */
    {
        uint32_t b = n ? 0xFF2A1D3Cu : 0xFF4F7898u;
        const float A = 612, B = 802, D = 30, H = 112, S = 94, W = (B - A) / 2;   /* S: yan aciklik */
        pm_line(A - S, HY - D, CW, HY - D, 3.2f, b, 1);
        for (x = A - S; x < CW; x += 4) {
            float y[2], xx;
            for (k = 0; k < 2; k++) {
                xx = x + k * 4;
                if (xx < A)       { float t = (xx - A + S) / S; y[k] = D + (H - D) * t * t; }
                else if (xx <= B) { float t = (xx - A - W) / W; y[k] = D + 6 + (H - D - 6) * t * t; }
                else              { float t = (B + S - xx) / S; y[k] = D + (H - D) * t * t; }
            }
            pm_line(x, HY - y[0], x + 4, HY - y[1], 1.8f, b, 1);
            if ((int)(x - A + S) % 12 == 0) {
                pm_line(x, HY - y[0], x, HY - D, .8f, b, .8f);
                if (n) { pm_disc(x, HY - y[0], 1.2f, 0xFF9FD0FFu, .95f); pm_glow(x, HY - y[0], 6, 0xFF5AA0FFu, .5f); }
            }
        }
        for (k = 0; k < 2; k++) {
            float t = k ? B : A;
            pm_line(t - 4, HY - 2, t - 3, HY - H - 3, 3.2f, b, 1); pm_line(t + 4, HY - 2, t + 3, HY - H - 3, 3.2f, b, 1);
            pm_line(t - 3, HY - H + 2, t + 3, HY - H + 2, 2.5f, b, 1); pm_line(t - 3, HY - 72, t + 3, HY - 72, 2.2f, b, 1);
            if (n) pm_glow(t, HY - H - 5, 9, 0xFFFF5040u, .9f);
        }
    }
    /* Tarihi yarimada: solda Ayasofya (x 142), saginda Galata (x 304) */
    c = sk_blocks(G, 0, 346, 9, 20, 900);
    c += sk_blocks(G + c, 262, 346, 20, 40, 930);
    for (k = 0; k < 17; k++) G[c++] = (sh_t){ 'D', k * 16.0f + 2, 13, 14, 7 + 9 * pm_n1(k + 960) };      /* agaclar */
    {
        const sh_t q[] = {
            {'R',304,12,0,64},{'R',304,14.5f,62,5},{'R',304,11,66,7},{'C',304,13,72,30},{'R',304,.6f,0,110},   /* Galata */
            {'R',142,92,0,45},{'R',142,70,0,54},{'R',142,50,0,61},{'D',142,47,61,33},{'R',142,.8f,0,103},       /* govde, kasnak, kubbe */
            {'R',56,7,0,51},{'R',228,7,0,51},{'R',84,9,0,60},{'R',200,9,0,60},                                   /* payandalar */
            {'D',68,9,45,6},{'D',216,9,45,6},{'D',142,30,54,12} };
        static const float M[4][3] = { {36,3.6f,122},{74,3.2f,126},{218,3.2f,128},{247,3.8f,124} };
        memcpy(G + c, q, sizeof q); c += sizeof q / sizeof q[0];
        for (k = 0; k < 4; k++) c += sk_minaret(G + c, M[k][0], M[k][1], M[k][2]);
        if (n) { pm_glow(142, HY - 34, 122, 0xFFFFB45Au, .38f); pm_glow(304, HY - 44, 52, 0xFFFFB45Au, .34f); }
        sk_draw(G, c, f0, f1, 118);
        for (k = 0; k < 4; k++) {
            sk_balcony(M[k][0], M[k][1], M[k][2], pm_mix(f0, f1, 1 - M[k][2] * .6f / 118, 0, 0));
            if (n) pm_glow(M[k][0], HY - M[k][2] * .56f - 1, 8, 0xFFFFD080u, .75f);
        }
    }
    if (n) {
        sk_win(G, c, 262, 346, 7, 7, .24f, 0xFFFFC870u, 7);
        sk_win(G, c, 4, 262, 9, 9, .10f, 0xFFFFC870u, 11);
        for (k = -5; k <= 5; k++) pm_disc(142 + k * 8, HY - 63, 1.2f, 0xFFFFDFA0u, .95f);                       /* kasnak pencereleri */
        for (k = -1; k <= 1; k++) pm_disc(304 + k * 7, HY - 56, 1.3f, 0xFFFFDFA0u, .95f);
    }
    sk_water(n ? 0xFF3A2348u : 0xFF6FA5C8u, n ? 0xFF0A0C1Eu : 0xFF2F6A94u, n ? .30f : .38f);
    /* Kiz Kulesi: kule alcak binanin sol ucunda, bina ve mazgalli duvar saga uzanir; grup ekran ortasinda */
    {
        uint32_t kc = n ? 0xFF0D0A1Au : 0xFF24506Fu;
        const float X = 408, Y = HY + 19;
        if (n) pm_glow(X, Y - 40, 70, 0xFFFFB860u, .5f);
        for (k = 0; k < 6; k++) pm_line(X - 34 + k * 1.6f, Y + k - 2, X + 74 - k * 1.6f, Y + k - 2, 1.4f, kc, 1);      /* rihtim */
        for (k = 0; k < 6; k++) pm_line(X - 18 + k, Y + 6 + k * 2.6f, X + 50 - k * 2, Y + 6 + k * 2.6f, 1.6f, kc, .5f - k * .08f);
        pm_panel(X - 14, Y - 19, 66, 18, 1, kc, kc, 1, 0, 0);
        for (k = 0; k < 7; k++) pm_panel(X + 15 + k * 5.4f, Y - 22, 3, 4, 0, kc, kc, 1, 0, 0);                         /* mazgal */
        pm_panel(X - 13, Y - 48, 26, 47, 1, kc, kc, 1, 0, 0);
        pm_panel(X - 16, Y - 51, 32, 3, 1, kc, kc, 1, 0, 0);
        pm_panel(X - 10, Y - 62, 20, 12, 1, kc, kc, 1, 0, 0);
        pm_panel(X - 12, Y - 64, 24, 3, 1, kc, kc, 1, 0, 0);
        for (k = 0; k < 13; k++) { float w = 11 * sqrtf(1 - k * k / 169.0f); pm_line(X - w, Y - 64 - k, X + w, Y - 64 - k, 1.3f, kc, 1); }
        pm_panel(X - 3, Y - 82, 6, 7, 1, kc, kc, 1, 0, 0);
        pm_line(X, Y - 80, X, Y - 113, 1.6f, kc, 1);
        pm_panel(X + 1, Y - 108, 11, 7, 0, 0xFFD8202Au, 0xFFD8202Au, 1, 0, 0);                                         /* bayrak */
        if (n) {
            for (k = 0; k < 5; k++) pm_disc(X - 7 + k * 12, Y - 9, 1.7f, 0xFFFFD890u, .95f);
            pm_disc(X, Y - 27, 1.7f, 0xFFFFD890u, .95f); pm_disc(X, Y - 39, 1.7f, 0xFFFFD890u, .95f);
            for (k = -1; k <= 1; k++) pm_disc(X + k * 6, Y - 56, 1.8f, 0xFFFFE6B0u, 1);
        }
    }
    sk_boat(556, HY + 20, .82f, n ? 0xFF0D0A1Au : 0xFFF4F8FBu, n);
    if (!n) {
        rect(529, HY + 11, 44, 2, 0xFF2F6A94u);
        sk_gull(500, 236, 1.1f, 0xFF31566Fu); sk_gull(532, 226, .8f, 0xFF31566Fu);
        sk_gull(478, 258, .75f, 0xFF31566Fu); sk_gull(352, 236, .8f, 0xFF31566Fu);
    }
}

static void sk_metropol(void)
{
    static const uint32_t SN[4] = { 0xFF050A18u, 0xFF0D2140u, 0xFF1F4B70u, 0xFF4FA3B5u }, SD[4] = { 0xFF7CBCEBu, 0xFFB5DBF4u, 0xFFE6F1F7u, 0xFFFDF0DCu };
    int n = T.night, k, c, l;
    static const uint32_t CN[3][2] = { {0xFF1E3F60u,0xFF3F7F95u},{0xFF122A47u,0xFF255070u},{0xFF081326u,0xFF10243Eu} }, CD[3][2] = { {0xFFA5C5DCu,0xFFDCE9F1u},{0xFF7099B8u,0xFFB3CDDEu},{0xFF3E6A8Cu,0xFF7DA3BDu} };
    sk_sky(n ? SN : SD); if (n) { sk_stars(80); sk_moon(424, 92, 17); }
    pm_glow(427, HY, 380, n ? 0xFF8FF0E8u : 0xFFFFFAEAu, n ? .34f : .7f);
    for (l = 0; l < 3; l++) {
        float x = -8;
        for (c = 0; x < CW && c < 200;) {
            float w = 11 + pm_n1(l * 700 + c) * 15, env = 0.55f + 0.45f * cosf((x - (l == 1 ? 560 : 330)) / 190.0f), h = 22 + (l == 2 ? 52 : 88) * env * (0.35f + 0.65f * pm_n1(l * 700 + c + 300)) + (l == 0 ? 16 : 0);
            int q = (int)(pm_n1(l * 700 + c + 600) * 6);
            G[c++] = (sh_t){ 'R', x + w, w + .3f, 0, h };
            if (q == 0) { G[c++] = (sh_t){ 'R', x + w, w * .6f, 0, h + 9 }; G[c++] = (sh_t){ 'R', x + w, .8f, 0, h + 26 }; }
            else if (q == 1) G[c++] = (sh_t){ 'C', x + w, w, h, 13 };
            else if (q == 2) G[c++] = (sh_t){ 'D', x + w, w, h, 9 };
            else if (q == 3) G[c++] = (sh_t){ 'R', x + w * .5f, w * .45f, 0, h + 7 };
            x += 2 * w + (l == 2 ? pm_n1(c) * 10 : 0);
        }
        sk_draw(G, c, n ? CN[l][0] : CD[l][0], n ? CN[l][1] : CD[l][1], 120);
        if (n) sk_win(G, c, 3, CW - 3, 5 + l, 6, l == 0 ? .16f : .36f, l == 1 ? 0xFFBFEFFFu : 0xFFFFD48Au, l * 99);
        else sk_win(G, c, 3, CW - 3, 6, 7, .30f, 0xFFEAF6FFu, l * 99);
        if (n && l == 1) for (k = 0; k < c; k++) if (G[k].hw < 1) pm_glow(G[k].x, HY - G[k].h, 8, 0xFFFF4A40u, .95f);
        if (l < 2) pm_glow(427, HY + 20, 460, n ? 0xFF4FA3B5u : 0xFFFFFFFFu, .16f);
    }
    sk_water(n ? 0xFF123550u : 0xFF86B4D0u, n ? 0xFF050C18u : 0xFF3F7699u, n ? .26f : .40f);
}

static void sk_balloon(float x, float y, float r, uint32_t a, uint32_t b, float haze, uint32_t hc)
{
    int i, j; float bx = x, by = y + r * 1.75f;
    for (j = y - r - 1; j <= y + r * 1.42f; j++) for (i = x - r - 1; i <= x + r + 1; i++) {
        float dy = (j + .5f - y) / r, w = dy < .35f ? sqrtf(pm_c01(1 - dy * dy)) : .937f - (dy - .35f) * .72f, dx = (i + .5f - x) / r, u;
        uint32_t col;
        if (w <= 0) continue;
        u = asinf(dx / w < -1 ? -1 : (dx / w > 1 ? 1 : dx / w)) * 2.55f;
        col = ((int)floorf(u + 40.5f) & 1) ? a : b;
        col = hz_shade(col, (int)(34 * -dx - 26 * dy)); if (T.night) col = pm_mix(col, 0xFFFFA040u, pm_c01(.55f - fabsf(dy - .9f) * .6f), i, j);
        pm_px(i, j, pm_mix(col, hc, haze, i, j), pm_c01((w - fabsf(dx)) * r + .5f));
    }
    { uint32_t k = pm_mix(T.night ? 0xFF1A1018u : 0xFF5A3A24u, hc, haze, 0, 0); pm_line(x - r * .24f, y + r * 1.38f, bx - r * .13f, by, 1, k, .8f); pm_line(x + r * .24f, y + r * 1.38f, bx + r * .13f, by, 1, k, .8f); pm_panel(bx - r * .17f, by, r * .34f + 1, r * .26f + 1, 1, k, k, 1, 0, 0); }
    if (T.night) pm_glow(x, y + r * 1.4f, r * .7f, 0xFFFFC060u, .7f);
}
static void sk_kapadokya(void)
{
    static const uint32_t SN[4] = { 0xFF0B1230u, 0xFF2C2C5Eu, 0xFF8A4F74u, 0xFFF2A072u }, SD[4] = { 0xFF7DBDEAu, 0xFFBFDDF0u, 0xFFFBE9D6u, 0xFFFFD3A0u };
    static const uint32_t CN[3][2] = { {0xFF5C3F63u,0xFFB06A66u},{0xFF35274Au,0xFF6A3F54u},{0xFF150F22u,0xFF2E1D30u} }, CD[3][2] = { {0xFFD9B79Eu,0xFFF6DEC4u},{0xFFC08F6Eu,0xFFE6BE98u},{0xFF8C5A3Cu,0xFFC08A60u} };
    int n = T.night, k, l, i, j;
    sk_sky(n ? SN : SD); if (n) { sk_stars(120); sk_moon(424, 92, 17); }
    pm_glow(330, HY - 6, 360, n ? 0xFFFFB070u : 0xFFFFF3D0u, n ? .5f : .85f);
    for (l = 0; l < 3; l++) {
        const uint32_t *C = n ? CN[l] : CD[l];
        static const int BY[3] = { 330, 356, 384 }, BH[3] = { 74, 50, 40 }, MX[3] = { 0, 15, 12 };
        for (i = 0; i < CW; i++) {
            float t[4], mn = 999, m;
            for (k = 0; k < 4; k++) {
                float x = i + k * .25f; int q;
                t[k] = BY[l] - BH[l] * (pm_ridge(x * (l ? 1.3f : .6f), 3100 + l * 50) - .3f);
                /* peri bacalari: govde + sapka */
                for (q = 0; q < MX[l]; q++) {
                    float cx = pm_n1(q + l * 90 + 4000) * CW, hh = (l == 1 ? 34 : 42) + 34 * pm_n1(q + l * 90 + 4100), hw = hh * .27f, d = fabsf(x - cx), y;
                    if (l == 2 && cx > 470 && cx < 640) continue;
                    if (d > hw) continue;
                    m = BY[l] + 14;
                    y = m - hh * powf(1 - d / hw, .55f); if (d < hw * .34f) { float yc = m - hh * 1.0f - hh * .20f * (1 - d / (hw * .34f)); if (yc < y) y = yc; }
                    if (y < t[k]) t[k] = y;
                }
                if (t[k] < mn) mn = t[k];
            }
            float tx = .10f * (pm_ridge(i * 3.0f, 88) - .5f);
            for (j = (int)mn; j < (l < 2 ? 420 : CH); j++) { float c = 0; for (k = 0; k < 4; k++) c += .25f * pm_c01(j + 1 - t[k]); pm_px(i, j, pm_mix(C[0], C[1], (j - mn) / 95.0f + tx, i, j), c); }
        }
        if (l == 0) { static const float B[6][3] = { {300,276,9},{360,250,11},{520,262,10},{596,238,12},{700,270,9},{770,244,11} }; static const uint32_t P[6][2] = { {0xFFE4572Eu,0xFFFFE0A8u},{0xFF2E7DB5u,0xFFFFFFFFu},{0xFFF2B134u,0xFFD8432Fu},{0xFF6B4FA0u,0xFFFFD56Bu},{0xFF2FA37Cu,0xFFFFF0C0u},{0xFFD8432Fu,0xFFFFFFFFu} };
            for (k = 0; k < 6; k++) sk_balloon(B[k][0], B[k][1], B[k][2], P[k][0], P[k][1], .34f, n ? 0xFF8A4F74u : 0xFFFBE9D6u); }
        if (l == 1) { sk_balloon(452, 262, 27, 0xFFE8502Au, 0xFFFFD37Au, n ? .10f : .04f, n ? 0xFF8A4F74u : 0xFFFBE9D6u); sk_balloon(652, 258, 21, 0xFF1F78B4u, 0xFFF7F3E8u, n ? .14f : .06f, n ? 0xFF8A4F74u : 0xFFFBE9D6u); sk_balloon(118, 276, 19, 0xFFF0A92Bu, 0xFFC93A2Bu, n ? .14f : .06f, n ? 0xFF8A4F74u : 0xFFFBE9D6u); }
    }
}

static void sk_cards(void)
{
    pm_glass(466, 74, 362, 120, 26);
    pm_glass(30, 392, 794, 74, 24);
    pm_disc(526, 134, 36, T.accent, 1);
}
static void pm_base_istanbul(void)  { sk_istanbul();  sk_cards(); }
static void pm_base_metropol(void)  { sk_metropol();  sk_cards(); }
static void pm_base_kapadokya(void) { sk_kapadokya(); sk_cards(); }

static void pm_live_sehir(void)
{
    uint32_t dot; const char *st = pm_link(&dot);
    pm_btn(H_ACT, 466, 74, 362, 120, 26);
    pm_num(32, 122, 92, pm_hm, PM_FG, T.accent, 1);
    pm_t(1, 380, 34, 196, 0, pm_date, PM_FG);
    pm_ic(&IC_cast_48, 526, 134, T.on_accent);
    pm_t(0, 200, 582, 118, 0, "Ride Play", PM_FG);
    pm_disc(588, 156, 5, dot, 1); pm_t(3, 180, 602, 156, 0, st, PM_FG);
    pm_ic(&IC_ileri_30, 796, 134, PM_FG);
    pm_dock4(30, 392, 794, 74, 20, pm_mola_s); /* kalan mola dugmede */
}
