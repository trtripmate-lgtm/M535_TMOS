/* ==========================================================================
 * tm_solar.inc — M535 Evrensel Saat Dilimi (30 dk adim) + Gun Dogumu/Batimi
 *
 * Tum dunyadaki saat dilimleri 30 dakikalik adimlarla (UTC-12:00 .. UTC+14:00)
 * tek bir tam sayi (g_tz_half: -24..+28, varsayilan +6 = UTC+03:00) ile secilir.
 * GPS ve isik sensoru olmadan sistem tarihine (tm_yday) gore NOAA yaklasimiyla
 * gun dogumu/batimi dakikasi hesaplanir (lon = tz_h * 15, lat = 39.9 K).
 * Telefon henuz tarih gondermemisse (tm_year < 124) sabit gece saatlerine duser.
 * ========================================================================== */
#ifndef TM_SOLAR_INC
#define TM_SOLAR_INC

#include <math.h>

#define TM_TZ_HALF_MIN (-24) /* UTC-12:00 */
#define TM_TZ_HALF_MAX (28)  /* UTC+14:00 */
#define TM_TZ_HALF_DEF (6)   /* UTC+03:00 (Turkiye) */

static void tm_tz_fmt(int tz_half, char *out, size_t cap)
{
    int neg = (tz_half < 0);
    int ah = neg ? -tz_half : tz_half;
    int hh = ah / 2;
    int mm = (ah & 1) ? 30 : 0;
    snprintf(out, cap, "UTC%c%02d:%02d", neg ? '-' : '+', hh, mm);
}

/* NOAA yaklasik gun dogumu / gun batimi hesabi (sivil alacakaranlik 96°, yerel dakika 0..1439) */
static void tm_solar_calc(int tz_half, int yday, int ofs_min, int *out_sr, int *out_ss)
{
    double deg2rad = 3.141592653589793 / 180.0;
    double tz_h = (double)tz_half * 0.5;
    double lon = tz_h * 15.0; /* standart meridyen -> ogle ~12:00 yerel */
    double lat_r = 39.9 * deg2rad;
    double g, eqtime, decl, cos_ha, ha_deg, sr, ss;

    g = (2.0 * 3.141592653589793 / 365.0) * (double)yday;
    eqtime = 229.18 * (0.000075 + 0.001868 * cos(g) - 0.032077 * sin(g)
                       - 0.014615 * cos(2.0 * g) - 0.040849 * sin(2.0 * g));
    decl = 0.006918 - 0.399912 * cos(g) + 0.070257 * sin(g)
           - 0.006758 * cos(2.0 * g) + 0.000907 * sin(2.0 * g)
           - 0.002697 * cos(3.0 * g) + 0.001480 * sin(3.0 * g);
    cos_ha = (cos(96.0 * deg2rad) / (cos(lat_r) * cos(decl))) - tan(lat_r) * tan(decl);

    if (cos_ha > 1.0) { *out_sr = 720; *out_ss = 720; return; }
    if (cos_ha < -1.0) { *out_sr = 0; *out_ss = 1439; return; }
    ha_deg = acos(cos_ha) / deg2rad;

    sr = 720.0 - 4.0 * (lon + ha_deg) - eqtime + tz_h * 60.0 + (double)ofs_min;
    ss = 720.0 - 4.0 * (lon - ha_deg) - eqtime + tz_h * 60.0 + (double)ofs_min;

    while (sr < 0.0) sr += 1440.0;
    while (sr >= 1440.0) sr -= 1440.0;
    while (ss < 0.0) ss += 1440.0;
    while (ss >= 1440.0) ss -= 1440.0;

    *out_sr = (int)(sr + 0.5) % 1440;
    *out_ss = (int)(ss + 0.5) % 1440;
}

#endif /* TM_SOLAR_INC */
