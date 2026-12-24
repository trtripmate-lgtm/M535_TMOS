/* ==========================================================================
 * tm_settings.inc — M535 Yeni 5 Sekmeli Ayarlar Menusu (Baloncuk Cerceve)
 *   Sol ray (x=0..192): Ana ekran geri kapsulu + 5 sekme (Gorunum, Isik, Surus, CarPlay, Sistem)
 *   Sag baloncuk (x=192..842, y=12..468): hy_settings_bubble_5() + hy_fillet() ile aktif sekmeye
 *   kesintisiz bagli cerceve icinde yeni modern sekme ici ayar tasarimlari.
 * ========================================================================== */
#ifndef TM_SETTINGS_INC
#define TM_SETTINGS_INC

static void redraw(void);

enum {
    PG_NONE = 0,
    PG_LANG,
    PG_UPD,
    PG_INFO,
    PG_SD,
    PG_RST
};

static int g_set_pg = PG_NONE;

/* 5 sekme koordinatlari (sol ray) */
static const int ST5_BACK_R[4] = { 14, 14, 166, 52 };
static const int ST5_TAB_Y[5]  = { 76, 154, 232, 310, 388 };
#define ST5_TAB_X 14
#define ST5_TAB_W 172
#define ST5_TAB_H 68

/* Preview onbellek anahtari (Gereksiz yeniden cizimi onler) */
static int g_prev_valid = 0;
static int g_prev_key[11];

/* Mini CarPlay centik surukleme durumu */
static int g_cp_drag = 0;
static int g_cp_drag_x0 = 0;
static int g_cp_drag_cx0 = 0;

/* Ortak cizim yardimcilari */
static uint32_t st5_btn_bg(void)  { return T.night ? 0xFF1F2630u : 0xFFD9DEE5u; }
static uint32_t st5_rail_bg(void) { return T.night ? 0xFF2B3340u : 0xFFC2C9D2u; }

static void ftext_fit(const ui_font_t *f, int x, int y, int w, const char *s, uint32_t col, int center)
{
    static const ui_font_t * const FCHAIN[5] = { &F_B28, &F_B24, &F_B22, &F_B18, &F_B14 };
    const ui_font_t *cf = f;
    int i, idx = 4, tw;
    for (i = 0; i < 5; i++) {
        if (FCHAIN[i] == f) { idx = i; break; }
    }
    while (idx < 4 && ftext_w(cf, s) > w) {
        idx++;
        cf = FCHAIN[idx];
    }
    tw = ftext_w(cf, s);
    if (center) ftext(cf, x + (w - tw) / 2, y + (f->size - cf->size) / 2, s, col);
    else ftext(cf, x, y + (f->size - cf->size) / 2, s, col);
}

static void st5_btn(int x, int y, int w, int h, const char *lbl, int sel, const ui_font_t *fn)
{
    uint32_t bg = sel ? T.accent : st5_btn_bg();
    uint32_t fg = sel ? T.on_accent : T.fg;
    rrect(x, y, w, h, 12, bg, bg, 0, 0);
    ftext_fit(fn ? fn : &F_B22, x + 8, y + (h - (fn ? fn->size : F_B22.size)) / 2 - 1, w - 16, lbl, fg, 1);
}

static void st5_disc(int cx, int cy, int r, uint32_t col)
{
    int x, y;
    for (y = cy - r - 1; y <= cy + r + 1; y++) {
        if (y < 0 || y >= CH) continue;
        for (x = cx - r - 1; x <= cx + r + 1; x++) {
            float d, a;
            if (x < 0 || x >= CW) continue;
            d = sqrtf((float)((x - cx) * (x - cx) + (y - cy) * (y - cy)));
            a = (float)r + 0.5f - d;
            if (a > 0.0f) px_blend(x, y, col, (int)((a > 1.0f ? 1.0f : a) * 255.0f));
        }
    }
}

static void st5_ring(int cx, int cy, int r, int thick, uint32_t col)
{
    int x, y;
    float r_in = (float)(r - thick), r_out = (float)r;
    for (y = cy - r - 1; y <= cy + r + 1; y++) {
        if (y < 0 || y >= CH) continue;
        for (x = cx - r - 1; x <= cx + r + 1; x++) {
            float d, a;
            if (x < 0 || x >= CW) continue;
            d = sqrtf((float)((x - cx) * (x - cx) + (y - cy) * (y - cy)));
            if (d < r_in - 1.0f || d > r_out + 1.0f) continue;
            a = fminf(d - r_in + 0.5f, r_out - d + 0.5f);
            if (a > 0.0f) px_blend(x, y, col, (int)((a > 1.0f ? 1.0f : a) * 255.0f));
        }
    }
}

static void st5_line(int x0, int y0, int x1, int y1, uint32_t col, int w)
{
    int dx = x1 - x0, dy = y1 - y0;
    int steps = abs(dx) > abs(dy) ? abs(dx) : abs(dy);
    int i, r = w / 2;
    if (steps <= 0) { st5_disc(x0, y0, r, col); return; }
    for (i = 0; i <= steps; i++) {
        int px = x0 + dx * i / steps;
        int py = y0 + dy * i / steps;
        st5_disc(px, py, r, col);
    }
}

static void st5_switch(int x, int y, int on)
{
    uint32_t bg = on ? T.accent : st5_rail_bg();
    uint32_t knob = on ? T.on_accent : T.mute;
    int kx = on ? (x + 84 - 5 - 18) : (x + 5 + 18);
    rrect(x, y, 84, 46, 23, bg, bg, 0, 0);
    st5_disc(kx, y + 23, 18, knob);
}

/* M669 tarzinda aktif sol sekme ile sag baloncugu birlestiren 5-sekmeli cerceve */
static void hy_settings_bubble_5(int sel)
{
    int ry = ST5_TAB_Y[sel];
    uint32_t bc = tm_mix(T.accent, T.bg, 62);
    uint32_t fc = hz_shade(T.surface, T.night ? -5 : -6);
    int ya = ry - 6, yh = ST5_TAB_H + 12, yb = ya + yh;

    /* Dis cerceve (sag panel + aktif sekme koprusu) */
    rrect(192, 12, 650, 456, 20, bc, bc, 0, 0);
    rrect(12, ya, 188, yh, 20, bc, bc, 0, 0);
    rect(170, ya, 30, yh, bc);

    /* Ic dolgu */
    rrect(195, 15, 644, 450, 17, fc, fc, 0, 0);
    rrect(15, ya + 3, 186, yh - 6, 17, fc, fc, 0, 0);
    rect(170, ya + 3, 32, yh - 6, fc);

    /* Ic bukey kose yaylari (3x3 yumusatmalı) */
    if (ya > 26)  hy_fillet(178, ya - 14, 178, ya - 14, fc, bc);
    if (yb < 452) hy_fillet(178, yb - 3, 178, yb + 14, fc, bc);
}

static void st5_draw_sd_format_now(void)
{
    const char *dev = (access("/dev/mmcblk0p1", F_OK) == 0) ? "/dev/mmcblk0p1" :
                      ((access("/dev/mmcblk0", F_OK) == 0) ? "/dev/mmcblk0" : NULL);
    if (!dev) {
        show_toast(TR("SD kart tak\xC4\xB1l\xC4\xB1 de\xC4\x9Fil!"));
        return;
    }
    char cmd[320];
    int rc, bfd, ok = 0, leftover = 0;
    FILE *tf;
    DIR *dd;
    struct dirent *de;
    show_toast(TR("SD kart bi\xC3\xA7imlendiriliyor..."));
    redraw();
    sync();
    system("umount /mnt/extsd >/dev/null 2>&1; umount -f /mnt/extsd >/dev/null 2>&1; umount -l /mnt/extsd >/dev/null 2>&1; umount -f /dev/mmcblk0p1 >/dev/null 2>&1; umount -f /dev/mmcblk0 >/dev/null 2>&1");
    usleep(300000);
    snprintf(cmd, sizeof cmd, "dd if=/dev/zero of=%s bs=65536 count=64 conv=fsync >/tmp/sdfmt.log 2>&1", dev);
    system(cmd);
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
    show_toast(ok ? TR("SD kart FAT32 bi\xC3\xA7imlendirildi") : TR("SD bi\xC3\xA7imlendirme hatas\xC4\xB1"));
}

/* ---------------------------------------------------------------- Tab 0: Gorunum */
static void st5_draw_gorunum(void)
{
    int i, x, y;
    int px0 = 212, py0 = 28, pw = 356, ph = 200;

    /* Onizleme g_prev_buf'tan kopyalanir (yalniz degisince uretilir) */
    rrect(px0 - 2, py0 - 2, pw + 4, ph + 4, 12, st5_rail_bg(), st5_rail_bg(), 0, 0);
    if (g_prev_buf) {
        for (y = 0; y < ph; y++) {
            int sy = (y * PREV_H) / ph;
            const uint32_t *src = g_prev_buf + (size_t)sy * PREV_W;
            uint32_t *dst = cv + (size_t)(py0 + y) * CW + px0;
            for (x = 0; x < pw; x++) dst[x] = src[(x * PREV_W) / pw];
        }
    }

    /* 12 Renk dairesi (4x3) */
    for (i = 0; i < 12; i++) {
        int cx = 588 + (i % 4) * 58 + 26;
        int cy = 28 + (i / 4) * 68 + 30;
        if (i == g_theme_color) st5_disc(cx, cy, 24, T.fg);
        if (i == g_theme_color) st5_disc(cx, cy, 21, hz_shade(T.surface, T.night ? -5 : -6));
        st5_disc(cx, cy, 18, THEME_SWATCH[i]);
    }

    /* Tema aciklamasi + sagda aktif renk adi */
    ftext_fit(&F_B18, 212, 236, 480, TR(DASH_DESC[g_dash]), T.mute, 0);
    ftext(&F_B18, 822 - ftext_w(&F_B18, TR(THEME_NAMES[g_theme_color])), 236, TR(THEME_NAMES[g_theme_color]), T.accent_text);

    /* Tema dugmeleri (5x3) */
    for (i = 0; i < M535_DASH_CNT; i++) {
        if (!dash_ok(i)) continue;
        int bx = 212 + (i % 5) * 124;
        int by = 266 + (i / 5) * 62;
        st5_btn(bx, by, 115, 54, TR(DASH_NAMES[i]), i == g_dash, &F_B18);
    }
}

/* ---------------------------------------------------------------- Tab 1: Isik */
static float st5_sky_y(float m) { return 28.0f + 46.0f - 31.0f * sinf((m - 360.0f) / 1440.0f * 6.2831853f); }

static void st5_draw_isik(void)
{
    static const char * const MODES[4] = {
        "G\xC3\xBCne\xC5\x9F" "e g\xC3\xB6re", "Saate g\xC3\xB6re", "Hep g\xC3\xBCnd\xC3\xBCz", "Hep gece"
    };
    int bx = 212, by = 28, bw = 610, bh = 122;
    int ns = g_night_start, ne = g_night_end;
    int cur_mode = (g_theme_mode == 2) ? 2 : ((g_theme_mode == 1) ? 3 : (g_night_solar ? 0 : 1));
    int x, y, i;
    time_t tt = time(NULL);
    struct tm *lt = localtime(&tt);
    int cm = lt ? (lt->tm_hour * 60 + lt->tm_min) : 720;
    int n_now = night_now();
    char b[64];

    night_bounds(&ns, &ne);

    /* Gun / Gece bandi */
    rrect(bx, by, bw, bh, 14, 0xFF111B30u, 0xFF111B30u, 0, 0);
    if (cur_mode == 2) {
        rrect(bx, by, bw, bh, 14, 0xFF2F74A8u, 0xFF2F74A8u, 0, 0);
    } else if (cur_mode == 0 || cur_mode == 1) {
        int x_sr = bx + ne * bw / 1440;
        int x_ss = bx + ns * bw / 1440;
        if (ne < ns) {
            rect(x_sr, by, x_ss - x_sr, bh, 0xFF2F74A8u);
        } else {
            rect(bx, by, x_ss - bx, bh, 0xFF2F74A8u);
            rect(x_sr, by, bx + bw - x_sr, bh, 0xFF2F74A8u);
        }
    }
    /* Gunes egrisi */
    for (x = 0; x < bw; x++) {
        float yc = st5_sky_y((float)x * 1440.0f / (float)bw);
        for (y = (int)yc - 2; y <= (int)yc + 2; y++) {
            float k = 1.8f - fabsf((float)y + 0.5f - yc);
            if (k > 0.0f && y >= by && y < by + bh)
                px_blend(bx + x, y, 0xFFFFFFFFu, (int)(92.0f * (k > 1.0f ? 1.0f : k)));
        }
    }
    /* Simdiki saat cizgisi + gunes/ay dairesi */
    {
        int sx = bx + cm * bw / 1440;
        int sy = (int)st5_sky_y((float)cm);
        rect(sx - 1, by + 2, 2, bh - 4, 0xFFFFFFFFu);
        st5_disc(sx, sy, 13, n_now ? 0xFFDFE6F2u : 0xFFFFD35Cu);
    }
    /* Gunduz / Gece etiketleri */
    if (cur_mode == 0 || cur_mode == 1) {
        int x_sr = bx + ne * bw / 1440;
        int x_ss = bx + ns * bw / 1440;
        snprintf(b, sizeof b, "%s %02d:%02d", TR("G\xC3\xBCnd\xC3\xBCz"), ne / 60, ne % 60);
        int tw = ftext_w(&F_B18, b);
        int tx = x_sr - tw / 2; if (tx < bx + 8) tx = bx + 8; if (tx + tw > bx + bw - 8) tx = bx + bw - 8 - tw;
        ftext(&F_B18, tx, by + bh - 26, b, 0xFFFFFFFFu);

        snprintf(b, sizeof b, "%s %02d:%02d", TR("Gece"), ns / 60, ns % 60);
        tw = ftext_w(&F_B18, b);
        tx = x_ss - tw / 2; if (tx < bx + 8) tx = bx + 8; if (tx + tw > bx + bw - 8) tx = bx + bw - 8 - tw;
        ftext(&F_B18, tx, by + bh - 26, b, 0xFFFFFFFFu);
    }

    /* 4 Mod secenegi */
    for (i = 0; i < 4; i++) {
        st5_btn(212 + i * 155, 162, 145, 58, TR(MODES[i]), i == cur_mode, &F_B22);
    }

    /* Alt baglam satiri */
    if (cur_mode == 0) {
        int ah = abs(g_tz_half);
        ftext(&F_B22, 212, 240, TR("Saat dilimi"), T.fg);
        snprintf(b, sizeof b, "UTC%c%02d:%02d", g_tz_half < 0 ? '-' : '+', ah / 2, (ah & 1) ? 30 : 0);
        ftext(&F_B24, 430, 248, b, T.accent_text);
        ftext(&F_B18, 212, 268, TR("30 dk ad\xC4\xB1mla ayarlan\xC4\xB1r"), T.mute);
        st5_btn(702, 236, 56, 56, "-", 0, &F_B28);
        st5_btn(766, 236, 56, 56, "+", 0, &F_B28);
    } else if (cur_mode == 1) {
        ftext(&F_B18, 212, 236, TR("Gece ba\xC5\x9Flar"), T.mute);
        snprintf(b, sizeof b, "%02d:%02d", g_night_start / 60, g_night_start % 60);
        ftext(&F_B24, 212, 260, b, T.fg);
        st5_btn(364, 236, 56, 56, "-", 0, &F_B28);
        st5_btn(428, 236, 56, 56, "+", 0, &F_B28);

        ftext(&F_B18, 530, 236, TR("Gece biter"), T.mute);
        snprintf(b, sizeof b, "%02d:%02d", g_night_end / 60, g_night_end % 60);
        ftext(&F_B24, 530, 260, b, T.fg);
        st5_btn(702, 236, 56, 56, "-", 0, &F_B28);
        st5_btn(766, 236, 56, 56, "+", 0, &F_B28);
    } else {
        ftext(&F_B22, 212, 250, cur_mode == 2 ? TR("Ekran her zaman g\xC3\xBCnd\xC3\xBCz g\xC3\xB6r\xC3\xBCn\xC3\xBCm\xC3\xBCnde") : TR("Ekran her zaman gece g\xC3\xB6r\xC3\xBCn\xC3\xBCm\xC3\xBCnde"), T.mute);
    }

    /* Gunduz / Gece parlaklik cubuklari */
    for (i = 0; i < 2; i++) {
        int row_y = (i == 0) ? 314 : 386;
        int is_n = (i == 1);
        int val = is_n ? g_night_bri : g_bri;
        int active = (n_now == is_n);
        uint32_t fc = active ? T.accent : mix(st5_rail_bg(), T.accent, 115);
        int seg;
        ftext(&F_B22, 212, row_y + 4, is_n ? TR("Gece \xC4\xB1\xC5\x9F\xC4\xB1\xC4\x9F\xC4\xB1") : TR("G\xC3\xBCnd\xC3\xBCz \xC4\xB1\xC5\x9F\xC4\xB1\xC4\x9F\xC4\xB1"), T.fg);
        snprintf(b, sizeof b, TR("%%%d%s"), val, active ? TR(" \xC2\xB7 aktif") : "");
        ftext(&F_B18, 212, row_y + 32, b, active ? T.accent_text : T.mute);
        st5_btn(370, row_y, 56, 56, "-", 0, &F_B28);
        for (seg = 0; seg < 10; seg++) {
            int filled = ((seg + 1) * 10 <= val);
            rrect(436 + seg * 32, row_y + 5, 28, 46, 7, filled ? fc : st5_rail_bg(), filled ? fc : st5_rail_bg(), 0, 0);
        }
        st5_btn(764, row_y, 56, 56, "+", 0, &F_B28);
    }
}

/* ---------------------------------------------------------------- Tab 2: Surus */
static float st5_road_y(float x) { return 90.0f + 38.0f + 14.0f * sinf(x / 62.0f); }

static void st5_draw_surus(void)
{
    int i, x, y, mx = 0;
    int toplam = BREAK_MINS[g_break_idx];
    char b[64];

    if (toplam > 0) {
        snprintf(b, sizeof b, TR("%d dk %s"), g_break_rem_min, TR("sonra mola"));
        ftext(&F_B28, 212, 26, b, T.fg);
        snprintf(b, sizeof b, TR("Her %d dk bir hat\xC4\xB1rlat\xC4\xB1r"), toplam);
        ftext(&F_B18, 212, 60, b, T.mute);
        st5_btn(676, 26, 146, 54, TR("Ba\xC5\x9Ftan say"), 0, &F_B22);
        mx = 48 + (int)((float)g_break_idx * 102.0f * (float)(toplam - g_break_rem_min) / (float)toplam);
        if (mx < 48) mx = 48;
        if (mx > 590) mx = 590;
    } else {
        ftext(&F_B28, 212, 26, TR("Mola hat\xC4\xB1rlat\xC4\xB1" "c\xC4\xB1 kapal\xC4\xB1"), T.fg);
        ftext(&F_B18, 212, 60, TR("S\xC3\xBCr\xC3\xBC\xC5\x9F" " s\xC3\xBCresini a\xC5\x9F" "a\xC4\x9F\xC4\xB1" "dan se\xC3\xA7"), T.mute);
    }

    /* Kivrımli mola yolu */
    for (x = 0; x < 610; x++) {
        float yc = st5_road_y((float)x);
        float s = 14.0f / 62.0f * cosf((float)x / 62.0f);
        float n = 1.0f / sqrtf(1.0f + s * s);
        uint32_t col = (toplam > 0 && x < mx) ? T.accent : st5_rail_bg();
        for (y = (int)yc - 17; y <= (int)yc + 17; y++) {
            float k = 15.0f - fabsf((float)y + 0.5f - yc) * n;
            if (k > 0.0f) px_blend(212 + x, y, col, (int)(255.0f * (k > 1.0f ? 1.0f : k)));
        }
        if ((x % 24) < 12) {
            for (y = (int)yc - 1; y <= (int)yc + 1; y++)
                px_blend(212 + x, y, T.fg, 170);
        }
    }
    if (toplam > 0) {
        sc_load_motor();
        if (sc_mot) sc_draw_motor(212 + mx, (int)st5_road_y((float)mx) + 4);
        else st5_disc(212 + mx, (int)st5_road_y((float)mx), 10, T.fg);
    }

    /* 6 Mola suresi */
    for (i = 0; i < 6; i++) {
        if (BREAK_MINS[i] == 0) snprintf(b, sizeof b, "%s", TR("Kapal\xC4\xB1"));
        else snprintf(b, sizeof b, TR("%d dk"), BREAK_MINS[i]);
        st5_btn(212 + i * 103, 176, 95, 58, b, g_break_idx == i, &F_B22);
    }

    /* Odak tusu satiri */
    rect(212, 258, 610, 2, st5_rail_bg());
    icon(&IC_odak_36, 212, 282, T.accent_text);
    ftext(&F_B22, 260, 274, TR("Odak tu\xC5\x9Fu"), T.fg);
    ftext(&F_B18, 260, 304, TR("Ana ekranda 2 sn bas\xC4\xB1nca ekran karar\xC4\xB1r"), T.mute);
    st5_btn(626, 274, 98, 54, TR("Karart"), 0, &F_B22);
    st5_switch(738, 278, g_focus_enabled);

    /* Lastik basinci satiri */
    rect(212, 348, 610, 2, st5_rail_bg());
    icon(&IC_lastik_36, 212, 372, g_tpms_enabled ? T.accent_text : T.mute);
    ftext(&F_B22, 260, 364, TR("Lastik bas\xC4\xB1nc\xC4\xB1"), T.fg);
    ftext(&F_B18, 260, 394, g_tpms_enabled ? TR("Sens\xC3\xB6r bekleniyor") : TR("Kapal\xC4\xB1"), T.mute);
    st5_switch(738, 368, g_tpms_enabled);
}

/* ---------------------------------------------------------------- Tab 3: CarPlay */
static void st5_draw_cp_preview(void)
{
    int mx = 212, my = 28, mw = 610, mh = 232;
    int mola_on = (g_cockpit_mola || (g_tpms_enabled && g_cockpit_tpms));
    char nb[32];

    /* Harita zemini + sol CarPlay seridi */
    rrect(mx, my, mw, mh, 14, 0xFF16202Cu, 0xFF16202Cu, 0, 0);
    rrect(mx, my, 58, mh, 14, 0xFF0D141Du, 0xFF0D141Du, 0, 0);
    rect(mx + 44, my, 14, mh, 0xFF0D141Du);
    rrect(mx + 12, my + 48, 34, 34, 8, 0xFF34C759u, 0xFF34C759u, 0, 0);
    rrect(mx + 12, my + 96, 34, 34, 8, 0xFF3D8BFFu, 0xFF3D8BFFu, 0, 0);
    rrect(mx + 12, my + 144, 34, 34, 8, 0xFFFF5E57u, 0xFFFF5E57u, 0, 0);

    /* Yollar + mavi rota */
    st5_line(mx + 70, my + 190, mx + 590, my + 95, 0xFF283747u, 4);
    st5_line(mx + 220, my + 20, mx + 290, my + 220, 0xFF283747u, 4);
    st5_line(mx + 390, my + 20, mx + 440, my + 220, 0xFF283747u, 4);
    st5_line(mx + 260, my + 226, mx + 330, my + 120, 0xFF3D8BFFu, 6);
    st5_line(mx + 330, my + 120, mx + 455, my + 150, 0xFF3D8BFFu, 6);
    st5_line(mx + 455, my + 150, mx + 478, my + 32, 0xFF3D8BFFu, 6);
    /* Beyaz ok */
    st5_disc(mx + 330, my + 120, 9, 0xFFFFFFFFu);

    /* Suruklenebilir mola centigi onizlemesi */
    if (mola_on) {
        int nw = (g_tpms_enabled && g_cockpit_tpms) ? 210 : 138;
        int ncx = mx + (g_notch_cx * mw) / CW;
        if (ncx - nw / 2 < mx + 64) ncx = mx + 64 + nw / 2;
        if (ncx + nw / 2 > mx + mw - 6) ncx = mx + mw - 6 - nw / 2;
        rrect(ncx - nw / 2, my + 2, nw, 46, 12, 0xFF0A0E14u, 0xFF0A0E14u, 0, 0);
        if (g_tpms_enabled && g_cockpit_tpms) snprintf(nb, sizeof nb, TR("%d dk · -- bar"), g_break_rem_min);
        else snprintf(nb, sizeof nb, TR("%d dk"), g_break_rem_min);
        ftext_c(&F_B22, ncx, my + 14, nb, 0xFFFFFFFFu);
        if (abs(g_notch_cx - CW / 2) > 12) st5_btn(mx + 74, my + mh - 62, 108, 48, TR("Ortala"), 0, &F_B18);
    }

    /* Yuzen kisayol tusu onizlemesi */
    if (g_float_btn) {
        int fx = mx + (g_fb_x * mw) / CW;
        int fy = my + (g_fb_y * mh) / CH;
        if (fx < mx + 76) fx = mx + 76;
        if (fx > mx + mw - 28) fx = mx + mw - 28;
        if (fy < my + 28) fy = my + 28;
        if (fy > my + mh - 28) fy = my + mh - 28;
        st5_disc(fx, fy, 22, 0xFF0D1117u);
        st5_ring(fx, fy, 22, 2, T.accent);
        st5_disc(fx, fy, 6, T.accent);
    }
}

static void st5_draw_carplay(void)
{
    int mola_on = (g_cockpit_mola || (g_tpms_enabled && g_cockpit_tpms));
    static const char * const TITLES[3] = {
        "Mola \xC3\xA7" "enti\xC4\x9Fi", "K\xC4\xB1sayol tu\xC5\x9Fu", "Otomatik a\xC3\xA7"
    };
    static const char * const DESCS[3] = {
        "Parma\xC4\x9F\xC4\xB1nla s\xC3\xBCr\xC3\xBCkle", "Men\xC3\xBCye d\xC3\xB6n\xC3\xBC\xC5\x9F tu\xC5\x9Fu", "Telefon ba\xC4\x9Flan\xC4\xB1nca"
    };
    int vals[3] = { mola_on, g_float_btn, g_auto_cp };
    int i;

    st5_draw_cp_preview();
    for (i = 0; i < 3; i++) {
        int cx = 212 + i * 206, cy = 278, cw = 198, ch = 172;
        uint32_t bg = st5_btn_bg();
        rrect(cx, cy, cw, ch, 14, bg, bg, 0, 0);
        ftext_fit(&F_B22, cx + 16, cy + 20, cw - 32, TR(TITLES[i]), T.fg, 0);
        ftext_fit(&F_B18, cx + 16, cy + 54, cw - 32, TR(DESCS[i]), T.mute, 0);
        st5_switch(cx + 16, cy + 106, vals[i]);
    }
}

/* ---------------------------------------------------------------- Tab 4: Sistem */
static void st5_draw_sistem_hdr(const char *title)
{
    icon(&IC_geri_28, 212, 34, T.mute);
    ftext(&F_B28, 250, 32, title, T.fg);
    rect(212, 78, 610, 2, st5_rail_bg());
}

static void st5_draw_sistem(void)
{
    char b[64];
    int i;
    if (g_set_pg == PG_NONE) {
        /* 3 Satir: Dil / Guncelleme / Cihaz durumu */
        const char *titles[3] = { TR("Dil"), TR("G\xC3\xBCncelleme"), TR("Cihaz durumu") };
        const ui_icon_t *ics[3] = { &IC_dil_36, &IC_guncel_36, &IC_surum_36 };
        char vals[3][32];
        snprintf(vals[0], sizeof vals[0], "%s", LANG_NAMES[g_lang]);
        snprintf(vals[1], sizeof vals[1], "%s", M535_VER_STR);
        if (g_sm_temp >= 0) snprintf(vals[2], sizeof vals[2], "%d \xC2\xB0" "C", g_sm_temp);
        else snprintf(vals[2], sizeof vals[2], "M535 V3");

        for (i = 0; i < 3; i++) {
            int ry = 28 + i * 90;
            if (i > 0) rect(212, ry, 610, 2, st5_rail_bg());
            icon(ics[i], 212, ry + 26, T.fg);
            ftext(&F_B22, 262, ry + 32, titles[i], T.fg);
            ftext(&F_B22, 790 - ftext_w(&F_B22, vals[i]), ry + 32, vals[i], T.accent_text);
            icon(&IC_ileri_30, 794, ry + 28, T.mute);
        }
        /* 2 Kirmizi cerceveli tehlikeli islem */
        rrect(212, 326, 298, 108, 14, T.red, T.red, 0, 0);
        rrect(214, 328, 294, 104, 12, hz_shade(T.surface, T.night ? -5 : -6), hz_shade(T.surface, T.night ? -5 : -6), 0, 0);
        ftext_fit(&F_B22, 224, 366, 274, TR("SD kart\xC4\xB1 bi\xC3\xA7imlendir"), T.red, 1);

        rrect(524, 326, 298, 108, 14, T.red, T.red, 0, 0);
        rrect(526, 328, 294, 104, 12, hz_shade(T.surface, T.night ? -5 : -6), hz_shade(T.surface, T.night ? -5 : -6), 0, 0);
        ftext_fit(&F_B22, 536, 366, 274, TR("Fabrika ayarlar\xC4\xB1"), T.red, 1);
    } else if (g_set_pg == PG_LANG) {
        st5_draw_sistem_hdr(TR("Dil"));
        for (i = 0; i < 12; i++) {
            int col = i % 3, row = i / 3;
            st5_btn(212 + col * 207, 96 + row * 88, 196, 76, LANG_NAMES[i], g_lang == i, &F_B22);
        }
    } else if (g_set_pg == PG_UPD) {
        int has_sd = (access("/mnt/extsd/usr.upgrade", F_OK) == 0);
        st5_draw_sistem_hdr(TR("G\xC3\xBCncelleme"));
        snprintf(b, sizeof b, "%s: TMOS v%s", TR("Y\xC3\xBCkl\xC3\xBC s\xC3\xBCr\xC3\xBCm"), M535_VER_STR);
        ftext(&F_B22, 212, 98, b, T.mute);
        /* Wi-Fi OTA satiri */
        rrect(212, 146, 610, 88, 14, st5_btn_bg(), st5_btn_bg(), 0, 0);
        icon(&IC_wifi_28, 232, 176, T.accent_text);
        ftext(&F_B22, 276, 166, TR("Wi-Fi ile G\xC3\xBCncelle (OTA)"), T.fg);
        ftext(&F_B18, 276, 196, TR("\xC4\xB0nternetten son s\xC3\xBCr\xC3\xBCm\xC3\xBC indirir"), T.mute);
        icon(&IC_ileri_30, 782, 175, T.mute);
        /* SD kart satiri */
        rrect(212, 250, 610, 88, 14, st5_btn_bg(), st5_btn_bg(), 0, 0);
        icon(&IC_sd_28, 232, 280, has_sd ? T.good : T.mute);
        ftext(&F_B22, 276, 270, TR("SD Kart ile G\xC3\xBCncelle"), T.fg);
        ftext(&F_B18, 276, 300, has_sd ? TR("usr.upgrade bulundu · kurmak i\xC3\xA7in dokun") : TR("Kartta usr.upgrade bulunamad\xC4\xB1"), has_sd ? T.good : T.mute);
    } else if (g_set_pg == PG_INFO) {
        int up = (int)uptime_s();
        int uh = up / 3600, um = (up % 3600) / 60, us = up % 60;
        const char *sl = getenv("TMOS_ACTIVE_SLOT");
        char bt_n[36], dev_i[36];
        int tpct = (g_sm_temp >= 0) ? ((g_sm_temp - 30) * 100 / 60) : 0;
        if (tpct < 0) tpct = 0;
        if (tpct > 100) tpct = 100;
        st5_draw_sistem_hdr(TR("Cihaz durumu"));
        for (i = 0; i < 3; i++) {
            int ry = 98 + i * 62;
            int pct = (i == 0) ? g_sm_cpu : ((i == 1) ? tpct : g_sm_ram_pct);
            uint32_t bc = (pct > 80) ? T.red : T.accent;
            const char *lbl = (i == 0) ? "CPU" : ((i == 1) ? TR("S\xC4\xB1" "cakl\xC4\xB1k") : "RAM");
            if (i == 0) snprintf(b, sizeof b, TR("%%%d"), g_sm_cpu);
            else if (i == 1) snprintf(b, sizeof b, g_sm_temp >= 0 ? "%d \xC2\xB0" "C" : "--", g_sm_temp);
            else snprintf(b, sizeof b, TR("%%%d (%dM/%dM)"), g_sm_ram_pct, g_sm_ram_u, g_sm_ram_t);
            ftext(&F_B22, 212, ry + 12, lbl, T.fg);
            rrect(368, ry + 18, 290, 14, 7, st5_rail_bg(), st5_rail_bg(), 0, 0);
            if (pct > 0) rrect(368, ry + 18, 290 * pct / 100, 14, 7, bc, bc, 0, 0);
            ftext(&F_B18, 820 - ftext_w(&F_B18, b), ry + 14, b, T.accent_text);
        }
        rect(212, 286, 610, 2, st5_rail_bg());
        read_bt_device_info(bt_n, sizeof bt_n, dev_i, sizeof dev_i);
        snprintf(b, sizeof b, "M535 V3 · TMOS v%s · Slot: %s", M535_VER_STR, (sl && sl[0]) ? sl : "DIRECT");
        ftext(&F_B18, 212, 304, b, T.fg);
        snprintf(b, sizeof b, "SoC: Allwinner V851S · %s: %02d:%02d:%02d", TR("\xC3\x87" "al\xC4\xB1\xC5\x9Fma"), uh, um, us);
        ftext(&F_B18, 212, 336, b, T.mute);
        snprintf(b, sizeof b, "BT: %s", bt_n);
        ftext(&F_B18, 212, 368, b, T.mute);
        snprintf(b, sizeof b, "ID: %s", dev_i);
        ftext(&F_B18, 212, 400, b, T.mute);
    } else if (g_set_pg == PG_SD) {
        int has_card = (access("/dev/mmcblk0p1", F_OK) == 0 || access("/dev/mmcblk0", F_OK) == 0);
        st5_draw_sistem_hdr(TR("SD kart\xC4\xB1 bi\xC3\xA7imlendir"));
        if (!has_card) {
            ftext(&F_B24, 212, 120, TR("SD kart tak\xC4\xB1l\xC4\xB1 de\xC4\x9Fil"), T.mute);
        } else {
            ftext(&F_B24, 212, 102, TR("Karttaki t\xC3\xBCm veriler silinir"), T.fg);
            ftext(&F_B18, 212, 138, TR("FAT32 dosya sistemi yeniden olu\xC5\x9Fturulur"), T.mute);
            rrect(212, 198, 610, 88, 14, T.red, T.red, 0, 0);
            ftext_c(&F_B24, 517, 230, TR("Bi\xC3\xA7imlendir"), 0xFFFFFFFFu);
        }
        st5_btn(212, 304, 610, 72, TR("Vazge\xC3\xA7"), 0, &F_B24);
    } else if (g_set_pg == PG_RST) {
        st5_draw_sistem_hdr(TR("Fabrika ayarlar\xC4\xB1"));
        ftext(&F_B24, 212, 102, TR("T\xC3\xBCm ayarlar s\xC4\xB1" "f\xC4\xB1rlan\xC4\xB1r"), T.fg);
        ftext(&F_B18, 212, 138, TR("Tema, parlakl\xC4\xB1k, mola ve dil varsay\xC4\xB1lana d\xC3\xB6ner"), T.mute);
        rrect(212, 198, 610, 88, 14, T.red, T.red, 0, 0);
        ftext_c(&F_B24, 517, 230, TR("S\xC4\xB1" "f\xC4\xB1rla"), 0xFFFFFFFFu);
        st5_btn(212, 304, 610, 72, TR("Vazge\xC3\xA7"), 0, &F_B24);
    }
}

static void draw_settings_v2(void)
{
    static const char * const TABS[5] = {
        "G\xC3\xB6r\xC3\xBCn\xC3\xBCm", "I\xC5\x9F\xC4\xB1k", "S\xC3\xBCr\xC3\xBC\xC5\x9F", "Ride Play", "Sistem"
    };
    const ui_icon_t *ICS[5] = { &IC_tema_36, &IC_gunduz_36, &IC_mola_30, &IC_ekran_36, &IC_ayar_36 };
    int i;

    if (g_set_tab < 0 || g_set_tab > 4) g_set_tab = 0;

    /* Gorunum sekmesindeyken onizlemeyi yalniz anahtar degisince uret */
    if (g_set_tab == 0) {
        int ns = g_night_start, ne = g_night_end;
        time_t tt = time(NULL);
        struct tm *lt = localtime(&tt);
        int cm = lt ? (lt->tm_hour * 60 + lt->tm_min) : 0;
        int key[11];
        night_bounds(&ns, &ne);
        key[0] = g_dash; key[1] = g_theme_color; key[2] = g_lang; key[3] = g_theme_mode;
        key[4] = night_now(); key[5] = ns * 1440 + ne; key[6] = cm; key[7] = g_break_rem_min;
        key[8] = bri_now(); key[9] = g_tpms_enabled; key[10] = g_link_connected;
        if (!g_prev_valid || memcmp(key, g_prev_key, sizeof key) != 0) {
            render_dash_preview(g_dash);
            memcpy(g_prev_key, key, sizeof key);
            g_prev_valid = 1;
        }
    }

    hz_bg();
    /* Baloncuk cerceve (sol aktif sekme + sag panel kesintisiz bagli!) */
    hy_settings_bubble_5(g_set_tab);

    /* Sol ust: Ana ekran geri kapsulu */
    rrect(ST5_BACK_R[0], ST5_BACK_R[1], ST5_BACK_R[2], ST5_BACK_R[3], 14, T.surface, T.surface, T.line, 2);
    icon(&IC_geri_28, ST5_BACK_R[0] + 8, ST5_BACK_R[1] + 12, T.mute);
    ftext_fit(&F_B22, ST5_BACK_R[0] + 38, ST5_BACK_R[1] + 15, ST5_BACK_R[2] - 46, TR("Ana ekran"), T.fg, 0);

    /* 5 Sol sekme */
    for (i = 0; i < 5; i++) {
        int act = (g_set_tab == i);
        int ty = ST5_TAB_Y[i];
        if (act) rrect(ST5_TAB_X + 6, ty + 16, 5, ST5_TAB_H - 32, 3, T.accent, T.accent, 0, 0);
        icon(ICS[i], ST5_TAB_X + 18, ty + (ST5_TAB_H - ICS[i]->h) / 2, act ? T.accent_text : T.mute);
        ftext_fit(&F_B22, ST5_TAB_X + 60, ty + (ST5_TAB_H - F_B22.size) / 2 - 1, ST5_TAB_W - 66, TR(TABS[i]), act ? T.fg : T.mute, 0);
    }

    /* Sag icerik */
    if (g_set_tab == 0) st5_draw_gorunum();
    else if (g_set_tab == 1) st5_draw_isik();
    else if (g_set_tab == 2) st5_draw_surus();
    else if (g_set_tab == 3) st5_draw_carplay();
    else st5_draw_sistem();

    draw_toast();
}

static void handle_settings_touch(int st, int x, int y)
{
    int i;
    /* Mini CarPlay centik surukleme */
    if (g_set_tab == 3 && g_cp_drag) {
        if (st == 2) {
            int ncx = notch_clamp(g_cp_drag_cx0 + ((x - g_cp_drag_x0) * CW) / 610);
            if (ncx != g_notch_cx) {
                g_notch_cx = ncx;
                st5_draw_cp_preview();
                flush_rect(212, 28, 610, 232);
            }
            return;
        }
        if (st == 0) {
            g_cp_drag = 0;
            cfg_save();
            dirty = 1;
            return;
        }
    }

    if (st == 1 && g_set_tab == 3 && inrect(x, y, 212, 28, 610, 62)) {
        if (g_cockpit_mola || (g_tpms_enabled && g_cockpit_tpms)) {
            g_cp_drag = 1;
            g_cp_drag_x0 = x;
            g_cp_drag_cx0 = g_notch_cx;
            return;
        }
    }

    if (st != 0) return;

    /* Ana ekran geri */
    if (inrect(x, y, ST5_BACK_R[0], ST5_BACK_R[1], ST5_BACK_R[2], ST5_BACK_R[3])) {
        g_sm_on = 0;
        g_set_pg = PG_NONE;
        mode = M_MENU;
        dirty = 1;
        return;
    }

    /* 5 Sol sekme */
    for (i = 0; i < 5; i++) {
        if (inrect(x, y, ST5_TAB_X, ST5_TAB_Y[i], ST5_TAB_W, ST5_TAB_H)) {
            if (g_set_tab == 4 && g_set_pg == PG_INFO && i != 4) g_sm_on = 0;
            g_set_tab = i;
            g_set_pg = PG_NONE;
            if (i == 4 && g_sm_temp < 0) sysmon_poll();
            dirty = 1;
            return;
        }
    }

    if (g_set_tab == 0) {
        /* 12 Renk */
        for (i = 0; i < 12; i++) {
            int cx = 588 + (i % 4) * 58, cy = 28 + (i / 4) * 68;
            if (inrect(x, y, cx, cy, 56, 64)) {
                g_theme_color = i; apply_theme(0); cfg_save(); g_prev_valid = 0; dirty = 1; return;
            }
        }
        /* Temalar */
        for (i = 0; i < M535_DASH_CNT; i++) {
            if (!dash_ok(i)) continue;
            int bx = 212 + (i % 5) * 124, by = 266 + (i / 5) * 62;
            if (inrect(x, y, bx, by, 115, 54)) {
                g_dash = i; cfg_save(); g_prev_valid = 0; dirty = 1; return;
            }
        }
    } else if (g_set_tab == 1) {
        int cur_mode = (g_theme_mode == 2) ? 2 : ((g_theme_mode == 1) ? 3 : (g_night_solar ? 0 : 1));
        for (i = 0; i < 4; i++) {
            if (inrect(x, y, 212 + i * 155, 162, 145, 58)) {
                if (i == 0) { g_theme_mode = 0; g_night_solar = 1; }
                else if (i == 1) { g_theme_mode = 0; g_night_solar = 0; }
                else if (i == 2) { g_theme_mode = 2; }
                else { g_theme_mode = 1; }
                apply_theme(1); cfg_save(); g_prev_valid = 0; return;
            }
        }
        if (cur_mode == 0) {
            if (inrect(x, y, 702, 236, 56, 56) && g_tz_half > TM_TZ_HALF_MIN) { g_tz_half--; apply_theme(1); cfg_save(); g_prev_valid = 0; return; }
            if (inrect(x, y, 766, 236, 56, 56) && g_tz_half < TM_TZ_HALF_MAX) { g_tz_half++; apply_theme(1); cfg_save(); g_prev_valid = 0; return; }
        } else if (cur_mode == 1) {
            if (inrect(x, y, 364, 236, 56, 56)) { g_night_start = snap10_step(g_night_start, -1); apply_theme(1); cfg_save(); g_prev_valid = 0; return; }
            if (inrect(x, y, 428, 236, 56, 56)) { g_night_start = snap10_step(g_night_start, +1); apply_theme(1); cfg_save(); g_prev_valid = 0; return; }
            if (inrect(x, y, 702, 236, 56, 56)) { g_night_end = snap10_step(g_night_end, -1); apply_theme(1); cfg_save(); g_prev_valid = 0; return; }
            if (inrect(x, y, 766, 236, 56, 56)) { g_night_end = snap10_step(g_night_end, +1); apply_theme(1); cfg_save(); g_prev_valid = 0; return; }
        }
        /* Gunduz / Gece parlaklik satirlari */
        for (i = 0; i < 2; i++) {
            int row_y = (i == 0) ? 314 : 386;
            int is_n = (i == 1);
            int cur_v = is_n ? g_night_bri : g_bri;
            if (inrect(x, y, 370, row_y, 56, 56)) { bri_set(is_n, cur_v - 10); return; }
            if (inrect(x, y, 764, row_y, 56, 56)) { bri_set(is_n, cur_v + 10); return; }
            if (inrect(x, y, 434, row_y, 324, 56)) {
                int seg = (x - 436) / 32;
                if (seg < 0) seg = 0;
                if (seg > 9) seg = 9;
                bri_set(is_n, (seg + 1) * 10);
                return;
            }
        }
    } else if (g_set_tab == 2) {
        if (BREAK_MINS[g_break_idx] > 0 && inrect(x, y, 676, 26, 146, 54)) {
            break_reset(BREAK_MINS[g_break_idx]); dirty = 1; return;
        }
        for (i = 0; i < 6; i++) {
            if (inrect(x, y, 212 + i * 103, 176, 95, 58)) {
                g_break_idx = i; break_reset(BREAK_MINS[i]); cfg_save(); dirty = 1; return;
            }
        }
        if (inrect(x, y, 626, 274, 98, 54)) { g_focus_wake = 0; focus_mode_set(1); return; }
        if (inrect(x, y, 212, 260, 610, 86)) { g_focus_enabled = !g_focus_enabled; cfg_save(); dirty = 1; return; }
        if (inrect(x, y, 212, 350, 610, 86)) {
            g_tpms_enabled = !g_tpms_enabled;
            if (!g_tpms_enabled) g_cockpit_tpms = 0;
            cfg_save(); dirty = 1; return;
        }
    } else if (g_set_tab == 3) {
        if (inrect(x, y, 286, 198, 108, 48) && abs(g_notch_cx - CW / 2) > 12) {
            g_notch_cx = CW / 2; cfg_save(); dirty = 1; return;
        }
        if (inrect(x, y, 212, 278, 198, 172)) {
            int nv = !(g_cockpit_mola || (g_tpms_enabled && g_cockpit_tpms));
            g_cockpit_mola = nv;
            g_cockpit_tpms = (nv && g_tpms_enabled) ? 1 : 0;
            cfg_save(); dirty = 1; return;
        }
        if (inrect(x, y, 418, 278, 198, 172)) { g_float_btn = !g_float_btn; cfg_save(); dirty = 1; return; }
        if (inrect(x, y, 624, 278, 198, 172)) { g_auto_cp = !g_auto_cp; cfg_save(); dirty = 1; return; }
    } else if (g_set_tab == 4) {
        if (g_set_pg == PG_NONE) {
            if (inrect(x, y, 212, 28, 610, 88)) { g_set_pg = PG_LANG; dirty = 1; return; }
            if (inrect(x, y, 212, 118, 610, 88)) { g_set_pg = PG_UPD; dirty = 1; return; }
            if (inrect(x, y, 212, 208, 610, 88)) { g_sm_on = 1; sysmon_poll(); g_set_pg = PG_INFO; dirty = 1; return; }
            if (inrect(x, y, 212, 326, 298, 108)) { g_set_pg = PG_SD; dirty = 1; return; }
            if (inrect(x, y, 524, 326, 298, 108)) { g_set_pg = PG_RST; dirty = 1; return; }
        } else {
            /* Alt sayfa baslik geri */
            if (inrect(x, y, 212, 16, 400, 60)) {
                if (g_set_pg == PG_INFO) g_sm_on = 0;
                g_set_pg = PG_NONE; dirty = 1; return;
            }
            if (g_set_pg == PG_LANG) {
                for (i = 0; i < 12; i++) {
                    if (inrect(x, y, 212 + (i % 3) * 207, 96 + (i / 3) * 88, 196, 76)) {
                        g_lang = i; cfg_save(); g_prev_valid = 0; dirty = 1; return;
                    }
                }
            } else if (g_set_pg == PG_UPD) {
                if (inrect(x, y, 212, 146, 610, 88)) {
                    g_sub = SUB_WOTA; mode = M_SUB;
                    wota_start_thread(wota_scan_thread);
                    dirty = 1; return;
                }
                if (inrect(x, y, 212, 250, 610, 88) && access("/mnt/extsd/usr.upgrade", F_OK) == 0) {
                    show_toast(TR("SD g\xC3\xBCncelleme ba\xC5\x9Flat\xC4\xB1l\xC4\xB1yor..."));
                    redraw();
                    system("cp /mnt/extsd/usr.upgrade /tmp/ota_usr.upgrade && sync");
                    if (wota_flash_mtd4("/tmp/ota_usr.upgrade") == 0) {
                        show_toast(TR("G\xC3\xBCncellendi! Yeniden ba\xC5\x9Flat\xC4\xB1l\xC4\xB1yor..."));
                        redraw(); usleep(800000); sync(); reboot(RB_AUTOBOOT);
                    } else {
                        show_toast(TR("SD g\xC3\xBCncelleme hatas\xC4\xB1"));
                    }
                    dirty = 1; return;
                }
            } else if (g_set_pg == PG_SD) {
                if (inrect(x, y, 212, 304, 610, 72)) { g_set_pg = PG_NONE; dirty = 1; return; }
                if (inrect(x, y, 212, 198, 610, 88)) { st5_draw_sd_format_now(); g_set_pg = PG_NONE; dirty = 1; return; }
            } else if (g_set_pg == PG_RST) {
                if (inrect(x, y, 212, 304, 610, 72)) { g_set_pg = PG_NONE; dirty = 1; return; }
                if (inrect(x, y, 212, 198, 610, 88)) {
                    cfg_defaults();
                    apply_theme(1);
                    bri_send();
                    break_reset(BREAK_MINS[g_break_idx]);
                    cfg_save();
                    g_prev_valid = 0;
                    g_set_pg = PG_NONE;
                    show_toast(TR("Fabrika ayarlar\xC4\xB1na d\xC3\xB6n\xC3\xBCld\xC3\xBC"));
                    dirty = 1; return;
                }
            }
        }
    }
}

#endif /* TM_SETTINGS_INC */
