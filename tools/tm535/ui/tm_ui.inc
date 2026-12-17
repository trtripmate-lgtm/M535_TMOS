/* ==========================================================================
 * tm_ui.inc — M535 TMOS Arayüzü (M669_new Hibrit/Kokpit dili, 854x480)
 * GPS ve Kamera YOK; Ride Play, Mola Hatırlatıcısı, TPMS (hazır), Gece Modu,
 * Yüzen Kısayol, TM Kokpit (yalnız mola süresi), Tema Seçimi + Renk/Görünüm,
 * Ayarlar (EKRAN / SÜRÜŞ / SİSTEM) ve M669 alt sayfa düzeni.
 * ========================================================================== */

#include "tm_lang.h"
#include <math.h>

enum {
    M_SPLASH = 0, M_MENU = 1, M_CARPLAY = 2, M_SETTINGS = 3,
    M_BRIGHT = 4, M_BREAK_MODAL = 5, M_SUB = 6, M_RIDEPLAY = 7
};

enum {
    SUB_NONE = 0,
    SUB_DASHSEL,    /* Ekran > Tema Secimi (gosterge secimi + onizleme) */
    SUB_THEME,      /* Ekran > Renk ve Gorunum (12 renk + 3 gorunum + Kaydet) */
    SUB_NIGHT,      /* Ekran > Gece Modu (baslangic/bitis saati + gece parlakligi) */
    SUB_SHORTCUT,   /* Ekran > Kisayol Tusu (CarPlay uzerinde yuzen buton) */
    SUB_COCKPIT,    /* Ekran > TM Kokpit (yalniz mola suresi centigi) */
    SUB_FOCUS,      /* Ekran > Odaklanma Modu (ekran isigini kapatma) */
    SUB_BREAK,      /* Surus > Mola Hatirlatici */
    SUB_TPMS,       /* Surus > Lastik Basinci */
    SUB_LANG,       /* Sistem > Dil */
    SUB_INFO,       /* Sistem > Sistem Bilgisi */
    SUB_UPDATE,     /* Sistem > Yazilim Guncelleme */
    SUB_WOTA,       /* Sistem > Wi-Fi OTA */
    SUB_SDFMT,      /* Sistem > SD Bicimlendir */
    SUB_RESET       /* Sistem > Fabrika Ayarlari */
};

typedef struct {
    uint32_t bg, surface, surface2, fg, mute, line, track, chip;
    uint32_t accent, accent_text, on_accent, good, red;
    int night;
} tm_theme_t;

static tm_theme_t T;
#define TM_THEME_COLORS 12
static const char * const THEME_NAMES[TM_THEME_COLORS] = {
    "Turuncu", "Cyan", "K\xC4\xB1rm\xC4\xB1z\xC4\xB1", "Pembe", "Mor", "Ye\xC5\x9Fil",
    "Sar\xC4\xB1", "Mavi", "Turkuaz", "Lime", "Silver", "Bak\xC4\xB1r"
};
static const uint32_t THEME_SWATCH[TM_THEME_COLORS] = {
    0xFFFF8A00u, 0xFF22D3EEu, 0xFFFF3B30u, 0xFFFF4FA3u, 0xFFA855F7u, 0xFF22FF7Au,
    0xFFFFD60Au, 0xFF3D8BFFu, 0xFF14D6B4u, 0xFFB6F23Cu, 0xFFC9D2DEu, 0xFFD98A55u
};
static const char * const MODE_NAMES[3] = { "Otomatik", "Hep Gece", "Hep G\xC3\xBCnd\xC3\xBCz" };
#define M535_DASH_CNT 13
static const char * const DASH_NAMES[M535_DASH_CNT] = {
    "Ufuk", "Lamba Saat", "Otoyol", "Motorsport", "Teknik \xC3\x87" "izim",
    "Hibrit", "Klasik", "Sport HUD", "Karbon", "Kronograf", "Enstr\xC3\xBCman", "Blok", "Old School"
};
static const char * const DASH_DESC[M535_DASH_CNT]  = {
    "Alaca karanl\xC4\xB1k / Sabah da\xC4\x9F ufku & buzlu cam",
    "Nixie cam vakum t\xC3\xBCpl\xC3\xBC saat & pirin\xC3\xA7 \xC3\xA7" "er\xC3\xA7" "eve",
    "Sisli gece / g\xC3\xBCnd\xC3\xBCz otoban perspektifi",
    "OLED siyah / Seramik g\xC3\xBCnd\xC3\xBCz & dakika cetveli",
    "CAD m\xC3\xBChendislik \xC4\xB1zgaras\xC4\xB1 & \xC3\xB6l\xC3\xA7\xC3\xBC cetveli",
    "Mola kart\xC4\xB1, Ride Play ve TPMS",
    "\xC4\xB0kili dengeli TMOS kartlar\xC4\xB1",
    "Tam geni\xC5\x9Flik s\xC3\xBCr\xC3\xBC\xC5\x9F bar\xC4\xB1 & \xC5\x9F" "erit",
    "Karbon fiber \xC3\xB6rg\xC3\xBC kokpit dokusu",
    "\xC3\x87ift dairesel kronograf kadran",
    "Teknik \xC4\xB1zgaral\xC4\xB1 enstr\xC3\xBCman paneli",
    "Y\xC3\xBCksek kontrastl\xC4\xB1 3D bento bloklar",
    "Klasik 3D t\xC3\xBCnel & perspektif kanatlar (Gece/G\xC3\xBCnd\xC3\xBCz)"
};
static const int BREAK_MINS[6] = { 0, 30, 45, 60, 90, 120 };

/* Kalici ayarlar (/mnt/UDISK/tm_cfg) */
static int g_dash         = 0;    /* 0..6 */
static int g_theme_color  = 0;    /* 0..11 */
static int g_theme_mode   = 0;    /* 0:Otomatik, 1:Hep Gece, 2:Hep Gunduz */
static int g_bri          = 80;   /* 10..100 */
static int g_night_start  = 20 * 60; /* dakika */
static int g_night_end    = 7 * 60;
static int g_night_bri    = 40;   /* 10..100 */
static int g_float_btn    = 1;    /* CarPlay ustunde yuzen kisayol tusu */
static int g_cockpit_mola = 1;    /* TM Kokpit: yalniz mola suresi centigi */
static int g_notch_cx     = CW / 2; /* TM Kokpit centik X merkezi */
static int g_break_idx    = 4;    /* 90 dk */
static int g_lang         = 0;    /* 0:TR, 1..9:en..ru, 10..11:zh/ja->en */
static int g_auto_cp      = 1;    /* telefon baglaninca otomatik CarPlay */

static const char * const LANG_NAMES[12] = {
    "T\xC3\xBCrk\xC3\xA7" "e", "English", "Deutsch", "Fran\xC3\xA7" "ais",
    "Italiano", "Espa\xC3\xB1ol", "Portugu\xC3\xAAs", "Nederlands",
    "Polski", "\xD0\xA0\xD1\x83\xD1\x81\xD1\x81\xD0\xBA\xD0\xB8\xD0\xB9",
    "Chinese (EN)", "Japanese (EN)"
};

static uint32_t tm_fnv(const char *s)
{
    uint32_t h = 0x811C9DC5u;
    while (*s) { h ^= (uint8_t)*s++; h *= 0x01000193u; }
    return h;
}

static const char *TR(const char *s)
{
    if (!g_lang || !s || !*s) return s;
    int ti = (g_lang >= 1 && g_lang <= 9) ? (g_lang - 1) : 0;
    const tm_tr_t *t = TM_LANG_TAB[ti];
    uint32_t h = tm_fnv(s);
    int lo = 0, hi = TM_LANG_N - 1;
    while (lo <= hi) {
        int m = (lo + hi) / 2;
        if (t[m].h == h) return t[m].s;
        if (t[m].h < h) lo = m + 1; else hi = m - 1;
    }
    return s;
}

/* Calisma zamani durumu */
static int g_set_tab      = 0;    /* 0:EKRAN, 1:SURUS, 2:SISTEM */
static int g_sub          = SUB_NONE;
static int g_dashsel      = 0;
static int g_ds_flow      = 0;
static int g_night_cur    = -1;
static int clock_min      = -1;
static int auto_armed     = 1;
static long g_break_target_ms = 0;
static int  g_break_due       = 0;
static int  g_break_rem_min   = 60;
static char g_toast[64];
static long g_toast_until = 0;
static int  g_toast_bri = -1; /* >=0: M669 10-parcali parlaklik banneri */

/* 1 Hz Canli Sistem Izleme (CPU / RAM / Sicaklik / Uptime) */
static int g_sm_on = 0;
static int g_sm_cpu = 0, g_sm_temp = -1, g_sm_ram_u = 0, g_sm_ram_t = 0, g_sm_ram_pct = 0;
static int g_sm_hist[30], g_sm_rhist[30], g_sm_thist[30];
static unsigned long long g_sm_lwork = 0, g_sm_ltot = 0;

static void sysmon_push_hist(int *hist, int val)
{
    if (val < 0) val = 0;
    if (val > 100) val = 100;
    memmove(&hist[0], &hist[1], 29 * sizeof(int));
    hist[29] = val;
}

static void sysmon_poll(void)
{
    FILE *f;
    /* 1. CPU (/proc/stat) */
    f = fopen("/proc/stat", "re");
    if (f) {
        unsigned long long u = 0, n = 0, s = 0, id = 0, io = 0, ir = 0, si = 0;
        if (fscanf(f, "cpu %llu %llu %llu %llu %llu %llu %llu", &u, &n, &s, &id, &io, &ir, &si) >= 4) {
            unsigned long long tot = u + n + s + id + io + ir + si;
            unsigned long long wrk = u + n + s + ir + si;
            if (g_sm_ltot > 0 && tot > g_sm_ltot) {
                int pct = (int)((wrk - g_sm_lwork) * 100ULL / (tot - g_sm_ltot));
                if (pct < 0) pct = 0;
                if (pct > 100) pct = 100;
                g_sm_cpu = pct;
                sysmon_push_hist(g_sm_hist, pct);
            }
            g_sm_ltot = tot; g_sm_lwork = wrk;
        }
        fclose(f);
    }
    /* 2. RAM (/proc/meminfo) */
    f = fopen("/proc/meminfo", "re");
    if (f) {
        char k[64]; long v = 0, tot = 0, avail = -1, mfree = 0, buf = 0, cac = 0;
        while (fscanf(f, "%63s %ld %*s", k, &v) >= 2) {
            if (strcmp(k, "MemTotal:") == 0) tot = v;
            else if (strcmp(k, "MemAvailable:") == 0) avail = v;
            else if (strcmp(k, "MemFree:") == 0) mfree = v;
            else if (strcmp(k, "Buffers:") == 0) buf = v;
            else if (strcmp(k, "Cached:") == 0) cac = v;
        }
        fclose(f);
        if (avail < 0) avail = mfree + buf + cac;
        if (tot > 0) {
            long used = tot - avail;
            if (used < 0) used = 0;
            g_sm_ram_t = (int)(tot / 1024);
            g_sm_ram_u = (int)(used / 1024);
            g_sm_ram_pct = (int)(used * 100 / tot);
            sysmon_push_hist(g_sm_rhist, g_sm_ram_pct);
        }
    }
    /* 3. Sicaklik (/sys/class/thermal/thermal_zone0/temp) */
    f = fopen("/sys/class/thermal/thermal_zone0/temp", "re");
    if (f) {
        long tv = 0;
        if (fscanf(f, "%ld", &tv) == 1) {
            g_sm_temp = (tv > 1000) ? (int)(tv / 1000) : (int)tv;
            sysmon_push_hist(g_sm_thist, (g_sm_temp - 30) * 100 / 60);
        }
        fclose(f);
    }
}

/* Ana ekran alt dock butonlari (5 adet) + ust rozet/mola + orta aksiyon */
enum { H_ACT, H_BADGE, H_MOLA, H_BRI, H_MODE, H_FOCUS, H_CP, H_SET, H_N };
static int HR[H_N][4];
static int press = -1;
static long g_press_ms = 0;
static int g_focus_enabled = 1, g_focus_mode = 0, g_focus_wake = 0, g_focus_hold_fired = 0;
static long g_focus_enter_ms = 0;
static int g_tpms_enabled = 0, g_cockpit_tpms = 0;
static int g_link_mode = 0, g_link_connected = 0, g_rp_hold = -1, g_rp_hold_fired = 0;
static long g_rp_press_ms = 0;

#define EXB_X (CW - 114)
#define EXB_Y 10
#define EXB_W 100
#define EXB_H 46

static void show_toast(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(g_toast, sizeof g_toast, fmt, ap);
    va_end(ap);
    g_toast_bri = -1;
    g_toast_until = now_ms() + 2200;
    dirty = 1;
}

static void show_bri_banner(int pct)
{
    snprintf(g_toast, sizeof g_toast, "Parlakl\xC4\xB1k %%%d", pct);
    g_toast_bri = pct;
    g_toast_until = now_ms() + 2200;
    dirty = 1;
}

static void theme_build(int color, int night)
{
    tm_theme_t t;
    memset(&t, 0, sizeof t);
    t.night = night;
    if (night) {
        t.bg = 0xFF05070Au; t.surface = 0xFF10141Au; t.surface2 = 0xFF181D25u; t.fg = 0xFFFFFFFFu;
        t.mute = 0xFF9AA4B2u; t.line = 0xFF323B49u; t.track = 0xFF232A35u;
        t.good = 0xFF34C759u; t.red = 0xFFFF453Au;
        switch (color) {
        default:
        case 0:  t.accent = 0xFFFF8C00u; t.accent_text = 0xFFFFA238u; t.on_accent = 0xFF0A0A0Au; t.chip = 0xFF2A1C0Au; break;
        case 1:  t.accent = 0xFF00D7FFu; t.accent_text = 0xFF3FE0FFu; t.on_accent = 0xFF00141Au; t.chip = 0xFF06272Fu; break;
        case 2:  t.accent = 0xFFFF4D4Du; t.accent_text = 0xFFFF7A7Au; t.on_accent = 0xFF0A0A0Au; t.chip = 0xFF2E0E0Eu; break;
        case 3:  t.accent = 0xFFFF4FA3u; t.accent_text = 0xFFFF7DBBu; t.on_accent = 0xFF0A0A0Au; t.chip = 0xFF2E0C1Eu; break;
        case 4:  t.accent = 0xFFB072FFu; t.accent_text = 0xFFC69BFFu; t.on_accent = 0xFF0A0A0Au; t.chip = 0xFF1E1233u; break;
        case 5:  t.accent = 0xFF22FF7Au; t.accent_text = 0xFF5CFF9Cu; t.on_accent = 0xFF03140Au; t.chip = 0xFF0A2B16u; break;
        case 6:  t.accent = 0xFFFFD60Au; t.accent_text = 0xFFFFE04Du; t.on_accent = 0xFF0A0A0Au; t.chip = 0xFF2A2404u; break;
        case 7:  t.accent = 0xFF3D8BFFu; t.accent_text = 0xFF7AB0FFu; t.on_accent = 0xFF04101Fu; t.chip = 0xFF0C1C36u; break;
        case 8:  t.accent = 0xFF14D6B4u; t.accent_text = 0xFF4DE6CBu; t.on_accent = 0xFF03140Fu; t.chip = 0xFF062B24u; break;
        case 9:  t.accent = 0xFFB6F23Cu; t.accent_text = 0xFFCBF76Eu; t.on_accent = 0xFF0C1402u; t.chip = 0xFF1B2606u; break;
        case 10: t.accent = 0xFFB4BCC8u; t.accent_text = 0xFFF1F3F6u; t.on_accent = 0xFF0A0D12u; t.chip = 0xFF262C36u; break;
        case 11: t.accent = 0xFFD98A55u; t.accent_text = 0xFFE9A678u; t.on_accent = 0xFF0A0A0Au; t.chip = 0xFF2B1A0Fu; break;
        }
    } else {
        t.bg = 0xFFC3C9D1u; t.surface = 0xFFEEF1F4u; t.surface2 = 0xFFE1E5EAu; t.fg = 0xFF07090Cu;
        t.mute = 0xFF3B4451u; t.line = 0xFF8E98A6u; t.track = 0xFFC2C9D2u;
        t.good = 0xFF178A3Au; t.red = 0xFFD42F24u;
        switch (color) {
        default:
        case 0:  t.accent = 0xFFE57A00u; t.accent_text = 0xFFA35400u; t.on_accent = 0xFF07090Cu; t.chip = 0xFFFFEBD2u; break;
        case 1:  t.accent = 0xFF00809Du; t.accent_text = 0xFF006A82u; t.on_accent = 0xFFFFFFFFu; t.chip = 0xFFD5F1F7u; break;
        case 2:  t.accent = 0xFFD32F2Fu; t.accent_text = 0xFFB71C1Cu; t.on_accent = 0xFFFFFFFFu; t.chip = 0xFFFDE2E2u; break;
        case 3:  t.accent = 0xFFD81B78u; t.accent_text = 0xFFAD1457u; t.on_accent = 0xFFFFFFFFu; t.chip = 0xFFFCE1EFu; break;
        case 4:  t.accent = 0xFF7B3FE4u; t.accent_text = 0xFF5E2CB8u; t.on_accent = 0xFFFFFFFFu; t.chip = 0xFFECE2FBu; break;
        case 5:  t.accent = 0xFF22B455u; t.accent_text = 0xFF15803Du; t.on_accent = 0xFFFFFFFFu; t.chip = 0xFFD8F7E2u; break;
        case 6:  t.accent = 0xFFC79A00u; t.accent_text = 0xFF7A5C00u; t.on_accent = 0xFF07090Cu; t.chip = 0xFFFFF1BFu; break;
        case 7:  t.accent = 0xFF1F66D6u; t.accent_text = 0xFF1450A8u; t.on_accent = 0xFFFFFFFFu; t.chip = 0xFFD8E6FCu; break;
        case 8:  t.accent = 0xFF0B9C84u; t.accent_text = 0xFF077563u; t.on_accent = 0xFFFFFFFFu; t.chip = 0xFFD3F4EDu; break;
        case 9:  t.accent = 0xFF6FA80Eu; t.accent_text = 0xFF4A7A06u; t.on_accent = 0xFF07090Cu; t.chip = 0xFFE5F4C4u; break;
        case 10: t.accent = 0xFF3A414Cu; t.accent_text = 0xFF0B0D10u; t.on_accent = 0xFFFFFFFFu; t.chip = 0xFFD9DEE4u; break;
        case 11: t.accent = 0xFFA8571Eu; t.accent_text = 0xFF84400Fu; t.on_accent = 0xFFFFFFFFu; t.chip = 0xFFF6E1D2u; break;
        }
    }
    T = t;
}

static int night_window_now(void)
{
    time_t now = time(NULL);
    struct tm *lt = localtime(&now);
    int m = lt ? lt->tm_hour * 60 + lt->tm_min : 12 * 60;
    if (g_night_start == g_night_end) return 0;
    if (g_night_start > g_night_end) return (m >= g_night_start || m < g_night_end);
    return (m >= g_night_start && m < g_night_end);
}

static int night_now(void)
{
    if (g_theme_mode == 1) return 1;
    if (g_theme_mode == 2) return 0;
    return night_window_now();
}

#define FB_R     30
#define FB_DEF_X 815
#define FB_DEF_Y 103
static int g_fb_x = FB_DEF_X, g_fb_y = FB_DEF_Y;

static void cfg_defaults(void)
{
    g_dash = 0; g_theme_color = 0; g_theme_mode = 0; g_bri = 80;
    g_night_start = 20 * 60; g_night_end = 7 * 60; g_night_bri = 40;
    g_float_btn = 1; g_cockpit_mola = 1; g_focus_enabled = 1;
    g_tpms_enabled = 0; g_cockpit_tpms = 0; g_link_mode = 0;
    g_notch_cx = CW / 2; g_break_idx = 4; g_lang = 0; g_auto_cp = 1;
    g_fb_x = FB_DEF_X; g_fb_y = FB_DEF_Y;
}

static void cfg_load(void)
{
    FILE *f = fopen("/mnt/UDISK/tm_cfg", "re");
    if (!f) f = fopen("/tmp/tm_cfg", "re");
    if (f) {
        int d = 0, c = 0, m = 0, b = 80, ns = 1200, ne = 420, nb = 40, fb = 1, cm = 1, br = 3, lg2 = 0, ac = 1, nx = CW / 2, fe = 1, te = 0, ct = 0, lm = 0, fbx = FB_DEF_X, fby = FB_DEF_Y;
        int n = fscanf(f, "TM535_V2 %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d",
                       &d, &c, &m, &b, &ns, &ne, &nb, &fb, &cm, &br, &lg2, &ac, &nx, &fe, &te, &ct, &lm, &fbx, &fby);
        if (n >= 13) {
            if (d >= 0 && d < M535_DASH_CNT) g_dash = d;
            if (c >= 0 && c < TM_THEME_COLORS) g_theme_color = c;
            if (m >= 0 && m <= 2) g_theme_mode = m;
            if (b >= 10 && b <= 100) g_bri = b;
            if (ns >= 0 && ns < 1440) g_night_start = (ns / 10) * 10;
            if (ne >= 0 && ne < 1440) g_night_end = (ne / 10) * 10;
            if (nb >= 10 && nb <= 100) g_night_bri = nb;
            g_float_btn = fb ? 1 : 0;
            g_cockpit_mola = cm ? 1 : 0;
            if (br >= 0 && br < 6) g_break_idx = br;
            if (lg2 >= 0 && lg2 < 12) g_lang = lg2;
            g_auto_cp = ac ? 1 : 0;
            if (nx >= 84 && nx <= CW - 84) g_notch_cx = nx;
            if (n >= 14) g_focus_enabled = fe ? 1 : 0;
            if (n >= 15) g_tpms_enabled = te ? 1 : 0;
            if (n >= 16) g_cockpit_tpms = ct ? 1 : 0;
            if (n >= 17) g_link_mode = lm ? 1 : 0;
            if (n >= 19) {
                if (fbx >= FB_R + 6 && fbx <= CW - FB_R - 6) g_fb_x = fbx;
                if (fby >= 64 && fby <= CH - FB_R - 6) g_fb_y = fby;
            }
        }
        fclose(f);
    }
}

static void cfg_save(void)
{
    FILE *f = fopen("/mnt/UDISK/tm_cfg", "we");
    if (!f) f = fopen("/tmp/tm_cfg", "we");
    if (f) {
        fprintf(f, "TM535_V2 %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d %d\n",
                g_dash, g_theme_color, g_theme_mode, g_bri,
                g_night_start, g_night_end, g_night_bri,
                g_float_btn, g_cockpit_mola, g_break_idx, g_lang, g_auto_cp, g_notch_cx, g_focus_enabled,
                g_tpms_enabled, g_cockpit_tpms, g_link_mode, g_fb_x, g_fb_y);
        fflush(f);
        fsync(fileno(f));
        fclose(f);
    }
}

static void apply_bri(int v)
{
    char b[48];
    if (v < 10) v = 10;
    if (v > 100) v = 100;
    g_bri = v;
    if (engine_ok && !g_focus_mode) {
        snprintf(b, sizeof b, "{\"cmd\":64,\"ret\":1,\"value\":%d}", g_bri);
        ucmd(b, 0, NULL, 0);
    }
    cfg_save();
    dirty = 1;
}

static void focus_mode_set(int on)
{
    char b[48];
    g_focus_mode = on ? 1 : 0;
    if (g_focus_mode) {
        g_focus_enter_ms = now_ms();
        if (engine_ok) {
            snprintf(b, sizeof b, "{\"cmd\":64,\"ret\":1,\"value\":1}");
            ucmd(b, 0, NULL, 0);
        }
        rect(0, 0, CW, CH, 0xFF000000u);
        flush();
        dirty = 0;
    } else {
        if (engine_ok) {
            int bv = (night_now() && g_theme_mode == 0) ? g_night_bri : g_bri;
            snprintf(b, sizeof b, "{\"cmd\":64,\"ret\":1,\"value\":%d}", bv);
            ucmd(b, 0, NULL, 0);
        }
        dirty = 1;
    }
    L("ODAK MODU %s", g_focus_mode ? "ACIK" : "KAPALI");
}

static void apply_theme(int send_motor)
{
    int n = night_now();
    theme_build(g_theme_color, n);
    if (send_motor && engine_ok && n != g_night_cur) {
        char b[48];
        snprintf(b, sizeof b, "{\"cmd\":153,\"ret\":1,\"value\":%d}", n ? 1 : 0);
        ucmd(b, 0, NULL, 0);
        if (g_theme_mode == 0) {
            snprintf(b, sizeof b, "{\"cmd\":64,\"ret\":1,\"value\":%d}", n ? g_night_bri : g_bri);
            ucmd(b, 0, NULL, 0);
        }
    }
    g_night_cur = n;
    dirty = 1;
}

static void break_reset(int mins)
{
    g_break_due = 0;
    if (mins <= 0) {
        g_break_target_ms = 0;
        g_break_rem_min = 0;
    } else {
        g_break_target_ms = now_ms() + (long)mins * 60000L;
        g_break_rem_min = mins;
    }
}

static int g_nd_on, g_nd_drag, g_nd_x0, g_nd_cx0, g_nd_dirty, g_nd_old_cx;

static void break_poll(void)
{
    int mins = BREAK_MINS[g_break_idx];
    if (mins <= 0 || g_break_target_ms <= 0) {
        if (g_break_rem_min != 0) { g_break_rem_min = 0; dirty = 1; }
        return;
    }
    long rem = g_break_target_ms - now_ms();
    if (rem <= 0) {
        if (!g_break_due) {
            g_break_due = 1;
            g_break_rem_min = 0;
            L("MOLA ZAMANI");
            if (mode == M_MENU || mode == M_SETTINGS || mode == M_SUB) {
                prev_mode = mode;
                mode = M_BREAK_MODAL;
                dirty = 1;
            } else {
                show_toast("MOLA ZAMANI!");
            }
        }
    } else {
        int rmin = (int)((rem + 59999L) / 60000L);
        if (rmin != g_break_rem_min) {
            g_break_rem_min = rmin;
            if (mode == M_MENU) dirty = 1;
            else if (mode == M_CARPLAY) {
                if (!g_nd_dirty) g_nd_old_cx = g_notch_cx;
                g_nd_dirty = 1;
            }
        }
    }
}

/* ---------------------------------------------------------------- 3D Derinlik & Doku Ilkelleri (M669_new/tm_hybrid.inc) */
static inline uint32_t hz_shade(uint32_t c, int d)
{
    int r = (int)((c >> 16) & 255) + d, g = (int)((c >> 8) & 255) + d, b = (int)(c & 255) + d;
    if (r < 0) r = 0; else if (r > 255) r = 255;
    if (g < 0) g = 0; else if (g > 255) g = 255;
    if (b < 0) b = 0; else if (b > 255) b = 255;
    return (c & 0xFF000000u) | ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
}

static inline int hz_lum(uint32_t c)
{
    return (int)((((c >> 16) & 255) * 30 + ((c >> 8) & 255) * 59 + (c & 255) * 11) / 100);
}

static uint32_t *g_hz_bg = NULL;
static uint32_t  g_hz_bgkey = 0;

static void hz_bg(void)
{
    const size_t n = (size_t)CW * CH;
    uint32_t key = (T.bg * 2654435761u) ^ (T.accent * 2246822519u) ^ (T.night ? 0x5A5A1234u : 0x1234A5A5u);
    if (!g_hz_bg) g_hz_bg = (uint32_t *)malloc(n * 4);
    if (g_hz_bg && g_hz_bgkey == key) { memcpy(cv, g_hz_bg, n * 4); return; }
    const uint32_t c0 = hz_shade(T.bg, T.night ? 14 : 8), c1 = hz_shade(T.bg, T.night ? -6 : -14);
    const int r0 = (c0 >> 16) & 255, g0 = (c0 >> 8) & 255, b0 = c0 & 255;
    const int r1 = (c1 >> 16) & 255, g1 = (c1 >> 8) & 255, b1 = c1 & 255;
    const int ar = (T.accent >> 16) & 255, ag = (T.accent >> 8) & 255, ab = T.accent & 255;
    const int glow_max = T.night ? 26 : 16;
    int x, y;
    for (y = 0; y < CH; y++) {
        float dy = (y - 180) / 310.0f, dy2 = dy * dy;
        uint32_t *row = cv + (size_t)y * CW;
        for (x = 0; x < CW; x++) {
            float dx = (x - CW / 2) / 420.0f;
            float t = sqrtf(dx * dx + dy2);
            if (t > 1.0f) t = 1.0f;
            int it = (int)(t * 255.0f);
            int rr = r0 + ((r1 - r0) * it) / 255;
            int gg = g0 + ((g1 - g0) * it) / 255;
            int bb = b0 + ((b1 - b0) * it) / 255;
            int ga = ((255 - it) * (255 - it) * glow_max) / (255 * 255);
            rr += ((ar - rr) * ga) / 255;
            gg += ((ag - gg) * ga) / 255;
            bb += ((ab - bb) * ga) / 255;
            row[x] = 0xFF000000u | ((uint32_t)rr << 16) | ((uint32_t)gg << 8) | (uint32_t)bb;
        }
    }
    if (g_hz_bg) { memcpy(g_hz_bg, cv, n * 4); g_hz_bgkey = key; }
}

static void tm_shadow(int x, int y, int w, int h, int r)
{
    int L, py, px;
    uint32_t scol = T.night ? 0xFF000000u : 0xFF1A2230u;
    for (L = 0; L < 3; L++) {
        int oy = T.night ? (L == 0 ? 9 : (L == 1 ? 5 : 2)) : (L == 0 ? 7 : (L == 1 ? 4 : 2));
        int a  = T.night ? (L == 0 ? 32 : (L == 1 ? 64 : 105)) : (L == 0 ? 14 : (L == 1 ? 26 : 42));
        float Y0 = (float)(y + oy), Y1 = (float)(y + oy + h);
        for (py = y + h - r; py < (int)Y1 + 1; py++) {
            if (py < 0 || py >= CH) continue;
            float fy = py + 0.5f;
            float cy = fy < Y0 + r ? Y0 + r : (fy > Y1 - r ? Y1 - r : fy);
            float dy = fy - cy, dy2 = dy * dy;
            float c_mid = r - fabsf(dy) + 0.5f;
            if (c_mid > 0.0f) {
                if (c_mid > 1.0f) c_mid = 1.0f;
                int am = (int)(c_mid * a);
                int xm0 = x + r < 0 ? 0 : x + r, xm1 = x + w - r > CW ? CW : x + w - r;
                for (px = xm0; px < xm1; px++) px_blend(px, py, scol, am);
            }
            for (int side = 0; side < 2; side++) {
                int sx0 = side == 0 ? x : x + w - r, sx1 = side == 0 ? x + r : x + w;
                float cx = side == 0 ? (float)x + r : (float)(x + w) - r;
                for (px = sx0; px < sx1; px++) {
                    if (px < 0 || px >= CW) continue;
                    float dx = px + 0.5f - cx;
                    float c = r - sqrtf(dx * dx + dy2) + 0.5f;
                    if (c <= 0.0f) continue;
                    if (c > 1.0f) c = 1.0f;
                    px_blend(px, py, scol, (int)(c * a));
                }
            }
        }
    }
}

static void tm_card(int x, int y, int w, int h, int r, uint32_t fill, uint32_t border, int bw)
{
    int bright = hz_lum(fill) > 150;
    uint32_t ctop = hz_shade(fill, T.night ? (bright ? 30 : 20) : 12);
    uint32_t cbot = hz_shade(fill, T.night ? (bright ? -22 : -14) : -18);
    int j, i;
    tm_shadow(x, y, w, h, r);
    rrect(x, y, w, h, r, ctop, cbot, border, bw);
    /* fircalanmis mikro-doku + ust/alt 3D pah */
    if (h >= 24) {
        int xa = x + bw + 2, xb = x + w - bw - 2;
        if (xa < 0) xa = 0;
        if (xb > CW) xb = CW;
        for (j = bw + 2; j < h - bw - 2; j++) {
            int yy = y + j, d = (j & 1) ? 2 : -2;
            int x0 = xa, x1 = xb;
            if (yy < 0 || yy >= CH) continue;
            if (j < r) {
                float dy = r - j - 0.5f;
                int inset = (int)ceilf(r - sqrtf((float)r * r - dy * dy));
                if (inset < bw + 2) inset = bw + 2;
                x0 = x + inset; x1 = x + w - inset;
            } else if (j >= h - r) {
                float dy = j - (h - r) + 0.5f;
                int inset = (int)ceilf(r - sqrtf((float)r * r - dy * dy));
                if (inset < bw + 2) inset = bw + 2;
                x0 = x + inset; x1 = x + w - inset;
            }
            if (x0 < 0) x0 = 0;
            if (x1 > CW) x1 = CW;
            uint32_t *row = cv + (size_t)yy * CW;
            int sheen = (j < (h * 3) / 10) ? (((h * 3) / 10 - j) * (T.night ? 14 : 18)) / ((h * 3) / 10 + 1) : 0;
            for (i = x0; i < x1; i++) {
                uint32_t p = row[i];
                int rr = (int)((p >> 16) & 255) + d + sheen, gg = (int)((p >> 8) & 255) + d + sheen, bb = (int)(p & 255) + d + sheen;
                if (rr < 0) rr = 0; else if (rr > 255) rr = 255;
                if (gg < 0) gg = 0; else if (gg > 255) gg = 255;
                if (bb < 0) bb = 0; else if (bb > 255) bb = 255;
                row[i] = 0xFF000000u | ((uint32_t)rr << 16) | ((uint32_t)gg << 8) | (uint32_t)bb;
            }
        }
        {
            int hy = y + bw + 1, by = y + h - bw - 2;
            int ha = T.night ? (bright ? 115 : 64) : 200, ba = T.night ? 95 : 60;
            for (i = x + r; i < x + w - r; i++) {
                px_blend(i, hy, 0xFFFFFFFFu, ha);
                px_blend(i, hy + 1, 0xFFFFFFFFu, ha / 2);
                px_blend(i, by, 0xFF000000u, ba);
            }
        }
    }
}

static void hz_well(int x, int y, int w, int h, int r, uint32_t col)
{
    int i;
    rrect(x, y, w, h, r, hz_shade(col, T.night ? -9 : -12), hz_shade(col, T.night ? 5 : 4), 0, 0);
    if (h >= 12) {
        int a = T.night ? 18 : 70;
        for (i = x + r; i < x + w - r; i++) px_blend(i, y + h - 2, 0xFFFFFFFFu, a);
    }
}

static void hz_disc_rad(float cx, float cy, float r, uint32_t cin, uint32_t cout)
{
    int x0 = (int)(cx - r - 1), x1 = (int)(cx + r + 1), y0 = (int)(cy - r - 1), y1 = (int)(cy + r + 1);
    const float r2_out = (r + 1.0f) * (r + 1.0f), inv_r = 1.0f / (r * 1.18f), cy_l = cy - r * 0.18f;
    const int r0 = (cin >> 16) & 255, g0 = (cin >> 8) & 255, b0 = cin & 255;
    const int dr = ((int)((cout >> 16) & 255)) - r0, dg = ((int)((cout >> 8) & 255)) - g0, db = ((int)(cout & 255)) - b0;
    int x, y;
    for (y = y0; y <= y1; y++) {
        if (y < 0 || y >= CH) continue;
        float dyc = y + 0.5f - cy, dyc2 = dyc * dyc, dyl = y + 0.5f - cy_l, dyl2 = dyl * dyl;
        for (x = x0; x <= x1; x++) {
            if (x < 0 || x >= CW) continue;
            float dx = x + 0.5f - cx, dx2 = dx * dx, d2c = dx2 + dyc2;
            if (d2c > r2_out) continue;
            float d = sqrtf(d2c), c = r - d + 0.5f;
            if (c <= 0.0f) continue;
            if (c > 1.0f) c = 1.0f;
            float t = sqrtf(dx2 + dyl2) * inv_r; if (t > 1.0f) t = 1.0f;
            int it = (int)(t * 256.0f);
            uint32_t col = 0xFF000000u | ((uint32_t)(r0 + ((dr * it) >> 8)) << 16) |
                           ((uint32_t)(g0 + ((dg * it) >> 8)) << 8) | (uint32_t)(b0 + ((db * it) >> 8));
            px_blend(x, y, col, (int)(c * 255.0f + 0.5f));
        }
    }
}

static void hz_conic_ring(float cx, float cy, float ro, float ri, int night)
{
    static const uint32_t pn[8] = {0xFF6B7686u, 0xFFEEF2F7u, 0xFF7C8696u, 0xFF3A4250u, 0xFF9AA4B2u, 0xFFF4F7FAu, 0xFF5E6877u, 0xFF6B7686u};
    static const uint32_t pd[8] = {0xFFA9B2BFu, 0xFFFFFFFFu, 0xFFB5BDC9u, 0xFF7E8896u, 0xFFC9D0DAu, 0xFFFFFFFFu, 0xFF9AA3B0u, 0xFFA9B2BFu};
    const uint32_t *pal = night ? pn : pd;
    int x0 = (int)(cx - ro - 1), x1 = (int)(cx + ro + 1), y0 = (int)(cy - ro - 1), y1 = (int)(cy + ro + 1);
    const float ro2 = (ro + 1.0f) * (ro + 1.0f), ri2 = (ri > 1.0f) ? (ri - 1.0f) * (ri - 1.0f) : 0.0f;
    int x, y;
    for (y = y0; y <= y1; y++) {
        if (y < 0 || y >= CH) continue;
        float dy = y + 0.5f - cy, dy2 = dy * dy;
        for (x = x0; x <= x1; x++) {
            if (x < 0 || x >= CW) continue;
            float dx = x + 0.5f - cx, d2 = dx * dx + dy2;
            if (d2 > ro2 || d2 < ri2) continue;
            float d = sqrtf(d2), c = ro - d + 0.5f;
            if (c > 1.0f) c = 1.0f;
            float ci = ri - d + 0.5f;
            if (ci > 0.0f) c -= (ci > 1.0f ? 1.0f : ci);
            if (c <= 0.0f) continue;
            float ang = atan2f(dx, -dy) * 57.29578f + 200.0f;
            if (ang >= 360.0f) ang -= 360.0f; else if (ang < 0.0f) ang += 360.0f;
            float f = ang * (7.0f / 360.0f); int i0 = (int)f; float t = f - i0;
            if (i0 > 6) { i0 = 6; t = 1.0f; }
            uint32_t rgb = mix(pal[i0], pal[i0 + 1], (int)(t * 255.0f));
            px_blend(x, y, rgb, (int)(c * 255.0f + 0.5f));
        }
    }
}

static void hz_glow(float cx, float cy, float r0, float r1, uint32_t col, int amax)
{
    const float r0_2 = r0 * r0, r1_2 = r1 * r1, inv_w = 1.0f / (r1 - r0);
    int x0 = (int)(cx - r1 - 1), x1 = (int)(cx + r1 + 1), y0 = (int)(cy - r1 - 1), y1 = (int)(cy + r1 + 1), x, y;
    for (y = y0; y <= y1; y++) {
        if (y < 0 || y >= CH) continue;
        float dy = y + 0.5f - cy, dy2 = dy * dy;
        for (x = x0; x <= x1; x++) {
            if (x < 0 || x >= CW) continue;
            float dx = x + 0.5f - cx, d2 = dx * dx + dy2;
            if (d2 < r0_2 || d2 > r1_2) continue;
            float u = 1.0f - (sqrtf(d2) - r0) * inv_w;
            int a = (int)(u * u * amax);
            if (a > 0) px_blend(x, y, col, a);
        }
    }
}

/* ---------------------------------------------------------------- Ortak Bilesenler */
static void draw_topbar(const char *title, int back_btn)
{
    char b[40];
    int lw;
    if (back_btn) {
        tm_card(24, 10, 84, 58, 14, T.surface, T.line, 3);
        icon(&IC_geri_28, 24 + 28, 10 + 15, T.fg);
        if (title) ftext_c(&F_B28, CW / 2, 16, title, T.fg);
    } else {
        time_t tt = time(NULL);
        struct tm *tmv = localtime(&tt);
        hz_well(18, 12, 118, 38, 19, T.surface);
        icon(&IC_sdyok_28, 28, 17, T.accent);
        icon(&IC_wifi_28, 63, 17, engine_ok ? T.good : T.mute);
        icon(&IC_bt_28, 98, 17, engine_ok ? T.good : T.mute);
        snprintf(b, sizeof b, "%02d:%02d", tmv->tm_hour, tmv->tm_min);
        clock_min = tmv->tm_hour * 60 + tmv->tm_min;
        ftext_c(&F_S46, CW / 2, 6, b, T.fg);
    }
    lw = ftext_w(&F_B24, "Trip Mate");
    ftext(&F_B24, CW - 24 - lw, 18, "Trip Mate", T.fg);
    logo(CW - 24 - lw - 8 - UI_LOGO_W, 12);
}

static uint32_t tm_mix(uint32_t a, uint32_t b, int pct)
{
    int ra = (a >> 16) & 255, ga = (a >> 8) & 255, ba = a & 255;
    int rb = (b >> 16) & 255, gb = (b >> 8) & 255, bb = b & 255;
    int r = rb + ((ra - rb) * pct) / 100;
    int g = gb + ((ga - gb) * pct) / 100;
    int bl = bb + ((ba - bb) * pct) / 100;
    return 0xFF000000u | ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)bl;
}

static void draw_toast(void)
{
    if ((!g_toast[0] && g_toast_bri < 0) || now_ms() > g_toast_until) return;
    int bw = 540, bh = 74;
    int bx = (CW - bw) / 2, by = 10;
    tm_card(bx, by, bw, bh, 20, T.surface, T.accent, 2);
    if (g_toast_bri >= 0) {
        int i, seg = g_toast_bri / 10;
        char nb[12];
        icon(&IC_gunduz_36, bx + 16, by + (bh - 36) / 2, T.accent);
        rect(bx + 66, by + 16, 2, bh - 32, T.line);
        ftext(&F_B14, bx + 80, by + 12, "PARLAKLIK", T.mute);
        snprintf(nb, sizeof nb, "%%%d", g_toast_bri);
        ftext(&F_B28, bx + 80, by + 32, nb, T.fg);
        {
            int sx0 = bx + 186, sx1 = bx + bw - 18, gap = 5;
            int sw = (sx1 - sx0 - gap * 9) / 10;
            for (i = 0; i < 10; i++) {
                int x2 = sx0 + i * (sw + gap), y2 = by + 22;
                if (i < seg) rrect(x2, y2, sw, 30, 6, T.accent, hz_shade(T.accent, -16), 0, 0);
                else hz_well(x2, y2, sw, 30, 6, T.track);
            }
        }
    } else {
        const ui_font_t *f = (ftext_w(&F_B22, g_toast) <= bw - 96) ? &F_B22 : &F_B18;
        hz_well(bx + 14, by + 17, 40, 40, 12, T.chip);
        icon(&IC_check_24, bx + 22, by + 25, T.accent);
        rect(bx + 66, by + 16, 2, bh - 32, T.line);
        ftext(&F_B14, bx + 80, by + 12, "B\xC4\xB0LG\xC4\xB0", T.mute);
        ftext(f, bx + 80, by + 34, g_toast, T.fg);
    }
}

static const char *theme_mode_lbl(void)
{
    return TR(g_theme_mode == 0 ? "Otomatik" : (g_theme_mode == 1 ? "Gece" : "G\xC3\xBCnd\xC3\xBCz"));
}

static void dock_btn(int id, const ui_icon_t *ic, const char *lbl, int accent_fill)
{
    const int *r = HR[id];
    int p = (press == id);
    uint32_t fill = accent_fill ? T.accent : (p ? T.surface2 : T.surface);
    uint32_t br   = accent_fill ? T.accent : (p ? T.accent : T.line);
    const ui_font_t *f = &F_B22;
    int tw = ic->w + 10 + ftext_w(f, lbl);
    int sx = r[0] + (r[2] - tw) / 2;
    tm_card(r[0], r[1], r[2], r[3], 15, fill, br, 2);
    icon(ic, sx, r[1] + (r[3] - ic->h) / 2, accent_fill ? T.on_accent : T.accent);
    ftext(f, sx + ic->w + 10, r[1] + (r[3] - f->size) / 2 - 1, lbl, accent_fill ? T.on_accent : T.fg);
}

static void draw_home_dock(void)
{
    int dy = 407, dh = 54, gap = 12, x0 = 26, bw = 259; /* 259*3 + 24 = 801 */
    tm_card(18, 400, 818, 68, 20, hz_shade(T.bg, T.night ? 7 : -6), T.line, 2);
    HR[H_CP][2] = 0; HR[H_MODE][2] = 0;
    HR[H_BRI][0]   = x0;              HR[H_BRI][1]   = dy; HR[H_BRI][2]   = bw; HR[H_BRI][3]   = dh;
    HR[H_FOCUS][0] = x0 + bw + gap;   HR[H_FOCUS][1] = dy; HR[H_FOCUS][2] = bw; HR[H_FOCUS][3] = dh;
    HR[H_SET][0]   = HR[H_FOCUS][0] + bw + gap; HR[H_SET][1] = dy; HR[H_SET][2] = bw; HR[H_SET][3] = dh;

    char bri_lbl[24];
    snprintf(bri_lbl, sizeof bri_lbl, "I\xC5\x9EIK %%%d", g_bri);
    dock_btn(H_BRI,   &IC_gunduz_36, bri_lbl, 0);
    dock_btn(H_FOCUS, &IC_odak_36, TR("ODAK"), 0);
    dock_btn(H_SET,   &IC_ayar_36, TR("AYARLAR"), 0);
}

static void draw_mola_val(int cx, int cy, int big)
{
    char b[16];
    if (BREAK_MINS[g_break_idx] == 0) {
        ftext_c(&F_B24, cx, cy - 10, "KAPALI", T.mute);
    } else {
        snprintf(b, sizeof b, "%d", g_break_rem_min);
        const ui_font_t *nf = big ? &F_S46 : &F_S40;
        int nw = ftext_w(nf, b), dw = ftext_w(&F_B22, "dk");
        int sx = cx - (nw + 6 + dw) / 2;
        ftext(nf, sx, cy - (big ? 24 : 20), b, g_break_due ? T.red : T.fg);
        ftext(&F_B22, sx + nw + 6, cy - 2, "dk", T.mute);
    }
}

/* ---------------------------------------------------------------- 3 Ana Ekran Temasi (g_dash) */
static void draw_menu_hibrit(void)
{
    /* Sol kart: Mola | Orta hero: Ride Play halka | Sag kart: TPMS + Gorunum rozeti */
    int cy = 224;
    HR[H_MOLA][0] = 24;  HR[H_MOLA][1] = 84; HR[H_MOLA][2] = 236; HR[H_MOLA][3] = 286;
    HR[H_ACT][0]  = 282; HR[H_ACT][1]  = 84; HR[H_ACT][2]  = 290; HR[H_ACT][3]  = 286;
    HR[H_BADGE][0]= 594; HR[H_BADGE][1]= 84; HR[H_BADGE][2]= 236; HR[H_BADGE][3]= 286;

    /* Sol kart: Mola Hatirlatici (3D oyuk disk + metalik halka) */
    tm_card(24, 84, 236, 286, 22, T.surface, g_break_due ? T.red : T.line, 3);
    ftext(&F_B18, 44, 104, "MOLA SAYACI", T.mute);
    hz_disc_rad(142, 200, 56.0f, hz_shade(T.bg, T.night ? 10 : 4), hz_shade(T.bg, T.night ? -12 : -14));
    hz_conic_ring(142, 200, 58.0f, 54.0f, T.night);
    if (g_break_due) disc(142, 200, 54, T.red, 3);
    icon(&IC_mola_30, 142 - 15, 200 - 44, g_break_due ? T.red : T.accent);
    draw_mola_val(142, 214, 0);
    ftext_c(&F_B18, 142, 330, g_break_due ? "MOLA ZAMANI" : "S\xC3\xBCr\xC3\xBC\xC5\x9F s\xC3\xBCresi", g_break_due ? T.red : T.mute);

    /* Orta hero: Ride Play (3D kadran + vurgu pariltisi + metalik halka) */
    tm_card(282, 84, 290, 286, 22, T.surface, T.accent, 3);
    hz_glow(427, cy - 22, 66.0f, 82.0f, T.accent, T.night ? 55 : 35);
    hz_disc_rad(427, cy - 22, 66.0f, hz_shade(T.chip, T.night ? 14 : 6), hz_shade(T.chip, T.night ? -10 : -12));
    hz_conic_ring(427, cy - 22, 68.0f, 64.0f, T.night);
    disc(427, cy - 22, 64, T.accent, 2);
    icon(&IC_carplay_48, 427 - 24, cy - 22 - 24, T.accent);
    ftext_c(&F_B28, 427, cy + 58, "RIDE PLAY", T.fg);
    ftext_c(&F_B18, 427, cy + 94, engine_ok ? "CarPlay \xC2\xB7 Android Auto" : "Ba\xC5\x9Flat\xC4\xB1l\xC4\xB1yor...", T.mute);

    /* Sag kart: TPMS (aciksa) veya Gece/Gunduz Gorunum */
    tm_card(594, 84, 236, 286, 22, T.surface, T.line, 3);
    if (g_tpms_enabled) {
        ftext(&F_B14, 614, 104, TR("LAST\xC4\xB0K BASINCI"), T.mute);
        hz_well(684, 140, 56, 56, 14, T.chip);
        icon(&IC_lastik_36, 694, 150, T.accent);
        ftext_c(&F_S40, 712, 214, "-- / --", T.fg);
        ftext_c(&F_B18, 712, 264, "bar", T.mute);
        ftext_c(&F_B18, 712, 330, "TPMS bekleniyor", T.mute);
    } else {
        ftext(&F_B14, 614, 104, "G\xC3\x96R\xC3\x9CN\xC3\x9CM", T.mute);
        hz_well(678, 138, 68, 68, 18, T.chip);
        icon(T.night ? &IC_gece_36 : &IC_gunduz_36, 694, 154, T.accent);
        ftext_c(&F_B28, 712, 228, theme_mode_lbl(), T.fg);
        ftext_c(&F_B18, 712, 268, T.night ? "Gece Temas\xC4\xB1" : "G\xC3\xBCnd\xC3\xBCz Temas\xC4\xB1", T.accent_text);
        ftext_c(&F_B14, 712, 332, "DOKUN = DE\xC4\x9E\xC4\xB0\xC5\x9ET\xC4\xB0R", T.mute);
    }
}

static void draw_menu_klasik(void)
{
    /* Ikili buyuk TMOS karti: Sol = Ride Play, Sag ust = Mola, Sag alt = Gorunum/TPMS */
    HR[H_ACT][0]  = 24;  HR[H_ACT][1]  = 84;  HR[H_ACT][2]  = 394; HR[H_ACT][3]  = 286;
    HR[H_MOLA][0] = 436; HR[H_MOLA][1] = 84;  HR[H_MOLA][2] = 394; HR[H_MOLA][3] = 142;
    HR[H_BADGE][0]= 436; HR[H_BADGE][1]= 226; HR[H_BADGE][2]= 394; HR[H_BADGE][3]= 144;

    tm_card(24, 84, 394, 286, 22, T.surface, T.accent, 3);
    hz_well(48, 108, 72, 72, 18, T.chip);
    icon(&IC_carplay_48, 60, 120, T.accent);
    icon(&IC_ileri_30, 366, 126, T.mute);
    ftext(&F_B34, 48, 256, "Ride Play", T.fg);
    ftext(&F_B22, 48, 304, engine_ok ? "CarPlay & Android Auto" : "Ba\xC5\x9Flat\xC4\xB1l\xC4\xB1yor...", T.mute);

    tm_card(436, 84, 394, 286, 22, T.surface, g_break_due ? T.red : T.line, 3);
    hz_well(460, 108, 72, 72, 18, T.chip);
    icon(&IC_mola_30, 481, 129, g_break_due ? T.red : T.accent);
    ftext(&F_B14, 550, 114, TR("MOLA SAYACI"), T.mute);
    draw_mola_val(640, 152, 1);
    rect(460, 226, 346, 2, T.line);
    if (g_tpms_enabled) {
        icon(&IC_lastik_36, 464, 258, T.accent);
        ftext(&F_B22, 514, 252, "Lastik Bas\xC4\xB1nc\xC4\xB1", T.fg);
        ftext(&F_B18, 514, 284, "TPMS bekleniyor", T.mute);
    } else {
        icon(T.night ? &IC_gece_36 : &IC_gunduz_36, 464, 258, T.accent);
        ftext(&F_B22, 514, 252, theme_mode_lbl(), T.fg);
        ftext(&F_B18, 514, 284, T.night ? "Gece \xC2\xB7 Dokun = De\xC4\x9Fi\xC5\x9Ftir" : "G\xC3\xBCnd\xC3\xBCz \xC2\xB7 Dokun = De\xC4\x9Fi\xC5\x9Ftir", T.mute);
    }
}

static void draw_menu_sport(void)
{
    /* Sport HUD: Ust vurgulu mola + Gorunum/TPMS + Ride Play genis aksiyon bar */
    HR[H_MOLA][0] = 24;  HR[H_MOLA][1] = 84;  HR[H_MOLA][2] = 394; HR[H_MOLA][3] = 136;
    HR[H_BADGE][0]= 436; HR[H_BADGE][1]= 84;  HR[H_BADGE][2]= 394; HR[H_BADGE][3]= 136;
    HR[H_ACT][0]  = 24;  HR[H_ACT][1]  = 236; HR[H_ACT][2] = 806; HR[H_ACT][3] = 134;

    tm_card(24, 84, 394, 136, 20, T.surface, g_break_due ? T.red : T.line, 3);
    icon(&IC_mola_30, 48, 136, g_break_due ? T.red : T.accent);
    ftext(&F_B14, 96, 112, "MOLA HATIRLATICISI", T.mute);
    draw_mola_val(260, 158, 1);

    tm_card(436, 84, 394, 136, 20, T.surface, T.line, 3);
    if (g_tpms_enabled) {
        icon(&IC_lastik_36, 460, 134, T.accent);
        ftext(&F_B14, 512, 112, TR("LAST\xC4\xB0K BASINCI"), T.mute);
        ftext(&F_B24, 512, 148, "-- / -- bar", T.fg);
    } else {
        icon(T.night ? &IC_gece_36 : &IC_gunduz_36, 460, 134, T.accent);
        ftext(&F_B14, 512, 112, "G\xC3\x96R\xC3\x9CN\xC3\x9CM MODU", T.mute);
        ftext(&F_B24, 512, 148, theme_mode_lbl(), T.fg);
    }

    tm_card(24, 236, 806, 134, 22, T.surface, T.accent, 3);
    hz_well(48, 266, 74, 74, 18, T.chip);
    icon(&IC_carplay_48, 61, 279, T.accent);
    ftext(&F_B34, 144, 268, "RIDE PLAY", T.fg);
    ftext(&F_B22, 144, 314, engine_ok ? "Kablosuz Apple CarPlay / Android Auto" : "Ba\xC5\x9Flat\xC4\xB1l\xC4\xB1yor...", T.mute);
    icon(&IC_ileri_30, 774, 288, T.accent);
}

static void hz_bg_tex(int style)
{
    int x, y;
    hz_bg();
    if (style == 1) {
        /* Karbon fiber capraz orgu dokusu */
        uint32_t hi = hz_shade(T.surface, T.night ? 10 : -12);
        for (y = 0; y < CH; y++) {
            uint32_t *row = cv + (size_t)y * CW;
            int ym = y & 7;
            for (x = 0; x < CW; x++) {
                int xm = (x + ((y & 8) ? 4 : 0)) & 7;
                if ((xm < 4 && ym < 3) || (xm >= 4 && ym >= 4 && ym < 7)) {
                    uint32_t p = row[x];
                    int rr = (int)((p >> 16) & 255), gg = (int)((p >> 8) & 255), bb = (int)(p & 255);
                    int hr = (int)((hi >> 16) & 255), hg = (int)((hi >> 8) & 255), hb = (int)(hi & 255);
                    row[x] = 0xFF000000u |
                             ((uint32_t)(rr + ((hr - rr) * 90) / 255) << 16) |
                             ((uint32_t)(gg + ((hg - gg) * 90) / 255) << 8) |
                             (uint32_t)(bb + ((hb - bb) * 90) / 255);
                }
            }
        }
    } else if (style == 2) {
        /* Kokpit ince teknik izgara */
        for (y = 64; y < CH; y += 44) {
            for (x = 0; x < CW; x++) px_blend(x, y, T.line, 80);
        }
        for (x = 0; x < CW; x += 44) {
            for (y = 64; y < CH; y++) px_blend(x, y, T.line, 80);
        }
    } else if (style == 3) {
        /* Capraz yaris seritleri */
        for (y = 0; y < CH; y++) {
            int s1 = 180 - y / 2, s2 = 216 - y / 2, dx;
            for (dx = 0; dx < 18; dx++) {
                int x1 = s1 + dx, x2 = s2 + dx / 2;
                if (x1 >= 0 && x1 < CW) px_blend(x1, y, T.accent, 34);
                if (x2 >= 0 && x2 < CW) px_blend(x2, y, T.fg, 20);
            }
        }
    }
}

static void draw_menu_karbon(void)
{
    /* Karbon Kokpit: Sol Mola + Orta Konik Ride Play + Sag TPMS */
    int cx = 427, cy = 224;
    HR[H_MOLA][0] = 24;  HR[H_MOLA][1] = 88; HR[H_MOLA][2] = 224; HR[H_MOLA][3] = 278;
    HR[H_ACT][0]  = 264; HR[H_ACT][1]  = 84; HR[H_ACT][2]  = 326; HR[H_ACT][3]  = 286;
    HR[H_BADGE][0]= 606; HR[H_BADGE][1]= 88; HR[H_BADGE][2]= 224; HR[H_BADGE][3]= 278;

    tm_card(24, 88, 224, 278, 20, T.surface, g_break_due ? T.red : T.line, 3);
    hz_well(104, 114, 64, 64, 16, T.chip);
    icon(&IC_mola_30, 121, 131, g_break_due ? T.red : T.accent);
    ftext_c(&F_B18, 136, 196, TR("MOLA SAYACI"), T.mute);
    draw_mola_val(136, 250, 0);
    ftext_c(&F_B18, 136, 326, g_break_due ? "Mola verin!" : "Dokun = Ayarla", g_break_due ? T.red : T.mute);

    hz_disc_rad(cx, cy, 138, T.accent, T.night ? 70 : 48);
    hz_conic_ring((float)cx, (float)cy, 118.0f, 105.0f, T.night);
    disc(cx, cy, 102, T.surface, T.surface2);
    icon(&IC_carplay_48, cx - 24, cy - 52, T.accent);
    ftext_c(&F_B28, cx, cy + 12, "RIDE PLAY", T.fg);
    ftext_c(&F_B18, cx, cy + 48, engine_ok ? "CarPlay / AA" : "...", T.accent_text);

    tm_card(606, 88, 224, 278, 20, T.surface, g_tpms_enabled ? T.accent : T.line, 3);
    if (g_tpms_enabled) {
        hz_well(686, 114, 64, 64, 16, T.chip);
        icon(&IC_lastik_36, 700, 128, T.accent);
        ftext_c(&F_B14, 718, 196, TR("LAST\xC4\xB0K BASINCI"), T.mute);
        ftext_c(&F_S40, 718, 236, "-- / --", T.fg);
        ftext_c(&F_B18, 718, 326, "TPMS bekleniyor", T.mute);
    } else {
        hz_well(686, 114, 64, 64, 16, T.chip);
        icon(T.night ? &IC_gece_36 : &IC_gunduz_36, 700, 128, T.accent);
        ftext_c(&F_B14, 718, 196, "G\xC3\x96R\xC3\x9CN\xC3\x9CM", T.mute);
        ftext_c(&F_B28, 718, 238, theme_mode_lbl(), T.fg);
        ftext_c(&F_B14, 718, 328, "DOKUN = DE\xC4\x9E\xC4\xB0\xC5\x9ET\xC4\xB0R", T.mute);
    }
}

static void draw_menu_krono(void)
{
    /* Kronograf: Cift dairesel konik kadran (Sol Mola, Sag Ride Play) + alt Gorunum/TPMS serit */
    int lx = 224, rx = 630, cy = 200;
    HR[H_MOLA][0] = 60;  HR[H_MOLA][1] = 80;  HR[H_MOLA][2] = 328; HR[H_MOLA][3] = 236;
    HR[H_ACT][0]  = 466; HR[H_ACT][1] = 80;  HR[H_ACT][2] = 328; HR[H_ACT][3] = 236;
    HR[H_BADGE][0]= 24;  HR[H_BADGE][1]= 326; HR[H_BADGE][2]= 806; HR[H_BADGE][3]= 54;

    hz_conic_ring((float)lx, (float)cy, 108.0f, 96.0f, T.night);
    disc(lx, cy, 93, T.surface, T.surface2);
    icon(&IC_mola_30, lx - 15, cy - 58, g_break_due ? T.red : T.accent);
    draw_mola_val(lx, cy + 6, 0);
    ftext_c(&F_B14, lx, cy + 46, TR("MOLA SAYACI"), T.mute);

    hz_disc_rad(rx, cy, 122, T.accent, T.night ? 64 : 44);
    hz_conic_ring((float)rx, (float)cy, 108.0f, 96.0f, T.night);
    disc(rx, cy, 93, T.surface, T.surface2);
    icon(&IC_carplay_48, rx - 24, cy - 48, T.accent);
    ftext_c(&F_B24, rx, cy + 12, "RIDE PLAY", T.fg);
    ftext_c(&F_B18, rx, cy + 44, engine_ok ? "CarPlay / AA" : "...", T.mute);

    tm_card(24, 326, 806, 54, 16, T.surface, g_tpms_enabled ? T.accent : T.line, 3);
    if (g_tpms_enabled) {
        icon(&IC_lastik_36, 44, 335, T.accent);
        ftext(&F_B22, 92, 342, TR("LAST\xC4\xB0K BASINCI"), T.fg);
        ftext(&F_B22, 650, 342, "-- / -- bar", T.accent_text);
    } else {
        icon(T.night ? &IC_gece_36 : &IC_gunduz_36, 44, 335, T.accent);
        ftext(&F_B22, 92, 342, "G\xC3\xB6r\xC3\xBCn\xC3\xBCm Modu", T.fg);
        ftext(&F_B22, 650, 342, theme_mode_lbl(), T.accent_text);
    }
}

static void draw_menu_enstruman(void)
{
    /* Enstruman: Sol buyuk Ride Play + Sag ust Mola & Sag alt Gorunum/TPMS */
    HR[H_ACT][0]  = 24;  HR[H_ACT][1]  = 84;  HR[H_ACT][2]  = 460; HR[H_ACT][3]  = 286;
    HR[H_MOLA][0] = 502; HR[H_MOLA][1] = 84;  HR[H_MOLA][2] = 328; HR[H_MOLA][3] = 135;
    HR[H_BADGE][0]= 502; HR[H_BADGE][1] = 235; HR[H_BADGE][2] = 328; HR[H_BADGE][3] = 135;

    tm_card(24, 84, 460, 286, 22, T.surface, T.accent, 3);
    hz_well(214, 128, 80, 80, 20, T.chip);
    icon(&IC_carplay_48, 230, 144, T.accent);
    ftext_c(&F_B34, 254, 232, "RIDE PLAY", T.fg);
    ftext_c(&F_B22, 254, 280, engine_ok ? "Kablosuz CarPlay & Android Auto" : "Ba\xC5\x9Flat\xC4\xB1l\xC4\xB1yor...", T.mute);

    tm_card(502, 84, 328, 135, 18, T.surface, g_break_due ? T.red : T.line, 3);
    hz_well(522, 118, 60, 60, 14, T.chip);
    icon(&IC_mola_30, 537, 133, g_break_due ? T.red : T.accent);
    ftext(&F_B14, 600, 108, TR("MOLA SAYACI"), T.mute);
    draw_mola_val(690, 154, 0);

    tm_card(502, 235, 328, 135, 18, T.surface, T.line, 3);
    hz_well(522, 269, 60, 60, 14, T.chip);
    if (g_tpms_enabled) {
        icon(&IC_lastik_36, 534, 281, T.accent);
        ftext(&F_B14, 600, 258, TR("LAST\xC4\xB0K BASINCI"), T.mute);
        ftext(&F_B24, 600, 294, "-- / -- bar", T.fg);
    } else {
        icon(T.night ? &IC_gece_36 : &IC_gunduz_36, 534, 281, T.accent);
        ftext(&F_B14, 600, 258, "G\xC3\x96R\xC3\x9CN\xC3\x9CM", T.mute);
        ftext(&F_B24, 600, 294, theme_mode_lbl(), T.fg);
    }
}

static void draw_menu_blok(void)
{
    /* Blok: 3 esit genis bento blok + ust vurgu seridi */
    HR[H_MOLA][0] = 24;  HR[H_MOLA][1] = 84; HR[H_MOLA][2] = 256; HR[H_MOLA][3] = 286;
    HR[H_ACT][0]  = 299; HR[H_ACT][1]  = 84; HR[H_ACT][2]  = 256; HR[H_ACT][3] = 286;
    HR[H_BADGE][0]= 574; HR[H_BADGE][1]= 84; HR[H_BADGE][2]= 256; HR[H_BADGE][3]= 286;

    tm_card(24, 84, 256, 286, 20, T.surface, g_break_due ? T.red : T.line, 3);
    rrect(44, 102, 216, 6, 3, g_break_due ? T.red : T.accent, g_break_due ? T.red : T.accent, 0, 0);
    ftext_c(&F_B14, 152, 128, TR("MOLA SAYACI"), T.mute);
    draw_mola_val(152, 214, 1);
    ftext_c(&F_B14, 152, 328, "DOKUN = AYARLA", T.mute);

    tm_card(299, 84, 256, 286, 20, T.accent, T.accent, 3);
    icon(&IC_carplay_48, 403, 146, T.on_accent);
    ftext_c(&F_B28, 427, 224, "RIDE PLAY", T.on_accent);
    ftext_c(&F_B18, 427, 272, engine_ok ? "CarPlay / AA" : "...", T.on_accent);

    tm_card(574, 84, 256, 286, 20, T.surface, T.line, 3);
    rrect(594, 102, 216, 6, 3, T.accent, T.accent, 0, 0);
    if (g_tpms_enabled) {
        ftext_c(&F_B14, 702, 128, TR("LAST\xC4\xB0K BASINCI"), T.mute);
        ftext_c(&F_S40, 702, 204, "-- / --", T.fg);
        ftext_c(&F_B18, 702, 326, "bar", T.mute);
    } else {
        ftext_c(&F_B14, 702, 128, "G\xC3\x96R\xC3\x9CN\xC3\x9CM", T.mute);
        icon(T.night ? &IC_gece_36 : &IC_gunduz_36, 684, 166, T.accent);
        ftext_c(&F_B28, 702, 226, theme_mode_lbl(), T.fg);
        ftext_c(&F_B14, 702, 328, "DOKUN = DE\xC4\x9E\xC4\xB0\xC5\x9ET\xC4\xB0R", T.mute);
    }
}

static int g_in_preview = 0;

/* Tek bir smoked-glass Nixie vakum tupu + tel kafes + parlayan rakam cizer */
static void draw_nixie_tube(int tx, int ty, int tw, int th, char digit)
{
    int x, y;
    char s[2] = { digit, 0 };
    uint32_t glass_bg = 0xFF100C09u;
    uint32_t glass_br = 0xFF4A3D32u;
    uint32_t mesh_col = 0xFF231B14u;
    uint32_t glow_col = 0xFFFF8C28u;
    uint32_t core_col = 0xFFFFE0A0u;
    /* Ust cam kubbe ucu (pip) */
    rrect(tx + tw / 2 - 7, ty - 7, 14, 10, 5, 0xFF28221Du, glass_bg, glass_br, 1);
    /* Ana cam silindir govde */
    rrect(tx, ty, tw, th, tw / 2 - 4, 0xFF1D1713u, glass_bg, glass_br, 2);
    /* Sol dikey cam yansima seridi */
    rrect(tx + 7, ty + 16, 4, th - 32, 2, 0xFF564B42u, 0xFF2B241Fu, 0, 0);
    /* Ince katot tel kafes (capraz mikro izgara) */
    for (y = ty + 20; y < ty + th - 14; y += 7) {
        for (x = tx + 10; x < tx + tw - 10; x += 7) {
            px_blend(x, y, mesh_col, 140);
            px_blend(x + 3, y + 3, mesh_col, 110);
        }
    }
    /* Sicak tungsten ic parlama */
    hz_disc_rad(tx + tw / 2, ty + th / 2 + 4, tw / 2 - 2, glow_col, 92);
    /* Cift katmanli parlayan Nixie rakami (F_S96) */
    {
        int dw = ftext_w(&F_S96, s);
        int dx = tx + (tw - dw) / 2;
        int dy = ty + (th - 88) / 2 + 2;
        ftext(&F_S96, dx - 1, dy, s, glow_col);
        ftext(&F_S96, dx + 1, dy, s, glow_col);
        ftext(&F_S96, dx, dy, s, core_col);
    }
    /* Alt metal soket halkasi */
    rrect(tx + 4, ty + th - 10, tw - 8, 10, 3, 0xFF3E3834u, 0xFF1A1715u, 0xFF5A5048u, 1);
}

/* V3 Flagship Temalar (style: 0=Ufuk, 1=Lamba Saat/Nixie, 2=Otoyol, 3=Motorsport/Swiss, 4=Teknik Cizim) */
static void draw_menu_v3(int style)
{
    static const char * const DAYS_TR[7] = {
        "Pazar", "Pazartesi", "Sal\xC4\xB1", "\xC3\x87" "ar\xC5\x9F" "amba",
        "Per\xC5\x9F" "embe", "Cuma", "Cumartesi"
    };
    static const char * const MONS_TR[12] = {
        "Ocak", "\xC5\x9E" "ubat", "Mart", "Nisan", "May\xC4\xB1s", "Haziran",
        "Temmuz", "A\xC4\x9Fustos", "Eyl\xC3\xBCl", "Ekim", "Kas\xC4\xB1m", "Aral\xC4\xB1k"
    };
    int night = T.night;
    int x, y, i;
    time_t now = time(NULL);
    struct tm *lt = localtime(&now);
    int hh = lt ? lt->tm_hour : 21, mm = lt ? lt->tm_min : 47;
    char shh[4], smm[4], sdate[48], smola[32];
    uint32_t c_bg, c_fg, c_mute, c_line, c_card, c_card_br, c_dock, c_dock_br;
    int floating_dock = (style == 0) || (style == 2 && !night);

    snprintf(shh, sizeof shh, "%02d", hh);
    snprintf(smm, sizeof smm, "%02d", mm);
    if (lt) {
        snprintf(sdate, sizeof sdate, "%s \xC2\xB7 %d %s",
                 DAYS_TR[lt->tm_wday % 7], lt->tm_mday, MONS_TR[lt->tm_mon % 12]);
    } else {
        snprintf(sdate, sizeof sdate, "TripMate M535");
    }
    if (BREAK_MINS[g_break_idx] > 0) snprintf(smola, sizeof smola, "MOLA \xC2\xB7 %d DK", g_break_rem_min);
    else snprintf(smola, sizeof smola, "MOLA \xC2\xB7 KAPALI");

    /* 1) Tema bazli palet & arka plan */
    if (style == 0) {
        /* Ufuk: Alaca karanlik (Gece) / Berrak sabah dag ufku (Gunduz) */
        c_bg      = night ? 0xFF1A202Au : 0xFFDCEBF6u;
        c_fg      = night ? 0xFFF7F8FAu : 0xFF0E141Cu;
        c_mute    = night ? 0xFFB6BFCBu : 0xFF4E5B6Au;
        c_line    = night ? 0xFF3A4454u : 0xFFC8D4E0u;
        c_card    = night ? 0xFF1A202Au : 0xFFF4F7FAu;
        c_card_br = night ? 0xFF4A5466u : 0xFFFFFFFFu;
        c_dock    = night ? 0xFF1A202Au : 0xFFF6F8FAu;
        c_dock_br = night ? 0xFF4A5466u : 0xFFFFFFFFu;
        for (y = 0; y < CH; y++) {
            uint32_t c;
            if (night) {
                if (y < 200)      c = mix(0xFF0B1220u, 0xFF1C273Au, y * 255 / 200);
                else if (y < 350) c = mix(0xFF1C273Au, 0xFF4C3A3Bu, (y - 200) * 255 / 150);
                else              c = mix(0xFF4C3A3Bu, 0xFF7B563Eu, (y - 350) * 255 / 130);
            } else {
                if (y < 240)      c = mix(0xFFBDD8EEu, 0xFFDCEBF6u, y * 255 / 240);
                else              c = mix(0xFFDCEBF6u, 0xFFF2F5F8u, (y - 240) * 255 / 240);
            }
            rect(0, y, CW, 1, c);
        }
        {
            uint32_t m1 = night ? 0xFF1A212Du : 0xFFBCCAD8u;
            uint32_t m2 = night ? 0xFF11161Fu : 0xFFCEDAE5u;
            for (x = 0; x < CW; x++) {
                float fx = (float)x / (float)CW;
                int y1 = 412 - (int)(26.0f * sinf(fx * 5.2f + 0.4f) + 14.0f * cosf(fx * 11.7f));
                int y2 = 434 - (int)(18.0f * sinf(fx * 7.8f + 2.1f) + 10.0f * cosf(fx * 15.3f));
                if (y1 < CH) rect(x, y1, 1, CH - y1, m1);
                if (y2 < CH) rect(x, y2, 1, CH - y2, m2);
            }
        }
    } else if (style == 1) {
        /* Lamba Saat (Nixie Horology): Espresso-obsidian (Gece) / Leica Silver Chrome (Gunduz) */
        c_bg      = night ? 0xFF0A0705u : 0xFFEAE6DFu;
        c_fg      = night ? 0xFFF5EFE6u : 0xFF1A1612u;
        c_mute    = night ? 0xFFA69684u : 0xFF6A5E52u;
        c_line    = night ? 0xFF332920u : 0xFFC8BFB2u;
        c_card    = night ? 0xFF120E0Bu : 0xFFF7F4EEu;
        c_card_br = night ? 0xFF8C7152u : 0xFF9E8464u;
        c_dock    = night ? 0xFF14100Du : 0xFFDFD9CEu;
        c_dock_br = night ? 0xFF524334u : 0xFFB0A392u;
        for (y = 0; y < CH; y++) {
            uint32_t c = night ? mix(0xFF140F0Bu, 0xFF070504u, y * 255 / CH)
                               : mix(0xFFF0ECE5u, 0xFFE2DDD4u, y * 255 / CH);
            rect(0, y, CW, 1, c);
        }
    } else if (style == 2) {
        /* Otoyol: Sisli gece / gunduz otoban perspektifi */
        int hy = 290, vx = CW / 2;
        c_bg      = night ? 0xFF0A0E14u : 0xFFDCE6F0u;
        c_fg      = night ? 0xFFF6F7FAu : 0xFF0E1218u;
        c_mute    = night ? 0xFF9AA4B2u : 0xFF4D5866u;
        c_line    = night ? 0xFF28303Cu : 0xFFB8C6D6u;
        c_card    = night ? 0xFF141922u : 0xFFF2F6FAu;
        c_card_br = night ? 0xFF384252u : 0xFFFFFFFFu;
        c_dock    = night ? 0xFF0E1219u : 0xFFF4F7FAu;
        c_dock_br = night ? 0xFF2A3240u : 0xFFFFFFFFu;
        /* Gokyuzu + sisli ufuk */
        for (y = 0; y < hy; y++) {
            uint32_t c = night ? mix(0xFF05080Du, 0xFF1B2430u, y * 255 / hy)
                               : mix(0xFFB5CFE4u, 0xFFE6EEF4u, y * 255 / hy);
            rect(0, y, CW, 1, c);
        }
        /* Perspektif asfalt yol + bariyer + serit cizgileri */
        for (y = hy; y < CH; y++) {
            int t = (y - hy) * 255 / (CH - hy);
            int halfw = 18 + (t * 420) / 255;
            uint32_t side_c = night ? mix(0xFF10151Cu, 0xFF07090Cu, t) : mix(0xFFB8C4CEu, 0xFF8C9AA8u, t);
            uint32_t road_c = night ? mix(0xFF1C222Bu, 0xFF0D1016u, t) : mix(0xFF8A96A4u, 0xFF5E6976u, t);
            uint32_t edge_c = night ? mix(0xFF2E3846u, 0xFF6A788Au, t) : mix(0xFFDCE4ECu, 0xFFFFFFFFu, t);
            int lx = vx - halfw, rx = vx + halfw;
            rect(0, y, CW, 1, side_c);
            if (lx < 0) lx = 0;
            if (rx > CW) rx = CW;
            rect(lx, y, rx - lx, 1, road_c);
            /* Kenar serit cizgileri */
            {
                int ew = 2 + (t * 4) / 255;
                if (vx - halfw >= 0 && vx - halfw < CW) rect(vx - halfw, y, ew, 1, edge_c);
                if (vx + halfw - ew >= 0 && vx + halfw <= CW) rect(vx + halfw - ew, y, ew, 1, edge_c);
            }
            /* Orta kesikli seritler */
            if (((y - hy) / (6 + t / 28)) % 2 == 0) {
                int cw2 = 1 + (t * 4) / 255;
                rect(vx - cw2 / 2, y, cw2, 1, night ? mix(0xFF2B3440u, 0xFF8A98AAu, t) : 0xFFE8EEF4u);
            }
        }
        /* Gece ufukta hafif sisli uzak far/stop isiklari */
        if (night) {
            hz_disc_rad(vx - 8, hy + 4, 24, 0xFFE83A28u, 70);
            hz_disc_rad(vx + 8, hy + 4, 24, 0xFFE83A28u, 70);
            disc(vx - 6, hy + 4, 2, 0xFFFF6854u, 0);
            disc(vx + 6, hy + 4, 2, 0xFFFF6854u, 0);
        }
    } else if (style == 3) {
        /* Motorsport / Daylight Swiss */
        c_bg      = night ? 0xFF060709u : 0xFFF1F2F4u;
        c_fg      = night ? 0xFFF6F7F9u : 0xFF0E1014u;
        c_mute    = night ? 0xFF8A8F98u : 0xFF636872u;
        c_line    = night ? 0xFF22252Bu : 0xFFDCDEE3u;
        c_card    = night ? 0xFF121418u : 0xFFFFFFFFu;
        c_card_br = night ? 0xFF282C34u : 0xFFDCDEE3u;
        c_dock    = night ? 0xFF0C0E11u : 0xFFFFFFFFu;
        c_dock_br = night ? 0xFF22252Bu : 0xFFDADCE2u;
        rect(0, 0, CW, CH, c_bg);
    } else {
        /* Teknik Cizim (CAD Blueprint) */
        c_bg      = night ? 0xFF071A30u : 0xFFF3F6FAu;
        c_fg      = night ? 0xFFF4F8FCu : 0xFF091E3Au;
        c_mute    = night ? 0xFF8BA4C2u : 0xFF4A6484u;
        c_line    = night ? 0xFF1E3F66u : 0xFFB8CCE4u;
        c_card    = night ? 0xFF0D2542u : 0xFFFFFFFFu;
        c_card_br = night ? 0xFF3E6C9Eu : 0xFF2A5888u;
        c_dock    = night ? 0xFF0A203Au : 0xFFEAF0F7u;
        c_dock_br = night ? 0xFF274D78u : 0xFF9EBAD8u;
        rect(0, 0, CW, CH, c_bg);
        {
            uint32_t gcol = night ? 0xFF102B4Au : 0xFFDCE6F2u;
            for (y = 62; y < CH; y += 24) rect(0, y, CW, 1, gcol);
            for (x = 0; x < CW; x += 24) rect(x, 62, 1, CH - 62, gcol);
        }
    }

    /* 2) Minimalist ust durum cubugu + standart Trip Mate logosu */
    icon(&IC_bt_28, 28, 16, c_mute);
    icon(&IC_wifi_28, 68, 16, c_mute);
    {
        int lw = ftext_w(&F_B24, "Trip Mate");
        ftext(&F_B24, CW - 24 - lw, 18, "Trip Mate", c_fg);
        logo(CW - 24 - lw - 8 - UI_LOGO_W, 12);
    }
    rect(0, 61, CW, 1, c_line);

    /* 3) Sol kolon: Saat + tarih + Mola cubugu */
    if (style == 1) {
        /* 4 adet smoked-glass Nixie vakum tupu + metal taban */
        int sx = 34, ty = 104, tw = 74, th = 148, gap = 8;
        draw_nixie_tube(sx,                      ty, tw, th, shh[0]);
        draw_nixie_tube(sx + tw + gap,           ty, tw, th, shh[1]);
        /* Parlayan iki nokta */
        disc(sx + 2 * tw + gap + 14, ty + 54, 4, 0xFFFFB248u, 0);
        disc(sx + 2 * tw + gap + 14, ty + 94, 4, 0xFFFFB248u, 0);
        draw_nixie_tube(sx + 2 * tw + gap + 28,      ty, tw, th, smm[0]);
        draw_nixie_tube(sx + 3 * tw + 2 * gap + 28,  ty, tw, th, smm[1]);
        /* Fircalanmis koyu titanyum taban */
        rrect(sx - 6, ty + th - 2, 4 * tw + 2 * gap + 40, 16, 6, 0xFF3E3833u, 0xFF1A1613u, 0xFF5E5348u, 1);
        ftext_c(&F_B22, sx + (4 * tw + 2 * gap + 28) / 2, ty + th + 24, sdate, c_fg);
        {
            int mx = sx + 22, my = ty + th + 62, mw = 300;
            int tot = BREAK_MINS[g_break_idx];
            int pct = (tot > 0) ? (g_break_rem_min * 100) / tot : 0;
            if (pct < 0) pct = 0;
            if (pct > 100) pct = 100;
            rrect(mx, my, mw, 10, 5, c_dock, c_dock, c_card_br, 1);
            if (pct > 0) rrect(mx + 2, my + 2, ((mw - 4) * pct) / 100, 6, 3, g_break_due ? T.red : 0xFFE69A38u, g_break_due ? T.red : 0xFFB87220u, 0, 0);
            ftext_c(&F_B14, mx + mw / 2, my + 18, smola, g_break_due ? T.red : c_mute);
        }
    } else {
        int sx = 42, sy = 104;
        int w1 = ftext_w(&F_S96, shh);
        int wc = ftext_w(&F_S96, ":");
        ftext(&F_S96, sx, sy, shh, c_fg);
        ftext(&F_S96, sx + w1 + 2, sy - 6, ":", T.accent);
        ftext(&F_S96, sx + w1 + wc + 4, sy, smm, c_fg);

        if (style == 3 || style == 4) {
            int ty = 224, tw = 336;
            for (i = 0; i <= 36; i++) {
                int tx = sx + (i * tw) / 36;
                int major = (i % 6 == 0);
                int act = (i == (mm * 36) / 60);
                int th = act ? 18 : (major ? 14 : 8);
                rect(tx, ty + (18 - th) / 2, act ? 2 : 1, th, act ? T.accent : c_line);
            }
            ftext(&F_B22, sx, 256, sdate, c_mute);
        } else {
            ftext(&F_B22, sx, 224, sdate, c_mute);
        }

        {
            int mx = sx, my = (style == 0 || style == 2) ? 268 : 302, mw = 336;
            int tot = BREAK_MINS[g_break_idx];
            int pct = (tot > 0) ? (g_break_rem_min * 100) / tot : 0;
            if (pct < 0) pct = 0;
            if (pct > 100) pct = 100;
            if (floating_dock) {
                rrect(mx, my, mw, 50, 14, c_card, c_card, c_card_br, 1);
                ftext(&F_B18, mx + 16, my + 14, smola, g_break_due ? T.red : c_fg);
                rrect(mx + 178, my + 21, 142, 8, 4, c_line, c_line, 0, 0);
                if (pct > 0) rrect(mx + 178, my + 21, (142 * pct) / 100, 8, 4, g_break_due ? T.red : T.accent, g_break_due ? T.red : T.accent, 0, 0);
            } else {
                ftext(&F_B18, mx, my, smola, g_break_due ? T.red : c_mute);
                rrect(mx, my + 28, mw, 7, 3, c_line, c_line, 0, 0);
                if (pct > 0) rrect(mx, my + 28, (mw * pct) / 100, 7, 3, g_break_due ? T.red : T.accent, g_break_due ? T.red : T.accent, 0, 0);
            }
        }
    }

    /* 4) Sag kolon: TEK guclu Ride Play (Kablosuz Yansitma) karti */
    {
        int rx = 434, ry = 104, rw = 380, rh = 246;
        const char *st_lbl = g_link_connected ? "Ba\xC4\x9Fl\xC4\xB1" : (engine_ok ? "Haz\xC4\xB1r" : "Ba\xC5\x9Flat\xC4\xB1l\xC4\xB1yor");
        uint32_t st_dot = g_link_connected ? T.good : (engine_ok ? T.accent : c_mute);
        HR[H_ACT][0] = rx; HR[H_ACT][1] = ry; HR[H_ACT][2] = rw; HR[H_ACT][3] = rh;
        HR[H_CP][2] = 0; HR[H_BADGE][2] = 0; HR[H_MODE][2] = 0;

        if (!night && style != 4) {
            rrect(rx + 2, ry + 6, rw, rh, 18, mix(c_bg, 0xFF000000u, 22), mix(c_bg, 0xFF000000u, 22), 0, 0);
        }
        rrect(rx, ry, rw, rh, style == 4 ? 12 : 18, c_card, c_card, c_card_br, 1);
        if (style == 4) {
            int cs = 6;
            rect(rx + 10 - cs / 2, ry + 10, cs, 1, c_card_br); rect(rx + 10, ry + 10 - cs / 2, 1, cs, c_card_br);
            rect(rx + rw - 10 - cs / 2, ry + 10, cs, 1, c_card_br); rect(rx + rw - 10, ry + 10 - cs / 2, 1, cs, c_card_br);
            rect(rx + 10 - cs / 2, ry + rh - 10, cs, 1, c_card_br); rect(rx + 10, ry + rh - 10 - cs / 2, 1, cs, c_card_br);
            rect(rx + rw - 10 - cs / 2, ry + rh - 10, cs, 1, c_card_br); rect(rx + rw - 10, ry + rh - 10 - cs / 2, 1, cs, c_card_br);
        }
        icon(&IC_cast_48, rx + 30, ry + 32, c_fg);
        ftext(&F_B34, rx + 30, ry + 102, "Ride Play", c_fg);
        ftext(&F_B18, rx + 30, ry + 146, "Kablosuz Yans\xC4\xB1tma", c_mute);
        rrect(rx + 30, ry + 188, 124, 34, 17, night ? hz_shade(c_card, 12) : hz_shade(c_bg, -6), night ? hz_shade(c_card, 12) : hz_shade(c_bg, -6), c_line, 1);
        disc(rx + 48, ry + 205, 5, st_dot, 0);
        ftext(&F_B18, rx + 62, ry + 195, st_lbl, c_fg);
        icon(&IC_ileri_30, rx + rw - 48, ry + rh / 2 - 15, c_mute);
    }

    /* 5) Alt 4 butonlu dock: PARLAKLIK | MOLA | ODAK | AYARLAR */
    {
        const ui_icon_t *d_ic[4] = { &IC_gunduz_36, &IC_mola_30, &IC_odak_36, &IC_ayar_36 };
        const char *d_lb[4] = { "PARLAKLIK", "MOLA", "ODAK", "AYARLAR" };
        int d_hit[4] = { H_BRI, H_MOLA, H_FOCUS, H_SET };
        int dx, dy, dw, dh;
        if (style == 1) {
            /* Lamba Saat: 4 ayri gomulu dokunsal metal hap dugme */
            dy = 406; dh = 54;
            for (i = 0; i < 4; i++) {
                int bw = 188, gap = 16;
                int bx = 26 + i * (bw + gap);
                int hk = d_hit[i];
                HR[hk][0] = bx; HR[hk][1] = dy; HR[hk][2] = bw; HR[hk][3] = dh;
                rrect(bx, dy, bw, dh, 14, c_dock, hz_shade(c_dock, night ? -5 : -8), c_dock_br, 1);
                icon(d_ic[i], bx + 18, dy + (dh - d_ic[i]->h) / 2, c_fg);
                ftext(&F_B18, bx + 62, dy + 17, d_lb[i], c_fg);
            }
        } else {
            if (floating_dock) {
                dx = 167; dy = 392; dw = 520; dh = 74;
                if (!night) rrect(dx + 2, dy + 5, dw, dh, 22, mix(c_bg, 0xFF000000u, 22), mix(c_bg, 0xFF000000u, 22), 0, 0);
                rrect(dx, dy, dw, dh, 22, c_dock, c_dock, c_dock_br, 1);
            } else {
                dx = 0; dy = 396; dw = CW; dh = CH - dy;
                rect(dx, dy, dw, dh, c_dock);
                rect(dx, dy, dw, 1, c_dock_br);
            }
            for (i = 0; i < 4; i++) {
                int cw = dw / 4;
                int bx = dx + i * cw;
                int cx = bx + cw / 2;
                int hk = d_hit[i];
                if (i > 0 && !floating_dock) rect(bx, dy + 14, 1, dh - 28, c_dock_br);
                HR[hk][0] = bx; HR[hk][1] = dy; HR[hk][2] = cw; HR[hk][3] = dh;
                icon(d_ic[i], cx - d_ic[i]->w / 2, dy + 8, (i == 0 && press == H_BRI) ? T.accent : c_fg);
                ftext_c(&F_B14, cx, dy + dh - 22, d_lb[i], c_mute);
            }
            if (style == 4) ftext(&F_B14, CW - 92, CH - 18, "\xC3\x96L\xC3\x87" "EK 1:1", c_mute);
        }
    }
}

/* 12: Old School — Orijinal V3 3D tunel + perspektif kanatlar (Gece & Gunduz) */
static void draw_os_wing(int x0, int w, int y_outer, int y_inner, int h_outer, int h_inner,
                         int right_side, uint32_t c_top, uint32_t c_bot, uint32_t c_br, uint32_t c_grid)
{
    int xx, yy;
    for (xx = 0; xx < w; xx++) {
        int t = right_side ? (w - 1 - xx) : xx;
        int yt = y_outer + (y_inner - y_outer) * t / (w - 1);
        int ht = h_outer + (h_inner - h_outer) * t / (w - 1);
        int yb = yt + ht - 1;
        for (yy = yt; yy <= yb; yy++) {
            int gy = (ht > 1) ? (yy - yt) * 255 / (ht - 1) : 0;
            uint32_t col = mix(c_top, c_bot, gy);
            /* Kenar cercevesi (2 px) */
            if (xx < 2 || xx >= w - 2 || yy - yt < 2 || yb - yy < 2) {
                col = c_br;
            } else if (((xx % 12) == 0 && (yy % 12) == 0) || (xx > w / 2 && ((xx + yy) % 18 == 0))) {
                col = mix(col, c_grid, 48);
            }
            px_blend(x0 + xx, yy, col, 225);
        }
    }
}

static void draw_menu_oldschool(void)
{
    static const char * const DAYS_TR[7] = {
        "Pazar", "Pazartesi", "Sal\xC4\xB1", "\xC3\x87" "ar\xC5\x9F" "amba",
        "Per\xC5\x9F" "embe", "Cuma", "Cumartesi"
    };
    static const char * const MONS_TR[12] = {
        "Ocak", "\xC5\x9E" "ubat", "Mart", "Nisan", "May\xC4\xB1s", "Haziran",
        "Temmuz", "A\xC4\x9Fustos", "Eyl\xC3\xBCl", "Ekim", "Kas\xC4\xB1m", "Aral\xC4\xB1k"
    };
    int night = T.night;
    int x, y, i;
    time_t now = time(NULL);
    struct tm *lt = localtime(&now);
    int hh = lt ? lt->tm_hour : 11, mm = lt ? lt->tm_min : 35;
    char stime[12], sdate[48], smola[32];
    uint32_t c_top = night ? 0xFF0A0F1Cu : 0xFFD4DFECu;
    uint32_t c_hor = night ? 0xFF1A263Eu : 0xFFEAF0F7u;
    uint32_t c_flr = night ? 0xFF090D16u : 0xFFC2CEDEu;
    uint32_t c_fg  = night ? 0xFFF5F8FCu : 0xFF0C121Cu;
    uint32_t c_mut = night ? 0xFFA4B3C8u : 0xFF475569u;
    uint32_t c_ln  = night ? 0xFF4F6284u : 0xFF7B8CA4u;
    uint32_t c_lw  = night ? 0xFF17314Du : 0xFFE2ECF6u;
    uint32_t c_lwb = night ? 0xFF102238u : 0xFFCFDCECu;
    uint32_t c_lbr = night ? 0xFF53A8E2u : 0xFF2B6CB0u;
    uint32_t c_rw  = night ? 0xFF1E2244u : 0xFFEAE8F6u;
    uint32_t c_rwb = night ? 0xFF141834u : 0xFFD6D4ECu;
    uint32_t c_rbr = night ? T.accent    : T.accent;

    snprintf(stime, sizeof stime, "%02d:%02d", hh, mm);
    if (lt) snprintf(sdate, sizeof sdate, "%s \xC2\xB7 %d %s", DAYS_TR[lt->tm_wday % 7], lt->tm_mday, MONS_TR[lt->tm_mon % 12]);
    else snprintf(sdate, sizeof sdate, "TripMate M535");
    if (BREAK_MINS[g_break_idx] > 0) snprintf(smola, sizeof smola, "MOLA \xC2\xB7 %d DK", g_break_rem_min);
    else snprintf(smola, sizeof smola, "MOLA \xC2\xB7 KAPALI");

    /* 1) 3D Tunel Arka Plani */
    for (y = 0; y < CH; y++) {
        uint32_t rowc = (y < 235) ? mix(c_top, c_hor, y * 255 / 235)
                                  : mix(c_hor, c_flr, (y - 235) * 255 / (CH - 236));
        uint32_t *dst = cv + (size_t)y * CW;
        for (x = 0; x < CW; x++) dst[x] = rowc;
    }
    /* Ufuk parlamasi + perspektif yol seritleri */
    for (y = 228; y < 252; y++) {
        int a = (y < 240) ? (y - 228) * 6 : (252 - y) * 6;
        for (x = 180; x < CW - 180; x++) {
            int dx = abs(x - CW / 2);
            int ka = a * (260 - (dx > 260 ? 260 : dx)) / 260;
            px_blend(x, y, night ? 0xFF3E689Cu : 0xFFFFFFFFu, ka);
        }
    }
    for (y = 240; y < 386; y++) {
        int t = y - 240;
        int xl = CW / 2 - 42 - t * 22 / 10;
        int xr = CW / 2 + 42 + t * 22 / 10;
        px_blend(xl, y, c_ln, 140);
        px_blend(xl + 1, y, c_ln, 90);
        px_blend(xr, y, c_ln, 140);
        px_blend(xr - 1, y, c_ln, 90);
    }
    /* Ust vizor kavis cizgisi */
    for (x = 40; x < CW - 40; x++) {
        int vy = (x < 210) ? (60 + (x - 40) * 14 / 170) : (x > CW - 210 ? (60 + (CW - 40 - x) * 14 / 170) : 74);
        px_blend(x, vy, c_ln, 150);
    }

    draw_topbar(NULL, 0);

    /* 2) Sol & Sag Perspektif Kanatlar */
    draw_os_wing(34, 344, 118, 146, 232, 176, 0, c_lw, c_lwb, c_lbr, c_lbr);
    draw_os_wing(476, 344, 118, 146, 232, 176, 1, c_rw, c_rwb, c_rbr, c_rbr);

    /* Sol Kanat Icerigi: Saat + Tarih + Mola */
    ftext(&F_S46, 62, 160, stime, c_fg);
    ftext(&F_B18, 64, 224, sdate, c_mut);
    rrect(62, 268, 250, 34, 10, night ? 0xFF0E1B2Cu : 0xFFD5E1EEu, night ? 0xFF0E1B2Cu : 0xFFD5E1EEu, c_lbr, 1);
    ftext(&F_B14, 76, 277, smola, c_fg);
    if (BREAK_MINS[g_break_idx] > 0) {
        int pct = g_break_rem_min * 100 / BREAK_MINS[g_break_idx];
        int fw = (86 * (pct > 100 ? 100 : (pct < 0 ? 0 : pct))) / 100;
        rrect(210, 281, 86, 8, 4, night ? 0xFF1E2D42u : 0xFFB8C7D8u, night ? 0xFF1E2D42u : 0xFFB8C7D8u, 0, 0);
        if (fw > 4) rrect(210, 281, fw, 8, 4, T.accent, T.accent, 0, 0);
    }

    /* Sag Kanat Icerigi: Ride Play Hero */
    icon(&IC_cast_48, 540, 152, T.accent);
    ftext(&F_B34, 540, 212, "Ride Play", c_fg);
    ftext(&F_B18, 540, 254, TR("Kablosuz Yans\xC4\xB1tma"), c_mut);
    rrect(540, 286, 130, 28, 14, night ? 0xFF10182Cu : 0xFFDDE5F2u, night ? 0xFF10182Cu : 0xFFDDE5F2u, T.accent, 1);
    disc(558, 300, 5, (g_link_connected ? T.good : T.accent), 0);
    ftext(&F_B14, 570, 292, TR(g_link_connected ? "Ba\xC4\x9Fl\xC4\xB1" : "Haz\xC4\xB1r"), c_fg);
    HR[H_CP][0] = 476; HR[H_CP][1] = 118; HR[H_CP][2] = 344; HR[H_CP][3] = 232;
    HR[H_ACT][0] = 0; HR[H_ACT][1] = 0; HR[H_ACT][2] = 0; HR[H_ACT][3] = 0;

    /* 3) Alt Kokpit Rafi + 4 Dairesel Dugme */
    for (x = 40; x < CW - 40; x++) px_blend(x, 384, c_ln, 140);
    {
        static const char * const DL[4] = { "PARLAKLIK", "MOLA", "ODAK", "AYARLAR" };
        const ui_icon_t *DI[4] = { &IC_gunduz_36, &IC_mola_30, &IC_odak_36, &IC_ayar_36 };
        const int ids[4] = { H_BRI, H_MOLA, H_FOCUS, H_SET };
        int cx0 = 185, step = 160;
        for (i = 0; i < 4; i++) {
            int cx = cx0 + i * step, cy = 404;
            int prs = (press == ids[i]);
            uint32_t dbg = prs ? T.accent : (night ? 0xFF1B2336u : 0xFFE6ECF4u);
            uint32_t dbr = prs ? T.accent : c_lbr;
            disc(cx, cy, 30, dbr, 2);
            disc(cx, cy, 28, dbg, 0);
            icon(DI[i], cx - DI[i]->w / 2, cy - DI[i]->h / 2, prs ? T.on_accent : c_fg);
            ftext_c(&F_B14, cx, 444, TR(DL[i]), c_mut);
            HR[ids[i]][0] = cx - 44; HR[ids[i]][1] = 370; HR[ids[i]][2] = 88; HR[ids[i]][3] = 96;
        }
        HR[H_MODE][0] = 0; HR[H_MODE][1] = 0; HR[H_MODE][2] = 0; HR[H_MODE][3] = 0;
    }
}

static void draw_menu(void)
{
    if (g_dash <= 4) {
        draw_menu_v3(g_dash);
        if (!g_in_preview) draw_toast();
        return;
    }
    if (g_dash == 12) {
        draw_menu_oldschool();
        if (!g_in_preview) draw_toast();
        return;
    }
    {
        int ld = g_dash - 5;
        int bg_tex = (ld == 3) ? 1 : ((ld == 1 || ld == 5) ? 2 : ((ld == 2) ? 3 : 0));
        hz_bg_tex(bg_tex);
        draw_topbar(NULL, 0);
        if (ld == 1) draw_menu_klasik();
        else if (ld == 2) draw_menu_sport();
        else if (ld == 3) draw_menu_karbon();
        else if (ld == 4) draw_menu_krono();
        else if (ld == 5) draw_menu_enstruman();
        else if (ld == 6) draw_menu_blok();
        else draw_menu_hibrit();
        draw_home_dock();
        if (!g_in_preview) draw_toast();
    }
}

/* ---------------------------------------------------------------- Ayarlar Ana Menusu (M_SETTINGS) */
static const int ST_BACK_R[4] = { 24, 10, 84, 58 };
static const int ST_TAB_R[3][4] = { {24, 82, 160, 114}, {24, 210, 160, 114}, {24, 338, 160, 114} };
static const int ST_TILE_R[6][4] = {
    {204, 82, 198, 174}, {418, 82, 198, 174}, {632, 82, 198, 174},
    {204, 274, 198, 174}, {418, 274, 198, 174}, {632, 274, 198, 174}
};

static void stile(int idx, const ui_icon_t *ic, const char *name, const char *val, int accent_border)
{
    const int *r = ST_TILE_R[idx];
    const ui_font_t *nf = (ftext_w(&F_B22, name) > r[2] - 28) ? &F_B18 : &F_B22;
    const ui_font_t *vf = (val && ftext_w(&F_B22, val) > r[2] - 28) ? &F_B18 : &F_B22;
    (void)accent_border;
    tm_card(r[0], r[1], r[2], r[3], 18, T.surface, T.line, 3);
    hz_well(r[0] + 16, r[1] + 16, 54, 54, 14, T.chip);
    icon(ic, r[0] + 16 + (54 - ic->w) / 2, r[1] + 16 + (54 - ic->h) / 2, T.accent);
    icon(&IC_ileri_30, r[0] + r[2] - 34, r[1] + 28, T.mute);
    if (val && *val) ftext(vf, r[0] + 16, r[1] + 84, val, T.accent_text);
    ftext(nf, r[0] + 16, r[1] + r[3] - 34, name, T.fg);
}

static void read_bt_device_info(char *bt_name, size_t bn_sz, char *dev_id, size_t di_sz)
{
    FILE *f;
    char ln[192];
    snprintf(bt_name, bn_sz, "RidePlay");
    snprintf(dev_id, di_sz, "--");
    f = fopen("/mnt/UDISK/bt_conf.ini", "re");
    if (f) {
        while (fgets(ln, sizeof ln, f)) {
            if (strncmp(ln, "localname=", 10) == 0) {
                char *v = ln + 10;
                size_t l = strlen(v);
                while (l > 0 && (v[l - 1] == '\n' || v[l - 1] == '\r')) v[--l] = 0;
                if (*v) snprintf(bt_name, bn_sz, "%s", v);
            }
        }
        fclose(f);
    }
    f = fopen("/mnt/UDISK/carplay.ini", "re");
    if (!f) f = fopen("/tmp/carplay.ini", "re");
    if (f) {
        while (fgets(ln, sizeof ln, f)) {
            if (strncmp(ln, "deviceId", 8) == 0) {
                char *eq = strchr(ln, '=');
                if (eq) {
                    char *v = eq + 1;
                    size_t l;
                    while (*v == ' ' || *v == '\t') v++;
                    l = strlen(v);
                    while (l > 0 && (v[l - 1] == '\n' || v[l - 1] == '\r' || v[l - 1] == ' ')) v[--l] = 0;
                    if (*v) snprintf(dev_id, di_sz, "%s", v);
                }
            }
        }
        fclose(f);
    }
}

static void draw_rideplay(void)
{
    char bt_name[64], dev_id[64], b[128];
    int cp_act = (g_link_mode == 0), aa_act = (g_link_mode == 1);
    read_bt_device_info(bt_name, sizeof bt_name, dev_id, sizeof dev_id);
    hz_bg_tex(0);
    draw_topbar("RIDE PLAY", 1);

    /* Sol kart: Apple CarPlay */
    tm_card(24, 86, 394, 250, 22, T.surface, cp_act ? T.accent : ((g_rp_hold == 0) ? T.fg : T.line), 3);
    hz_well(181, 118, 80, 80, 20, T.chip);
    icon(&IC_apple_48, 197, 134, cp_act ? T.accent : T.mute);
    if (cp_act) {
        rrect(286, 98, 116, 26, 13, T.accent, T.accent, 0, 0);
        ftext_c(&F_B14, 344, 104, g_link_connected ? "BA\xC4\x9ELI" : "AKT\xC4\xB0" "F", T.on_accent);
    }
    ftext_c(&F_B34, 221, 212, "Apple CarPlay", T.fg);
    ftext_c(&F_B18, 221, 262, cp_act ? (g_link_connected ? "Yans\xC4\xB1tmak i\xC3\xA7in dokunun" : "Ba\xC4\x9Flant\xC4\xB1 bekleniyor...") : "Ge\xC3\xA7mek i\xC3\xA7in 2 sn bas\xC4\xB1l\xC4\xB1 tutun", cp_act ? T.accent_text : T.mute);
    ftext_c(&F_B14, 221, 296, cp_act ? "KABLOSUZ IPHONE BA\xC4\x9ELANTISI" : "BEKLEMEDE", T.mute);

    /* Sag kart: Android Auto */
    tm_card(436, 86, 394, 250, 22, T.surface, aa_act ? T.good : ((g_rp_hold == 1) ? T.fg : T.line), 3);
    hz_well(593, 118, 80, 80, 20, T.chip);
    icon(&IC_android_48, 609, 134, aa_act ? T.good : T.mute);
    if (aa_act) {
        rrect(698, 98, 116, 26, 13, T.good, T.good, 0, 0);
        ftext_c(&F_B14, 756, 104, g_link_connected ? "BA\xC4\x9ELI" : "AKT\xC4\xB0" "F", 0xFF061018u);
    }
    ftext_c(&F_B34, 633, 212, "Android Auto", T.fg);
    ftext_c(&F_B18, 633, 262, aa_act ? (g_link_connected ? "Yans\xC4\xB1tmak i\xC3\xA7in dokunun" : "Ba\xC4\x9Flant\xC4\xB1 bekleniyor...") : "Ge\xC3\xA7mek i\xC3\xA7in 2 sn bas\xC4\xB1l\xC4\xB1 tutun", aa_act ? T.good : T.mute);
    ftext_c(&F_B14, 633, 296, aa_act ? "KABLOSUZ ANDROID BA\xC4\x9ELANTISI" : "BEKLEMEDE", T.mute);

    /* Alt bilgi karti: BT Adi + Device ID */
    tm_card(24, 354, 806, 108, 18, T.surface, T.line, 3);
    ftext(&F_B14, 48, 368, "BLUETOOTH ADI", T.mute);
    ftext(&F_B24, 48, 388, bt_name, T.fg);
    ftext(&F_B14, 440, 368, "C\xC4\xB0HAZ ID  \xC2\xB7  WI-FI AP", T.mute);
    snprintf(b, sizeof b, "%s  \xC2\xB7  192.168.169.1", dev_id);
    ftext(&F_B22, 440, 390, b, T.accent_text);
    draw_toast();
}

static void hy_fillet(int x, int y, int cx, int cy, uint32_t fillc, uint32_t borc)
{
    int i, j, si, sj;
    for (j = 0; j < 17; j++) {
        int py = y + j;
        if (py < 0 || py >= CH) continue;
        for (i = 0; i < 17; i++) {
            int px = x + i;
            uint32_t bgc;
            int r = 0, g = 0, b = 0;
            if (px < 0 || px >= CW) continue;
            bgc = g_hz_bg ? g_hz_bg[(size_t)py * CW + px] : T.bg;
            for (sj = 0; sj < 3; sj++) for (si = 0; si < 3; si++) {
                float dx = px + (si + 0.5f) / 3.0f - (float)cx;
                float dy = py + (sj + 0.5f) / 3.0f - (float)cy;
                float d = sqrtf(dx * dx + dy * dy);
                uint32_t c = (d < 14.0f) ? bgc : ((d < 17.0f) ? borc : fillc);
                r += (int)((c >> 16) & 255);
                g += (int)((c >> 8) & 255);
                b += (int)(c & 255);
            }
            cv[(size_t)py * CW + px] = 0xFF000000u | ((uint32_t)(r / 9) << 16) | ((uint32_t)(g / 9) << 8) | (uint32_t)(b / 9);
        }
    }
}

static void hy_settings_bubble(int sel)
{
    const int *r = ST_TAB_R[sel];
    uint32_t bc = tm_mix(T.accent, T.bg, 62);
    uint32_t fc = hz_shade(T.surface, T.night ? -5 : -6);
    int ya = r[1] - 8, yh = r[3] + 16, yb = ya + yh;
    /* Dis cerceve (sag kutu + aktif sol sekme koprusu) */
    rrect(192, 74, 650, 386, 20, bc, bc, 0, 0);
    if (sel == 0) rect(192, 74, 24, 24, bc);
    if (sel == 2) rect(192, 436, 24, 24, bc);
    rrect(16, ya, 184, yh, 20, bc, bc, 0, 0);
    rect(170, ya, 28, yh, bc);
    /* Ic dolgu */
    rrect(195, 77, 644, 380, 17, fc, fc, 0, 0);
    if (sel == 0) rect(195, 77, 24, 24, fc);
    if (sel == 2) rect(195, 433, 24, 24, fc);
    rrect(19, ya + 3, 182, yh - 6, 17, fc, fc, 0, 0);
    rect(170, ya + 3, 32, yh - 6, fc);
    /* Ic bukey kose yaylari (3x3 anti-aliased) */
    if (sel > 0) hy_fillet(178, ya - 14, 178, ya - 14, fc, bc);
    if (sel < 2) hy_fillet(178, yb - 3, 178, yb + 14, fc, bc);
}

static void draw_settings(void)
{
    static const char * const TABS[3] = { "EKRAN", "S\xC3\x9CR\xC3\x9C\xC5\x9E", "S\xC4\xB0STEM" };
    char b[32];
    int i;
    hz_bg();
    draw_topbar(TR("AYARLAR"), 1);
    hy_settings_bubble(g_set_tab);
    for (i = 0; i < 3; i++) {
        const int *r = ST_TAB_R[i];
        int act = (g_set_tab == i);
        tm_card(r[0], r[1], r[2], r[3], 18, act ? T.accent : T.surface, act ? T.accent : T.line, 3);
        if (act) rrect(r[0] + 10, r[1] + 24, 6, r[3] - 48, 3, T.on_accent, T.on_accent, 0, 0);
        ftext_c(&F_B24, r[0] + r[2] / 2 + (act ? 4 : 0), r[1] + r[3] / 2 - 12, TR(TABS[i]), act ? T.on_accent : T.fg);
    }
    if (g_set_tab == 0) {
        stile(0, &IC_ekran_36, TR("Tema Se\xC3\xA7imi"), TR(DASH_NAMES[g_dash]), 1);
        stile(1, &IC_tema_36, TR("Renk ve G\xC3\xB6r\xC3\xBCn\xC3\xBCm"), TR(THEME_NAMES[g_theme_color]), 1);
        snprintf(b, sizeof b, "%02d:%02d-%02d:%02d", g_night_start / 60, g_night_start % 60, g_night_end / 60, g_night_end % 60);
        stile(2, &IC_gece_36, TR("Gece Modu"), b, 0);
        stile(3, &IC_hedef_36, TR("K\xC4\xB1sayol Tu\xC5\x9Fu"), TR(g_float_btn ? "A\xC3\xA7\xC4\xB1k" : "Kapal\xC4\xB1"), g_float_btn);
        stile(4, &IC_mola_30, TR("TM Kokpit"), TR((g_cockpit_mola || (g_tpms_enabled && g_cockpit_tpms)) ? "A\xC3\xA7\xC4\xB1k" : "Kapal\xC4\xB1"), g_cockpit_mola || (g_tpms_enabled && g_cockpit_tpms));
        stile(5, &IC_odak_36, TR("Odaklanma Modu"), TR(g_focus_enabled ? "A\xC3\xA7\xC4\xB1k" : "Kapal\xC4\xB1"), g_focus_enabled);
    } else if (g_set_tab == 1) {
        if (BREAK_MINS[g_break_idx] == 0) snprintf(b, sizeof b, "%s", TR("Kapal\xC4\xB1"));
        else snprintf(b, sizeof b, "%d dk", BREAK_MINS[g_break_idx]);
        stile(0, &IC_mola_30, TR("Mola Hat\xC4\xB1rlat\xC4\xB1" "c\xC4\xB1"), b, BREAK_MINS[g_break_idx] > 0);
        stile(1, &IC_lastik_36, TR("Lastik Bas\xC4\xB1nc\xC4\xB1"), TR(g_tpms_enabled ? "A\xC3\xA7\xC4\xB1k" : "Kapal\xC4\xB1"), g_tpms_enabled);
    } else {
        stile(0, &IC_dil_36, TR("Dil"), LANG_NAMES[g_lang], 0);
        stile(1, &IC_surum_36, TR("Sistem Bilgisi"), "M535 V3", 0);
        stile(2, &IC_guncel_36, TR("Yaz\xC4\xB1l\xC4\xB1m G\xC3\xBCncelleme"), "SD / OTA", 0);
        stile(3, &IC_sd_28, TR("SD Bi\xC3\xA7imlendir"), "FAT32", 0);
        stile(4, &IC_sifirla_36, TR("Fabrika Ayarlar\xC4\xB1"), TR("S\xC4\xB1" "f\xC4\xB1rla"), 0);
    }
    draw_toast();
}

/* ---------------------------------------------------------------- Alt Sayfalar (M669 2-kart duzeni) */
/* Sol aciklama karti: x=24..284 (w=260), sag icerik: x=304..830 (w=526) */
static void draw_sub_left(const ui_icon_t *ic, const char *title, const char *d1, const char *d2, const char *cur_val, int danger)
{
    tm_card(24, 82, 260, 376, 20, T.surface, danger ? T.red : T.line, 3);
    hz_well(44, 102, 68, 68, 16, T.chip);
    icon(ic, 44 + (68 - ic->w) / 2, 102 + (68 - ic->h) / 2, danger ? T.red : T.accent);
    ftext(&F_B24, 44, 190, title, T.fg);
    if (d1) ftext(&F_B18, 44, 232, d1, T.mute);
    if (d2) ftext(&F_B18, 44, 258, d2, T.mute);
    if (cur_val) {
        ftext(&F_B18, 44, 344, "GE\xC3\x87" "ERL\xC4\xB0", T.mute);
        ftext(&F_B28, 44, 374, cur_val, danger ? T.red : T.accent_text);
    }
}

static void draw_opt_card(int x, int y, int w, int h, const char *lbl, const char *sub, int sel)
{
    tm_card(x, y, w, h, 18, sel ? T.accent : T.surface, sel ? T.accent : T.line, 3);
    ftext_c(&F_B24, x + w / 2, y + h / 2 - (sub ? 22 : 12), lbl, sel ? T.on_accent : T.fg);
    if (sub) ftext_c(&F_B18, x + w / 2, y + h / 2 + 12, sub, sel ? T.on_accent : T.mute);
    if (sel) icon(&IC_check_24, x + w - 34, y + 12, T.on_accent);
}

static void draw_sm_section(int bx, int y, int bw, const char *title, const char *val, int pct, const int *hist, uint32_t bar_col, uint32_t val_col)
{
    int i;
    ftext(&F_B18, bx, y, title, T.mute);
    ftext(&F_B22, bx + bw - ftext_w(&F_B22, val), y - 2, val, val_col);
    rrect(bx, y + 26, bw, 8, 4, T.track, T.track, 0, 0);
    if (g_sm_on && pct > 0) {
        int cp = pct > 100 ? 100 : pct;
        int fw = (bw * cp) / 100;
        if (fw < 8) fw = 8;
        rrect(bx, y + 26, fw, 8, 4, bar_col, hz_shade(bar_col, -16), 0, 0);
    }
    hz_well(bx, y + 42, bw, 54, 10, T.track);
    if (g_sm_on) {
        for (i = 0; i < 30; i++) {
            int hp = hist[i];
            int bh;
            if (hp < 0) hp = 0;
            if (hp > 100) hp = 100;
            bh = (hp * 40) / 100;
            if (bh < 3 && hp > 0) bh = 3;
            if (bh > 0) rrect(bx + 6 + i * 16, y + 89 - bh, 11, bh, 3, bar_col, hz_shade(bar_col, -16), 0, 0);
        }
    }
}

#include "tm_wota.inc"

static uint32_t *g_prev_buf = NULL;
#define PREV_W 480
#define PREV_H 270

static void render_dash_preview(int dash_idx)
{
    int saved_dash = g_dash;
    int px, py;
    if (!g_prev_buf) g_prev_buf = (uint32_t *)malloc((size_t)PREV_W * PREV_H * 4);
    if (!g_prev_buf) return;
    g_in_preview = 1;
    g_dash = dash_idx;
    draw_menu();
    g_dash = saved_dash;
    g_in_preview = 0;
    /* 854x480 -> 480x270 2x2 kutu filtreli canli kucultme */
    for (py = 0; py < PREV_H; py++) {
        int sy0 = (py * CH) / PREV_H;
        int sy1 = sy0 + 1 < CH ? sy0 + 1 : sy0;
        const uint32_t *r0 = cv + (size_t)sy0 * CW;
        const uint32_t *r1 = cv + (size_t)sy1 * CW;
        uint32_t *dst = g_prev_buf + (size_t)py * PREV_W;
        for (px = 0; px < PREV_W; px++) {
            int sx0 = (px * CW) / PREV_W;
            int sx1 = sx0 + 1 < CW ? sx0 + 1 : sx0;
            uint32_t p0 = r0[sx0], p1 = r0[sx1], p2 = r1[sx0], p3 = r1[sx1];
            uint32_t rr = (((p0 >> 16) & 255) + ((p1 >> 16) & 255) + ((p2 >> 16) & 255) + ((p3 >> 16) & 255)) >> 2;
            uint32_t gg = (((p0 >> 8) & 255)  + ((p1 >> 8) & 255)  + ((p2 >> 8) & 255)  + ((p3 >> 8) & 255)) >> 2;
            uint32_t bb = ((p0 & 255)         + (p1 & 255)         + (p2 & 255)         + (p3 & 255)) >> 2;
            dst[px] = 0xFF000000u | (rr << 16) | (gg << 8) | bb;
        }
    }
}

static void draw_sub(void)
{
    char b[48];
    int i;
    if (g_sub == SUB_DASHSEL) {
        render_dash_preview(g_dashsel);
    }
    hz_bg();
    if (g_sub == SUB_DASHSEL) {
        int px0 = (CW - PREV_W) / 2, py0 = 88;
        draw_topbar(TR("TEMA SE\xC3\x87\xC4\xB0M\xC4\xB0"), 1);
        tm_card(24, 178, 64, 96, 16, T.surface, T.line, 3);
        icon(&IC_geri_28, 42, 212, T.fg);
        tm_card(766, 178, 64, 96, 16, T.surface, T.line, 3);
        icon(&IC_ileri_30, 784, 211, T.fg);

        tm_card(px0 - 8, py0 - 8, PREV_W + 16, PREV_H + 16, 16, T.surface, (g_dashsel == g_dash) ? T.accent : T.line, 3);
        if (g_prev_buf) {
            int y;
            for (y = 0; y < PREV_H; y++)
                memcpy(cv + (size_t)(py0 + y) * CW + px0, g_prev_buf + (size_t)y * PREV_W, PREV_W * 4);
        }
        snprintf(b, sizeof b, "%d / %d", g_dashsel + 1, M535_DASH_CNT);
        ftext(&F_B18, 28, 392, b, T.accent_text);
        ftext(&F_B28, 102, 386, DASH_NAMES[g_dashsel], T.fg);
        ftext(&F_B18, 102, 424, DASH_DESC[g_dashsel], T.mute);
        tm_card(590, 394, 240, 64, 18, T.accent, T.accent, 2);
        ftext_c(&F_B24, 710, 414, TR("\xC4\xB0LER\xC4\xB0"), T.on_accent);
    } else if (g_sub == SUB_THEME) {
        draw_topbar(TR("RENK VE G\xC3\x96R\xC3\x9CN\xC3\x9CM"), 1);
        ftext(&F_B22, 24, 76, TR("Vurgu rengi"), T.mute);
        for (i = 0; i < 12; i++) {
            int col = i % 6, row = i / 6;
            int x = 24 + col * 136, y = 108 + row * 82, w = 126, h = 72;
            int sel = (g_theme_color == i);
            rrect(x, y, w, h, 14, T.surface, T.surface2, sel ? T.fg : T.line, sel ? 3 : 2);
            disc(x + w / 2, y + 26, 16, THEME_SWATCH[i], 0);
            if (sel) icon(&IC_check_24, x + w / 2 - 12, y + 14, 0xFF000000u);
            ftext_c(&F_B18, x + w / 2, y + 48, TR(THEME_NAMES[i]), T.fg);
        }
        ftext(&F_B22, 24, 282, TR("G\xC3\xB6r\xC3\xBCn\xC3\xBCm"), T.mute);
        for (i = 0; i < 3; i++) {
            int x = 24 + i * 204, y = 314, w = 192, h = 136;
            int sel = (g_theme_mode == i);
            rrect(x, y, w, h, 18, sel ? T.accent : T.surface, sel ? T.accent : T.surface2, sel ? T.accent : T.line, 3);
            icon(i == 1 ? &IC_gece_36 : &IC_gunduz_36, x + w / 2 - 18, y + 24, sel ? T.on_accent : T.accent);
            ftext_c(&F_B24, x + w / 2, y + 84, TR(MODE_NAMES[i]), sel ? T.on_accent : T.fg);
        }
        rrect(646, 376, 184, 74, 18, T.accent, T.accent, T.accent, 2);
        ftext_c(&F_B24, 738, 401, TR("KAYDET"), T.on_accent);
    } else if (g_sub == SUB_NIGHT) {
        draw_topbar(TR("GECE MODU"), 1);
        snprintf(b, sizeof b, "%02d:%02d - %02d:%02d", g_night_start / 60, g_night_start % 60, g_night_end / 60, g_night_end % 60);
        draw_sub_left(&IC_gece_36, "Gece Modu", "Otomatik saat", "aral\xC4\xB1\xC4\x9F\xC4\xB1 (10 dk ad\xC4\xB1m)", b, 0);
        /* Baslangic saati */
        tm_card(304, 82, 526, 112, 18, T.surface, T.line, 3);
        ftext(&F_B22, 326, 100, "Gece Ba\xC5\x9Flang\xC4\xB1\xC3\xA7", T.mute);
        snprintf(b, sizeof b, "%02d:%02d", g_night_start / 60, g_night_start % 60);
        ftext(&F_S40, 326, 134, b, T.accent_text);
        tm_card(614, 108, 88, 60, 14, T.surface2, T.line, 3); ftext_c(&F_B28, 658, 124, "<", T.fg);
        tm_card(720, 108, 88, 60, 14, T.surface2, T.line, 3); ftext_c(&F_B28, 764, 124, ">", T.fg);
        /* Bitis saati */
        tm_card(304, 214, 526, 112, 18, T.surface, T.line, 3);
        ftext(&F_B22, 326, 232, "Gece Biti\xC5\x9F", T.mute);
        snprintf(b, sizeof b, "%02d:%02d", g_night_end / 60, g_night_end % 60);
        ftext(&F_S40, 326, 266, b, T.accent_text);
        tm_card(614, 240, 88, 60, 14, T.surface2, T.line, 3); ftext_c(&F_B28, 658, 256, "<", T.fg);
        tm_card(720, 240, 88, 60, 14, T.surface2, T.line, 3); ftext_c(&F_B28, 764, 256, ">", T.fg);
        /* Gece parlakligi */
        tm_card(304, 346, 526, 112, 18, T.surface, T.line, 3);
        ftext(&F_B22, 326, 364, "Gece Parlakl\xC4\xB1\xC4\x9F\xC4\xB1", T.mute);
        snprintf(b, sizeof b, "%%%d", g_night_bri);
        ftext(&F_S40, 326, 398, b, T.accent_text);
        tm_card(614, 372, 88, 60, 14, T.surface2, T.line, 3); ftext_c(&F_B28, 658, 388, "-", T.fg);
        tm_card(720, 372, 88, 60, 14, T.surface2, T.line, 3); ftext_c(&F_B28, 764, 388, "+", T.fg);
    } else if (g_sub == SUB_SHORTCUT) {
        draw_topbar("KISAYOL TU\xC5\x9EU", 1);
        draw_sub_left(&IC_hedef_36, "K\xC4\xB1sayol Tu\xC5\x9Fu", "CarPlay \xC3\xBCst\xC3\xBCnde", "y\xC3\xBCzen geri/men\xC3\xBC tu\xC5\x9Fu", g_float_btn ? "A\xC3\xA7\xC4\xB1k" : "Kapal\xC4\xB1", 0);
        draw_opt_card(304, 82, 254, 180, "A\xC3\xA7\xC4\xB1k", "Y\xC3\xBCzen buton g\xC3\xB6ster", g_float_btn == 1);
        draw_opt_card(576, 82, 254, 180, "Kapal\xC4\xB1", "Tam ekran CarPlay", g_float_btn == 0);
    } else if (g_sub == SUB_FOCUS) {
        draw_topbar(TR("ODAKLANMA MODU"), 1);
        draw_sub_left(&IC_odak_36, TR("Odaklanma Modu"), "Ana ekranda ODAK", "tu\xC5\x9Funa 2 sn bas\xC4\xB1l\xC4\xB1 tut", g_focus_enabled ? TR("A\xC3\xA7\xC4\xB1k") : TR("Kapal\xC4\xB1"), 0);
        draw_opt_card(304, 82, 254, 160, "A\xC3\xA7\xC4\xB1k", "2 sn bas\xC4\xB1l\xC4\xB1 tutma aktif", g_focus_enabled == 1);
        draw_opt_card(576, 82, 254, 160, "Kapal\xC4\xB1", "Devre d\xC4\xB1\xC5\x9F\xC4\xB1", g_focus_enabled == 0);
        tm_card(304, 266, 526, 72, 18, T.accent, T.accent, 3);
        ftext_c(&F_B24, 567, 290, "EKRAN I\xC5\x9EI\xC4\x9EINI \xC5\x9E\xC4\xB0MD\xC4\xB0 KAPAT", T.on_accent);
    } else if (g_sub == SUB_COCKPIT) {
        int show_tpms_opt = g_tpms_enabled;
        int any_on = g_cockpit_mola || (show_tpms_opt && g_cockpit_tpms);
        int py = show_tpms_opt ? 268 : 206;
        int ph = 456 - py;
        draw_topbar(TR("TM KOKP\xC4\xB0T"), 1);
        draw_sub_left(&IC_mola_30, "TM Kokpit", "CarPlay \xC3\xBCst\xC3\xBCnde", show_tpms_opt ? "Mola ve TPMS \xC3\xA7" "enti\xC4\x9Fi" : "mola s\xC3\xBCresi \xC3\xA7" "enti\xC4\x9Fi", any_on ? TR("A\xC3\xA7\xC4\xB1k") : TR("Kapal\xC4\xB1"), 0);
        /* Ust sira: Acik | Kapali | Ortala yan yana */
        draw_opt_card(304, 82, 166, 108, TR("A\xC3\xA7\xC4\xB1k"), "\xC3\x87" "entik aktif", any_on);
        draw_opt_card(484, 82, 166, 108, TR("Kapal\xC4\xB1"), "Gizle", !any_on);
        tm_card(664, 82, 166, 108, 18, T.surface, (g_notch_cx == CW / 2) ? T.line : T.accent, 3);
        ftext_c(&F_B24, 747, 114, "Ortala", (g_notch_cx == CW / 2) ? T.mute : T.accent_text);
        ftext_c(&F_B14, 747, 150, (g_notch_cx == CW / 2) ? "ORTADA" : "MERKEZE AL", T.mute);
        /* TPMS aciksa Mola / TPMS secim satiri */
        if (show_tpms_opt) {
            tm_card(304, 202, 256, 54, 14, g_cockpit_mola ? T.accent : T.surface, g_cockpit_mola ? T.accent : T.line, 2);
            ftext_c(&F_B18, 432, 219, g_cockpit_mola ? "Mola: A\xC3\xA7\xC4\xB1k" : "Mola: Kapal\xC4\xB1", g_cockpit_mola ? T.on_accent : T.fg);
            tm_card(574, 202, 256, 54, 14, g_cockpit_tpms ? T.accent : T.surface, g_cockpit_tpms ? T.accent : T.line, 2);
            ftext_c(&F_B18, 702, 219, g_cockpit_tpms ? "TPMS: A\xC3\xA7\xC4\xB1k" : "TPMS: Kapal\xC4\xB1", g_cockpit_tpms ? T.on_accent : T.fg);
        }
        /* Alt bolum: Canli TM Kokpit onizlemesi */
        tm_card(304, py, 526, ph, 18, T.surface, T.line, 3);
        ftext(&F_B14, 324, py + 12, "TM KOKP\xC4\xB0T \xC3\x96N\xC4\xB0ZLEME (CARPLAY)", T.mute);
        {
            int sx = 324, sy = py + 34, sw = 486, sh = ph - 48;
            hz_well(sx, sy, sw, sh, 14, 0xFF0D1420u);
            /* Temsili CarPlay harita/sol bar */
            rrect(sx + 8, sy + 8, 34, sh - 16, 8, 0xFF1A2232u, 0xFF1A2232u, 0, 0);
            rrect(sx + 50, sy + 12, sw - 58, sh - 24, 10, 0xFF141D2Cu, 0xFF141D2Cu, 0, 0);
            if (any_on) {
                int pnw = (g_cockpit_mola && show_tpms_opt && g_cockpit_tpms) ? 164 : 104;
                int pnx = sx + (g_notch_cx * sw) / CW - pnw / 2;
                if (pnx < sx + 48) pnx = sx + 48;
                if (pnx + pnw > sx + sw - 12) pnx = sx + sw - 12 - pnw;
                rrect(pnx, sy, pnw, 36, 12, 0xFF07090Cu, 0xFF07090Cu, T.accent, 2);
                if (g_cockpit_mola && show_tpms_opt && g_cockpit_tpms) {
                    snprintf(b, sizeof b, "%d dk | -- bar", BREAK_MINS[g_break_idx] > 0 ? g_break_rem_min : 0);
                } else if (g_cockpit_mola) {
                    if (BREAK_MINS[g_break_idx] > 0) snprintf(b, sizeof b, "%d dk", g_break_rem_min);
                    else snprintf(b, sizeof b, "-- dk");
                } else {
                    snprintf(b, sizeof b, "-- bar");
                }
                ftext_c(&F_B18, pnx + pnw / 2, sy + 9, b, 0xFFFFFFFFu);
            } else {
                ftext_c(&F_B18, sx + sw / 2 + 16, sy + sh / 2 - 9, "\xC3\x87" "entik Gizli (Tam Ekran)", T.mute);
            }
        }
    } else if (g_sub == SUB_BREAK) {
        draw_topbar("MOLA HATIRLATICISI", 1);
        if (BREAK_MINS[g_break_idx] == 0) snprintf(b, sizeof b, "Kapal\xC4\xB1");
        else snprintf(b, sizeof b, "%d dk", BREAK_MINS[g_break_idx]);
        draw_sub_left(&IC_mola_30, "Mola Uyar\xC4\xB1s\xC4\xB1", "Belirlenen s\xC3\xBCrede", "mola uyar\xC4\xB1s\xC4\xB1 verir", b, 0);
        for (i = 0; i < 6; i++) {
            int col = i % 2, row = i / 2;
            if (BREAK_MINS[i] == 0) snprintf(b, sizeof b, "Kapal\xC4\xB1");
            else snprintf(b, sizeof b, "%d dk", BREAK_MINS[i]);
            draw_opt_card(304 + col * 272, 82 + row * 128, 254, 114, b, NULL, g_break_idx == i);
        }
    } else if (g_sub == SUB_TPMS) {
        draw_topbar(TR("LAST\xC4\xB0K BASINCI"), 1);
        draw_sub_left(&IC_lastik_36, "Lastik Bas\xC4\xB1nc\xC4\xB1", "BLE TPMS takibi", "S\xC3\xBCr\xC3\xBC\xC5\x9F ve TM Kokpit", g_tpms_enabled ? TR("A\xC3\xA7\xC4\xB1k") : TR("Kapal\xC4\xB1"), 0);
        draw_opt_card(304, 82, 254, 160, TR("A\xC3\xA7\xC4\xB1k"), "TPMS takibi aktif", g_tpms_enabled == 1);
        draw_opt_card(576, 82, 254, 160, TR("Kapal\xC4\xB1"), "TPMS gizli / kapal\xC4\xB1", g_tpms_enabled == 0);
        tm_card(304, 266, 526, 150, 18, T.surface, T.line, 3);
        ftext(&F_B24, 330, 292, g_tpms_enabled ? "Sens\xC3\xB6r Durumu: Bekleniyor" : "TPMS Takibi Kapal\xC4\xB1", g_tpms_enabled ? T.fg : T.mute);
        ftext(&F_B22, 330, 336, "\xC3\x96n: -- bar   |   Arka: -- bar", T.mute);
        ftext(&F_B18, 330, 374, g_tpms_enabled ? "TM Kokpit'te TPMS g\xC3\xB6r\xC3\xBCn\xC3\xBCm\xC3\xBC se\xC3\xA7ilebilir." : "A\xC3\xA7\xC4\xB1ld\xC4\xB1\xC4\x9F\xC4\xB1nda ana ekran ve kokpitte g\xC3\xB6r\xC3\xBCn\xC3\xBCr.", T.mute);
    } else if (g_sub == SUB_LANG) {
        draw_topbar(TR("D\xC4\xB0L SE\xC3\x87\xC4\xB0M\xC4\xB0"), 1);
        draw_sub_left(&IC_dil_36, TR("Dil"), TR("Aray\xC3\xBCz dili"), TR("Saat telefondan gelir"), LANG_NAMES[g_lang], 0);
        for (i = 0; i < 12; i++) {
            int col = i % 3, row = i / 3;
            int x = 304 + col * 178, y = 82 + row * 94, w = 166, h = 82;
            int sel = (g_lang == i);
            rrect(x, y, w, h, 14, sel ? T.accent : T.surface, sel ? T.accent : T.surface2, sel ? T.accent : T.line, 3);
            ftext_c(&F_B22, x + w / 2, y + h / 2 - 11, LANG_NAMES[i], sel ? T.on_accent : T.fg);
        }
    } else if (g_sub == SUB_INFO) {
        int up = (int)uptime_s();
        int uh = up / 3600, um = (up % 3600) / 60, us = up % 60;
        int tpct = (g_sm_temp >= 0) ? ((g_sm_temp - 30) * 100 / 60) : 0;
        uint32_t c_cpu = (!g_sm_on) ? T.mute : (g_sm_cpu > 80 ? T.red : T.accent);
        uint32_t c_tmp = (!g_sm_on || g_sm_temp < 0) ? T.mute : (g_sm_temp >= 80 ? T.red : (g_sm_temp >= 65 ? T.accent : T.good));
        uint32_t c_ram = (!g_sm_on) ? T.mute : (g_sm_ram_pct > 85 ? T.red : T.accent);
        char vb[48];
        if (tpct < 0) tpct = 0;
        if (tpct > 100) tpct = 100;

        draw_topbar(TR("S\xC4\xB0STEM B\xC4\xB0LG\xC4\xB0S\xC4\xB0"), 1);
        tm_card(24, 82, 260, 290, 20, T.surface, T.line, 3);
        hz_well(44, 102, 62, 62, 16, T.chip);
        icon(&IC_surum_36, 44 + 13, 102 + 13, T.accent);
        ftext(&F_B24, 120, 114, "M535 V3", T.fg);
        ftext(&F_B18, 120, 144, "TMOS v" M535_VER_STR, T.accent_text);
        ftext(&F_B18, 44, 186, "SoC: Allwinner V851S", T.mute);
        {
            char bt_n[36], dev_i[36];
            read_bt_device_info(bt_n, sizeof bt_n, dev_i, sizeof dev_i);
            snprintf(b, sizeof b, "BT: %s", bt_n);
            ftext(&F_B14, 44, 214, b, T.mute);
            snprintf(b, sizeof b, "ID: %s", dev_i);
            ftext(&F_B14, 44, 240, b, T.mute);
        }
        snprintf(b, sizeof b, "\xC3\x87" "al\xC4\xB1\xC5\x9Fma: %02d:%02d:%02d", uh, um, us);
        ftext(&F_B18, 44, 280, b, T.fg);
        {
            const char *sl = getenv("TMOS_ACTIVE_SLOT");
            snprintf(b, sizeof b, "A/B Slot: %s", (sl && sl[0]) ? sl : "DIRECT");
            ftext(&F_B18, 44, 314, b, (sl && (sl[0] == 'A' || sl[0] == 'B')) ? T.good : T.mute);
        }
        tm_card(24, 386, 260, 72, 18, T.surface, g_sm_on ? T.good : T.line, 3);
        ftext_c(&F_B22, 154, 411, g_sm_on ? "1 Hz \xC4\xB0ZLEME: A\xC3\x87IK" : "1 Hz \xC4\xB0ZLEME: KAPALI", g_sm_on ? T.good : T.mute);

        /* Sag: M669 tarzi 3 canli bolum (CPU / Sicaklik / RAM) + 30 sn bar grafikleri */
        tm_card(304, 82, 526, 376, 20, T.surface, T.line, 3);
        if (g_sm_on) snprintf(vb, sizeof vb, "%%%d", g_sm_cpu);
        else snprintf(vb, sizeof vb, "--");
        draw_sm_section(324, 96, 486, TR("\xC4\xB0\xC5\x9ELEMC\xC4\xB0 (CPU)"), vb, g_sm_cpu, g_sm_hist, c_cpu, g_sm_on ? (g_sm_cpu > 80 ? T.red : T.accent_text) : T.mute);

        if (g_sm_on && g_sm_temp >= 0) snprintf(vb, sizeof vb, "%d \xC2\xB0" "C", g_sm_temp);
        else snprintf(vb, sizeof vb, "--");
        draw_sm_section(324, 216, 486, TR("\xC4\xB0\xC5\x9ELEMC\xC4\xB0 SICAKLI\xC4\x9EI"), vb, tpct, g_sm_thist, c_tmp, c_tmp);

        if (g_sm_on) snprintf(vb, sizeof vb, "%%%d (%dM/%dM)", g_sm_ram_pct, g_sm_ram_u, g_sm_ram_t);
        else snprintf(vb, sizeof vb, "--");
        draw_sm_section(324, 336, 486, TR("BELLEK (RAM)"), vb, g_sm_ram_pct, g_sm_rhist, c_ram, g_sm_on ? (g_sm_ram_pct > 85 ? T.red : T.fg) : T.mute);
    } else if (g_sub == SUB_UPDATE) {
        int has_upd = (access("/mnt/extsd/usr.upgrade", F_OK) == 0);
        draw_topbar(TR("YAZILIM G\xC3\x9CNCELLEME"), 1);
        draw_sub_left(&IC_guncel_36, "G\xC3\xBCncelleme", "Wi-Fi OTA veya", "SD kart ile g\xC3\xBCncelle", "v" M535_VER_STR, 0);
        tm_card(304, 82, 526, 174, 18, T.surface, has_upd ? T.good : T.line, 3);
        ftext(&F_B24, 332, 110, has_upd ? "SD kartta usr.upgrade bulundu" : "SD kartta g\xC3\xBCncelleme paketi yok", T.fg);
        ftext(&F_B22, 332, 152, has_upd ? "Kurmak i\xC3\xA7in bu karta dokunun" : "Beklenen: /mnt/extsd/usr.upgrade", has_upd ? T.good : T.mute);
        tm_card(304, 274, 526, 84, 18, T.accent, T.accent, 3);
        ftext_c(&F_B24, 567, 304, "WI-FI OTA (\xC4\xB0NTERNETTEN G\xC3\x9CNCELLE)", T.on_accent);
    } else if (g_sub == SUB_WOTA) {
        draw_wota();
    } else if (g_sub == SUB_SDFMT) {
        int sd_ok = (access("/dev/mmcblk0p1", F_OK) == 0 || access("/dev/mmcblk0", F_OK) == 0);
        draw_topbar(TR("SD B\xC4\xB0\xC3\x87\xC4\xB0MLEND\xC4\xB0R"), 1);
        draw_sub_left(&IC_sd_28, TR("SD Bi\xC3\xA7imlendir"), "Karttaki t\xC3\xBCm veriler", "silinecektir", sd_ok ? "FAT32" : "Kart Yok", 1);
        tm_card(304, 82, 526, 180, 18, T.night ? 0xFF2A0C0Au : 0xFFFBE0DEu, T.red, 3);
        hz_well(330, 108, 56, 56, 14, T.chip);
        icon(&IC_sd_28, 344, 122, T.red);
        ftext(&F_B24, 404, 112, sd_ok ? "D\xC4\xB0KKAT: SD kart silinir!" : "SD kart tak\xC4\xB1l\xC4\xB1 de\xC4\x9Fil", T.red);
        ftext(&F_B22, 404, 148, sd_ok ? "FAT32 olarak bi\xC3\xA7imlendirilecek." : "Bi\xC3\xA7imlendirmek i\xC3\xA7in SD kart tak\xC4\xB1n.", T.fg);
        tm_card(304, 286, 526, 72, 18, sd_ok ? T.red : T.surface2, sd_ok ? T.red : T.line, 3);
        ftext_c(&F_B24, 567, 310, TR("SD KARTI B\xC4\xB0\xC3\x87\xC4\xB0MLEND\xC4\xB0R"), sd_ok ? 0xFFFFFFFFu : T.mute);
    } else if (g_sub == SUB_RESET) {
        draw_topbar(TR("FABR\xC4\xB0KA AYARLARI"), 1);
        draw_sub_left(&IC_sifirla_36, "Fabrika Ayarlar\xC4\xB1", "T\xC3\xBCm TMOS tercihleri", "varsay\xC4\xB1lana d\xC3\xB6ner", "S\xC4\xB1" "f\xC4\xB1rla", 1);
        tm_card(304, 82, 526, 180, 18, T.night ? 0xFF2A0C0Au : 0xFFFBE0DEu, T.red, 3);
        hz_well(330, 108, 56, 56, 14, T.chip);
        icon(&IC_sifirla_36, 340, 118, T.red);
        ftext(&F_B24, 404, 112, "Varsay\xC4\xB1lan ayarlara d\xC3\xB6n\xC3\xBCls\xC3\xBCn m\xC3\xBC?", T.fg);
        ftext(&F_B22, 404, 148, "Tema, mola, parlakl\xC4\xB1k s\xC4\xB1" "f\xC4\xB1rlan\xC4\xB1r.", T.mute);
        tm_card(304, 286, 526, 72, 18, T.red, T.red, 3);
        ftext_c(&F_B24, 567, 310, "FABR\xC4\xB0KA AYARLARINA D\xC3\x96N", 0xFFFFFFFFu);
    }
    draw_toast();
}

/* ---------------------------------------------------------------- Modallar & CarPlay */
static const int BRI_CARD[4] = { 87, 110, 680, 260 };
static const int BRI_OK[4]   = { 347, 304, 160, 48 };

static void draw_bright(void)
{
    char b[16];
    int i, bx = BRI_CARD[0] + 40, by = BRI_CARD[1] + 98, bw = 54, gap = 6;
    if (prev_mode == M_SETTINGS) draw_settings();
    else if (prev_mode == M_SUB) draw_sub();
    else draw_menu();
    tm_card(BRI_CARD[0], BRI_CARD[1], BRI_CARD[2], BRI_CARD[3], 22, T.surface, T.accent, 3);
    ftext(&F_B28, BRI_CARD[0] + 32, BRI_CARD[1] + 24, "EKRAN PARLAKLI\xC4\x9EI", T.fg);
    snprintf(b, sizeof b, "%%%d", g_bri);
    ftext(&F_S40, BRI_CARD[0] + BRI_CARD[2] - 32 - ftext_w(&F_S40, b), BRI_CARD[1] + 18, b, T.accent_text);
    hz_well(bx - 10, by - 8, 10 * bw + 9 * gap + 20, 82, 14, T.track);
    for (i = 0; i < 10; i++) {
        int on = ((i + 1) * 10 <= g_bri);
        rrect(bx + i * (bw + gap), by, bw, 66, 10, on ? T.accent : T.surface2, on ? hz_shade(T.accent, -16) : T.surface2, on ? T.accent : T.line, 2);
    }
    tm_card(BRI_OK[0], BRI_OK[1], BRI_OK[2], BRI_OK[3], 14, T.accent, T.accent, 3);
    ftext_c(&F_B24, BRI_OK[0] + BRI_OK[2] / 2, BRI_OK[1] + 12, TR("TAMAM"), T.on_accent);
}

static const int BRK_CARD[4]   = { 127, 110, 600, 260 };
static const int BRK_SNOOZE[4] = { 167, 296, 240, 52 };
static const int BRK_RESET[4]  = { 447, 296, 240, 52 };

static void draw_break_modal(void)
{
    if (prev_mode == M_SETTINGS) draw_settings();
    else if (prev_mode == M_SUB) draw_sub();
    else draw_menu();
    tm_card(BRK_CARD[0], BRK_CARD[1], BRK_CARD[2], BRK_CARD[3], 22, T.surface, T.red, 3);
    hz_well(BRK_CARD[0] + 28, BRK_CARD[1] + 24, 56, 56, 14, T.chip);
    icon(&IC_mola_30, BRK_CARD[0] + 41, BRK_CARD[1] + 37, T.red);
    ftext(&F_B28, BRK_CARD[0] + 98, BRK_CARD[1] + 34, "MOLA ZAMANI", T.fg);
    ftext(&F_B22, BRK_CARD[0] + 32, BRK_CARD[1] + 102, "S\xC3\xBCr\xC3\xBC\xC5\x9F g\xC3\xBCvenli\xC4\x9Fi i\xC3\xA7in k\xC4\xB1sa bir mola verin.", T.mute);
    tm_card(BRK_SNOOZE[0], BRK_SNOOZE[1], BRK_SNOOZE[2], BRK_SNOOZE[3], 14, T.accent, T.accent, 3);
    ftext_c(&F_B24, BRK_SNOOZE[0] + BRK_SNOOZE[2] / 2, BRK_SNOOZE[1] + 14, "30 DK ERTELE", T.on_accent);
    tm_card(BRK_RESET[0], BRK_RESET[1], BRK_RESET[2], BRK_RESET[3], 14, T.surface2, T.line, 3);
    ftext_c(&F_B24, BRK_RESET[0] + BRK_RESET[2] / 2, BRK_RESET[1] + 14, "SIFIRLA", T.fg);
}

#define NOTCH_W  ((g_cockpit_mola && g_tpms_enabled && g_cockpit_tpms) ? 316 : 192)
#define NOTCH_H  56
#define NOTCH_FR 16
#define NOTCH_X  (g_notch_cx - NOTCH_W / 2)

static int notch_clamp(int cx)
{
    int lo = NOTCH_W / 2 + NOTCH_FR, hi = CW - NOTCH_W / 2 - NOTCH_FR;
    if (cx < lo) cx = lo;
    if (cx > hi) cx = hi;
    return cx;
}

static void draw_carplay_notch(void)
{
    int show_tpms = (g_tpms_enabled && g_cockpit_tpms);
    /* TM Kokpit: iPhone X tarzi, saga/sola suruklenebilir, tiklayinca ana menuye doner */
    if (g_cockpit_mola || show_tpms) {
        const uint32_t BG = 0xFF07090Cu;
        int nw = NOTCH_W;
        int nx = g_notch_cx - nw / 2, xx, yy, side;
        if (nx < NOTCH_FR) nx = NOTCH_FR;
        if (nx + nw > CW - NOTCH_FR) nx = CW - NOTCH_FR - nw;
        rrect(nx, -24, nw, NOTCH_H + 24, 22, BG, BG, 0, 0);
        /* ust koselerde ters kavisler */
        for (side = 0; side < 2; side++) {
            int cx = side ? (nx + nw + NOTCH_FR) : (nx - NOTCH_FR);
            int cy = NOTCH_FR;
            int x0 = side ? (nx + nw) : (nx - NOTCH_FR);
            for (yy = 0; yy < NOTCH_FR; yy++) {
                for (xx = x0; xx < x0 + NOTCH_FR; xx++) {
                    long dx = (xx - cx) * 2 + 1, dy = (yy - cy) * 2 + 1;
                    long d2 = dx * dx + dy * dy, R2 = (long)(2 * NOTCH_FR) * (2 * NOTCH_FR);
                    if (d2 >= R2) {
                        int a = (d2 >= R2 + 4L * NOTCH_FR) ? 255 : (int)((d2 - R2) * 255 / (4L * NOTCH_FR));
                        px_blend(xx, yy, BG, a);
                    }
                }
            }
        }
        /* tutamak cizgisi */
        rrect(nx + nw / 2 - 24, NOTCH_H - 7, 48, 4, 2, g_nd_drag ? T.accent : 0xFF3A424Du, g_nd_drag ? T.accent : 0xFF3A424Du, 0, 0);
        if (g_cockpit_mola && show_tpms) {
            char b[16];
            if (BREAK_MINS[g_break_idx] > 0) snprintf(b, sizeof b, "%d dk", g_break_rem_min);
            else snprintf(b, sizeof b, "-- dk");
            icon(&IC_mola_30, nx + 18, 10, g_break_due ? T.red : T.accent);
            ftext(&F_B28, nx + 56, 11, b, g_break_due ? T.red : 0xFFFFFFFFu);
            icon(&IC_lastik_36, nx + 164, 7, T.accent);
            ftext(&F_B28, nx + 206, 11, "-- bar", 0xFFFFFFFFu);
        } else if (g_cockpit_mola) {
            char b[16];
            if (BREAK_MINS[g_break_idx] > 0) snprintf(b, sizeof b, "%d dk", g_break_rem_min);
            else snprintf(b, sizeof b, "-- dk");
            uint32_t mc = g_break_due ? T.red : 0xFFFFFFFFu;
            int tw = 30 + 10 + ftext_w(&F_B28, b);
            int sx = nx + nw / 2 - tw / 2;
            icon(&IC_mola_30, sx, 10, g_break_due ? T.red : T.accent);
            ftext(&F_B28, sx + 40, 11, b, mc);
        } else {
            int tw = 36 + 10 + ftext_w(&F_B28, "-- bar");
            int sx = nx + nw / 2 - tw / 2;
            icon(&IC_lastik_36, sx, 7, T.accent);
            ftext(&F_B28, sx + 46, 11, "-- bar", 0xFFFFFFFFu);
        }
    }
}

static int g_fb_on, g_fb_drag, g_fb_x0, g_fb_y0, g_fb_bx0, g_fb_by0;
static int g_fb_dirty, g_fb_old_x, g_fb_old_y;

static void fb_clamp(int *px, int *py)
{
    int x = *px, y = *py;
    int miny = NOTCH_H + FB_R + 8;
    if (x < FB_R + 6) x = FB_R + 6;
    if (x > CW - FB_R - 6) x = CW - FB_R - 6;
    if (y < miny) y = miny;
    if (y > CH - FB_R - 6) y = CH - FB_R - 6;
    *px = x; *py = y;
}

static void draw_carplay_float(void)
{
    if (!g_float_btn) return;
    fb_clamp(&g_fb_x, &g_fb_y);
    disc(g_fb_x, g_fb_y, FB_R, 0xFF0A0E16u, 0);
    disc(g_fb_x, g_fb_y, FB_R, g_fb_drag ? 0xFFFFFFFFu : T.accent, 3);
    icon(&IC_hedef_36, g_fb_x - 18, g_fb_y - 18, g_fb_drag ? T.accent : 0xFFFFFFFFu);
}

static void carplay_float_update(int old_x, int old_y)
{
    int x0 = (old_x < g_fb_x ? old_x : g_fb_x) - FB_R - 4;
    int x1 = (old_x > g_fb_x ? old_x : g_fb_x) + FB_R + 4;
    int y0 = (old_y < g_fb_y ? old_y : g_fb_y) - FB_R - 4;
    int y1 = (old_y > g_fb_y ? old_y : g_fb_y) + FB_R + 4;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 > CW) x1 = CW;
    if (y1 > CH) y1 = CH;
    rect(x0, y0, x1 - x0, y1 - y0, C_CLEAR);
    draw_carplay_float();
    flush_rect(x0, y0, x1 - x0, y1 - y0);
}

static void draw_carplay(void)
{
    rect(0, 0, CW, CH, C_CLEAR);
    draw_carplay_notch();
    draw_carplay_float();
}

/* Sadece eski ve yeni centik araligini temizleyip yeniden cizer + kismi flush */
static void carplay_notch_update(int old_cx)
{
    int nw = NOTCH_W;
    int ox = old_cx - nw / 2, nx = g_notch_cx - nw / 2;
    int x0, x1;
    if (ox < NOTCH_FR) ox = NOTCH_FR;
    if (ox + nw > CW - NOTCH_FR) ox = CW - NOTCH_FR - nw;
    if (nx < NOTCH_FR) nx = NOTCH_FR;
    if (nx + nw > CW - NOTCH_FR) nx = CW - NOTCH_FR - nw;
    x0 = (ox < nx ? ox : nx) - NOTCH_FR - 2;
    x1 = (ox > nx ? ox : nx) + nw + NOTCH_FR + 2;
    if (x0 < 0) x0 = 0;
    if (x1 > CW) x1 = CW;
    rect(x0, 0, x1 - x0, NOTCH_H + 4, C_CLEAR);
    draw_carplay_notch();
    flush_rect(x0, 0, x1 - x0, NOTCH_H + 4);
}

static void redraw(void)
{
    long t_a = now_ms();
    if (g_focus_mode) {
        rect(0, 0, CW, CH, 0xFF000000u);
        flush();
        dirty = 0;
        return;
    }
    if (mode == M_MENU) draw_menu();
    else if (mode == M_RIDEPLAY) draw_rideplay();
    else if (mode == M_SETTINGS) draw_settings();
    else if (mode == M_SUB) draw_sub();
    else if (mode == M_BRIGHT) draw_bright();
    else if (mode == M_BREAK_MODAL) draw_break_modal();
    else if (mode == M_CARPLAY) draw_carplay();
    else draw_splash();
    last_draw_ms = now_ms() - t_a;
    flush();
    L("FRAME mode=%d sub=%d draw=%ld flush=%ld ms", mode, g_sub, last_draw_ms, last_flush_ms);
    last_redraw = now_ms();
    dirty = 0;
}

/* ---------------------------------------------------------------- Dokunma Yoneticisi */
static void handle_touch(int st, int rx, int ry)
{
    int x, y;
    map_xy(rx, ry, &x, &y);
    lrx = rx; lry = ry; lx = x; ly = y; ltouch = (st != 0);
    if (rawlog_left > 0 || st != 2) L("TS st=%d raw=%d,%d map=%d,%d mode=%d", st, rx, ry, x, y, mode);

    if (g_focus_mode) {
        if (st == 1 && now_ms() - g_focus_enter_ms >= 1000) {
            g_focus_wake = 1;
            focus_mode_set(0);
        }
        return;
    }
    if (st == 0 && g_focus_wake) { g_focus_wake = 0; return; }

    if (mode == M_MENU) {
        int k, hit = -1;
        for (k = 0; k < H_N; k++)
            if (HR[k][2] > 0 && inrect(x, y, HR[k][0], HR[k][1], HR[k][2], HR[k][3])) hit = k;
        if (st == 1) { press = hit; g_press_ms = now_ms(); g_focus_hold_fired = 0; dirty = 1; }
        else if (st == 0) {
            int was = press;
            press = -1; dirty = 1;
            if (g_focus_hold_fired) { g_focus_hold_fired = 0; return; }
            if (hit >= 0 && hit == was) {
                L("HOME tap %d", hit);
                if (hit == H_CP || hit == H_ACT) {
                    if (g_link_connected && engine_ok) {
                        if (g_link_mode) start_androidauto();
                        else start_carplay();
                    } else {
                        mode = M_RIDEPLAY; dirty = 1;
                    }
                }
                else if (hit == H_BRI) {
                    int nb = ((g_bri / 10) % 10 + 1) * 10;
                    g_theme_mode = (nb < 50) ? 1 : 2;
                    apply_bri(nb);
                    apply_theme(1);
                    cfg_save();
                    show_bri_banner(g_bri);
                }
                else if (hit == H_MODE) {
                    g_theme_mode = (g_theme_mode + 1) % 3;
                    apply_theme(1); cfg_save();
                    show_toast("G\xC3\xB6r\xC3\xBCn\xC3\xBCm: %s", MODE_NAMES[g_theme_mode]);
                } else if (hit == H_FOCUS) {
                    show_toast(g_focus_enabled ? "Ekran\xC4\xB1 kapatmak i\xC3\xA7in 2 sn bas\xC4\xB1l\xC4\xB1 tutun" : "Odaklanma modu kapal\xC4\xB1");
                } else if (hit == H_MOLA) {
                    g_sub = SUB_BREAK; mode = M_SUB;
                } else if (hit == H_BADGE) {
                    if (g_tpms_enabled) {
                        g_sub = SUB_TPMS; mode = M_SUB;
                    } else {
                        g_theme_mode = (g_theme_mode + 1) % 3;
                        apply_theme(1); cfg_save();
                        show_toast("G\xC3\xB6r\xC3\xBCn\xC3\xBCm: %s", MODE_NAMES[g_theme_mode]);
                    }
                } else if (hit == H_SET) {
                    mode = M_SETTINGS;
                }
            }
        }
    } else if (mode == M_RIDEPLAY) {
        if (st == 1) {
            if (inrect(x, y, 24, 86, 394, 250)) { g_rp_hold = 0; g_rp_press_ms = now_ms(); g_rp_hold_fired = 0; dirty = 1; }
            else if (inrect(x, y, 436, 86, 394, 250)) { g_rp_hold = 1; g_rp_press_ms = now_ms(); g_rp_hold_fired = 0; dirty = 1; }
        } else if (st == 0) {
            int was = g_rp_hold;
            g_rp_hold = -1; dirty = 1;
            if (g_rp_hold_fired) { g_rp_hold_fired = 0; return; }
            if (inrect(x, y, ST_BACK_R[0], ST_BACK_R[1], ST_BACK_R[2], ST_BACK_R[3])) {
                mode = M_MENU; dirty = 1; return;
            }
            {
                int hit_m = inrect(x, y, 24, 86, 394, 250) ? 0 : (inrect(x, y, 436, 86, 394, 250) ? 1 : -1);
                if (hit_m >= 0 && hit_m == was) {
                    if (hit_m == g_link_mode && g_link_connected && engine_ok) {
                        if (g_link_mode) start_androidauto();
                        else start_carplay();
                    } else if (hit_m != g_link_mode) {
                        show_toast("Mod ge\xC3\xA7i\xC5\x9Fi i\xC3\xA7in 2 sn bas\xC4\xB1l\xC4\xB1 tutun");
                    } else {
                        show_toast("Ba\xC4\x9Flant\xC4\xB1 bekleniyor...");
                    }
                    return;
                }
            }
        }
    } else if (mode == M_SETTINGS) {
        if (st == 0) {
            int i;
            if (inrect(x, y, ST_BACK_R[0], ST_BACK_R[1], ST_BACK_R[2], ST_BACK_R[3])) {
                mode = M_MENU; dirty = 1; return;
            }
            for (i = 0; i < 3; i++) {
                if (inrect(x, y, ST_TAB_R[i][0], ST_TAB_R[i][1], ST_TAB_R[i][2], ST_TAB_R[i][3])) {
                    g_set_tab = i; dirty = 1; return;
                }
            }
            for (i = 0; i < 6; i++) {
                if (inrect(x, y, ST_TILE_R[i][0], ST_TILE_R[i][1], ST_TILE_R[i][2], ST_TILE_R[i][3])) {
                    if (g_set_tab == 0) {
                        if (i == 0) { g_dashsel = g_dash; g_ds_flow = 0; g_sub = SUB_DASHSEL; mode = M_SUB; }
                        else if (i == 1) { g_ds_flow = 0; g_sub = SUB_THEME; mode = M_SUB; }
                        else if (i == 2) { g_sub = SUB_NIGHT; mode = M_SUB; }
                        else if (i == 3) { g_sub = SUB_SHORTCUT; mode = M_SUB; }
                        else if (i == 4) { g_sub = SUB_COCKPIT; mode = M_SUB; }
                        else if (i == 5) { g_sub = SUB_FOCUS; mode = M_SUB; }
                    } else if (g_set_tab == 1) {
                        if (i == 0) { g_sub = SUB_BREAK; mode = M_SUB; }
                        else if (i == 1) { g_sub = SUB_TPMS; mode = M_SUB; }
                    } else {
                        if (i == 0) { g_sub = SUB_LANG; mode = M_SUB; }
                        else if (i == 1) { if (g_sm_on) sysmon_poll(); g_sub = SUB_INFO; mode = M_SUB; }
                        else if (i == 2) { g_sub = SUB_UPDATE; mode = M_SUB; }
                        else if (i == 3) { g_sub = SUB_SDFMT; mode = M_SUB; }
                        else if (i == 4) { g_sub = SUB_RESET; mode = M_SUB; }
                    }
                    dirty = 1;
                    return;
                }
            }
        }
    } else if (mode == M_SUB) {
        if (st == 0) {
            int i;
            if (inrect(x, y, ST_BACK_R[0], ST_BACK_R[1], ST_BACK_R[2], ST_BACK_R[3])) {
                if (g_sub == SUB_WOTA) {
                    if (g_wota_st == WOTA_ST_DL || g_wota_st == WOTA_ST_FLASH) return;
                    if (g_wota_st == WOTA_ST_KB) { g_wota_st = WOTA_ST_LIST; dirty = 1; return; }
                    wota_restore_ap();
                    g_sub = SUB_UPDATE;
                } else if (g_sub == SUB_THEME && g_ds_flow) { g_ds_flow = 0; g_sub = SUB_DASHSEL; }
                else { g_sub = SUB_NONE; mode = M_SETTINGS; }
                dirty = 1; return;
            }
            if (g_sub == SUB_DASHSEL) {
                if (inrect(x, y, 16, 168, 84, 116)) { g_dashsel = (g_dashsel + M535_DASH_CNT - 1) % M535_DASH_CNT; dirty = 1; }
                else if (inrect(x, y, 754, 168, 84, 116)) { g_dashsel = (g_dashsel + 1) % M535_DASH_CNT; dirty = 1; }
                else if (inrect(x, y, 590, 390, 240, 70)) {
                    g_dash = g_dashsel; cfg_save();
                    g_ds_flow = 1; g_sub = SUB_THEME; dirty = 1;
                } else if (inrect(x, y, 108, 84, 638, 290)) {
                    g_dash = g_dashsel; cfg_save();
                    show_toast("Tema: %s", DASH_NAMES[g_dash]);
                }
            } else if (g_sub == SUB_THEME) {
                for (i = 0; i < 12; i++) {
                    int col = i % 6, row = i / 6;
                    if (inrect(x, y, 24 + col * 136, 108 + row * 82, 126, 72)) {
                        g_theme_color = i; apply_theme(0); cfg_save(); return;
                    }
                }
                for (i = 0; i < 3; i++) {
                    if (inrect(x, y, 24 + i * 204, 314, 192, 136)) {
                        g_theme_mode = i; apply_theme(1); cfg_save(); return;
                    }
                }
                if (inrect(x, y, 646, 376, 184, 74)) {
                    g_sub = SUB_NONE; g_ds_flow = 0; mode = M_SETTINGS;
                    show_toast("Tema kaydedildi");
                }
            } else if (g_sub == SUB_NIGHT) {
                if (inrect(x, y, 614, 108, 88, 60)) { g_night_start = (g_night_start + 1440 - 10) % 1440; apply_theme(1); cfg_save(); }
                else if (inrect(x, y, 720, 108, 88, 60)) { g_night_start = (g_night_start + 10) % 1440; apply_theme(1); cfg_save(); }
                else if (inrect(x, y, 614, 240, 88, 60)) { g_night_end = (g_night_end + 1440 - 10) % 1440; apply_theme(1); cfg_save(); }
                else if (inrect(x, y, 720, 240, 88, 60)) { g_night_end = (g_night_end + 10) % 1440; apply_theme(1); cfg_save(); }
                else if (inrect(x, y, 614, 372, 88, 60)) { if (g_night_bri > 10) g_night_bri -= 10; apply_theme(1); cfg_save(); }
                else if (inrect(x, y, 720, 372, 88, 60)) { if (g_night_bri < 100) g_night_bri += 10; apply_theme(1); cfg_save(); }
            } else if (g_sub == SUB_SHORTCUT) {
                if (inrect(x, y, 304, 82, 254, 180)) { g_float_btn = 1; cfg_save(); dirty = 1; }
                else if (inrect(x, y, 576, 82, 254, 180)) { g_float_btn = 0; cfg_save(); dirty = 1; }
            } else if (g_sub == SUB_FOCUS) {
                if (inrect(x, y, 304, 82, 254, 160)) { g_focus_enabled = 1; cfg_save(); dirty = 1; }
                else if (inrect(x, y, 576, 82, 254, 160)) { g_focus_enabled = 0; cfg_save(); dirty = 1; }
                else if (inrect(x, y, 304, 266, 526, 72)) { g_focus_wake = 0; focus_mode_set(1); }
            } else if (g_sub == SUB_COCKPIT) {
                if (inrect(x, y, 304, 82, 166, 108)) { g_cockpit_mola = 1; cfg_save(); dirty = 1; }
                else if (inrect(x, y, 484, 82, 166, 108)) { g_cockpit_mola = 0; g_cockpit_tpms = 0; cfg_save(); dirty = 1; }
                else if (inrect(x, y, 664, 82, 166, 108)) { g_notch_cx = CW / 2; cfg_save(); dirty = 1; }
                else if (g_tpms_enabled && inrect(x, y, 304, 202, 256, 54)) { g_cockpit_mola = !g_cockpit_mola; cfg_save(); dirty = 1; }
                else if (g_tpms_enabled && inrect(x, y, 574, 202, 256, 54)) { g_cockpit_tpms = !g_cockpit_tpms; cfg_save(); dirty = 1; }
            } else if (g_sub == SUB_TPMS) {
                if (inrect(x, y, 304, 82, 254, 160)) { g_tpms_enabled = 1; cfg_save(); dirty = 1; }
                else if (inrect(x, y, 576, 82, 254, 160)) { g_tpms_enabled = 0; cfg_save(); dirty = 1; }
            } else if (g_sub == SUB_BREAK) {
                for (i = 0; i < 6; i++) {
                    int col = i % 2, row = i / 2;
                    if (inrect(x, y, 304 + col * 272, 82 + row * 128, 254, 114)) {
                        g_break_idx = i; break_reset(BREAK_MINS[i]); cfg_save(); dirty = 1; break;
                    }
                }
            } else if (g_sub == SUB_LANG) {
                for (i = 0; i < 12; i++) {
                    int col = i % 3, row = i / 3;
                    if (inrect(x, y, 304 + col * 178, 82 + row * 94, 166, 82)) {
                        g_lang = i; cfg_save(); dirty = 1; break;
                    }
                }
            } else if (g_sub == SUB_INFO) {
                if (inrect(x, y, 24, 386, 260, 72)) {
                    g_sm_on = !g_sm_on;
                    if (g_sm_on) sysmon_poll();
                    dirty = 1;
                }
            } else if (g_sub == SUB_UPDATE) {
                if (inrect(x, y, 304, 274, 526, 84)) {
                    g_sub = SUB_WOTA;
                    wota_start_thread(wota_scan_thread);
                    dirty = 1;
                } else if (inrect(x, y, 304, 82, 526, 174) && access("/mnt/extsd/usr.upgrade", F_OK) == 0) {
                    if (wota_flash_mtd4("/mnt/extsd/usr.upgrade") == 0) {
                        sync();
                        reboot(RB_AUTOBOOT);
                    } else {
                        show_toast("SD g\xC3\xBCncelleme hatas\xC4\xB1");
                    }
                }
            } else if (g_sub == SUB_WOTA) {
                wota_touch(x, y);
            } else if (g_sub == SUB_SDFMT) {
                if (inrect(x, y, 304, 286, 526, 72)) {
                    const char *dev = (access("/dev/mmcblk0p1", F_OK) == 0) ? "/dev/mmcblk0p1" :
                                      ((access("/dev/mmcblk0", F_OK) == 0) ? "/dev/mmcblk0" : NULL);
                    if (!dev) {
                        show_toast("SD kart tak\xC4\xB1l\xC4\xB1 de\xC4\x9Fil!");
                    } else {
                        char cmd[320];
                        int rc, bfd, ok = 0, leftover = 0;
                        FILE *tf;
                        DIR *dd;
                        struct dirent *de;
                        show_toast("SD kart bi\xC3\xA7imlendiriliyor...");
                        redraw();
                        sync();
                        system("umount /mnt/extsd >/dev/null 2>&1; umount -f /mnt/extsd >/dev/null 2>&1; umount -l /mnt/extsd >/dev/null 2>&1; umount -f /dev/mmcblk0p1 >/dev/null 2>&1; umount -f /dev/mmcblk0 >/dev/null 2>&1");
                        usleep(300000);
                        /* Ilk 4 MB sifirla (eski FAT/exFAT/NTFS tablosunu kesin siler) */
                        snprintf(cmd, sizeof cmd, "dd if=/dev/zero of=%s bs=65536 count=64 conv=fsync >/tmp/sdfmt.log 2>&1", dev);
                        system(cmd);
                        /* Stok Allwinner FAT32 araci: /usr/sbin/newfs_msdos */
                        if (access("/usr/sbin/newfs_msdos", X_OK) == 0) {
                            snprintf(cmd, sizeof cmd, "/usr/sbin/newfs_msdos -F 32 -n 2 -O allwinner -L TRIPMATE %s >>/tmp/sdfmt.log 2>&1", dev);
                        } else {
                            snprintf(cmd, sizeof cmd, "/sbin/mkfs.vfat -n TRIPMATE %s >>/tmp/sdfmt.log 2>&1", dev);
                        }
                        rc = system(cmd);
                        sync();
                        bfd = open(dev, O_RDONLY);
                        if (bfd >= 0) { ioctl(bfd, 0x1261u /* BLKFLSBUF */, 0); close(bfd); }
                        mkdir("/mnt/extsd", 0755);
                        snprintf(cmd, sizeof cmd, "mount -t vfat %s /mnt/extsd >>/tmp/sdfmt.log 2>&1", dev);
                        if (rc == 0 && system(cmd) == 0) {
                            /* Gercekten bos mu ve yazilabiliyor mu dogrula */
                            dd = opendir("/mnt/extsd");
                            if (dd) {
                                while ((de = readdir(dd)) != NULL) {
                                    if (strcmp(de->d_name, ".") != 0 && strcmp(de->d_name, "..") != 0 &&
                                        strcmp(de->d_name, "System Volume Information") != 0)
                                        leftover++;
                                }
                                closedir(dd);
                            }
                            if (leftover == 0) {
                                tf = fopen("/mnt/extsd/.tm_fmt_ok", "we");
                                if (tf) { fputs("OK\n", tf); fflush(tf); fsync(fileno(tf)); fclose(tf); unlink("/mnt/extsd/.tm_fmt_ok"); ok = 1; }
                                sync();
                            }
                        }
                        L("SDFMT dev=%s rc=%d leftover=%d ok=%d", dev, rc, leftover, ok);
                        show_toast(ok ? "SD kart FAT32 bi\xC3\xA7imlendirildi" : "SD bi\xC3\xA7imlendirme hatas\xC4\xB1");
                    }
                    dirty = 1;
                }
            } else if (g_sub == SUB_RESET) {
                if (inrect(x, y, 304, 286, 526, 72)) {
                    cfg_defaults();
                    apply_theme(1);
                    apply_bri(g_bri);
                    break_reset(BREAK_MINS[g_break_idx]);
                    cfg_save();
                    g_sub = SUB_NONE; mode = M_SETTINGS;
                    show_toast("Fabrika ayarlar\xC4\xB1na d\xC3\xB6n\xC3\xBCld\xC3\xBC");
                }
            }
        }
    } else if (mode == M_BRIGHT) {
        if (st == 1 || st == 2 || st == 0) {
            int bx = BRI_CARD[0] + 40, by = BRI_CARD[1] + 98, bw = 54, gap = 6;
            if (inrect(x, y, bx, by - 10, 10 * (bw + gap), 86)) {
                int idx = (x - bx) / (bw + gap);
                if (idx < 0) idx = 0;
                if (idx > 9) idx = 9;
                apply_bri((idx + 1) * 10);
                return;
            }
            if (st == 0 && (inrect(x, y, BRI_OK[0], BRI_OK[1], BRI_OK[2], BRI_OK[3]) ||
                            !inrect(x, y, BRI_CARD[0], BRI_CARD[1], BRI_CARD[2], BRI_CARD[3]))) {
                mode = prev_mode; dirty = 1;
            }
        }
    } else if (mode == M_BREAK_MODAL) {
        if (st == 0) {
            if (inrect(x, y, BRK_SNOOZE[0], BRK_SNOOZE[1], BRK_SNOOZE[2], BRK_SNOOZE[3])) {
                break_reset(30); mode = prev_mode; dirty = 1;
                show_toast("Mola 30 dk ertelendi");
            } else if (inrect(x, y, BRK_RESET[0], BRK_RESET[1], BRK_RESET[2], BRK_RESET[3])) {
                break_reset(BREAK_MINS[g_break_idx]); mode = prev_mode; dirty = 1;
                show_toast("Mola s\xC4\xB1" "f\xC4\xB1rland\xC4\xB1");
            }
        }
    } else if (mode == M_CARPLAY) {
        char b[96];
        if (g_cockpit_mola || (g_tpms_enabled && g_cockpit_tpms)) {
            if (st == 1 && y <= NOTCH_H + 14 && x >= NOTCH_X - 10 && x <= NOTCH_X + NOTCH_W + 10) {
                g_nd_on = 1; g_nd_drag = 0; g_nd_x0 = x; g_nd_cx0 = g_notch_cx;
                return;
            }
            if (g_nd_on) {
                if (st == 2) {
                    int dx = x - g_nd_x0;
                    if (!g_nd_drag && (dx > 14 || dx < -14)) g_nd_drag = 1;
                    if (g_nd_drag) {
                        int n = notch_clamp(g_nd_cx0 + dx);
                        if (n != g_notch_cx) {
                            if (!g_nd_dirty) g_nd_old_cx = g_notch_cx;
                            g_notch_cx = n;
                            g_nd_dirty = 1;
                        }
                    }
                    return;
                }
                if (st == 0) {
                    int was_drag = g_nd_drag;
                    g_nd_on = 0; g_nd_drag = 0;
                    if (was_drag) {
                        cfg_save();
                        if (!g_nd_dirty) g_nd_old_cx = g_notch_cx;
                        g_nd_dirty = 1;
                    }
                    else { stop_carplay(); }
                    return;
                }
            }
        }
        if (g_float_btn) {
            int fdx = x - g_fb_x, fdy = y - g_fb_y;
            if (st == 1 && fdx * fdx + fdy * fdy <= (FB_R + 10) * (FB_R + 10)) {
                g_fb_on = 1; g_fb_drag = 0;
                g_fb_x0 = x; g_fb_y0 = y;
                g_fb_bx0 = g_fb_x; g_fb_by0 = g_fb_y;
                return;
            }
            if (g_fb_on) {
                if (st == 2) {
                    int dx = x - g_fb_x0, dy = y - g_fb_y0;
                    if (!g_fb_drag && (dx > 12 || dx < -12 || dy > 12 || dy < -12)) g_fb_drag = 1;
                    if (g_fb_drag) {
                        int nx = g_fb_bx0 + dx, ny = g_fb_by0 + dy;
                        fb_clamp(&nx, &ny);
                        if (nx != g_fb_x || ny != g_fb_y) {
                            if (!g_fb_dirty) { g_fb_old_x = g_fb_x; g_fb_old_y = g_fb_y; }
                            g_fb_x = nx; g_fb_y = ny;
                            g_fb_dirty = 1;
                        }
                    }
                    return;
                }
                if (st == 0) {
                    int was_drag = g_fb_drag;
                    g_fb_on = 0; g_fb_drag = 0;
                    if (was_drag) {
                        cfg_save();
                        if (!g_fb_dirty) { g_fb_old_x = g_fb_x; g_fb_old_y = g_fb_y; }
                        g_fb_dirty = 1;
                    } else {
                        stop_carplay();
                    }
                    return;
                }
            }
        }
        snprintf(b, sizeof b, "{\"cmd\":53,\"ret\":2,\"st\":%d,\"x\":%d,\"y\":%d}", st, x, y);
        ucmd(b, 0, NULL, 0);
    }
}
