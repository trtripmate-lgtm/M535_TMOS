/* ==========================================================================
 * tm_wota.inc — M535 Wi-Fi Tarama + QWERTY Klavye + GitHub HTTPS OTA + MTD4 Flash
 * ========================================================================== */
#ifndef TM_WOTA_INC
#define TM_WOTA_INC

#include <dlfcn.h>
#include <netdb.h>
#include <pthread.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <sys/reboot.h>
#include <sys/mman.h>
#include <net/if.h>
#include <arpa/inet.h>
#include "../tm_ab.h"

#define M535_VER_STR      "1.2.13"
#define M535_VER_CODE     100213u
#define M535_OTA_JSON_URL "https://raw.githubusercontent.com/trtripmate-lgtm/OTA/main/m535/latest.json"
#define M535_WIFI_CONF    "/mnt/UDISK/wifi_sta.conf"
#define M535_OTA_TMP      "/tmp/ota_usr.upgrade"
#define M535_OTA_APP_TMP  "/tmp/ota_app.gz"

typedef struct {
    char ssid[64];
    int  rssi;
    int  locked;
    int  saved;
} wota_net_t;

enum {
    WOTA_ST_SCAN = 0,
    WOTA_ST_LIST,
    WOTA_ST_KB,
    WOTA_ST_CONN,
    WOTA_ST_CHK,
    WOTA_ST_READY,
    WOTA_ST_DL,
    WOTA_ST_FLASH,
    WOTA_ST_UPTODATE,
    WOTA_ST_ERR
};

static volatile int  g_wota_st = WOTA_ST_LIST;
static wota_net_t    g_wota_nets[16];
static int           g_wota_net_n = 0;
static int           g_wota_page = 0;
static char          g_wota_ssid[64] = "";
static char          g_wota_psk[64] = "";
static int           g_wota_show_psk = 0;
static int           g_wota_kb_mode = 0; /* 0=abc, 1=ABC, 2=123# */
static char          g_wota_msg[160] = "Wi-Fi a\xC4\x9Flar\xC4\xB1 taran\xC4\xB1yor...";
static char          g_wota_ip[32] = "";
static volatile int  g_wota_dl_pct = 0;
static uint32_t      g_wota_new_code = 0;
static char          g_wota_new_ver[32] = "";
static char          g_wota_new_url[512] = "";
static char          g_wota_app_url[512] = "";
static char          g_wota_app_sha[72] = "";
static uint32_t      g_wota_min_base = 0;
static int           g_wota_use_ab = 0;
static char          g_wota_new_log[256] = "";
static int           g_wota_sta_dirty = 0;

static int wota_load_psk(const char *ssid, char *out_psk, size_t max_len)
{
    FILE *f = fopen(M535_WIFI_CONF, "re");
    char ln[192];
    int ok = 0;
    if (!f) return 0;
    while (fgets(ln, sizeof ln, f)) {
        size_t L2 = strlen(ln);
        char *tab;
        while (L2 > 0 && (ln[L2 - 1] == '\n' || ln[L2 - 1] == '\r')) ln[--L2] = 0;
        tab = strchr(ln, '\t');
        if (!tab) continue;
        *tab = 0;
        if (strcmp(ln, ssid) == 0) {
            snprintf(out_psk, max_len, "%s", tab + 1);
            ok = 1;
            break;
        }
    }
    fclose(f);
    return ok;
}

static void wota_save_psk(const char *ssid, const char *psk)
{
    char keep[16][192];
    int kn = 0, i;
    FILE *f = fopen(M535_WIFI_CONF, "re");
    if (f) {
        char ln[192];
        while (kn < 15 && fgets(ln, sizeof ln, f)) {
            size_t L2 = strlen(ln);
            char tmp[192], *tab;
            while (L2 > 0 && (ln[L2 - 1] == '\n' || ln[L2 - 1] == '\r')) ln[--L2] = 0;
            snprintf(tmp, sizeof tmp, "%s", ln);
            tab = strchr(tmp, '\t');
            if (tab) { *tab = 0; if (strcmp(tmp, ssid) == 0) continue; }
            if (ln[0]) snprintf(keep[kn++], 192, "%s", ln);
        }
        fclose(f);
    }
    f = fopen(M535_WIFI_CONF, "we");
    if (!f) return;
    fprintf(f, "%s\t%s\n", ssid, psk);
    for (i = 0; i < kn; i++) fprintf(f, "%s\n", keep[i]);
    fflush(f);
    fsync(fileno(f));
    fclose(f);
}

/* ---- OpenSSL 1.1 dinamik HTTPS istemcisi ---- */
typedef struct ssl_ctx_st SSL_CTX;
typedef struct ssl_st SSL;
static void *g_hssl = NULL, *g_hcry = NULL;
static const void *(*fn_TLS_client_method)(void) = NULL;
static SSL_CTX *(*fn_SSL_CTX_new)(const void *) = NULL;
static void (*fn_SSL_CTX_free)(SSL_CTX *) = NULL;
static SSL *(*fn_SSL_new)(SSL_CTX *) = NULL;
static void (*fn_SSL_free)(SSL *) = NULL;
static int (*fn_SSL_set_fd)(SSL *, int) = NULL;
static long (*fn_SSL_ctrl)(SSL *, int, long, void *) = NULL;
static int (*fn_SSL_connect)(SSL *) = NULL;
static int (*fn_SSL_write)(SSL *, const void *, int) = NULL;
static int (*fn_SSL_read)(SSL *, void *, int) = NULL;

static int wota_ssl_init(void)
{
    if (fn_SSL_new) return 1;
    g_hcry = dlopen("/lib/libcrypto.so.1.1", RTLD_LAZY | RTLD_GLOBAL);
    if (!g_hcry) g_hcry = dlopen("libcrypto.so.1.1", RTLD_LAZY | RTLD_GLOBAL);
    g_hssl = dlopen("/lib/libssl.so.1.1", RTLD_LAZY | RTLD_GLOBAL);
    if (!g_hssl) g_hssl = dlopen("libssl.so.1.1", RTLD_LAZY | RTLD_GLOBAL);
    if (!g_hssl) return 0;
    fn_TLS_client_method = dlsym(g_hssl, "TLS_client_method");
    fn_SSL_CTX_new       = dlsym(g_hssl, "SSL_CTX_new");
    fn_SSL_CTX_free      = dlsym(g_hssl, "SSL_CTX_free");
    fn_SSL_new           = dlsym(g_hssl, "SSL_new");
    fn_SSL_free          = dlsym(g_hssl, "SSL_free");
    fn_SSL_set_fd        = dlsym(g_hssl, "SSL_set_fd");
    fn_SSL_ctrl          = dlsym(g_hssl, "SSL_ctrl");
    fn_SSL_connect       = dlsym(g_hssl, "SSL_connect");
    fn_SSL_write         = dlsym(g_hssl, "SSL_write");
    fn_SSL_read          = dlsym(g_hssl, "SSL_read");
    return fn_TLS_client_method && fn_SSL_CTX_new && fn_SSL_new &&
           fn_SSL_set_fd && fn_SSL_connect && fn_SSL_write && fn_SSL_read;
}

static int wota_tcp_connect(const char *host, const char *port)
{
    struct addrinfo hints, *res = NULL, *rp;
    int fd = -1;
    memset(&hints, 0, sizeof hints);
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    if (getaddrinfo(host, port, &hints, &res) != 0 || !res) return -1;
    for (rp = res; rp; rp = rp->ai_next) {
        struct timeval tv = { 25, 0 };
        fd = socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
        if (fd < 0) continue;
        setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof tv);
        setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof tv);
        if (connect(fd, rp->ai_addr, rp->ai_addrlen) == 0) break;
        close(fd);
        fd = -1;
    }
    freeaddrinfo(res);
    return fd;
}

static char *wota_strcasestr(const char *h, const char *n)
{
    size_t nl = strlen(n);
    if (!nl) return (char *)h;
    for (; *h; h++) {
        if (strncasecmp(h, n, nl) == 0) return (char *)h;
    }
    return NULL;
}

static int wota_https_fetch(const char *url_in, char *out_buf, size_t out_cap,
                            const char *out_file, volatile int *pct_out)
{
    char cur_url[2048];
    int redir;
    if (!wota_ssl_init()) return -10;
    snprintf(cur_url, sizeof cur_url, "%s", url_in);

    for (redir = 0; redir < 5; redir++) {
        int is_https = (strncmp(cur_url, "https://", 8) == 0);
        const char *p = cur_url + (is_https ? 8 : (strncmp(cur_url, "http://", 7) == 0 ? 7 : 0));
        char host[192] = "", port[16], *colon;
        const char *slash, *path;
        size_t hlen;
        int fd, rlen, wr, status = 0;
        SSL_CTX *ctx = NULL;
        SSL *ssl = NULL;
        char req[2560], hdr[8192], *body_start = NULL;
        size_t hpos = 0, extra = 0;
        long long clen = -1, got = 0;
        FILE *fp = NULL;

        if (p == cur_url) return -11;
        snprintf(port, sizeof port, "%s", is_https ? "443" : "80");
        slash = strchr(p, '/');
        path = slash ? slash : "/";
        hlen = slash ? (size_t)(slash - p) : strlen(p);
        if (hlen >= sizeof host) hlen = sizeof host - 1;
        memcpy(host, p, hlen); host[hlen] = 0;
        colon = strchr(host, ':');
        if (colon) { *colon = 0; snprintf(port, sizeof port, "%s", colon + 1); }

        fd = wota_tcp_connect(host, port);
        if (fd < 0) return -12;

        if (is_https) {
            ctx = fn_SSL_CTX_new(fn_TLS_client_method());
            ssl = ctx ? fn_SSL_new(ctx) : NULL;
            if (!ssl) { if (ctx && fn_SSL_CTX_free) fn_SSL_CTX_free(ctx); close(fd); return -13; }
            fn_SSL_set_fd(ssl, fd);
            if (fn_SSL_ctrl) fn_SSL_ctrl(ssl, 55, 0, (void *)host);
            if (fn_SSL_connect(ssl) != 1) {
                if (fn_SSL_free) fn_SSL_free(ssl);
                if (fn_SSL_CTX_free) fn_SSL_CTX_free(ctx);
                close(fd);
                return -14;
            }
        }

        rlen = snprintf(req, sizeof req,
            "GET %s HTTP/1.1\r\nHost: %s\r\nUser-Agent: TripMate-M535-OTA/1.0\r\nAccept: */*\r\nConnection: close\r\n\r\n",
            path, host);
        wr = ssl ? fn_SSL_write(ssl, req, rlen) : (int)send(fd, req, (size_t)rlen, 0);
        if (wr <= 0) {
            if (ssl && fn_SSL_free) fn_SSL_free(ssl);
            if (ctx && fn_SSL_CTX_free) fn_SSL_CTX_free(ctx);
            close(fd);
            return -15;
        }

        while (hpos + 1 < sizeof hdr) {
            int n = ssl ? fn_SSL_read(ssl, hdr + hpos, (int)(sizeof hdr - 1 - hpos))
                        : (int)recv(fd, hdr + hpos, sizeof hdr - 1 - hpos, 0);
            char *sep;
            if (n <= 0) break;
            hpos += (size_t)n;
            hdr[hpos] = 0;
            sep = strstr(hdr, "\r\n\r\n");
            if (sep) {
                body_start = sep + 4;
                extra = hpos - (size_t)(body_start - hdr);
                *sep = 0;
                break;
            }
        }
        if (!body_start) {
            if (ssl && fn_SSL_free) fn_SSL_free(ssl);
            if (ctx && fn_SSL_CTX_free) fn_SSL_CTX_free(ctx);
            close(fd);
            return -16;
        }

        sscanf(hdr, "HTTP/%*d.%*d %d", &status);
        if (status == 301 || status == 302 || status == 307 || status == 308) {
            char *loc = wota_strcasestr(hdr, "\nLocation:");
            char *eol;
            size_t ll;
            if (!loc) {
                if (ssl && fn_SSL_free) fn_SSL_free(ssl);
                if (ctx && fn_SSL_CTX_free) fn_SSL_CTX_free(ctx);
                close(fd);
                return -17;
            }
            loc += 10;
            while (*loc == ' ' || *loc == '\t') loc++;
            eol = strpbrk(loc, "\r\n");
            ll = eol ? (size_t)(eol - loc) : strlen(loc);
            if (ll >= sizeof cur_url) ll = sizeof cur_url - 1;
            memcpy(cur_url, loc, ll); cur_url[ll] = 0;
            if (ssl && fn_SSL_free) fn_SSL_free(ssl);
            if (ctx && fn_SSL_CTX_free) fn_SSL_CTX_free(ctx);
            close(fd);
            continue;
        }
        if (status != 200) {
            if (ssl && fn_SSL_free) fn_SSL_free(ssl);
            if (ctx && fn_SSL_CTX_free) fn_SSL_CTX_free(ctx);
            close(fd);
            return -100 - status;
        }

        {
            char *cl = wota_strcasestr(hdr, "\nContent-Length:");
            if (cl) clen = atoll(cl + 16);
        }

        fp = out_file ? fopen(out_file, "wb") : NULL;
        if (out_file && !fp) {
            if (ssl && fn_SSL_free) fn_SSL_free(ssl);
            if (ctx && fn_SSL_CTX_free) fn_SSL_CTX_free(ctx);
            close(fd);
            return -18;
        }

        if (extra > 0) {
            if (fp) fwrite(body_start, 1, extra, fp);
            if (out_buf && out_cap > 1) {
                size_t cp = extra < out_cap - 1 ? extra : out_cap - 1;
                memcpy(out_buf, body_start, cp);
                out_buf[cp] = 0;
            }
            got += (long long)extra;
        }

        for (;;) {
            char buf[8192];
            int n = ssl ? fn_SSL_read(ssl, buf, sizeof buf) : (int)recv(fd, buf, sizeof buf, 0);
            if (n <= 0) break;
            if (fp) {
                if (fwrite(buf, 1, (size_t)n, fp) != (size_t)n) {
                    fclose(fp);
                    if (ssl && fn_SSL_free) fn_SSL_free(ssl);
                    if (ctx && fn_SSL_CTX_free) fn_SSL_CTX_free(ctx);
                    close(fd);
                    return -21;
                }
            }
            if (out_buf && out_cap > 1 && (size_t)got < out_cap - 1) {
                size_t rem = out_cap - 1 - (size_t)got;
                size_t cp = (size_t)n < rem ? (size_t)n : rem;
                memcpy(out_buf + got, buf, cp);
                out_buf[got + cp] = 0;
            }
            got += n;
            if (pct_out && clen > 0) {
                int np = (int)(got * 100 / clen);
                if (np > 100) np = 100;
                if (np != *pct_out) { *pct_out = np; dirty = 1; }
            }
        }
        if (fp) { fflush(fp); fsync(fileno(fp)); fclose(fp); }
        if (ssl && fn_SSL_free) fn_SSL_free(ssl);
        if (ctx && fn_SSL_CTX_free) fn_SSL_CTX_free(ctx);
        close(fd);
        if (clen > 0 && got < clen) return -19;
        return 0;
    }
    return -20;
}

static int wota_json_u32(const char *j, const char *k, uint32_t *out)
{
    char pat[64];
    const char *p;
    snprintf(pat, sizeof pat, "\"%s\"", k);
    p = strstr(j, pat);
    if (!p) return 0;
    p = strchr(p + strlen(pat), ':');
    if (!p) return 0;
    while (*p == ':' || *p == ' ' || *p == '\t') p++;
    if (*p < '0' || *p > '9') return 0;
    *out = (uint32_t)strtoul(p, NULL, 10);
    return 1;
}

static int wota_json_str(const char *j, const char *k, char *out, size_t max_len)
{
    char pat[64];
    const char *p, *q;
    size_t len;
    snprintf(pat, sizeof pat, "\"%s\"", k);
    p = strstr(j, pat);
    if (!p) return 0;
    p = strchr(p + strlen(pat), ':');
    if (!p) return 0;
    p = strchr(p, '"');
    if (!p) return 0;
    p++;
    q = strchr(p, '"');
    if (!q) return 0;
    len = (size_t)(q - p);
    if (len >= max_len) len = max_len - 1;
    memcpy(out, p, len);
    out[len] = 0;
    return 1;
}

/* /dev/mtd4 uzerine SquashFS imajini dogrulayarak yazar */
static int wota_flash_mtd4(const char *img_path)
{
    struct { uint8_t type; uint32_t flags, size, erasesize, writesize, oobsize; uint64_t pad; } mi;
    struct { uint32_t start, length; } ei;
    FILE *fp;
    long sz;
    uint8_t hdr[64], buf[4096], vbuf[4096];
    int mfd;
    uint32_t off;

    fp = fopen(img_path, "rb");
    if (!fp) return -1;
    fseek(fp, 0, SEEK_END);
    sz = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    if (sz < 65536 || fread(hdr, 1, 4, fp) != 4 || memcmp(hdr, "hsqs", 4) != 0) {
        fclose(fp);
        return -2;
    }
    fseek(fp, sz - 61, SEEK_SET);
    if (fread(hdr, 1, 61, fp) != 61 || strncmp((char *)hdr, "M535_TMOS_V", 11) != 0) {
        fclose(fp);
        return -3;
    }
    fseek(fp, 0, SEEK_SET);

    mfd = open("/dev/mtd4", O_RDWR);
    if (mfd < 0) { fclose(fp); return -4; }
    memset(&mi, 0, sizeof mi);
    if (ioctl(mfd, 0x80204D01u /* MEMGETINFO */, &mi) < 0 || (uint32_t)sz > mi.size) {
        close(mfd); fclose(fp);
        return -5;
    }

    /* BASE'ten calisirken program kodu da mtd4'te: silmeden once hepsi RAM'e kilitlenir, olmazsa hic baslanmaz */
    if (mlockall(MCL_CURRENT) != 0) {
        close(mfd); fclose(fp);
        return -9;
    }

    for (off = 0; off < mi.size; off += mi.erasesize) {
        ei.start = off;
        ei.length = mi.erasesize;
        if (ioctl(mfd, 0x40084D02u /* MEMERASE */, &ei) < 0) {
            close(mfd); fclose(fp);
            return -6;
        }
    }

    off = 0;
    while (off < (uint32_t)sz) {
        size_t n = fread(buf, 1, sizeof buf, fp);
        if (n == 0) break;
        if (lseek(mfd, (off_t)off, SEEK_SET) < 0 || write(mfd, buf, n) != (ssize_t)n) {
            close(mfd); fclose(fp);
            return -7;
        }
        if (lseek(mfd, (off_t)off, SEEK_SET) < 0 || read(mfd, vbuf, n) != (ssize_t)n || memcmp(buf, vbuf, n) != 0) {
            close(mfd); fclose(fp);
            return -8;
        }
        off += (uint32_t)n;
        g_wota_dl_pct = (int)((long long)off * 100 / sz);
        dirty = 1;
    }

    fsync(mfd);
    close(mfd);
    fclose(fp);
    sync();
    return 0;
}

static int wota_hex_to_bin(const char *hex, uint8_t out[32])
{
    int i;
    if (!hex || strlen(hex) < 64) return -1;
    for (i = 0; i < 32; i++) {
        int hi = hex[i * 2], lo = hex[i * 2 + 1];
        uint8_t v = 0;
        if (hi >= '0' && hi <= '9') v = (uint8_t)((hi - '0') << 4);
        else if (hi >= 'a' && hi <= 'f') v = (uint8_t)((hi - 'a' + 10) << 4);
        else if (hi >= 'A' && hi <= 'F') v = (uint8_t)((hi - 'A' + 10) << 4);
        else return -1;
        if (lo >= '0' && lo <= '9') v |= (uint8_t)(lo - '0');
        else if (lo >= 'a' && lo <= 'f') v |= (uint8_t)(lo - 'a' + 10);
        else if (lo >= 'A' && lo <= 'F') v |= (uint8_t)(lo - 'A' + 10);
        else return -1;
        out[i] = v;
    }
    return 0;
}

/* Pasif 512 KB A/B TMOS slotuna atomik + SHA256 dogrulamali yazim */
static int wota_flash_ab_slot(const char *gz_path, uint32_t ver_code, const char *expected_sha_hex)
{
    struct { uint8_t type; uint32_t flags, size, erasesize, writesize, oobsize; uint64_t pad; } mi;
    struct { uint32_t start, length; } ei;
    FILE *fp;
    long sz;
    uint8_t *gzbuf;
    tm_sha256_ctx_t sha;
    uint8_t digest[32], exp_sha[32];
    int mfd;
    tm_slot_hdr_t ha, hb, hdr, vhdr;
    uint32_t max_seq = 0, target_off, off;
    const char *cur_slot = getenv("TMOS_ACTIVE_SLOT");
    uint8_t vbuf[4096];

    fp = fopen(gz_path, "rb");
    if (!fp) return -1;
    fseek(fp, 0, SEEK_END);
    sz = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    if (sz < 1024 || (uint32_t)sz > TM_SLOT_MAX_GZ) { fclose(fp); return -2; }

    gzbuf = (uint8_t *)malloc((size_t)sz);
    if (!gzbuf) { fclose(fp); return -3; }
    if (fread(gzbuf, 1, (size_t)sz, fp) != (size_t)sz) { free(gzbuf); fclose(fp); return -4; }
    fclose(fp);

    /* Gzip magic 1F 8B kontrolu */
    if (gzbuf[0] != 0x1fu || gzbuf[1] != 0x8bu) { free(gzbuf); return -5; }

    tm_sha256_init(&sha);
    tm_sha256_update(&sha, gzbuf, (size_t)sz);
    tm_sha256_final(&sha, digest);
    if (expected_sha_hex && expected_sha_hex[0]) {
        if (wota_hex_to_bin(expected_sha_hex, exp_sha) != 0 || memcmp(digest, exp_sha, 32) != 0) {
            free(gzbuf);
            return -6;
        }
    }

    mfd = open(TM_AB_MTD_DEV, O_RDWR);
    if (mfd < 0) { free(gzbuf); return -7; }
    memset(&mi, 0, sizeof mi);
    if (ioctl(mfd, 0x80204D01u /* MEMGETINFO */, &mi) < 0 ||
        mi.size < TM_SLOT_B_OFF + TM_SLOT_SIZE || mi.erasesize == 0) {
        close(mfd); free(gzbuf);
        return -8;
    }

    if (tm_slot_read_hdr(mfd, TM_SLOT_A_OFF, &ha) == 0 && ha.seq > max_seq) max_seq = ha.seq;
    if (tm_slot_read_hdr(mfd, TM_SLOT_B_OFF, &hb) == 0 && hb.seq > max_seq) max_seq = hb.seq;

    target_off = (cur_slot && strcmp(cur_slot, "A") == 0) ? TM_SLOT_B_OFF : TM_SLOT_A_OFF;

    /* 1) Yalnizca pasif slottaki 8 blogu (512 KB) sil */
    for (off = 0; off < TM_SLOT_SIZE; off += mi.erasesize) {
        ei.start = target_off + off;
        ei.length = mi.erasesize;
        if (ioctl(mfd, 0x40084D02u /* MEMERASE */, &ei) < 0) {
            close(mfd); free(gzbuf);
            return -9;
        }
    }

    /* 2) Gzip payload'u (target_off + 64) adresine yaz ve dogrula */
    off = 0;
    while (off < (uint32_t)sz) {
        uint32_t chunk = (uint32_t)sz - off;
        if (chunk > sizeof vbuf) chunk = sizeof vbuf;
        if (lseek(mfd, (off_t)(target_off + TM_SLOT_HDR_SZ + off), SEEK_SET) < 0 ||
            write(mfd, gzbuf + off, chunk) != (ssize_t)chunk) {
            close(mfd); free(gzbuf);
            return -10;
        }
        if (lseek(mfd, (off_t)(target_off + TM_SLOT_HDR_SZ + off), SEEK_SET) < 0 ||
            read(mfd, vbuf, chunk) != (ssize_t)chunk ||
            memcmp(gzbuf + off, vbuf, chunk) != 0) {
            close(mfd); free(gzbuf);
            return -11;
        }
        off += chunk;
        g_wota_dl_pct = (int)((long long)off * 95 / sz);
        dirty = 1;
    }
    free(gzbuf);

    /* 3) EN SON 64 baytlik atomik basligi yaz ve dogrula */
    memset(&hdr, 0, sizeof hdr);
    hdr.magic    = TM_SLOT_MAGIC;
    hdr.ver_code = ver_code;
    hdr.seq      = max_seq + 1u;
    hdr.gz_size  = (uint32_t)sz;
    memcpy(hdr.sha256, digest, 32);
    hdr.flags    = 0;
    hdr.hdr_crc  = tm_hdr_fnv(&hdr);

    if (lseek(mfd, (off_t)target_off, SEEK_SET) < 0 ||
        write(mfd, &hdr, sizeof hdr) != (ssize_t)sizeof hdr) {
        close(mfd);
        return -12;
    }
    if (lseek(mfd, (off_t)target_off, SEEK_SET) < 0 ||
        read(mfd, &vhdr, sizeof vhdr) != (ssize_t)sizeof vhdr ||
        memcmp(&hdr, &vhdr, sizeof hdr) != 0) {
        close(mfd);
        return -13;
    }

    g_wota_dl_pct = 100;
    dirty = 1;
    fsync(mfd);
    close(mfd);
    sync();
    return 0;
}

static void wota_restore_ap(void)
{
    if (!g_wota_sta_dirty) return;
    g_wota_sta_dirty = 0;
    system("killall wpa_supplicant udhcpc >/dev/null 2>&1; "
           "ifconfig wlan0 192.168.169.1 netmask 255.255.255.0 up >/dev/null 2>&1; "
           "udhcpd /etc/udhcpd.conf >/dev/null 2>&1; "
           "hostapd -B /etc/hostapd.conf >/dev/null 2>&1");
}

static void *wota_check_thread(void *arg)
{
    char jbuf[4096] = "";
    uint32_t vc = 0;
    int rc;
    (void)arg;
    g_wota_st = WOTA_ST_CHK;
    snprintf(g_wota_msg, sizeof g_wota_msg, "%s", TR("G\xC3\xBCncelleme kontrol ediliyor..."));
    dirty = 1;

    rc = wota_https_fetch(M535_OTA_JSON_URL, jbuf, sizeof jbuf, NULL, NULL);
    if (rc != 0) {
        g_wota_st = WOTA_ST_ERR;
        snprintf(g_wota_msg, sizeof g_wota_msg, TR("Sunucuya ula\xC5\x9F\xC4\xB1lamad\xC4\xB1 (kod %d)."), rc);
        dirty = 1;
        return NULL;
    }
    if (!wota_json_u32(jbuf, "ver_code", &vc) ||
        !wota_json_str(jbuf, "ver_str", g_wota_new_ver, sizeof g_wota_new_ver) ||
        !wota_json_str(jbuf, "url", g_wota_new_url, sizeof g_wota_new_url)) {
        g_wota_st = WOTA_ST_ERR;
        snprintf(g_wota_msg, sizeof g_wota_msg, "%s", TR("G\xC3\xBCncelleme bilgisi okunamad\xC4\xB1."));
        dirty = 1;
        return NULL;
    }
    g_wota_new_code = vc;
    g_wota_app_url[0] = 0;
    g_wota_app_sha[0] = 0;
    g_wota_min_base = 0;
    g_wota_use_ab = 0;
    wota_json_str(jbuf, "app_url", g_wota_app_url, sizeof g_wota_app_url);
    wota_json_str(jbuf, "app_sha256", g_wota_app_sha, sizeof g_wota_app_sha);
    wota_json_u32(jbuf, "min_base_ver", &g_wota_min_base);
    {
        const char *bv_env = getenv("TMOS_BASE_VER");
        const char *sl_env = getenv("TMOS_ACTIVE_SLOT");
        uint32_t local_base = bv_env ? (uint32_t)strtoul(bv_env, NULL, 10) : 0;
        if (g_wota_app_url[0] && sl_env && local_base >= g_wota_min_base)
            g_wota_use_ab = 1;
    }
    if (!wota_json_str(jbuf, "changelog", g_wota_new_log, sizeof g_wota_new_log))
        snprintf(g_wota_new_log, sizeof g_wota_new_log, "%s", TR("Yeni M535 TMOS g\xC3\xBCncellemesi haz\xC4\xB1r."));

    if (vc <= M535_VER_CODE) {
        g_wota_st = WOTA_ST_UPTODATE;
        snprintf(g_wota_msg, sizeof g_wota_msg, TR("Sisteminiz g\xC3\xBCncel (v%s)."), M535_VER_STR);
        dirty = 1;
        return NULL;
    }
    g_wota_st = WOTA_ST_READY;
    snprintf(g_wota_msg, sizeof g_wota_msg, TR("Yeni s\xC3\xBCr\xC3\xBCm haz\xC4\xB1r: v%s%s"),
             g_wota_new_ver, g_wota_use_ab ? TR(" (H\xC4\xB1zl\xC4\xB1 A/B)") : "");
    dirty = 1;
    return NULL;
}

static void *wota_download_thread(void *arg)
{
    int rc;
    (void)arg;
    g_wota_dl_pct = 0;
    g_wota_st = WOTA_ST_DL;
    snprintf(g_wota_msg, sizeof g_wota_msg, TR("v%s indiriliyor%s..."),
             g_wota_new_ver, g_wota_use_ab ? " (A/B)" : "");
    dirty = 1;

    if (g_wota_use_ab) {
        rc = wota_https_fetch(g_wota_app_url, NULL, 0, M535_OTA_APP_TMP, &g_wota_dl_pct);
        if (rc != 0) {
            unlink(M535_OTA_APP_TMP);
            g_wota_st = WOTA_ST_ERR;
            snprintf(g_wota_msg, sizeof g_wota_msg, TR("\xC4\xB0ndirme ba\xC5\x9F" "ar\xC4\xB1s\xC4\xB1z (kod %d)."), rc);
            dirty = 1;
            return NULL;
        }
        g_wota_dl_pct = 0;
        g_wota_st = WOTA_ST_FLASH;
        snprintf(g_wota_msg, sizeof g_wota_msg, "%s", TR("A/B slotuna yaz\xC4\xB1l\xC4\xB1yor..."));
        dirty = 1;

        rc = wota_flash_ab_slot(M535_OTA_APP_TMP, g_wota_new_code, g_wota_app_sha);
        unlink(M535_OTA_APP_TMP);
        if (rc != 0) {
            g_wota_st = WOTA_ST_ERR;
            snprintf(g_wota_msg, sizeof g_wota_msg, TR("A/B slotuna yazma hatas\xC4\xB1 (kod %d)."), rc);
            dirty = 1;
            return NULL;
        }
    } else {
        rc = wota_https_fetch(g_wota_new_url, NULL, 0, M535_OTA_TMP, &g_wota_dl_pct);
        if (rc != 0) {
            unlink(M535_OTA_TMP);
            g_wota_st = WOTA_ST_ERR;
            snprintf(g_wota_msg, sizeof g_wota_msg, TR("\xC4\xB0ndirme ba\xC5\x9F" "ar\xC4\xB1s\xC4\xB1z (kod %d)."), rc);
            dirty = 1;
            return NULL;
        }

        g_wota_dl_pct = 0;
        g_wota_st = WOTA_ST_FLASH;
        snprintf(g_wota_msg, sizeof g_wota_msg, "%s", TR("Flash yaz\xC4\xB1l\xC4\xB1yor (kapatmay\xC4\xB1n)..."));
        dirty = 1;

        rc = wota_flash_mtd4(M535_OTA_TMP);
        unlink(M535_OTA_TMP);
        if (rc != 0) {
            g_wota_st = WOTA_ST_ERR;
            snprintf(g_wota_msg, sizeof g_wota_msg, TR("Flash yazma hatas\xC4\xB1 (kod %d)."), rc);
            dirty = 1;
            return NULL;
        }
    }
    sync();
    usleep(500000);
    reboot(RB_AUTOBOOT);
    return NULL;
}

static void *wota_scan_thread(void *arg)
{
    FILE *wf, *pp;
    int w, t, i, j;
    (void)arg;
    g_wota_st = WOTA_ST_SCAN;
    g_wota_net_n = 0;
    g_wota_page = 0;
    g_wota_sta_dirty = 1;
    snprintf(g_wota_msg, sizeof g_wota_msg, "%s", TR("Wi-Fi a\xC4\x9Flar\xC4\xB1 taran\xC4\xB1yor..."));
    dirty = 1;

    system("killall hostapd udhcpd udhcpc wpa_supplicant >/dev/null 2>&1; "
           "ifconfig wlan0 0.0.0.0 up >/dev/null 2>&1");

    wf = fopen("/tmp/wpa_sta.conf", "w");
    if (wf) {
        fprintf(wf, "ctrl_interface=/var/run/wpa_supplicant\nupdate_config=1\n");
        fclose(wf);
    }
    mkdir("/var/run/wpa_supplicant", 0755);
    system("wpa_supplicant -Dnl80211 -iwlan0 -c /tmp/wpa_sta.conf -B >/tmp/wpa_sta.log 2>&1");
    for (w = 0; w < 20; w++) {
        FILE *pg = popen("/sbin/wpa_cli -i wlan0 ping 2>/dev/null", "r");
        int pong = 0;
        if (pg) {
            char b[32] = "";
            if (fgets(b, sizeof b, pg) && strstr(b, "PONG")) pong = 1;
            pclose(pg);
        }
        if (pong) break;
        usleep(150000);
    }
    system("/sbin/wpa_cli -i wlan0 scan >/dev/null 2>&1");
    for (t = 0; t < 10; t++) {
        FILE *chk;
        int nl = 0;
        usleep(500000);
        chk = popen("/sbin/wpa_cli -i wlan0 scan_results 2>/dev/null | wc -l", "r");
        if (chk) {
            if (fscanf(chk, "%d", &nl) != 1) nl = 0;
            pclose(chk);
        }
        if (nl > 1) break;
        if (t == 4) system("/sbin/wpa_cli -i wlan0 scan >/dev/null 2>&1");
    }

    pp = popen("/sbin/wpa_cli -i wlan0 scan_results 2>/dev/null", "r");
    if (pp) {
        char line[256];
        while (fgets(line, sizeof line, pp)) {
            char *p1 = strtok(line, "\t");
            char *p2 = strtok(NULL, "\t");
            char *p3 = strtok(NULL, "\t");
            char *p4 = strtok(NULL, "\t");
            char *p5 = strtok(NULL, "\n\r");
            int sig, dup = -1;
            char flags[96], ssid[64], tmp_psk[64];
            wota_net_t *nw;
            if (!p1 || !p2 || !p3 || !p4 || !p5 || !p5[0]) continue;
            if (strncmp(p1, "bssid", 5) == 0) continue;
            sig = atoi(p3);
            snprintf(flags, sizeof flags, "%s", p4);
            snprintf(ssid, sizeof ssid, "%s", p5);
            if (!ssid[0]) continue;
            for (i = 0; i < g_wota_net_n; i++) {
                if (strcmp(g_wota_nets[i].ssid, ssid) == 0) { dup = i; break; }
            }
            if (dup >= 0) {
                if (sig > g_wota_nets[dup].rssi) g_wota_nets[dup].rssi = sig;
                continue;
            }
            if (g_wota_net_n >= 16) continue;
            nw = &g_wota_nets[g_wota_net_n++];
            snprintf(nw->ssid, sizeof nw->ssid, "%s", ssid);
            nw->rssi = sig;
            nw->locked = (strstr(flags, "WPA") || strstr(flags, "WEP") || strstr(flags, "PSK") || strstr(flags, "EAP")) ? 1 : 0;
            nw->saved = wota_load_psk(ssid, tmp_psk, sizeof tmp_psk);
        }
        pclose(pp);
    }

    for (i = 0; i < g_wota_net_n; i++) {
        for (j = i + 1; j < g_wota_net_n; j++) {
            if (g_wota_nets[j].rssi > g_wota_nets[i].rssi) {
                wota_net_t t2 = g_wota_nets[i]; g_wota_nets[i] = g_wota_nets[j]; g_wota_nets[j] = t2;
            }
        }
    }

    g_wota_st = WOTA_ST_LIST;
    if (g_wota_net_n == 0) snprintf(g_wota_msg, sizeof g_wota_msg, "%s", TR("Wi-Fi a\xC4\x9F\xC4\xB1 bulunamad\xC4\xB1. Yenile'ye bas\xC4\xB1n."));
    else snprintf(g_wota_msg, sizeof g_wota_msg, TR("%d a\xC4\x9F bulundu. Ba\xC4\x9Flanmak i\xC3\xA7in se\xC3\xA7in."), g_wota_net_n);
    dirty = 1;
    return NULL;
}

static void *wota_connect_thread(void *arg)
{
    FILE *wf;
    int s, linked = 0, sfd;
    (void)arg;
    g_wota_st = WOTA_ST_CONN;
    g_wota_ip[0] = 0;
    snprintf(g_wota_msg, sizeof g_wota_msg, TR("%s a\xC4\x9F\xC4\xB1na ba\xC4\x9Flan\xC4\xB1l\xC4\xB1yor..."), g_wota_ssid);
    dirty = 1;

    wf = fopen("/tmp/wpa_sta.conf", "w");
    if (!wf) {
        g_wota_st = WOTA_ST_ERR;
        snprintf(g_wota_msg, sizeof g_wota_msg, "%s", TR("Wi-Fi yap\xC4\xB1land\xC4\xB1rmas\xC4\xB1 yaz\xC4\xB1lamad\xC4\xB1."));
        dirty = 1;
        return NULL;
    }
    fprintf(wf, "ctrl_interface=/var/run/wpa_supplicant\nnetwork={\n  ssid=\"%s\"\n  scan_ssid=1\n", g_wota_ssid);
    if (g_wota_psk[0]) fprintf(wf, "  psk=\"%s\"\n", g_wota_psk);
    else fprintf(wf, "  key_mgmt=NONE\n");
    fprintf(wf, "}\n");
    fclose(wf);

    system("/sbin/wpa_cli -i wlan0 reconfigure >/dev/null 2>&1; "
           "/sbin/wpa_cli -i wlan0 enable_network 0 >/dev/null 2>&1; "
           "/sbin/wpa_cli -i wlan0 select_network 0 >/dev/null 2>&1");
    for (s = 0; s < 15; s++) {
        FILE *pp;
        sleep(1);
        pp = popen("/sbin/wpa_cli -i wlan0 status 2>/dev/null", "r");
        if (pp) {
            char ln[128];
            while (fgets(ln, sizeof ln, pp)) {
                if (strstr(ln, "wpa_state=COMPLETED")) { linked = 1; break; }
            }
            pclose(pp);
        }
        if (linked) break;
    }
    if (!linked) {
        g_wota_st = WOTA_ST_ERR;
        snprintf(g_wota_msg, sizeof g_wota_msg, "%s", TR("Ba\xC4\x9Flant\xC4\xB1 ba\xC5\x9F" "ar\xC4\xB1s\xC4\xB1z (\xC5\x9Fifre yanl\xC4\xB1\xC5\x9F olabilir)."));
        dirty = 1;
        return NULL;
    }

    system("/sbin/udhcpc -i wlan0 -s /usr/share/udhcpc/default.script -n -q -t 10 -T 2 >/tmp/udhcpc.log 2>&1");
    sfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sfd >= 0) {
        struct ifreq ifr;
        memset(&ifr, 0, sizeof ifr);
        snprintf(ifr.ifr_name, sizeof ifr.ifr_name, "wlan0");
        if (ioctl(sfd, SIOCGIFADDR, &ifr) == 0) {
            struct sockaddr_in *sa = (struct sockaddr_in *)&ifr.ifr_addr;
            snprintf(g_wota_ip, sizeof g_wota_ip, "%s", inet_ntoa(sa->sin_addr));
        }
        close(sfd);
    }
    if (!g_wota_ip[0]) {
        g_wota_st = WOTA_ST_ERR;
        snprintf(g_wota_msg, sizeof g_wota_msg, "%s", TR("IP adresi al\xC4\xB1namad\xC4\xB1."));
        dirty = 1;
        return NULL;
    }
    wota_save_psk(g_wota_ssid, g_wota_psk);
    wota_check_thread(NULL);
    return NULL;
}

static void wota_start_thread(void *(*fn)(void *))
{
    pthread_t th;
    if (pthread_create(&th, NULL, fn, NULL) == 0) pthread_detach(th);
}

/* ---- 854x480 Wi-Fi OTA Arayuzu ---- */
static const char * const WKB_ROWS[3][3] = {
    { "qwertyuiop", "asdfghjkl", "zxcvbnm._-" },
    { "QWERTYUIOP", "ASDFGHJKL", "ZXCVBNM@+!" },
    { "1234567890", "!@#$%^&*()", "-_=+/:;,.?" }
};

static void wota_draw_wrap(const ui_font_t *f, int x, int y, int max_w, int line_h, int max_lines, const char *s, uint32_t col)
{
    int line = 0;
    const char *p = s;
    if (!s || !s[0]) return;
    while (*p && line < max_lines) {
        char buf[160];
        const char *q = p, *last_sp = NULL, *end = p;
        size_t len;
        while (*q && *q != '\n') {
            if (*q == ' ' || *q == ',') last_sp = q + (*q == ',' ? 1 : 0);
            len = (size_t)(q - p) + 1;
            if (len >= sizeof buf - 1) break;
            memcpy(buf, p, len);
            buf[len] = 0;
            /* UTF-8 devam baytini yarim kesme */
            while (((unsigned char)q[1] & 0xC0u) == 0x80u && len + 1 < sizeof buf - 1) {
                q++; len++; buf[len - 1] = *q; buf[len] = 0;
            }
            if (ftext_w(f, buf) > max_w) {
                if (last_sp && last_sp > p) end = last_sp;
                else end = (q > p) ? q : p + 1;
                break;
            }
            end = q + 1;
            q++;
        }
        len = (size_t)(end - p);
        if (len >= sizeof buf) len = sizeof buf - 1;
        memcpy(buf, p, len);
        buf[len] = 0;
        while (len > 0 && (buf[len - 1] == ' ' || buf[len - 1] == '\r')) buf[--len] = 0;
        if (line == max_lines - 1 && (*end && *end != '\n')) {
            if (len > 3 && len < sizeof buf - 4) strcpy(buf + len - 3, "...");
        }
        ftext(f, x, y + line * line_h, buf, col);
        line++;
        p = end;
        while (*p == ' ' || *p == '\r') p++;
        if (*p == '\n') p++;
    }
}

static void draw_wota(void)
{
    char b[96];
    int i;
    draw_topbar(TR("WI-FI OTA G\xC3\x9CNCELLEME"), 1);

    if (g_wota_st == WOTA_ST_KB) {
        int r, col;
        tm_card(24, 76, 806, 84, 18, T.surface, T.line, 3);
        snprintf(b, sizeof b, TR("A\xC4\x9F: %s"), g_wota_ssid);
        ftext(&F_B18, 42, 86, b, T.mute);
        {
            char disp[72];
            size_t pl = strlen(g_wota_psk);
            if (g_wota_show_psk || pl == 0) snprintf(disp, sizeof disp, "%s_", g_wota_psk);
            else {
                size_t k;
                for (k = 0; k < pl && k < 64; k++) disp[k] = '*';
                disp[k] = '_'; disp[k + 1] = 0;
            }
            ftext(&F_B24, 42, 114, disp, T.fg);
        }
        tm_card(710, 90, 104, 54, 14, T.surface2, g_wota_show_psk ? T.accent : T.line, 2);
        ftext_c(&F_B18, 762, 108, g_wota_show_psk ? TR("G\xC4\xB0ZLE") : TR("G\xC3\x96STER"), T.fg);

        for (r = 0; r < 3; r++) {
            const char *ks = WKB_ROWS[g_wota_kb_mode][r];
            int n = (int)strlen(ks);
            int kw = 72, gap = 7, total = n * kw + (n - 1) * gap;
            int x0 = (CW - total) / 2, y = 172 + r * 68;
            for (col = 0; col < n; col++) {
                char cs[2] = { ks[col], 0 };
                int kx = x0 + col * (kw + gap);
                tm_card(kx, y, kw, 58, 12, T.surface, T.line, 2);
                ftext_c(&F_B24, kx + kw / 2, y + 17, cs, T.fg);
            }
        }
        /* Alt kontrol satiri */
        tm_card(24, 382, 126, 68, 14, T.surface2, T.line, 2);
        ftext_c(&F_B22, 87, 405, g_wota_kb_mode == 0 ? "ABC" : (g_wota_kb_mode == 1 ? "123#" : "abc"), T.fg);
        tm_card(162, 382, 290, 68, 14, T.surface, T.line, 2);
        ftext_c(&F_B22, 307, 405, TR("BO\xC5\x9ELUK"), T.mute);
        tm_card(464, 382, 136, 68, 14, T.surface2, T.line, 2);
        ftext_c(&F_B22, 532, 405, TR("S\xC4\xB0L"), T.red);
        tm_card(612, 382, 218, 68, 14, T.accent, T.accent, 2);
        ftext_c(&F_B24, 721, 404, TR("BA\xC4\x9ELAN"), T.on_accent);
        return;
    }

    if (g_wota_st == WOTA_ST_LIST) {
        int start = g_wota_page * 4;
        ftext(&F_B22, 24, 78, g_wota_msg, T.mute);
        for (i = 0; i < 4; i++) {
            int idx = start + i;
            int y = 114 + i * 74;
            if (idx >= g_wota_net_n) break;
            tm_card(24, y, 806, 64, 16, T.surface, g_wota_nets[idx].saved ? T.accent : T.line, 3);
            ftext(&F_B24, 44, y + 19, g_wota_nets[idx].ssid, T.fg);
            snprintf(b, sizeof b, "%ddBm%s%s", g_wota_nets[idx].rssi,
                     g_wota_nets[idx].locked ? TR("  [Kilit]") : TR("  [A\xC3\xA7\xC4\xB1k]"),
                     g_wota_nets[idx].saved ? "  *" : "");
            ftext(&F_B18, 808 - ftext_w(&F_B18, b), y + 22, b, g_wota_nets[idx].saved ? T.accent_text : T.mute);
        }
        tm_card(24, 412, 180, 52, 14, T.surface2, T.line, 2);
        ftext_c(&F_B22, 114, 427, TR("YEN\xC4\xB0LE"), T.fg);
        if (g_wota_page > 0) {
            tm_card(530, 412, 140, 52, 14, T.surface2, T.line, 2);
            ftext_c(&F_B22, 600, 427, TR("< \xC3\x96NCEK\xC4\xB0"), T.fg);
        }
        if (start + 4 < g_wota_net_n) {
            tm_card(690, 412, 140, 52, 14, T.surface2, T.line, 2);
            ftext_c(&F_B22, 760, 427, TR("SONRAK\xC4\xB0 >"), T.fg);
        }
        return;
    }

    /* SCAN / CONN / CHK / READY / DL / FLASH / UPTODATE / ERR */
    tm_card(24, 86, 806, 286, 22, T.surface, (g_wota_st == WOTA_ST_ERR) ? T.red : (g_wota_st == WOTA_ST_READY ? T.good : T.line), 3);
    snprintf(b, sizeof b, TR("Mevcut S\xC3\xBCr\xC3\xBCm: v%s%s%s"), M535_VER_STR, g_wota_ip[0] ? "   |   IP: " : "", g_wota_ip);
    ftext(&F_B18, 48, 110, b, T.mute);
    ftext(&F_B28, 48, 152, g_wota_msg, (g_wota_st == WOTA_ST_ERR) ? T.red : T.fg);

    if (g_wota_st == WOTA_ST_READY) {
        wota_draw_wrap(&F_B22, 48, 208, 758, 30, 4, g_wota_new_log, T.accent_text);
        tm_card(24, 392, 392, 68, 16, T.surface2, T.line, 3);
        ftext_c(&F_B22, 220, 415, TR("A\xC4\x9E SE\xC3\x87"), T.fg);
        tm_card(438, 392, 392, 68, 16, T.accent, T.accent, 3);
        ftext_c(&F_B24, 634, 414, TR("\xC4\xB0ND\xC4\xB0R VE KUR"), T.on_accent);
    } else if (g_wota_st == WOTA_ST_DL || g_wota_st == WOTA_ST_FLASH) {
        int pct = g_wota_dl_pct < 0 ? 0 : (g_wota_dl_pct > 100 ? 100 : g_wota_dl_pct);
        int fw = (758 * pct) / 100;
        snprintf(b, sizeof b, TR("%%%d"), pct);
        ftext(&F_S40, 48, 206, b, T.accent_text);
        rrect(48, 272, 758, 22, 11, T.track, T.track, 0, 0);
        if (fw > 0) {
            if (fw < 16) fw = 16;
            rrect(48, 272, fw, 22, 11, T.accent, hz_shade(T.accent, -16), 0, 0);
        }
    } else if (g_wota_st == WOTA_ST_ERR || g_wota_st == WOTA_ST_UPTODATE) {
        tm_card(24, 392, 392, 68, 16, T.surface2, T.line, 3);
        ftext_c(&F_B22, 220, 415, TR("A\xC4\x9E SE\xC3\x87"), T.fg);
        tm_card(438, 392, 392, 68, 16, T.accent, T.accent, 3);
        ftext_c(&F_B22, 634, 415, TR("TEKRAR KONTROL ET"), T.on_accent);
    }
}

static void wota_touch(int x, int y)
{
    if (g_wota_st == WOTA_ST_KB) {
        int r, col;
        if (inrect(x, y, 710, 90, 104, 54)) { g_wota_show_psk = !g_wota_show_psk; dirty = 1; return; }
        for (r = 0; r < 3; r++) {
            const char *ks = WKB_ROWS[g_wota_kb_mode][r];
            int n = (int)strlen(ks);
            int kw = 72, gap = 7, total = n * kw + (n - 1) * gap;
            int x0 = (CW - total) / 2, ky = 172 + r * 68;
            for (col = 0; col < n; col++) {
                int kx = x0 + col * (kw + gap);
                if (inrect(x, y, kx, ky, kw, 58)) {
                    size_t pl = strlen(g_wota_psk);
                    if (pl + 1 < sizeof g_wota_psk) { g_wota_psk[pl] = ks[col]; g_wota_psk[pl + 1] = 0; }
                    dirty = 1;
                    return;
                }
            }
        }
        if (inrect(x, y, 24, 382, 126, 68)) { g_wota_kb_mode = (g_wota_kb_mode + 1) % 3; dirty = 1; }
        else if (inrect(x, y, 162, 382, 290, 68)) {
            size_t pl = strlen(g_wota_psk);
            if (pl + 1 < sizeof g_wota_psk) { g_wota_psk[pl] = ' '; g_wota_psk[pl + 1] = 0; }
            dirty = 1;
        } else if (inrect(x, y, 464, 382, 136, 68)) {
            size_t pl = strlen(g_wota_psk);
            if (pl > 0) g_wota_psk[pl - 1] = 0;
            dirty = 1;
        } else if (inrect(x, y, 612, 382, 218, 68)) {
            wota_start_thread(wota_connect_thread);
        }
        return;
    }

    if (g_wota_st == WOTA_ST_LIST) {
        int i, start = g_wota_page * 4;
        for (i = 0; i < 4; i++) {
            int idx = start + i;
            if (idx >= g_wota_net_n) break;
            if (inrect(x, y, 24, 114 + i * 74, 806, 64)) {
                snprintf(g_wota_ssid, sizeof g_wota_ssid, "%s", g_wota_nets[idx].ssid);
                g_wota_psk[0] = 0;
                if (!g_wota_nets[idx].locked) wota_start_thread(wota_connect_thread);
                else if (wota_load_psk(g_wota_ssid, g_wota_psk, sizeof g_wota_psk)) wota_start_thread(wota_connect_thread);
                else { g_wota_st = WOTA_ST_KB; dirty = 1; }
                return;
            }
        }
        if (inrect(x, y, 24, 412, 180, 52)) { wota_start_thread(wota_scan_thread); return; }
        if (g_wota_page > 0 && inrect(x, y, 530, 412, 140, 52)) { g_wota_page--; dirty = 1; return; }
        if (start + 4 < g_wota_net_n && inrect(x, y, 690, 412, 140, 52)) { g_wota_page++; dirty = 1; return; }
        return;
    }

    if (g_wota_st == WOTA_ST_READY) {
        if (inrect(x, y, 24, 392, 392, 68)) { wota_start_thread(wota_scan_thread); }
        else if (inrect(x, y, 438, 392, 392, 68)) { wota_start_thread(wota_download_thread); }
    } else if (g_wota_st == WOTA_ST_ERR || g_wota_st == WOTA_ST_UPTODATE) {
        if (inrect(x, y, 24, 392, 392, 68)) { wota_start_thread(wota_scan_thread); }
        else if (inrect(x, y, 438, 392, 392, 68)) {
            if (g_wota_ip[0]) wota_start_thread(wota_check_thread);
            else wota_start_thread(wota_scan_thread);
        }
    }
}

#endif
