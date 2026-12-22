/* ==========================================================================
 * tm_ab.h — M535 /dev/mtd4 Kuyrugu A/B 512 KB TMOS Katmani (Ortak Baslik + SHA256)
 *
 * /dev/mtd4 (extend, 0x7A0000 = 7.995.392 B):
 *   0x000000 .. 0x69FFFF : Base SquashFS (/usr, maks 6.946.816 B)
 *   0x6A0000 .. 0x71FFFF : TMOS Slot A (512 KB = 8 x 64 KB erase block)
 *   0x720000 .. 0x79FFFF : TMOS Slot B (512 KB = 8 x 64 KB erase block)
 *
 * Atomik yazim sirasi:
 *   1) Pasif slottaki 8 blogu MEMERASE ile sil
 *   2) Gzip payload'u (slot_off + 64) adresinden baslayarak yaz + geri oku dogrula
 *   3) EN SON 64 baytlik tm_slot_hdr_t basligini (slot_off + 0) yaz + dogrula
 *   Elektrik kesilirse magic=0xFFFFFFFF kalir; aktif slot ve Base hic bozulmaz.
 * ========================================================================== */
#ifndef TM_AB_H
#define TM_AB_H

#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>

#define TM_AB_MTD_DEV   "/dev/mtd4"
#define TM_SLOT_MAGIC   0x534F4D54u /* "TMOS" */
#define TM_SLOT_A_OFF   0x6A0000u
#define TM_SLOT_B_OFF   0x720000u
#define TM_SLOT_SIZE    0x080000u   /* 512 KB */
#define TM_SLOT_HDR_SZ  64u
#define TM_SLOT_MAX_GZ  (TM_SLOT_SIZE - TM_SLOT_HDR_SZ)
#define TM_BASE_VER     100208u     /* v1.2.8 2-JPG Adaptif Sahne + Hareketli Gunes/Ay Base */

typedef struct {
    uint32_t magic;
    uint32_t ver_code;
    uint32_t seq;
    uint32_t gz_size;
    uint8_t  sha256[32];
    uint32_t flags;
    uint32_t hdr_crc;
    uint8_t  pad[8];
} tm_slot_hdr_t;

/* ---------------------------------------------------------------- Minimal SHA-256 */
typedef struct {
    uint32_t st[8];
    uint64_t bitlen;
    uint8_t  buf[64];
    size_t   len;
} tm_sha256_ctx_t;

static inline uint32_t tm_rotr32(uint32_t x, unsigned n) { return (x >> n) | (x << (32 - n)); }

static void tm_sha256_transform(tm_sha256_ctx_t *c, const uint8_t blk[64])
{
    static const uint32_t K[64] = {
        0x428a2f98u,0x71374491u,0xb5c0fbcfu,0xe9b5dba5u,0x3956c25bu,0x59f111f1u,0x923f82a4u,0xab1c5ed5u,
        0xd807aa98u,0x12835b01u,0x243185beu,0x550c7dc3u,0x72be5d74u,0x80deb1feu,0x9bdc06a7u,0xc19bf174u,
        0xe49b69c1u,0xefbe4786u,0x0fc19dc6u,0x240ca1ccu,0x2de92c6fu,0x4a7484aau,0x5cb0a9dcu,0x76f988dau,
        0x983e5152u,0xa831c66du,0xb00327c8u,0xbf597fc7u,0xc6e00bf3u,0xd5a79147u,0x06ca6351u,0x14292967u,
        0x27b70a85u,0x2e1b2138u,0x4d2c6dfcu,0x53380d13u,0x650a7354u,0x766a0abbu,0x81c2c92eu,0x92722c85u,
        0xa2bfe8a1u,0xa81a664bu,0xc24b8b70u,0xc76c51a3u,0xd192e819u,0xd6990624u,0xf40e3585u,0x106aa070u,
        0x19a4c116u,0x1e376c08u,0x2748774cu,0x34b0bcb5u,0x391c0cb3u,0x4ed8aa4au,0x5b9cca4fu,0x682e6ff3u,
        0x748f82eeu,0x78a5636fu,0x84c87814u,0x8cc70208u,0x90befffa,0xa4506cebu,0xbef9a3f7u,0xc67178f2u
    };
    uint32_t w[64], a, b, cc, d, e, f, g, h;
    int i;
    for (i = 0; i < 16; i++)
        w[i] = ((uint32_t)blk[i*4] << 24) | ((uint32_t)blk[i*4+1] << 16) |
               ((uint32_t)blk[i*4+2] << 8) | (uint32_t)blk[i*4+3];
    for (i = 16; i < 64; i++) {
        uint32_t s0 = tm_rotr32(w[i-15], 7) ^ tm_rotr32(w[i-15], 18) ^ (w[i-15] >> 3);
        uint32_t s1 = tm_rotr32(w[i-2], 17) ^ tm_rotr32(w[i-2], 19) ^ (w[i-2] >> 10);
        w[i] = w[i-16] + s0 + w[i-7] + s1;
    }
    a = c->st[0]; b = c->st[1]; cc = c->st[2]; d = c->st[3];
    e = c->st[4]; f = c->st[5]; g = c->st[6];  h = c->st[7];
    for (i = 0; i < 64; i++) {
        uint32_t S1 = tm_rotr32(e, 6) ^ tm_rotr32(e, 11) ^ tm_rotr32(e, 25);
        uint32_t ch = (e & f) ^ ((~e) & g);
        uint32_t t1 = h + S1 + ch + K[i] + w[i];
        uint32_t S0 = tm_rotr32(a, 2) ^ tm_rotr32(a, 13) ^ tm_rotr32(a, 22);
        uint32_t maj = (a & b) ^ (a & cc) ^ (b & cc);
        uint32_t t2 = S0 + maj;
        h = g; g = f; f = e; e = d + t1;
        d = cc; cc = b; b = a; a = t1 + t2;
    }
    c->st[0] += a; c->st[1] += b; c->st[2] += cc; c->st[3] += d;
    c->st[4] += e; c->st[5] += f; c->st[6] += g;  c->st[7] += h;
}

static void tm_sha256_init(tm_sha256_ctx_t *c)
{
    c->st[0]=0x6a09e667u; c->st[1]=0xbb67ae85u; c->st[2]=0x3c6ef372u; c->st[3]=0xa54ff53au;
    c->st[4]=0x510e527fu; c->st[5]=0x9b05688cu; c->st[6]=0x1f83d9abu; c->st[7]=0x5be0cd19u;
    c->bitlen = 0;
    c->len = 0;
}

static void tm_sha256_update(tm_sha256_ctx_t *c, const void *data, size_t n)
{
    const uint8_t *p = (const uint8_t *)data;
    while (n > 0) {
        size_t take = 64 - c->len;
        if (take > n) take = n;
        memcpy(c->buf + c->len, p, take);
        c->len += take;
        p += take;
        n -= take;
        if (c->len == 64) {
            tm_sha256_transform(c, c->buf);
            c->bitlen += 512;
            c->len = 0;
        }
    }
}

static void tm_sha256_final(tm_sha256_ctx_t *c, uint8_t out[32])
{
    int i;
    c->bitlen += (uint64_t)c->len * 8;
    c->buf[c->len++] = 0x80;
    if (c->len > 56) {
        while (c->len < 64) c->buf[c->len++] = 0;
        tm_sha256_transform(c, c->buf);
        c->len = 0;
    }
    while (c->len < 56) c->buf[c->len++] = 0;
    for (i = 7; i >= 0; i--) c->buf[56 + (7 - i)] = (uint8_t)(c->bitlen >> (i * 8));
    tm_sha256_transform(c, c->buf);
    for (i = 0; i < 8; i++) {
        out[i*4]   = (uint8_t)(c->st[i] >> 24);
        out[i*4+1] = (uint8_t)(c->st[i] >> 16);
        out[i*4+2] = (uint8_t)(c->st[i] >> 8);
        out[i*4+3] = (uint8_t)(c->st[i]);
    }
}

static uint32_t tm_hdr_fnv(const tm_slot_hdr_t *h)
{
    const uint8_t *p = (const uint8_t *)h;
    uint32_t v = 2166136261u;
    size_t i;
    for (i = 0; i < 52; i++) { v ^= p[i]; v *= 16777619u; }
    return v;
}

static int tm_slot_hdr_valid(const tm_slot_hdr_t *h)
{
    if (h->magic != TM_SLOT_MAGIC) return 0;
    if (h->gz_size < 1024u || h->gz_size > TM_SLOT_MAX_GZ) return 0;
    if (h->hdr_crc != tm_hdr_fnv(h)) return 0;
    return 1;
}

static int tm_slot_read_hdr(int fd, uint32_t slot_off, tm_slot_hdr_t *h)
{
    if (lseek(fd, (off_t)slot_off, SEEK_SET) < 0) return -1;
    if (read(fd, h, sizeof(*h)) != (ssize_t)sizeof(*h)) return -1;
    return tm_slot_hdr_valid(h) ? 0 : -1;
}

#endif /* TM_AB_H */
