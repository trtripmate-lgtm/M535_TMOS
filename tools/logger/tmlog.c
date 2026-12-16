/*
 * tmlog.c - M535 (Ride Play Basic V3) stok yazilim protokol logger'i
 *
 * LD_PRELOAD ile SADECE test cihazinda, SD kartla calistirilir (my_debug.sh).
 * Yalnizca "application", "mpp_app" ve "gocsdk" surecleri loglanir; diger
 * surecler (sh, insmod, hostapd...) bu kutuphaneyi yukleyip hicbir sey yapmaz.
 *
 * Neyi kaydeder:
 *   - UI <-> motor kontrol kanali: UDP 127.0.0.1:7080 ve unix /tmp/tui_msg
 *   - /dev ve /sys acilislari, ioctl'ler, sysfs/GPIO yazmalari
 *   - BT seri hatti (/dev/tty*) trafigi (rakam dizileri maskelenir)
 *   - dokunmatik / tus olaylari (/dev/input)
 *   - ALSA: cihaz adi, format, kanal, hiz, mixer kontrol adlari
 *   - system()/popen() komutlari, dlopen() kutuphaneleri
 *
 * Gizlilik: "pass", "psk", "pwd", "key=" gecen satirlar icerigi gizlenir.
 * Loglar yine de telefon adi / SSID gibi veri icerebilir: paylasmayin.
 *
 * Derleme: build.sh (WSL "Tmapp_test", musl-arm). "derle" denmeden calistirilmaz.
 */
#define _GNU_SOURCE
#include <dlfcn.h>
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <time.h>
#include <stdint.h>
#include <stddef.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/syscall.h>
#include <sys/uio.h>
#include <netinet/in.h>
#include <sys/un.h>

#define MAXFD   1024
#define LOGCAP  (6u << 20)   /* surec basina en fazla ~6 MB */
#define CTL_PORT 7080

enum { K_NONE = 0, K_CTL, K_TTY, K_INPUT, K_SOCK, K_DEV, K_FILE, K_PROC, K_SYS, K_SND };

static volatile int g_on;
static int g_log = -1;
static int g_pfd[2] = { -1, -1 };
static unsigned long long g_t0, g_tick;
static unsigned g_bytes;
static __thread int t_busy;
static unsigned char g_kind[MAXFD];
static unsigned char g_spk[MAXFD];
static char g_path[MAXFD][40];
static int g_cnt_file, g_cnt_in, g_cnt_conn;
static unsigned short g_rl[512];

/* ---------------------------------------------------------------- yardimcilar */

static unsigned long long now_ms(void)
{
	struct timespec ts;
	clock_gettime(CLOCK_MONOTONIC, &ts);
	return (unsigned long long)ts.tv_sec * 1000ULL + ts.tv_nsec / 1000000;
}

static void wr(const char *b, size_t n)
{
	if (g_log >= 0)
		syscall(SYS_write, g_log, b, n);
}

static void tlog(const char *fmt, ...)
{
	char buf[1500];
	int h, n;
	va_list ap;
	unsigned long long t;

	if (!g_on || t_busy)
		return;
	t_busy = 1;
	t = now_ms();
	if (t - g_tick >= 10000) {
		g_tick = t;
		h = snprintf(buf, sizeof buf, "%llu TICK epoch=%ld\n", t - g_t0, (long)time(NULL));
		wr(buf, h);
	}
	h = snprintf(buf, sizeof buf, "%llu p%ld t%ld ", t - g_t0,
		     (long)syscall(SYS_getpid), (long)syscall(SYS_gettid));
	va_start(ap, fmt);
	n = vsnprintf(buf + h, sizeof buf - h - 2, fmt, ap);
	va_end(ap);
	if (n < 0)
		n = 0;
	if (h + n > (int)sizeof buf - 2)
		n = (int)sizeof buf - 2 - h;
	buf[h + n] = '\n';
	wr(buf, h + n + 1);
	g_bytes += h + n + 1;
	if (g_bytes > LOGCAP) {
		const char *m = "LOG CAP REACHED\n";
		wr(m, strlen(m));
		g_on = 0;
	}
	t_busy = 0;
}

/* Gecersiz isaretcide cokmeden bellek kopyalar (pipe hilesi: EFAULT doner). */
static int safe_copy(void *dst, const void *src, size_t n)
{
	long w, r;
	if (g_pfd[1] < 0 || n == 0 || n > 4096)
		return -1;
	w = syscall(SYS_write, g_pfd[1], src, n);
	if (w <= 0)
		return -1;
	r = syscall(SYS_read, g_pfd[0], dst, (size_t)w);
	return r == w ? (int)w : -1;
}

/* Metin/ikili veriyi okunur hale getirir; mask=1: 7+ haneli rakam dizilerini N yapar. */
static void fmt_data(char *out, size_t os, const unsigned char *p, size_t n, int mask)
{
	size_t o = 0, i, j, k;
	for (i = 0; i < n && o + 6 < os; i++) {
		unsigned char c = p[i];
		if (mask && c >= '0' && c <= '9') {
			j = i;
			while (j < n && p[j] >= '0' && p[j] <= '9')
				j++;
			if (j - i >= 7) {
				for (k = i; k < j && o + 2 < os; k++)
					out[o++] = 'N';
				i = j - 1;
				continue;
			}
		}
		if (c == '\\' || c == '"') {
			out[o++] = '\\';
			out[o++] = (char)c;
		} else if (c >= 32 && c < 127) {
			out[o++] = (char)c;
		} else if (c == '\n') {
			out[o++] = '\\'; out[o++] = 'n';
		} else if (c == '\r') {
			out[o++] = '\\'; out[o++] = 'r';
		} else {
			o += snprintf(out + o, os - o, "\\x%02x", c);
		}
	}
	out[o] = 0;
}

/* Sifre/anahtar iceren satirlari gizle. */
static void scrub(char *s)
{
	if (strcasestr(s, "pass") || strcasestr(s, "psk") || strcasestr(s, "pwd") ||
	    strcasestr(s, "key=") || strcasestr(s, "\"key\"") || strcasestr(s, "secret")) {
		size_t l = strlen(s);
		char t[48];
		snprintf(t, sizeof t, "%.24s", s);
		snprintf(s, 120, "[GIZLENDI len=%zu bas=%s]", l, t);
	}
}

static void hexs(char *out, size_t os, const unsigned char *p, int n)
{
	int i;
	size_t o = 0;
	out[0] = 0;
	for (i = 0; i < n && o + 4 < os; i++)
		o += snprintf(out + o, os - o, "%02x", p[i]);
}

/* Genel veri dokumu (tty/sysfs/dev yazmalari). */
static void dump_generic(const char *tag, int fd, const void *b, ssize_t n, size_t max, int mask)
{
	char out[900];
	size_t m;
	if (n <= 0)
		return;
	m = (size_t)n > max ? max : (size_t)n;
	fmt_data(out, sizeof out, (const unsigned char *)b, m, mask);
	scrub(out);
	tlog("%s fd=%d %s n=%zd \"%s\"", tag, fd,
	     (fd >= 0 && fd < MAXFD) ? g_path[fd] : "?", n, out);
}

/* Kontrol kanali: JSON ise metin, 4/12 baytlik ikili ise u32 listesi de yaz. */
static void dump_ctl(const char *tag, int fd, const void *b, ssize_t n, const char *peer)
{
	char out[900], u[200];
	const unsigned char *p = (const unsigned char *)b;
	size_t m;
	u[0] = 0;
	if (n <= 0)
		return;
	m = (size_t)n > 300 ? 300 : (size_t)n;
	fmt_data(out, sizeof out, p, m, 0);
	scrub(out);
	if (p[0] != '{' && n % 4 == 0 && n <= 48) {
		size_t o = 0;
		ssize_t i;
		for (i = 0; i < n; i += 4) {
			uint32_t v;
			memcpy(&v, p + i, 4);
			o += snprintf(u + o, sizeof u - o, "%s%u", i ? "," : "", v);
		}
	}
	tlog("%s fd=%d n=%zd%s%s \"%s\"%s%s", tag, fd, n,
	     peer && peer[0] ? " peer=" : "", peer ? peer : "", out,
	     u[0] ? " u32=" : "", u);
}

static void track(int fd, const char *p, int k)
{
	if (fd < 0 || fd >= MAXFD)
		return;
	g_kind[fd] = (unsigned char)k;
	g_spk[fd] = 0;
	snprintf(g_path[fd], sizeof g_path[fd], "%s", p ? p : "");
}

static int classify(const char *p)
{
	if (!p)
		return K_FILE;
	if (!strncmp(p, "/dev/tty", 8))   return K_TTY;
	if (!strncmp(p, "/dev/input/", 11)) return K_INPUT;
	if (!strncmp(p, "/dev/snd", 8))    return K_SND;
	if (!strncmp(p, "/dev/", 5))       return K_DEV;
	if (!strncmp(p, "/sys/", 5))       return K_SYS;
	if (!strncmp(p, "/proc/", 6))      return K_PROC;
	return K_FILE;
}

static int rl_ok(int fd, unsigned long req)
{
	unsigned k = (unsigned)((fd * 31u) ^ (unsigned)req) & 511;
	unsigned c = g_rl[k];
	if (c < 65535)
		g_rl[k]++;
	return c < 30 || c % 200 == 0;
}

/* sockaddr aciklamasi; kontrol kanalina (7080 / tui_msg) aitse 1 doner. */
static int addr_desc(const struct sockaddr *a, socklen_t l, char *out, size_t os)
{
	out[0] = 0;
	if (!a || l < sizeof(sa_family_t))
		return 0;
	if (a->sa_family == AF_INET && l >= sizeof(struct sockaddr_in)) {
		const struct sockaddr_in *s = (const struct sockaddr_in *)a;
		const unsigned char *ip = (const unsigned char *)&s->sin_addr;
		unsigned port = ((unsigned)((const unsigned char *)&s->sin_port)[0] << 8) |
				((const unsigned char *)&s->sin_port)[1];
		snprintf(out, os, "%u.%u.%u.%u:%u", ip[0], ip[1], ip[2], ip[3], port);
		return port == CTL_PORT;
	}
	if (a->sa_family == AF_UNIX) {
		const struct sockaddr_un *s = (const struct sockaddr_un *)a;
		char tmp[sizeof s->sun_path + 1];
		size_t n = l > offsetof(struct sockaddr_un, sun_path) ?
			   l - offsetof(struct sockaddr_un, sun_path) : 0;
		if (n > sizeof s->sun_path)
			n = sizeof s->sun_path;
		memcpy(tmp, s->sun_path, n);
		tmp[n] = 0;
		if (!tmp[0] && n > 1)
			tmp[0] = '@';
		snprintf(out, os, "unix:%s", tmp);
		return strstr(tmp, "tui_msg") != NULL;
	}
	snprintf(out, os, "af%d", a->sa_family);
	return 0;
}

#define REAL(ret, name, args) \
	static ret (*real_##name) args; \
	if (!real_##name) real_##name = (ret (*) args)dlsym(RTLD_NEXT, #name)

/* ---------------------------------------------------------------- dosya hook'lari */

static void after_open(const char *op, int fd, const char *p, int fl)
{
	int k;
	if (!g_on || fd < 0 || !p)
		return;
	k = classify(p);
	track(fd, p, k);
	if (k == K_PROC)
		return;
	if (k == K_FILE && g_cnt_file++ > 300)
		return;
	tlog("%s \"%s\" fl=0x%x -> fd=%d", op, p, fl, fd);
}

int open(const char *p, int fl, ...)
{
	REAL(int, open, (const char *, int, ...));
	unsigned m = 0;
	int fd;
	if (!real_open) { errno = ENOSYS; return -1; }
	if (fl & O_CREAT) {
		va_list ap;
		va_start(ap, fl);
		m = va_arg(ap, unsigned);
		va_end(ap);
	}
	fd = real_open(p, fl, m);
	after_open("open", fd, p, fl);
	return fd;
}

int open64(const char *p, int fl, ...)
{
	REAL(int, open64, (const char *, int, ...));
	unsigned m = 0;
	int fd;
	if (!real_open64) { errno = ENOSYS; return -1; }
	if (fl & O_CREAT) {
		va_list ap;
		va_start(ap, fl);
		m = va_arg(ap, unsigned);
		va_end(ap);
	}
	fd = real_open64(p, fl, m);
	after_open("open64", fd, p, fl);
	return fd;
}

FILE *fopen(const char *p, const char *m)
{
	REAL(FILE *, fopen, (const char *, const char *));
	FILE *f;
	if (!real_fopen) { errno = ENOSYS; return NULL; }
	f = real_fopen(p, m);
	if (g_on && f && p && !t_busy) {
		int fd = fileno(f);
		int k = classify(p);
		track(fd, p, k);
		if (k != K_PROC && !(k == K_FILE && g_cnt_file++ > 300))
			tlog("fopen \"%s\" \"%s\" -> fd=%d", p, m ? m : "", fd);
	}
	return f;
}

FILE *fopen64(const char *p, const char *m)
{
	REAL(FILE *, fopen64, (const char *, const char *));
	FILE *f;
	if (!real_fopen64) { errno = ENOSYS; return NULL; }
	f = real_fopen64(p, m);
	if (g_on && f && p && !t_busy) {
		int fd = fileno(f);
		int k = classify(p);
		track(fd, p, k);
		if (k != K_PROC && !(k == K_FILE && g_cnt_file++ > 300))
			tlog("fopen \"%s\" \"%s\" -> fd=%d", p, m ? m : "", fd);
	}
	return f;
}

int close(int fd)
{
	REAL(int, close, (int));
	if (g_on && fd >= 0 && fd < MAXFD) {
		if (g_kind[fd] == K_CTL || g_kind[fd] == K_TTY || g_kind[fd] == K_DEV ||
		    g_kind[fd] == K_SND)
			tlog("close fd=%d %s", fd, g_path[fd]);
		g_kind[fd] = K_NONE;
	}
	return real_close(fd);
}

static void input_events(int fd, const unsigned char *p, ssize_t n)
{
	ssize_t i;
	if (n % 16)
		return;
	for (i = 0; i < n && g_cnt_in < 3000; i += 16) {
		uint16_t type, code;
		int32_t val;
		memcpy(&type, p + i + 8, 2);
		memcpy(&code, p + i + 10, 2);
		memcpy(&val, p + i + 12, 4);
		if (type == 1 || type == 3) {
			g_cnt_in++;
			tlog("input %s type=%u code=%u val=%d", g_path[fd], type, code, val);
		}
	}
}

ssize_t read(int fd, void *b, size_t n)
{
	REAL(ssize_t, read, (int, void *, size_t));
	ssize_t r = real_read(fd, b, n);
	if (g_on && !t_busy && r > 0 && fd >= 0 && fd < MAXFD) {
		switch (g_kind[fd]) {
		case K_CTL:   dump_ctl("read.ctl", fd, b, r, ""); break;
		case K_TTY:   dump_generic("tty.rx", fd, b, r, 160, 1); break;
		case K_INPUT: input_events(fd, (const unsigned char *)b, r); break;
		default: break;
		}
	}
	return r;
}

ssize_t write(int fd, const void *b, size_t n)
{
	REAL(ssize_t, write, (int, const void *, size_t));
	if (g_on && !t_busy && n > 0 && fd >= 0 && fd < MAXFD) {
		switch (g_kind[fd]) {
		case K_CTL: dump_ctl("write.ctl", fd, b, (ssize_t)n, ""); break;
		case K_TTY: dump_generic("tty.tx", fd, b, (ssize_t)n, 160, 1); break;
		case K_SYS:
		case K_DEV: dump_generic("write", fd, b, (ssize_t)n, 128, 0); break;
		default: break;
		}
	}
	return real_write(fd, b, n);
}

int ioctl(int fd, unsigned long req, ...)
{
	REAL(int, ioctl, (int, unsigned long, ...));
	va_list ap;
	unsigned long arg;
	unsigned char pre[64], post[64];
	int pn = 0, qn = 0, r, lg;
	unsigned sz = (unsigned)((req >> 16) & 0x3fff), dir = (unsigned)(req >> 30);

	va_start(ap, req);
	arg = va_arg(ap, unsigned long);
	va_end(ap);
	if (!g_on || t_busy || !real_ioctl)
		return real_ioctl ? real_ioctl(fd, req, arg) : -1;
	lg = rl_ok(fd, req);
	if (lg && arg >= 0x8000UL && arg < 0xc0000000UL) {
		size_t want = (sz && sz <= 64) ? sz : 32;
		pn = safe_copy(pre, (void *)arg, want);
	}
	r = real_ioctl(fd, req, arg);
	if (lg) {
		char a[140], b[140];
		a[0] = b[0] = 0;
		if (pn > 0)
			hexs(a, sizeof a, pre, pn);
		if ((dir & 2) && sz && sz <= 64 && arg >= 0x8000UL && arg < 0xc0000000UL) {
			qn = safe_copy(post, (void *)arg, sz);
			if (qn > 0)
				hexs(b, sizeof b, post, qn);
		}
		tlog("ioctl fd=%d %s req=0x%lx(dir=%u sz=%u nr=0x%lx) arg=0x%lx ret=%d in=%s%s%s",
		     fd, (fd >= 0 && fd < MAXFD) ? g_path[fd] : "?", req, dir, sz,
		     req & 0xffffUL, arg, r, a, b[0] ? " out=" : "", b);
	}
	return r;
}

/* ---------------------------------------------------------------- soket hook'lari */

int socket(int d, int t, int p)
{
	REAL(int, socket, (int, int, int));
	int fd = real_socket(d, t, p);
	if (g_on && fd >= 0) {
		track(fd, d == AF_UNIX ? "unix" : d == AF_INET ? "inet" : "sock", K_SOCK);
		tlog("socket fd=%d dom=%d type=0x%x proto=%d", fd, d, t, p);
	}
	return fd;
}

int bind(int fd, const struct sockaddr *a, socklen_t l)
{
	REAL(int, bind, (int, const struct sockaddr *, socklen_t));
	char d[120];
	int ctl = addr_desc(a, l, d, sizeof d);
	int r = real_bind(fd, a, l);
	if (g_on && fd >= 0 && fd < MAXFD) {
		if (r == 0 && ctl)
			g_kind[fd] = K_CTL;
		snprintf(g_path[fd], sizeof g_path[fd], "%s", d);
		tlog("bind fd=%d %s ret=%d%s", fd, d, r, ctl ? " [CTL]" : "");
	}
	return r;
}

int connect(int fd, const struct sockaddr *a, socklen_t l)
{
	REAL(int, connect, (int, const struct sockaddr *, socklen_t));
	char d[120];
	int ctl = addr_desc(a, l, d, sizeof d);
	int r = real_connect(fd, a, l);
	if (g_on && fd >= 0 && fd < MAXFD) {
		if (ctl)
			g_kind[fd] = K_CTL;
		snprintf(g_path[fd], sizeof g_path[fd], "%s", d);
		if (ctl || g_cnt_conn++ < 300)
			tlog("connect fd=%d %s ret=%d%s", fd, d, r, ctl ? " [CTL]" : "");
	}
	return r;
}

/* Kontrol kanali disindaki soketler: ilk 3 paket + boyut. */
static void other_sock(const char *tag, int fd, const void *b, ssize_t n)
{
	if (fd < 0 || fd >= MAXFD || n <= 0 || g_kind[fd] != K_SOCK || g_spk[fd] >= 3)
		return;
	g_spk[fd]++;
	{
		char h[80];
		hexs(h, sizeof h, (const unsigned char *)b, n > 32 ? 32 : (int)n);
		tlog("%s fd=%d %s n=%zd first=%s", tag, fd, g_path[fd], n, h);
	}
}

ssize_t sendto(int fd, const void *b, size_t n, int fl, const struct sockaddr *a, socklen_t l)
{
	REAL(ssize_t, sendto, (int, const void *, size_t, int, const struct sockaddr *, socklen_t));
	if (g_on && !t_busy && fd >= 0 && fd < MAXFD && n > 0) {
		char d[120];
		int ctl = a ? addr_desc(a, l, d, sizeof d) : 0;
		if (a && ctl)
			g_kind[fd] = K_CTL;
		if (g_kind[fd] == K_CTL)
			dump_ctl("send.ctl", fd, b, (ssize_t)n, a ? d : g_path[fd]);
		else
			other_sock("send", fd, b, (ssize_t)n);
	}
	return real_sendto(fd, b, n, fl, a, l);
}

ssize_t send(int fd, const void *b, size_t n, int fl)
{
	REAL(ssize_t, send, (int, const void *, size_t, int));
	if (g_on && !t_busy && fd >= 0 && fd < MAXFD && n > 0) {
		if (g_kind[fd] == K_CTL)
			dump_ctl("send.ctl", fd, b, (ssize_t)n, g_path[fd]);
		else
			other_sock("send", fd, b, (ssize_t)n);
	}
	return real_send(fd, b, n, fl);
}

ssize_t recvfrom(int fd, void *b, size_t n, int fl, struct sockaddr *a, socklen_t *l)
{
	REAL(ssize_t, recvfrom, (int, void *, size_t, int, struct sockaddr *, socklen_t *));
	ssize_t r = real_recvfrom(fd, b, n, fl, a, l);
	if (g_on && !t_busy && r > 0 && fd >= 0 && fd < MAXFD) {
		if (g_kind[fd] == K_CTL) {
			char d[120];
			d[0] = 0;
			if (a && l)
				addr_desc(a, *l, d, sizeof d);
			dump_ctl("recv.ctl", fd, b, r, d);
		} else {
			other_sock("recv", fd, b, r);
		}
	}
	return r;
}

ssize_t recv(int fd, void *b, size_t n, int fl)
{
	REAL(ssize_t, recv, (int, void *, size_t, int));
	ssize_t r = real_recv(fd, b, n, fl);
	if (g_on && !t_busy && r > 0 && fd >= 0 && fd < MAXFD) {
		if (g_kind[fd] == K_CTL)
			dump_ctl("recv.ctl", fd, b, r, g_path[fd]);
		else
			other_sock("recv", fd, b, r);
	}
	return r;
}

ssize_t sendmsg(int fd, const struct msghdr *m, int fl)
{
	REAL(ssize_t, sendmsg, (int, const struct msghdr *, int));
	if (g_on && !t_busy && fd >= 0 && fd < MAXFD && m && m->msg_iovlen > 0 &&
	    g_kind[fd] == K_CTL)
		dump_ctl("sendmsg.ctl", fd, m->msg_iov[0].iov_base,
			 (ssize_t)m->msg_iov[0].iov_len, g_path[fd]);
	return real_sendmsg(fd, m, fl);
}

/* ---------------------------------------------------------------- surec / kutuphane */

int system(const char *c)
{
	REAL(int, system, (const char *));
	int r;
	if (g_on && c && !t_busy) {
		char o[500];
		fmt_data(o, sizeof o, (const unsigned char *)c, strlen(c) > 300 ? 300 : strlen(c), 1);
		scrub(o);
		tlog("system \"%s\"", o);
	}
	r = real_system(c);
	if (g_on && c && !t_busy)
		tlog("system ret=%d", r);
	return r;
}

FILE *popen(const char *c, const char *m)
{
	REAL(FILE *, popen, (const char *, const char *));
	if (g_on && c && !t_busy) {
		char o[500];
		fmt_data(o, sizeof o, (const unsigned char *)c, strlen(c) > 300 ? 300 : strlen(c), 1);
		scrub(o);
		tlog("popen \"%s\" \"%s\"", o, m ? m : "");
	}
	return real_popen(c, m);
}

void *dlopen(const char *p, int fl)
{
	REAL(void *, dlopen, (const char *, int));
	void *h = real_dlopen(p, fl);
	if (g_on && !t_busy)
		tlog("dlopen \"%s\" fl=0x%x -> %p", p ? p : "(main)", fl, h);
	return h;
}

/* FILE* tabanli sysfs/dev yazmalari */
static int tracked_out(FILE *f)
{
	int fd;
	if (!g_on || t_busy || !f)
		return -1;
	fd = fileno(f);
	if (fd < 0 || fd >= MAXFD)
		return -1;
	return (g_kind[fd] == K_SYS || g_kind[fd] == K_DEV) ? fd : -1;
}

int fputs(const char *s, FILE *f)
{
	REAL(int, fputs, (const char *, FILE *));
	int fd = tracked_out(f);
	if (fd >= 0)
		dump_generic("fputs", fd, s, (ssize_t)strlen(s), 128, 0);
	return real_fputs(s, f);
}

size_t fwrite(const void *p, size_t s, size_t n, FILE *f)
{
	REAL(size_t, fwrite, (const void *, size_t, size_t, FILE *));
	int fd = tracked_out(f);
	if (fd >= 0)
		dump_generic("fwrite", fd, p, (ssize_t)(s * n), 128, 0);
	return real_fwrite(p, s, n, f);
}

int fprintf(FILE *f, const char *fmt, ...)
{
	va_list ap, cp;
	int r, fd = tracked_out(f);
	va_start(ap, fmt);
	if (fd >= 0) {
		char b[256];
		va_copy(cp, ap);
		vsnprintf(b, sizeof b, fmt, cp);
		va_end(cp);
		dump_generic("fprintf", fd, b, (ssize_t)strlen(b), 128, 0);
	}
	r = vfprintf(f, fmt, ap);
	va_end(ap);
	return r;
}

/* ---------------------------------------------------------------- ALSA (ses) */

int snd_pcm_open(void **pcm, const char *name, int stream, int mode)
{
	REAL(int, snd_pcm_open, (void **, const char *, int, int));
	int r = real_snd_pcm_open ? real_snd_pcm_open(pcm, name, stream, mode) : -38;
	tlog("alsa snd_pcm_open name=%s stream=%d(0=play,1=capture) mode=%d -> %d pcm=%p",
	     name ? name : "(null)", stream, mode, r, pcm ? *pcm : NULL);
	return r;
}

int snd_pcm_set_params(void *pcm, int format, int access, unsigned ch, unsigned rate,
		       int resample, unsigned latency)
{
	REAL(int, snd_pcm_set_params, (void *, int, int, unsigned, unsigned, int, unsigned));
	tlog("alsa snd_pcm_set_params pcm=%p format=%d access=%d ch=%u rate=%u resample=%d latency_us=%u",
	     pcm, format, access, ch, rate, resample, latency);
	return real_snd_pcm_set_params ? real_snd_pcm_set_params(pcm, format, access, ch, rate,
								 resample, latency) : -38;
}

int snd_pcm_hw_params_set_rate_near(void *pcm, void *p, unsigned *val, int *dir)
{
	REAL(int, snd_pcm_hw_params_set_rate_near, (void *, void *, unsigned *, int *));
	unsigned want = val ? *val : 0;
	int r = real_snd_pcm_hw_params_set_rate_near ?
		real_snd_pcm_hw_params_set_rate_near(pcm, p, val, dir) : -38;
	tlog("alsa hw rate_near pcm=%p want=%u got=%u", pcm, want, val ? *val : 0);
	return r;
}

int snd_pcm_hw_params_set_rate(void *pcm, void *p, unsigned val, int dir)
{
	REAL(int, snd_pcm_hw_params_set_rate, (void *, void *, unsigned, int));
	tlog("alsa hw rate pcm=%p rate=%u", pcm, val);
	return real_snd_pcm_hw_params_set_rate ?
	       real_snd_pcm_hw_params_set_rate(pcm, p, val, dir) : -38;
}

int snd_pcm_hw_params_set_channels(void *pcm, void *p, unsigned val)
{
	REAL(int, snd_pcm_hw_params_set_channels, (void *, void *, unsigned));
	tlog("alsa hw channels pcm=%p ch=%u", pcm, val);
	return real_snd_pcm_hw_params_set_channels ?
	       real_snd_pcm_hw_params_set_channels(pcm, p, val) : -38;
}

int snd_pcm_hw_params_set_format(void *pcm, void *p, int val)
{
	REAL(int, snd_pcm_hw_params_set_format, (void *, void *, int));
	tlog("alsa hw format pcm=%p fmt=%d", pcm, val);
	return real_snd_pcm_hw_params_set_format ?
	       real_snd_pcm_hw_params_set_format(pcm, p, val) : -38;
}

int snd_pcm_hw_params_set_period_size_near(void *pcm, void *p, unsigned long *val, int *dir)
{
	REAL(int, snd_pcm_hw_params_set_period_size_near, (void *, void *, unsigned long *, int *));
	unsigned long want = val ? *val : 0;
	int r = real_snd_pcm_hw_params_set_period_size_near ?
		real_snd_pcm_hw_params_set_period_size_near(pcm, p, val, dir) : -38;
	tlog("alsa hw period_size_near pcm=%p want=%lu got=%lu", pcm, want, val ? *val : 0);
	return r;
}

int snd_pcm_close(void *pcm)
{
	REAL(int, snd_pcm_close, (void *));
	tlog("alsa snd_pcm_close pcm=%p", pcm);
	return real_snd_pcm_close ? real_snd_pcm_close(pcm) : -38;
}

void snd_mixer_selem_id_set_name(void *id, const char *name)
{
	REAL(void, snd_mixer_selem_id_set_name, (void *, const char *));
	tlog("alsa mixer selem name=%s", name ? name : "(null)");
	if (real_snd_mixer_selem_id_set_name)
		real_snd_mixer_selem_id_set_name(id, name);
}

int snd_mixer_selem_set_playback_volume_all(void *elem, long v)
{
	REAL(int, snd_mixer_selem_set_playback_volume_all, (void *, long));
	tlog("alsa mixer playback_volume_all elem=%p v=%ld", elem, v);
	return real_snd_mixer_selem_set_playback_volume_all ?
	       real_snd_mixer_selem_set_playback_volume_all(elem, v) : -38;
}

int snd_mixer_selem_set_playback_volume(void *elem, int ch, long v)
{
	REAL(int, snd_mixer_selem_set_playback_volume, (void *, int, long));
	tlog("alsa mixer playback_volume elem=%p ch=%d v=%ld", elem, ch, v);
	return real_snd_mixer_selem_set_playback_volume ?
	       real_snd_mixer_selem_set_playback_volume(elem, ch, v) : -38;
}

int snd_mixer_selem_set_playback_switch_all(void *elem, int v)
{
	REAL(int, snd_mixer_selem_set_playback_switch_all, (void *, int));
	tlog("alsa mixer playback_switch_all elem=%p v=%d", elem, v);
	return real_snd_mixer_selem_set_playback_switch_all ?
	       real_snd_mixer_selem_set_playback_switch_all(elem, v) : -38;
}

/* ---------------------------------------------------------------- baslangic */

__attribute__((constructor)) static void tm_init(void)
{
	char c[32] = { 0 }, path[200];
	const char *dir;
	int f, fd;

	f = (int)syscall(SYS_openat, AT_FDCWD, "/proc/self/comm", O_RDONLY);
	if (f >= 0) {
		long r = syscall(SYS_read, f, c, sizeof c - 1);
		syscall(SYS_close, f);
		if (r > 0) {
			char *nl;
			c[r] = 0;
			nl = strchr(c, '\n');
			if (nl)
				*nl = 0;
		}
	}
	if (strcmp(c, "application") && strcmp(c, "mpp_app") && strcmp(c, "gocsdk"))
		return;
	dir = getenv("TMLOG_DIR");
	if (!dir)
		dir = "/mnt/extsd/tmlog";
	snprintf(path, sizeof path, "%s/%s-%ld.log", dir, c, (long)getpid());
	fd = (int)syscall(SYS_openat, AT_FDCWD, path, O_WRONLY | O_CREAT | O_APPEND, 0644);
	if (fd < 0)
		return;
	g_log = fcntl(fd, F_DUPFD_CLOEXEC, 800);
	if (g_log < 0) {
		g_log = fd;
	} else {
		syscall(SYS_close, fd);
	}
	if (pipe2(g_pfd, O_NONBLOCK | O_CLOEXEC) < 0)
		g_pfd[0] = g_pfd[1] = -1;
	g_t0 = g_tick = now_ms();
	g_on = 1;
	tlog("START comm=%s pid=%ld ppid=%ld epoch=%ld", c, (long)getpid(), (long)getppid(),
	     (long)time(NULL));
}
