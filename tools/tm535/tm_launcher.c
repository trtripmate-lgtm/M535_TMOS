/* ==========================================================================
 * tm_launcher.c — M535 2-Katmanli Hibrit A/B OTA Baslaticisi (/usr/bin/application)
 *
 * Acilista /dev/mtd4 kuyrugundaki 512 KB Slot A (0x6A0000) ve Slot B (0x720000)
 * basliklarini kontrol eder:
 *   1) Gecerli slotlari en yuksek seq (sonra ver_code) sirasina dizer.
 *   2) Payload'u okuyup SHA-256 ile dogrular, /lib/libz.so.1 ile /tmp/tm535'e acar.
 *   3) Watchdog altinda calistirir; 15 sn icinde cokerse diger gecerli slota,
 *      o da olmazsa SquashFS icindeki /usr/bin/tm535_base yedegine duser.
 *   4) Hic gecerli slot yoksa sifir ek yuk ile dogrudan /usr/bin/tm535_base exec eder.
 * ========================================================================== */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#include "tm_ab.h"

#define TM_BASE_BIN    "/usr/bin/tm535_base"
#define TM_TMP_GZ      "/tmp/.tm535.gz"
#define TM_TMP_BIN     "/tmp/tm535"
#define TM_LOG_PATH    "/tmp/tm_launcher.log"
#define TM_CRASH_WIN_S 15

static volatile pid_t g_child_pid = -1;

static void sig_fwd(int sig)
{
    if (g_child_pid > 0)
        kill(g_child_pid, sig);
}

static long mono_ms(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (long)ts.tv_sec * 1000L + ts.tv_nsec / 1000000L;
}

static void llog(const char *fmt, ...)
{
    FILE *f = fopen(TM_LOG_PATH, "ae");
    va_list ap;
    if (!f) return;
    fprintf(f, "[%ldms] ", mono_ms());
    va_start(ap, fmt);
    vfprintf(f, fmt, ap);
    va_end(ap);
    fputc('\n', f);
    fclose(f);
}

typedef void *(*fn_gzopen_t)(const char *, const char *);
typedef int   (*fn_gzread_t)(void *, void *, unsigned);
typedef int   (*fn_gzclose_t)(void *);

static int extract_slot(int mfd, uint32_t slot_off, const tm_slot_hdr_t *hdr)
{
    uint8_t *gzbuf;
    tm_sha256_ctx_t sha;
    uint8_t digest[32];
    FILE *fgz;
    void *hz;
    fn_gzopen_t  p_gzopen;
    fn_gzread_t  p_gzread;
    fn_gzclose_t p_gzclose;
    void *gz;
    int outfd;
    uint8_t dec[16384];
    int n, total = 0;
    uint8_t elf[4] = {0, 0, 0, 0};

    gzbuf = (uint8_t *)malloc(hdr->gz_size);
    if (!gzbuf) {
        llog("malloc(%u) basarisiz", hdr->gz_size);
        return -1;
    }

    if (lseek(mfd, (off_t)(slot_off + TM_SLOT_HDR_SZ), SEEK_SET) < 0) {
        free(gzbuf);
        return -2;
    }
    {
        size_t got = 0;
        while (got < hdr->gz_size) {
            ssize_t r = read(mfd, gzbuf + got, hdr->gz_size - got);
            if (r <= 0) {
                free(gzbuf);
                llog("mtd4 okuma hatasi off=0x%x", slot_off);
                return -3;
            }
            got += (size_t)r;
        }
    }

    tm_sha256_init(&sha);
    tm_sha256_update(&sha, gzbuf, hdr->gz_size);
    tm_sha256_final(&sha, digest);
    if (memcmp(digest, hdr->sha256, 32) != 0) {
        free(gzbuf);
        llog("SHA256 uyusmadi off=0x%x", slot_off);
        return -4;
    }

    fgz = fopen(TM_TMP_GZ, "wb");
    if (!fgz) {
        free(gzbuf);
        return -5;
    }
    if (fwrite(gzbuf, 1, hdr->gz_size, fgz) != hdr->gz_size) {
        fclose(fgz);
        unlink(TM_TMP_GZ);
        free(gzbuf);
        return -6;
    }
    fclose(fgz);
    free(gzbuf);

    hz = dlopen("/lib/libz.so.1", RTLD_LAZY);
    if (!hz) hz = dlopen("libz.so.1", RTLD_LAZY);
    if (!hz) {
        unlink(TM_TMP_GZ);
        llog("libz.so.1 acilamadi");
        return -7;
    }
    p_gzopen  = (fn_gzopen_t)dlsym(hz, "gzopen");
    p_gzread  = (fn_gzread_t)dlsym(hz, "gzread");
    p_gzclose = (fn_gzclose_t)dlsym(hz, "gzclose");
    if (!p_gzopen || !p_gzread || !p_gzclose) {
        dlclose(hz);
        unlink(TM_TMP_GZ);
        llog("libz sembolleri bulunamadi");
        return -8;
    }

    gz = p_gzopen(TM_TMP_GZ, "rb");
    if (!gz) {
        dlclose(hz);
        unlink(TM_TMP_GZ);
        llog("gzopen basarisiz");
        return -9;
    }

    unlink(TM_TMP_BIN);
    outfd = open(TM_TMP_BIN, O_WRONLY | O_CREAT | O_TRUNC, 0755);
    if (outfd < 0) {
        p_gzclose(gz);
        dlclose(hz);
        unlink(TM_TMP_GZ);
        return -10;
    }

    while ((n = p_gzread(gz, dec, sizeof dec)) > 0) {
        if (total == 0 && n >= 4)
            memcpy(elf, dec, 4);
        if (write(outfd, dec, (size_t)n) != n) {
            close(outfd);
            p_gzclose(gz);
            dlclose(hz);
            unlink(TM_TMP_GZ);
            unlink(TM_TMP_BIN);
            return -11;
        }
        total += n;
    }
    close(outfd);
    p_gzclose(gz);
    dlclose(hz);
    unlink(TM_TMP_GZ);

    if (n < 0 || total < 65536 || elf[0] != 0x7f || elf[1] != 'E' || elf[2] != 'L' || elf[3] != 'F') {
        unlink(TM_TMP_BIN);
        llog("acilan dosya gecerli ELF degil (total=%d)", total);
        return -12;
    }
    chmod(TM_TMP_BIN, 0755);
    return 0;
}

typedef struct {
    const char    *name;
    uint32_t       off;
    tm_slot_hdr_t  hdr;
} slot_cand_t;

static void exec_base(char **argv)
{
    char bv[16];
    snprintf(bv, sizeof bv, "%u", TM_BASE_VER);
    setenv("TMOS_BASE_VER", bv, 1);
    setenv("TMOS_ACTIVE_SLOT", "BASE", 1);
    llog("BASE calistiriliyor: %s", TM_BASE_BIN);
    execv(TM_BASE_BIN, argv);
    llog("execv(%s) basarisiz: %s", TM_BASE_BIN, strerror(errno));
    _exit(127);
}

int main(int argc, char **argv)
{
    int mfd;
    slot_cand_t cands[2];
    int nc = 0, i;
    char bv[16];
    (void)argc;

    unlink(TM_LOG_PATH);
    snprintf(bv, sizeof bv, "%u", TM_BASE_VER);
    setenv("TMOS_BASE_VER", bv, 1);

    mfd = open(TM_AB_MTD_DEV, O_RDONLY);
    if (mfd >= 0) {
        tm_slot_hdr_t h;
        /* Base'den eski slot kalintidir, kullanilmaz */
        if (tm_slot_read_hdr(mfd, TM_SLOT_A_OFF, &h) == 0 && h.ver_code >= TM_BASE_VER) {
            cands[nc].name = "A";
            cands[nc].off  = TM_SLOT_A_OFF;
            cands[nc].hdr  = h;
            nc++;
        }
        if (tm_slot_read_hdr(mfd, TM_SLOT_B_OFF, &h) == 0 && h.ver_code >= TM_BASE_VER) {
            cands[nc].name = "B";
            cands[nc].off  = TM_SLOT_B_OFF;
            cands[nc].hdr  = h;
            nc++;
        }
    }

    if (nc == 0) {
        if (mfd >= 0) close(mfd);
        exec_base(argv);
    }

    if (nc == 2) {
        int swap = 0;
        if (cands[1].hdr.seq > cands[0].hdr.seq) swap = 1;
        else if (cands[1].hdr.seq == cands[0].hdr.seq &&
                 cands[1].hdr.ver_code > cands[0].hdr.ver_code) swap = 1;
        if (swap) {
            slot_cand_t tmp = cands[0];
            cands[0] = cands[1];
            cands[1] = tmp;
        }
    }

    signal(SIGTERM, sig_fwd);
    signal(SIGINT, sig_fwd);

    for (i = 0; i < nc; i++) {
        long t0 = mono_ms();
        pid_t pid;
        int st = 0;

        llog("Slot %s deneniyor (ver=%u seq=%u gz=%u)",
             cands[i].name, cands[i].hdr.ver_code, cands[i].hdr.seq, cands[i].hdr.gz_size);

        if (extract_slot(mfd, cands[i].off, &cands[i].hdr) != 0)
            continue;

        llog("Slot %s acildi (%ldms), baslatiliyor...", cands[i].name, mono_ms() - t0);

        pid = fork();
        if (pid == 0) {
            close(mfd);
            setenv("TMOS_ACTIVE_SLOT", cands[i].name, 1);
            execv(TM_TMP_BIN, argv);
            _exit(126);
        }
        if (pid < 0)
            continue;

        g_child_pid = pid;
        t0 = mono_ms();
        while (waitpid(pid, &st, 0) < 0 && errno == EINTR) {}
        g_child_pid = -1;

        if (WIFEXITED(st) && WEXITSTATUS(st) == 0) {
            close(mfd);
            return 0;
        }
        if (WIFSIGNALED(st) && (WTERMSIG(st) == SIGTERM || WTERMSIG(st) == SIGINT)) {
            close(mfd);
            return 0;
        }

        llog("Slot %s beklenmedik cikis (st=0x%x sure=%ldms) -> rollback",
             cands[i].name, st, mono_ms() - t0);
        unlink(TM_TMP_BIN);

        if ((mono_ms() - t0) >= TM_CRASH_WIN_S * 1000L) {
            /* Uzun calisma sonrasi nadir cokme: Base yerine once guvenli Base'e don */
            break;
        }
    }

    if (mfd >= 0) close(mfd);
    unlink(TM_TMP_BIN);
    exec_base(argv);
    return 127;
}
