#!/bin/sh
# tm535 derleme (WSL "Tmapp_test"). Firmware imaji DEGIL; sadece test programi.
# Kullanim ("derle" denince):
#   cd /mnt/c/Users/murat/Projects/M535_TMOS && sh tools/tm535/build.sh
# Cikti: tools/tm535/sd/  -> icerigini SD kartin KOKUNE kopyala.
set -e
D="$(cd "$(dirname "$0")" && pwd)"
OUT="$D/sd"
mkdir -p "$OUT/tm535"

/home/murat/musl-arm/bin/musl-gcc -O2 -Wall -fno-pie -no-pie -fno-stack-protector \
	-o "$OUT/tm535/tm535" "$D/tm535.c" -lm -ldl -lpthread
arm-linux-gnueabihf-strip --strip-unneeded "$OUT/tm535/tm535" 2>/dev/null || true

/home/murat/musl-arm/bin/musl-gcc -O2 -Wall -fno-pie -no-pie -fno-stack-protector \
	-o "$OUT/tm535/tm_launcher" "$D/tm_launcher.c" -ldl
arm-linux-gnueabihf-strip --strip-unneeded "$OUT/tm535/tm_launcher" 2>/dev/null || true

# vfat'ta CRLF betigi bozar: LF'ye zorla
sed 's/\r$//' "$D/my_debug.sh" > "$OUT/my_debug.sh"
chmod +x "$OUT/my_debug.sh"

echo "--- dogrulama"
readelf -h "$OUT/tm535/tm535" | grep -E "Machine|Flags"
readelf -l "$OUT/tm535/tm535" | grep -E "interpreter" || true
readelf -d "$OUT/tm535/tm535" | grep -E "NEEDED" || true
sha256sum "$OUT/tm535/tm535" "$OUT/tm535/tm_launcher" "$OUT/my_debug.sh"
echo "tamam: $OUT"
