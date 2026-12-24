/*
 * tm535.c - M535 (Ride Play Basic V3) minimal TMOS spike.
 *
 * TEST AMACLI. Stok "application" yerine calisir, mpp_app motorunu kendisi
 * baslatir, 854x480 tuvali fb0 (480x854 portre) uzerine yazilim ile cevirir,
 * dokunmatigi okur, CarPlay baslat/durdur/dokunma komutlarini UDP 7080'e
 * yollar.
 *
 * Uretim imajina GIRMEZ (SD karttaki test bayraklari ve log dosyasi test icin).
 *
 * Test bayraklari (SD:/tm535/ icinde bos dosya): ROT_CCW, TS_SWAP, TS_FLIPX,
 * TS_FLIPY Log: SD:/tm535/tm535.log
 */
#define _GNU_SOURCE
#include <arpa/inet.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <linux/fb.h>
#include <linux/input.h>
#include <netinet/in.h>
#include <poll.h>
#include <signal.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/un.h>
#include <time.h>
#include <unistd.h>

#define CW 854
#define CH 480
#define SDIR "/mnt/extsd/tm535"

/* ---------------------------------------------------------------- log */
static FILE *lg;
static struct timespec t0;
static double up_start;

static long now_ms(void) {
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return (long)(t.tv_sec - t0.tv_sec) * 1000L +
         (t.tv_nsec - t0.tv_nsec) / 1000000L;
}

static double uptime_s(void) {
  double u = 0, i = 0;
  FILE *f = fopen("/proc/uptime", "re");
  if (f) {
    if (fscanf(f, "%lf %lf", &u, &i) < 1)
      u = 0;
    fclose(f);
  }
  return u;
}

static void L(const char *fmt, ...) {
  va_list ap;
  FILE *o = lg ? lg : stderr;
  fprintf(o, "%ld ", now_ms());
  va_start(ap, fmt);
  vfprintf(o, fmt, ap);
  va_end(ap);
  fputc('\n', o);
  fflush(o);
}

static int flag(const char *n) {
  char p[128];
  snprintf(p, sizeof p, SDIR "/%s", n);
  return access(p, F_OK) == 0;
}

/* ---------------------------------------------------------------- font 5x7 */
/* ASCII 0x20..0x5F, her karakter 5 sutun, bit0 = ust satir */
static const uint8_t F5[64][5] = {
    {0x00, 0x00, 0x00, 0x00, 0x00}, {0x00, 0x00, 0x5F, 0x00, 0x00},
    {0x00, 0x07, 0x00, 0x07, 0x00}, {0x14, 0x7F, 0x14, 0x7F, 0x14},
    {0x24, 0x2A, 0x7F, 0x2A, 0x12}, {0x23, 0x13, 0x08, 0x64, 0x62},
    {0x36, 0x49, 0x55, 0x22, 0x50}, {0x00, 0x05, 0x03, 0x00, 0x00},
    {0x00, 0x1C, 0x22, 0x41, 0x00}, {0x00, 0x41, 0x22, 0x1C, 0x00},
    {0x08, 0x2A, 0x1C, 0x2A, 0x08}, {0x08, 0x08, 0x3E, 0x08, 0x08},
    {0x00, 0x50, 0x30, 0x00, 0x00}, {0x08, 0x08, 0x08, 0x08, 0x08},
    {0x00, 0x60, 0x60, 0x00, 0x00}, {0x20, 0x10, 0x08, 0x04, 0x02},
    {0x3E, 0x51, 0x49, 0x45, 0x3E}, {0x00, 0x42, 0x7F, 0x40, 0x00},
    {0x42, 0x61, 0x51, 0x49, 0x46}, {0x21, 0x41, 0x45, 0x4B, 0x31},
    {0x18, 0x14, 0x12, 0x7F, 0x10}, {0x27, 0x45, 0x45, 0x45, 0x39},
    {0x3C, 0x4A, 0x49, 0x49, 0x30}, {0x01, 0x71, 0x09, 0x05, 0x03},
    {0x36, 0x49, 0x49, 0x49, 0x36}, {0x06, 0x49, 0x49, 0x29, 0x1E},
    {0x00, 0x36, 0x36, 0x00, 0x00}, {0x00, 0x56, 0x36, 0x00, 0x00},
    {0x00, 0x08, 0x14, 0x22, 0x41}, {0x14, 0x14, 0x14, 0x14, 0x14},
    {0x41, 0x22, 0x14, 0x08, 0x00}, {0x02, 0x01, 0x51, 0x09, 0x06},
    {0x32, 0x49, 0x79, 0x41, 0x3E}, {0x7E, 0x11, 0x11, 0x11, 0x7E},
    {0x7F, 0x49, 0x49, 0x49, 0x36}, {0x3E, 0x41, 0x41, 0x41, 0x22},
    {0x7F, 0x41, 0x41, 0x22, 0x1C}, {0x7F, 0x49, 0x49, 0x49, 0x41},
    {0x7F, 0x09, 0x09, 0x09, 0x01}, {0x3E, 0x41, 0x49, 0x49, 0x7A},
    {0x7F, 0x08, 0x08, 0x08, 0x7F}, {0x00, 0x41, 0x7F, 0x41, 0x00},
    {0x20, 0x40, 0x41, 0x3F, 0x01}, {0x7F, 0x08, 0x14, 0x22, 0x41},
    {0x7F, 0x40, 0x40, 0x40, 0x40}, {0x7F, 0x02, 0x0C, 0x02, 0x7F},
    {0x7F, 0x04, 0x08, 0x10, 0x7F}, {0x3E, 0x41, 0x41, 0x41, 0x3E},
    {0x7F, 0x09, 0x09, 0x09, 0x06}, {0x3E, 0x41, 0x51, 0x21, 0x5E},
    {0x7F, 0x09, 0x19, 0x29, 0x46}, {0x46, 0x49, 0x49, 0x49, 0x31},
    {0x01, 0x01, 0x7F, 0x01, 0x01}, {0x3F, 0x40, 0x40, 0x40, 0x3F},
    {0x1F, 0x20, 0x40, 0x20, 0x1F}, {0x3F, 0x40, 0x38, 0x40, 0x3F},
    {0x63, 0x14, 0x08, 0x14, 0x63}, {0x07, 0x08, 0x70, 0x08, 0x07},
    {0x61, 0x51, 0x49, 0x45, 0x43}, {0x00, 0x7F, 0x41, 0x41, 0x00},
    {0x02, 0x04, 0x08, 0x10, 0x20}, {0x00, 0x41, 0x41, 0x7F, 0x00},
    {0x04, 0x02, 0x01, 0x02, 0x04}, {0x40, 0x40, 0x40, 0x40, 0x40}};

/* ---------------------------------------------------------------- tuval + fb
 */
static uint32_t cv[CW * CH];

#define C_BG 0xFF101820u
#define C_WHITE 0xFFFFFFFFu
#define C_GREEN 0xFF20C060u
#define C_RED 0xFFE03030u
#define C_AMBER 0xFFFFB000u
#define C_GRAY 0xFF8090A0u
#define C_CLEAR 0x00000000u

static int fbfd = -1;
static uint32_t *fbmem;
static struct fb_var_screeninfo vi;
static struct fb_fix_screeninfo fi;
static int fbw, fbh, fbstride_px, nbuf = 1, curbuf;
static int rot_ccw;
static long last_flush_ms, last_draw_ms;

static void rect(int x, int y, int w, int h, uint32_t c) {
  int xx, yy;
  if (x < 0) {
    w += x;
    x = 0;
  }
  if (y < 0) {
    h += y;
    y = 0;
  }
  if (x + w > CW)
    w = CW - x;
  if (y + h > CH)
    h = CH - y;
  if (w <= 0 || h <= 0)
    return;
  for (yy = y; yy < y + h; yy++) {
    uint32_t *p = cv + (size_t)yy * CW + x;
    for (xx = 0; xx < w; xx++)
      p[xx] = c;
  }
}

static void glyph(int x, int y, int ch, int s, uint32_t c) {
  int col, row;
  if (ch >= 'a' && ch <= 'z')
    ch -= 32;
  if (ch < 32 || ch > 95)
    ch = '?';
  for (col = 0; col < 5; col++)
    for (row = 0; row < 7; row++)
      if (F5[ch - 32][col] & (1 << row))
        rect(x + col * s, y + row * s, s, s, c);
}

static void text(int x, int y, const char *t, int s, uint32_t c) {
  for (; *t; t++, x += 6 * s)
    glyph(x, y, (unsigned char)*t, s, c);
}

static int textw(const char *t, int s) {
  int n = (int)strlen(t);
  return n ? n * 6 * s - s : 0;
}

static void textc(int cx, int y, const char *t, int s, uint32_t c) {
  text(cx - textw(t, s) / 2, y, t, s, c);
}

/* ---------------------------------------------------------------- UI ilkelleri
 * (ui/ui_assets.h) */
/* ui_assets.h: python3 tools/tm535/ui/gen_assets.py <M669_new/tools/hibrit>
 * tools/tm535/ui/ui_assets.h */
#include "ui/ui_assets.h"

static uint32_t mix(uint32_t a, uint32_t b, int t) /* t: 0..255, a->b */
{
  uint32_t r = 0xFF000000u;
  int s;
  for (s = 0; s < 24; s += 8) {
    int ca = (a >> s) & 255, cb = (b >> s) & 255;
    r |= (uint32_t)((ca * (255 - t) + cb * t) / 255) << s;
  }
  return r;
}

static void px_blend(int x, int y, uint32_t c, int a) {
  uint32_t *p;
  if (a <= 0 || x < 0 || y < 0 || x >= CW || y >= CH)
    return;
  p = cv + (size_t)y * CW + x;
  *p = (a >= 255) ? c : mix(*p, c, a);
}

/* yuvarlak kose kapsami 0..255: (dx,dy) kose merkezinden piksel uzakligi, r
 * yaricap */
static int rcov(int dx, int dy, int r) {
  long d2 =
      (long)(dx * 2 + 1) * (dx * 2 + 1) + (long)(dy * 2 + 1) * (dy * 2 + 1);
  long R2 = (long)(2 * r) * (2 * r), e = 4L * r;
  if (d2 <= R2)
    return 255;
  if (d2 >= R2 + e)
    return 0;
  return (int)(255 - 255 * (d2 - R2) / e);
}

/* yuvarlak kose dikdortgen: ust->alt gradyan (ct->cb), kenar (cbr, bw px) */
static void rrect(int x, int y, int w, int h, int r, uint32_t ct, uint32_t cb,
                  uint32_t cbr, int bw) {
  int xx, yy;
  for (yy = 0; yy < h; yy++) {
    uint32_t fill = mix(ct, cb, h > 1 ? yy * 255 / (h - 1) : 0);
    for (xx = 0; xx < w; xx++) {
      int dx = 0, dy = 0, cov, in = 255;
      if (xx < r)
        dx = r - xx - 1;
      else if (xx >= w - r)
        dx = xx - (w - r);
      if (yy < r)
        dy = r - yy - 1;
      else if (yy >= h - r)
        dy = yy - (h - r);
      cov = (dx || dy) ? rcov(dx, dy, r) : 255;
      if (!cov)
        continue;
      if (bw > 0) {
        /* ic bolge: bw kadar kucultulmus yuvarlak dikdortgen */
        int ix = xx - bw, iy = yy - bw, iw = w - 2 * bw, ih = h - 2 * bw,
            ir = r - bw;
        if (ix < 0 || iy < 0 || ix >= iw || iy >= ih)
          in = 0;
        else {
          int ex = 0, ey = 0;
          if (ix < ir)
            ex = ir - ix - 1;
          else if (ix >= iw - ir)
            ex = ix - (iw - ir);
          if (iy < ir)
            ey = ir - iy - 1;
          else if (iy >= ih - ir)
            ey = iy - (ih - ir);
          in = (ex || ey) ? rcov(ex, ey, ir) : 255;
        }
      }
      px_blend(x + xx, y + yy, in >= 255 ? fill : mix(cbr, fill, in), cov);
    }
  }
}

static void disc(int cx, int cy, int r, uint32_t c, int ring) {
  int xx, yy;
  for (yy = cy - r - 1; yy <= cy + r + 1; yy++)
    for (xx = cx - r - 1; xx <= cx + r + 1; xx++) {
      long dx = (xx - cx) * 2, dy = (yy - cy) * 2, d2 = dx * dx + dy * dy;
      long R2 = (long)(2 * r) * (2 * r);
      int cov;
      if (d2 > R2 + 4L * r)
        continue;
      cov = (d2 > R2) ? (int)(255 - 255 * (d2 - R2) / (4L * r)) : 255;
      if (ring > 0) {
        long Ri = 2 * (r - ring), Ri2 = Ri * Ri;
        if (d2 < Ri2 - 4L * (r - ring))
          continue;
        if (d2 < Ri2)
          cov = (int)(cov * (d2 - (Ri2 - 4L * (r - ring))) / (4L * (r - ring)));
      }
      px_blend(xx, yy, c, cov);
    }
}

static void icon(const ui_icon_t *ic, int x, int y, uint32_t c) {
  int xx, yy;
  for (yy = 0; yy < ic->h; yy++)
    for (xx = 0; xx < ic->w; xx++)
      px_blend(x + xx, y + yy, c, ic->a[yy * ic->w + xx]);
}

static int u8next(const char **s) {
  const unsigned char *p = (const unsigned char *)*s;
  int c = *p++;
  if (c >= 0xC0 && c < 0xE0 && *p) {
    c = ((c & 0x1F) << 6) | (*p++ & 0x3F);
  } else if (c >= 0xE0 && *p && p[1]) {
    c = ((c & 0x0F) << 12) | ((p[0] & 0x3F) << 6) | (p[1] & 0x3F);
    p += 2;
  }
  *s = (const char *)p;
  return c;
}

static const ui_glyph_t *fglyph(const ui_font_t *f, int cp) {
  int lo = 0, hi = f->n - 1;
  while (lo <= hi) {
    int m = (lo + hi) / 2;
    if (f->g[m].cp == cp)
      return &f->g[m];
    if (f->g[m].cp < cp)
      lo = m + 1;
    else
      hi = m - 1;
  }
  return NULL;
}

static int ftext_w(const ui_font_t *f, const char *t) {
  int w = 0;
  while (*t) {
    const ui_glyph_t *g = fglyph(f, u8next(&t));
    if (g)
      w += g->adv;
  }
  return w;
}

/* y = metin ust kenari (ascent dahil) */
static void ftext(const ui_font_t *f, int x, int y, const char *t, uint32_t c) {
  while (*t) {
    const ui_glyph_t *g = fglyph(f, u8next(&t));
    int xx, yy;
    if (!g)
      continue;
    for (yy = 0; yy < g->h; yy++)
      for (xx = 0; xx < g->w; xx++) {
        int a = f->data[g->off + yy * g->w + xx];
        if (a)
          px_blend(x + g->xoff + xx, y + f->ascent + g->yoff + yy, c, a);
      }
    x += g->adv;
  }
}

static void ftext_c(const ui_font_t *f, int cx, int y, const char *t,
                    uint32_t c) {
  ftext(f, cx - ftext_w(f, t) / 2, y, t, c);
}

static void logo(int x, int y) {
  int xx, yy;
  for (yy = 0; yy < UI_LOGO_H; yy++)
    for (xx = 0; xx < UI_LOGO_W; xx++) {
      uint32_t p = UI_LOGO_px[yy * UI_LOGO_W + xx];
      px_blend(x + xx, y + yy, 0xFF000000u | (p & 0xFFFFFFu), (int)(p >> 24));
    }
}

static int fb_init(void) {
  size_t len;
  fbfd = open("/dev/fb0", O_RDWR | O_CLOEXEC);
  if (fbfd < 0) {
    L("FB open fail errno=%d", errno);
    return -1;
  }
  if (ioctl(fbfd, FBIOGET_VSCREENINFO, &vi) < 0 ||
      ioctl(fbfd, FBIOGET_FSCREENINFO, &fi) < 0) {
    L("FB ioctl fail errno=%d", errno);
    return -1;
  }
  L("FB x=%u y=%u vx=%u vy=%u bpp=%u line=%u smem=%u A(off=%u len=%u) R(%u) "
    "G(%u) B(%u)",
    vi.xres, vi.yres, vi.xres_virtual, vi.yres_virtual, vi.bits_per_pixel,
    fi.line_length, fi.smem_len, vi.transp.offset, vi.transp.length,
    vi.red.offset, vi.green.offset, vi.blue.offset);
  if (vi.bits_per_pixel != 32) {
    L("FB bpp!=32, destek yok");
    return -1;
  }
  fbw = (int)vi.xres;
  fbh = (int)vi.yres;
  fbstride_px = (int)(fi.line_length / 4);
  len = fi.smem_len;
  fbmem = mmap(NULL, len, PROT_READ | PROT_WRITE, MAP_SHARED, fbfd, 0);
  if (fbmem == MAP_FAILED) {
    L("FB mmap fail errno=%d", errno);
    fbmem = NULL;
    return -1;
  }
  nbuf = (vi.yres_virtual >= 2 * vi.yres &&
          (size_t)fi.line_length * vi.yres * 2 <= len)
             ? 2
             : 1;
  curbuf = 0;
  if (!((fbw == CW && fbh == CH) || (fbw == CH && fbh == CW))) {
    L("FB boyutu beklenmiyor %dx%d", fbw, fbh);
    return -1;
  }
  L("FB hazir nbuf=%d rot=%s", nbuf,
    (fbw == CW) ? "yok" : (rot_ccw ? "CCW" : "CW"));
  return 0;
}

static void flush_alpha(unsigned alpha) {
  long a = now_ms();
  int b = (nbuf == 2) ? 1 - curbuf : 0;
  uint32_t *dst = fbmem + (size_t)b * fbh * fbstride_px;
  int xx, yy;
  if (!fbmem)
    return;
  if (alpha >= 256) {
    if (fbw == CW && fbh == CH) {
      for (yy = 0; yy < CH; yy++)
        memcpy(dst + (size_t)yy * fbstride_px, cv + (size_t)yy * CW, CW * 4);
    } else if (!rot_ccw) {
      for (yy = 0; yy < fbh; yy++) {
        uint32_t *d = dst + (size_t)yy * fbstride_px;
        for (xx = 0; xx < fbw; xx++)
          d[xx] = cv[(size_t)(CH - 1 - xx) * CW + yy];
      }
    } else {
      for (yy = 0; yy < fbh; yy++) {
        uint32_t *d = dst + (size_t)yy * fbstride_px;
        for (xx = 0; xx < fbw; xx++)
          d[xx] = cv[(size_t)xx * CW + (CW - 1 - yy)];
      }
    }
  } else {
    for (yy = 0; yy < fbh; yy++) {
      uint32_t *d = dst + (size_t)yy * fbstride_px;
      for (xx = 0; xx < fbw; xx++) {
        uint32_t v = (!rot_ccw) ? cv[(size_t)(CH - 1 - xx) * CW + yy]
                                : cv[(size_t)xx * CW + (CW - 1 - yy)];
        if (fbw == CW && fbh == CH)
          v = cv[(size_t)yy * CW + xx];
        d[xx] = 0xFF000000u |
                ((((v & 0x00FF00FFu) * alpha) >> 8) & 0x00FF00FFu) |
                ((((v & 0x0000FF00u) * alpha) >> 8) & 0x0000FF00u);
      }
    }
  }
  vi.yoffset = (nbuf == 2) ? (uint32_t)(b * fbh) : 0;
  ioctl(fbfd, FBIOPAN_DISPLAY, &vi);
  curbuf = b;
  last_flush_ms = now_ms() - a;
}

static void flush(void) { flush_alpha(256); }

/* Kismi (dirty-rect) framebuffer guncelleme: sadece degisen dikdortgeni aktif
   ekran tamponuna yazar (tam ekran 854x480 rotasyon ve FBIOPAN_DISPLAY yok). */
static void flush_rect(int rx, int ry, int rw, int rh) {
  uint32_t *dst;
  int xx, yy;
  if (!fbmem || rw <= 0 || rh <= 0)
    return;
  if (rx < 0) { rw += rx; rx = 0; }
  if (ry < 0) { rh += ry; ry = 0; }
  if (rx + rw > CW) rw = CW - rx;
  if (ry + rh > CH) rh = CH - ry;
  if (rw <= 0 || rh <= 0)
    return;
  dst = fbmem + (size_t)curbuf * fbh * fbstride_px;
  if (fbw == CW && fbh == CH) {
    for (yy = ry; yy < ry + rh; yy++)
      memcpy(dst + (size_t)yy * fbstride_px + rx,
             cv + (size_t)yy * CW + rx, (size_t)rw * 4);
  } else if (!rot_ccw) {
    int x0 = CH - ry - rh;
    int x1 = CH - ry;
    for (yy = rx; yy < rx + rw; yy++) {
      uint32_t *d = dst + (size_t)yy * fbstride_px;
      for (xx = x0; xx < x1; xx++)
        d[xx] = cv[(size_t)(CH - 1 - xx) * CW + yy];
    }
  } else {
    int y0 = CW - rx - rw;
    int y1 = CW - rx;
    for (yy = y0; yy < y1; yy++) {
      uint32_t *d = dst + (size_t)yy * fbstride_px;
      for (xx = ry; xx < ry + rh; xx++)
        d[xx] = cv[(size_t)xx * CW + (CW - 1 - yy)];
    }
  }
}

/* ---------------------------------------------------------------- UDP motor */
static int ucmd(const char *json, int wait_ms, char *rep, int repsz) {
  struct sockaddr_in a;
  struct pollfd p;
  int n = -1;
  int s = socket(AF_INET, SOCK_DGRAM | SOCK_CLOEXEC, 0);
  if (s < 0)
    return -1;
  memset(&a, 0, sizeof a);
  a.sin_family = AF_INET;
  a.sin_port = htons(7080);
  a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  sendto(s, json, strlen(json), 0, (struct sockaddr *)&a, sizeof a);
  if (wait_ms > 0 && rep && repsz > 1) {
    p.fd = s;
    p.events = POLLIN;
    p.revents = 0;
    if (poll(&p, 1, wait_ms) > 0) {
      n = (int)recv(s, rep, repsz - 1, 0);
      if (n >= 0)
        rep[n] = 0;
    }
  }
  close(s);
  return n;
}

/* stok UI'nin acilista motora yolladigi komutlar (ilk goruldugu sira) */
static const char *INIT_CMDS[] = {
    "{\"cmd\":61,\"ret\":1,\"value\":70}",
    "{\"cmd\":62,\"ret\":1,\"value\":50}",
    "{\"cmd\":63,\"ret\":1,\"value\":50}",
    "{\"cmd\":84,\"ret\":1}",
    "{\"cmd\":86,\"ret\":1}",
    "{\"cmd\":88,\"ret\":1,\"value\":0}",
    "{\"cmd\":89,\"ret\":1,\"value\":1}",
    "{\"cmd\":94,\"ret\":2,\"juices_mode\":0}",
    "{\"cmd\":37,\"ret\":1,\"value\":70}",
    "{\"cmd\":64,\"ret\":1,\"value\":50}",
    "{\"cmd\":4,\"ret\":2,\"device_type\":1}",
    "{\"cmd\":49,\"ret\":1}",
    "{\"cmd\":24,\"ret\":1}",
    "{\"cmd\":25,\"ret\":1}",
    "{\"cmd\":26,\"ret\":1}",
    "{\"cmd\":65,\"ret\":1}",
    "{\"cmd\":98,\"ret\":1}",
    "{\"cmd\":87,\"ret\":1}",
    "{\"cmd\":93,\"ret\":1}",
    "{\"cmd\":75,\"ret\":2}",
    "{\"cmd\":74,\"ret\":2}",
    "{\"cmd\":70,\"ret\":1}",
    "{\"cmd\":72,\"ret\":1}",
    "{\"cmd\":73,\"ret\":1}",
    "{\"cmd\":35,\"ret\":1}",
    "{\"cmd\":153,\"ret\":1,\"value\":0}",
    "{\"cmd\":101,\"ret\":2,\"src_w\":854,\"src_h\":480}",
    "{\"cmd\":92,\"ret\":1,\"value\":0}",
    "{\"cmd\":100,\"ret\":10}",
    "{\"cmd\":6,\"ret\":10}",
    "{\"cmd\":9,\"ret\":2}",
    "{\"cmd\":16,\"ret\":2}",
    "{\"cmd\":115,\"ret\":1,\"value\":0}",
    "{\"cmd\":116,\"ret\":1,\"value\":63}",
    "{\"cmd\":117,\"ret\":1,\"value\":63}",
    "{\"cmd\":118,\"ret\":1,\"value\":0}",
    "{\"cmd\":90,\"ret\":1}",
    "{\"cmd\":85,\"ret\":1}",
    "{\"cmd\":107,\"ret\":2,\"sys_time_sone\":13}",
    "{\"cmd\":113,\"ret\":1}",
    "{\"cmd\":140,\"ret\":2}",
    NULL};

/* durum sorgulari (sadece cevaplari loglanir) */
static const char *POLL_CMDS[] = {"{\"cmd\":24,\"ret\":1}",
                                  "{\"cmd\":25,\"ret\":1}",
                                  "{\"cmd\":26,\"ret\":1}",
                                  "{\"cmd\":35,\"ret\":1}",
                                  "{\"cmd\":49,\"ret\":1}",
                                  "{\"cmd\":65,\"ret\":1}",
                                  "{\"cmd\":70,\"ret\":1}",
                                  "{\"cmd\":72,\"ret\":1}",
                                  "{\"cmd\":73,\"ret\":1}",
                                  "{\"cmd\":85,\"ret\":1}",
                                  "{\"cmd\":87,\"ret\":1}",
                                  "{\"cmd\":90,\"ret\":1}",
                                  "{\"cmd\":93,\"ret\":1}",
                                  "{\"cmd\":98,\"ret\":1}",
                                  NULL};
#define NPOLL 14
static char poll_last[NPOLL][40];

/* ---------------------------------------------------------------- tui_msg
 * (motor -> UI) */
static int tuifd = -1, tuicli = -1;

static void tui_init(void) {
  struct sockaddr_un a;
  tuifd = socket(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0);
  if (tuifd < 0) {
    L("TUI socket fail");
    return;
  }
  memset(&a, 0, sizeof a);
  a.sun_family = AF_UNIX;
  strcpy(a.sun_path, "/tmp/tui_msg");
  unlink(a.sun_path);
  if (bind(tuifd, (struct sockaddr *)&a, sizeof a) < 0 ||
      listen(tuifd, 2) < 0) {
    L("TUI bind/listen fail errno=%d", errno);
    close(tuifd);
    tuifd = -1;
    return;
  }
  L("TUI /tmp/tui_msg hazir");
}

/* ---------------------------------------------------------------- girdi */
struct tev {
  uint32_t s, us;
  uint16_t type, code;
  int32_t value;
}; /* 16 bayt (32-bit kernel) */

#define MAXIN 6
static int infd[MAXIN], ninp, touchfd = -1;
static int tmaxx, tmaxy;
static int ts_swap, ts_flipx, ts_flipy;
static int rawlog_left = 300;
static char tname[64];
static int opened[10];

/* sadece henuz acilmamis event cihazlarini acar; tekrar tekrar cagrilabilir */
static void open_inputs(void) {
  int i;
  for (i = 0; i < 10; i++) {
    char p[32], nm[80];
    int fd;
    if (opened[i])
      continue;
    snprintf(p, sizeof p, "/dev/input/event%d", i);
    fd = open(p, O_RDONLY | O_NONBLOCK | O_CLOEXEC);
    if (fd < 0)
      continue;
    opened[i] = 1;
    memset(nm, 0, sizeof nm);
    ioctl(fd, EVIOCGNAME(sizeof nm - 1), nm);
    L("INPUT %s name=\"%s\"", p, nm);
    if (touchfd < 0 && (strcasestr(nm, "sitronix") || strcasestr(nm, "touch") ||
                        strcasestr(nm, "goodix"))) {
      struct input_absinfo ax, ay;
      memset(&ax, 0, sizeof ax);
      memset(&ay, 0, sizeof ay);
      ioctl(fd, EVIOCGABS(ABS_MT_POSITION_X), &ax);
      ioctl(fd, EVIOCGABS(ABS_MT_POSITION_Y), &ay);
      tmaxx = ax.maximum;
      tmaxy = ay.maximum;
      snprintf(tname, sizeof tname, "%s", nm);
      L("TOUCH dev=%s ABS_X min=%d max=%d  ABS_Y min=%d max=%d", p, ax.minimum,
        ax.maximum, ay.minimum, ay.maximum);
      touchfd = fd;
    } else if (ninp < MAXIN) {
      infd[ninp++] = fd;
    } else {
      close(fd);
    }
  }
}

/* tani: dosyanin icerigini loga yaz (kabuk kullanmadan) */
static void dump_file(const char *path) {
  char b[512];
  FILE *f = fopen(path, "re");
  L("DUMP %s", path);
  if (!f) {
    L("  (acilamadi errno=%d)", errno);
    return;
  }
  while (fgets(b, sizeof b, f)) {
    size_t n = strlen(b);
    if (n && b[n - 1] == '\n')
      b[n - 1] = 0;
    L("  %s", b);
  }
  fclose(f);
}

static void map_xy(int rx, int ry, int *x, int *y) {
  /* Olcum: sitronix surucusu ABS araligini dikey panel (479x853) diye
     bildiriyor ama gelen degerler zaten yatay UI koordinati (0..853, 0..479).
     1:1 esleme. */
  int mx = CW - 1;
  int my = CH - 1;
  int t;
  if (ts_swap) {
    t = rx;
    rx = ry;
    ry = t;
    t = mx;
    mx = my;
    my = t;
  }
  if (ts_flipx)
    rx = mx - rx;
  if (ts_flipy)
    ry = my - ry;
  if (rx < 0)
    rx = 0;
  if (ry < 0)
    ry = 0;
  *x = (int)((long)rx * (CW - 1) / mx);
  *y = (int)((long)ry * (CH - 1) / my);
  if (*x > CW - 1)
    *x = CW - 1;
  if (*y > CH - 1)
    *y = CH - 1;
}

/* ---------------------------------------------------------------- UI durumu */
static int mode = 0;
static int prev_mode = 1;
static int dirty;
static long last_redraw;
static int engine_ok;
static long engine_ms = -1, first_frame_ms = -1;
static double first_frame_up;
static int lrx, lry, lx = -1, ly = -1, ltouch;
static char keyline[64] = "KEY: -";
static long cp_cmd_ms = -1;
static int run = 1;

static int inrect(int x, int y, int rx, int ry, int rw, int rh) {
  return x >= rx && x < rx + rw && y >= ry && y < ry + rh;
}

static void draw_splash(void) {
  rect(0, 0, CW, CH, C_BG);
  textc(CW / 2, 170, "TM535 TMOS", 6, C_WHITE);
  textc(CW / 2, 260, "STARTING...", 3, C_GRAY);
}

static void start_carplay(void);
static void start_androidauto(void);
static void stop_carplay(void);

#include "ui/tm_ui.inc"

static void start_link_mode(int jm, const char *tag) {
  long a = now_ms();
  char cmd94[64];
  char cmd40[128];
  const char *seq[5];
  snprintf(cmd94, sizeof cmd94, "{\"cmd\":94,\"ret\":2,\"juices_mode\":%d}", jm);
  /* CarPlay: 864x480 YUV | Android Auto: 1280x736 (16-hizali 720p) YUV */
  snprintf(cmd40, sizeof cmd40,
           "{\"cmd\":40,\"ret\":2,\"x\":0,\"y\":0,\"win_w\":854,\"win_h\":480,\"img_w\":%d,\"img_h\":%d}",
           jm ? 1280 : 864, jm ? 736 : 480);
  seq[0] = cmd94;
  seq[1] = "{\"cmd\":56,\"ret\":1}";
  seq[2] = "{\"cmd\":50,\"ret\":1,\"value\":3}";
  seq[3] = cmd40;
  seq[4] = "{\"cmd\":51,\"ret\":1}";
  L("%s START (juices_mode=%d)", tag, jm);
  for (int i = 0; i < 5; i++) {
    ucmd(seq[i], 0, NULL, 0);
    usleep(1500);
  }
  cp_cmd_ms = now_ms() - a;
  auto_armed = 0;
  mode = M_CARPLAY;
  redraw();
  L("%s START komutlari %ld ms, ekran %ld ms", tag, cp_cmd_ms, now_ms() - a);
}

static void start_carplay(void) { start_link_mode(0, "CARPLAY"); }
static void start_androidauto(void) { start_link_mode(1, "ANDROID_AUTO"); }

static void stop_carplay(void) {
  L("CARPLAY STOP");
  ucmd("{\"cmd\":52,\"ret\":2}", 0, NULL, 0);
  mode = M_MENU;
  redraw();
}

/* MT protocol B, sadece slot 0 */
static int cur_slot, touching, p_down, p_up, p_dirty, trx, try_;

static void touch_event(const struct tev *e) {
  if (rawlog_left > 0) {
    rawlog_left--;
    L("RAW touch type=%u code=%u val=%d", e->type, e->code, e->value);
  }
  if (e->type == EV_ABS) {
    if (e->code == ABS_MT_SLOT)
      cur_slot = e->value;
    else if (cur_slot == 0) {
      if (e->code == ABS_MT_TRACKING_ID) {
        if (e->value < 0)
          p_up = 1;
        else
          p_down = 1;
      } else if (e->code == ABS_MT_POSITION_X) {
        trx = e->value;
        p_dirty = 1;
      } else if (e->code == ABS_MT_POSITION_Y) {
        try_ = e->value;
        p_dirty = 1;
      }
    }
  } else if (e->type == EV_SYN && e->code == SYN_REPORT) {
    if (p_up) {
      if (touching) {
        touching = 0;
        handle_touch(0, trx, try_);
      }
    } else if (p_down && (!touching || g_focus_mode)) {
      touching = 1;
      handle_touch(1, trx, try_);
    } else if (touching && p_dirty) {
      handle_touch(2, trx, try_);
    }
    p_down = p_up = p_dirty = 0;
  }
}

static void key_event(int idx, const struct tev *e) {
  if (e->type != 1)
    return;
  snprintf(keyline, sizeof keyline, "KEY EV%d T%u C%u V%d", idx, e->type,
           e->code, e->value);
  if (rawlog_left > 0)
    L("RAW key idx=%d type=%u code=%u val=%d", idx, e->type, e->code, e->value);
  if (g_focus_mode && e->value == 1) {
    focus_mode_set(0);
    return;
  }
  if (mode != M_CARPLAY)
    dirty = 1;
}

/* ---------------------------------------------------------------- main */
static void on_term(int s) {
  (void)s;
  run = 0;
}

static int wait_engine(int max_ms) {
  long a = now_ms();
  char rep[64];
  while (now_ms() - a < max_ms && run) {
    if (ucmd("{\"cmd\":0,\"ret\":1}", 150, rep, sizeof rep) >= 0) {
      L("ENGINE cevap verdi: \"%s\"", rep);
      return 1;
    }
    usleep(30000);
  }
  return 0;
}

static void fix_carplay_ini(void) {
  FILE *f = fopen("/mnt/UDISK/carplay.ini", "re");
  char *buf, *out;
  size_t n, pos = 0, opos = 0;
  int changed = 0;
  if (!f)
    return;
  buf = (char *)malloc(8192);
  out = (char *)malloc(8192);
  if (!buf || !out) {
    free(buf);
    free(out);
    fclose(f);
    return;
  }
  n = fread(buf, 1, 8191, f);
  fclose(f);
  buf[n] = 0;
  while (pos < n) {
    size_t eol = pos;
    while (eol < n && buf[eol] != '\n')
      eol++;
    size_t len = eol - pos;
    if (len >= 11 && strncmp(buf + pos, "oemIconPath", 11) == 0) {
      if (!strstr(buf + pos, "/usr/bin/cp_home.png") ||
          (size_t)(strstr(buf + pos, "/usr/bin/cp_home.png") - (buf + pos)) > len) {
        const char *rep = "oemIconPath = /usr/bin/cp_home.png\n";
        size_t rl = strlen(rep);
        if (opos + rl < 8190) {
          memcpy(out + opos, rep, rl);
          opos += rl;
        }
        changed = 1;
        pos = (eol < n) ? eol + 1 : n;
        continue;
      }
    } else if (len >= 12 && strncmp(buf + pos, "oemIconLabel", 12) == 0) {
      if (!strstr(buf + pos, "TripMate") ||
          (size_t)(strstr(buf + pos, "TripMate") - (buf + pos)) > len) {
        const char *rep = "oemIconLabel = TripMate\n";
        size_t rl = strlen(rep);
        if (opos + rl < 8190) {
          memcpy(out + opos, rep, rl);
          opos += rl;
        }
        changed = 1;
        pos = (eol < n) ? eol + 1 : n;
        continue;
      }
    }
    if (opos + len + 1 < 8190) {
      memcpy(out + opos, buf + pos, len);
      opos += len;
      if (eol < n)
        out[opos++] = '\n';
    }
    pos = (eol < n) ? eol + 1 : n;
  }
  if (changed) {
    f = fopen("/mnt/UDISK/carplay.ini", "we");
    if (f) {
      fwrite(out, 1, opos, f);
      fflush(f);
      fsync(fileno(f));
      fclose(f);
      L("carplay.ini oemIconPath -> /usr/bin/cp_home.png guncellendi");
    }
  }
  free(buf);
  free(out);
}

int main(void) {
  struct pollfd pf[16];
  int i, pidx = 0;
  long last_poll = 0, last_sync = 0, last_scan = 0, last_p49 = 0;
  int diag = 0;

  clock_gettime(CLOCK_MONOTONIC, &t0);
  up_start = uptime_s();
  signal(SIGPIPE, SIG_IGN);
  signal(SIGTERM, on_term);
  signal(SIGINT, on_term);
  mkdir(SDIR, 0777);
  lg = fopen(SDIR "/tm535.log", "we");
  L("tm535 basladi, uptime=%.2f", up_start);

  rot_ccw = flag("ROT_CCW");
  ts_swap = flag("TS_SWAP");
  ts_flipx = flag("TS_FLIPX");
  ts_flipy = flag("TS_FLIPY");
  L("bayraklar ROT_CCW=%d TS_SWAP=%d TS_FLIPX=%d TS_FLIPY=%d", rot_ccw, ts_swap,
    ts_flipx, ts_flipy);
  fix_carplay_ini();

  cfg_load();
  apply_theme(0);
  break_reset(BREAK_MINS[g_break_idx]);

  /* 1) ilk kareyi hemen ciz, ardindan beklemeden BT/Wi-Fi/CarPlay motorunu (mpp_app)
        fade-in ile paralel baslat */
  if (fb_init() == 0) {
    int s;
    mode = M_MENU;
    draw_menu();
    flush_alpha(32);
    tui_init();
    setenv("LD_LIBRARY_PATH", "/usr/lib/eyesee-mpp", 1);
    if (chdir("/") != 0)
      L("chdir fail");
    {
      int r = system("mpp_app > /dev/null 2>&1 &");
      L("mpp_app ilk kareyle paralel baslatildi system()=%d", r);
    }
    for (s = 2; s <= 8; s++) {
      flush_alpha((unsigned)(256 * s / 8));
      usleep(10000);
    }
    first_frame_ms = now_ms();
    first_frame_up = uptime_s();
    L("FIRST_FRAME ms=%ld uptime=%.2f", first_frame_ms, first_frame_up);
  } else {
    L("fb baslatilamadi, cikiliyor");
    return 1;
  }

  /* 2) dokunmatik / tuslar: motor suruculeri yukleyene kadar ana donguda aranir
   */
  open_inputs();

  /* 3) motor hazir mi */
  engine_ok = wait_engine(20000);
  engine_ms = now_ms();
  L("ENGINE hazir=%d ms=%ld", engine_ok, engine_ms);
  open_inputs();
  if (engine_ok) {
    char c94[64];
    for (i = 0; INIT_CMDS[i]; i++) {
      if (strstr(INIT_CMDS[i], "\"cmd\":94")) {
        snprintf(c94, sizeof c94, "{\"cmd\":94,\"ret\":2,\"juices_mode\":%d}",
                 g_link_mode ? 1 : 0);
        ucmd(c94, 0, NULL, 0);
      } else {
        ucmd(INIT_CMDS[i], 0, NULL, 0);
      }
      usleep(1500);
    }
    L("INIT komutlari gonderildi (%d adet, juices_mode=%d)", i, g_link_mode ? 1 : 0);
    g_night_cur = -1;
    apply_theme(1);
    bri_send();
  }

  mode = M_MENU;
  redraw();
  L("MENU cizildi ms=%ld", now_ms());

  while (run) {
    int n = 0, k, r;
    if (touchfd >= 0) {
      pf[n].fd = touchfd;
      pf[n].events = POLLIN;
      pf[n].revents = 0;
      n++;
    }
    for (k = 0; k < ninp; k++) {
      pf[n].fd = infd[k];
      pf[n].events = POLLIN;
      pf[n].revents = 0;
      n++;
    }
    if (tuifd >= 0) {
      pf[n].fd = tuifd;
      pf[n].events = POLLIN;
      pf[n].revents = 0;
      n++;
    }
    if (tuicli >= 0) {
      pf[n].fd = tuicli;
      pf[n].events = POLLIN;
      pf[n].revents = 0;
      n++;
    }
    r = poll(pf, n, 20);
    if (r > 0) {
      for (k = 0; k < n; k++) {
        if (!(pf[k].revents & (POLLIN | POLLHUP)))
          continue;
        if (pf[k].fd == touchfd) {
          struct tev ev[32];
          ssize_t m = read(touchfd, ev, sizeof ev);
          int j;
          for (j = 0; j < (int)(m / (ssize_t)sizeof(struct tev)); j++)
            touch_event(&ev[j]);
        } else if (pf[k].fd == tuifd) {
          int c = accept(tuifd, NULL, NULL);
          if (c >= 0) {
            if (tuicli >= 0)
              close(tuicli);
            tuicli = c;
            fcntl(c, F_SETFD, FD_CLOEXEC);
            L("TUI motor baglandi");
          }
        } else if (pf[k].fd == tuicli) {
          unsigned char b[64];
          ssize_t m = read(tuicli, b, sizeof b);
          if (m <= 0) {
            close(tuicli);
            tuicli = -1;
            L("TUI motor koptu");
          } else {
            int j;
            char hx[200];
            FILE *tf;
            hx[0] = 0;
            for (j = 0; j < m && j < 40; j++)
              sprintf(hx + strlen(hx), "%02x", b[j]);
            L("TUI event %zd bayt: %s", m, hx);
            tf = fopen("/tmp/tui_events.log", "ae");
            if (tf) {
              fprintf(tf, "%ld mode=%d len=%zd hex=%s\n", now_ms(), mode, m, hx);
              fclose(tf);
            }
            for (j = 0; j + 4 <= (int)m; j += 4) {
              uint32_t tcmd = 0;
              memcpy(&tcmd, b + j, 4);
              if ((tcmd == 0x1004u || tcmd == 0x2095u || tcmd == 0x2096u ||
                   tcmd == 0x200au || tcmd == 0x200bu || tcmd == 0x2009u) &&
                  mode == M_CARPLAY) {
                L("TUI CARPLAY HOME (0x%x) -> ana menuye donuluyor", tcmd);
                stop_carplay();
                break;
              }
            }
          }
        } else {
          int idx;
          for (idx = 0; idx < ninp; idx++) {
            if (pf[k].fd == infd[idx]) {
              struct tev ev[16];
              ssize_t m = read(infd[idx], ev, sizeof ev);
              int j;
              for (j = 0; j < (int)(m / (ssize_t)sizeof(struct tev)); j++)
                key_event(idx, &ev[j]);
            }
          }
        }
      }
    }
    /* durum sorgulari: 100 ms'de bir tane, sadece degisimi logla */
    if (engine_ok && now_ms() - last_poll >= 100) {
      char rep[40];
      int n2;
      last_poll = now_ms();
      rep[0] = 0;
      n2 = ucmd(POLL_CMDS[pidx], 40, rep, sizeof rep);
      if (n2 >= 0 &&
          strncmp(rep, poll_last[pidx], sizeof poll_last[pidx] - 1) != 0) {
        snprintf(poll_last[pidx], sizeof poll_last[pidx], "%s", rep);
        L("STAT %s -> \"%s\"", POLL_CMDS[pidx], rep);
      }
      pidx = (pidx + 1) % NPOLL;
    }
    /* telefon baglaninca CarPlay otomatik baslasin: stok uygulama da cmd 49'u
       ~300 ms'de bir sorgular ve cevap "2" olunca hemen cmd 56 ile baslatir. */
    if (engine_ok && now_ms() - last_p49 >= 300) {
      char r49[16];
      int n49;
      last_p49 = now_ms();
      r49[0] = 0;
      n49 = ucmd("{\"cmd\":49,\"ret\":1}", 40, r49, sizeof r49);
      if (n49 >= 0) {
        int v49 = atoi(r49);
        int cp_ok = ((v49 & 0xF) == 2);
        int aa_ok = (((v49 >> 4) & 0xF) >= 1);
        if (v49 == 0) {
          if (g_link_connected) {
            g_link_connected = 0;
            if (mode == M_RIDEPLAY || mode == M_MENU) dirty = 1;
          }
          auto_armed = 1;
          if (mode == M_CARPLAY) {
            L("AUTO LINK bitti (telefon ayrildi)");
            stop_carplay();
          }
        } else if (cp_ok || aa_ok) {
          if (!g_link_connected) {
            g_link_connected = 1;
            if (mode == M_RIDEPLAY || mode == M_MENU) dirty = 1;
          }
          if (g_auto_cp && (mode == M_MENU || mode == M_RIDEPLAY) && auto_armed) {
            auto_armed = 0;
            L("AUTO LINK baslatiliyor (cmd49=%d, cp=%d, aa=%d)", v49, cp_ok, aa_ok);
            if (aa_ok) start_androidauto();
            else start_carplay();
          }
        }
      }
    }
    /* dokunmatik henuz yoksa 200 ms'de bir tekrar ara; gec gelen cihazlari da
     * yakalar */
    if (touchfd < 0 && now_ms() - last_scan >= 200) {
      last_scan = now_ms();
      open_inputs();
      if (touchfd >= 0) {
        L("TOUCH gec bulundu ms=%ld", now_ms());
        dirty = 1;
      }
    }
    /* tani: dokunmatik hala yoksa 3 ve 8 sn'de sistem durumunu dok */
    if (touchfd < 0 &&
        ((diag == 0 && now_ms() >= 3000) || (diag == 1 && now_ms() >= 8000))) {
      diag++;
      dump_file("/proc/bus/input/devices");
      dump_file("/proc/modules");
    }
    if (now_ms() - last_redraw >= 1000) {
      time_t tt = time(NULL);
      struct tm *tmv = localtime(&tt);
      if (mode == M_MENU && tmv->tm_hour * 60 + tmv->tm_min != clock_min)
        dirty = 1;
      if ((mode == M_SUB && g_sub == SUB_INFO && g_sm_on) ||
          (mode == M_SETTINGS && g_set_tab == 4 && g_set_pg == PG_INFO && g_sm_on)) {
        sysmon_poll();
        dirty = 1;
      }
      if (night_now() != g_night_cur)
        apply_theme(1);
      break_poll();
    }
    if (mode == M_MENU && press == H_FOCUS && !g_focus_hold_fired &&
        !g_focus_mode && g_focus_enabled && now_ms() - g_press_ms >= 2000) {
      g_focus_hold_fired = 1;
      press = -1;
      dirty = 1;
      focus_mode_set(1);
    }
    if (mode == M_RIDEPLAY && g_rp_hold >= 0 && !g_rp_hold_fired &&
        now_ms() - g_rp_press_ms >= 2000) {
      g_rp_hold_fired = 1;
      g_link_mode = g_rp_hold;
      g_rp_hold = -1;
      cfg_save();
      if (engine_ok) {
        char c94[64];
        snprintf(c94, sizeof c94, "{\"cmd\":94,\"ret\":2,\"juices_mode\":%d}",
                 g_link_mode ? 1 : 0);
        ucmd(c94, 0, NULL, 0);
        usleep(2000);
        ucmd("{\"cmd\":56,\"ret\":1}", 0, NULL, 0);
        usleep(2000);
        ucmd("{\"cmd\":50,\"ret\":1,\"value\":3}", 0, NULL, 0);
      }
      show_toast(g_link_mode ? TR("Android Auto modu aktif")
                             : TR("Apple CarPlay modu aktif"));
      dirty = 1;
    }
    if ((g_toast[0] || g_toast_bri >= 0) && now_ms() > g_toast_until) {
      g_toast[0] = 0;
      g_toast_bri = -1;
      dirty = 1;
    }
    if (mode == M_CARPLAY && g_nd_dirty && !g_focus_mode) {
      carplay_notch_update(g_nd_old_cx);
      g_nd_dirty = 0;
    }
    if (mode == M_CARPLAY && g_fb_dirty && !g_focus_mode) {
      carplay_float_update(g_fb_old_x, g_fb_old_y);
      g_fb_dirty = 0;
    }
    if (dirty && !g_focus_mode && mode != M_CARPLAY &&
        now_ms() - last_redraw >= 33)
      redraw();
    if (now_ms() - last_sync >= 2000) {
      last_sync = now_ms();
      if (lg)
        fsync(fileno(lg));
    }
  }
  L("cikis");
  return 0;
}
