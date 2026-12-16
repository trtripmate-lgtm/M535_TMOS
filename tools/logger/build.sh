#!/bin/sh
# M535 logger derleme (WSL "Tmapp_test"). Firmware imaji DEGIL; sadece test .so'su.
# Kullanim ("derle" denince):
#   cd /mnt/c/Users/murat/Projects/M535_TMOS && sh tools/logger/build.sh
# Cikti: tools/logger/sd/  -> icerigini SD kartin KOKUNE kopyala.
set -e
D="$(cd "$(dirname "$0")" && pwd)"
OUT="$D/sd"
mkdir -p "$OUT/tmlog"

/home/murat/musl-arm/bin/musl-gcc -shared -fPIC -O2 -Wall -fno-stack-protector \
	-o "$OUT/tmlog/tmlog.so" "$D/tmlog.c" -ldl
arm-linux-gnueabihf-strip --strip-unneeded "$OUT/tmlog/tmlog.so" 2>/dev/null || true

# vfat'ta CRLF betigi bozar: LF'ye zorla
sed 's/\r$//' "$D/my_debug.sh" > "$OUT/my_debug.sh"
chmod +x "$OUT/my_debug.sh"

echo "--- dogrulama"
readelf -h "$OUT/tmlog/tmlog.so" | grep -E "Machine|Flags"
readelf -d "$OUT/tmlog/tmlog.so" | grep -E "NEEDED|SONAME" || true
readelf --dyn-syms "$OUT/tmlog/tmlog.so" | grep -cE " (open|ioctl|sendto|recvfrom|system|snd_pcm_open)$" | \
	sed 's/^/hook sembolu sayisi (beklenen >=6): /'
sha256sum "$OUT/tmlog/tmlog.so" "$OUT/my_debug.sh"
echo "tamam: $OUT"
