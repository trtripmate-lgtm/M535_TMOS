#!/bin/sh
# M535 TMOS SPIKE (tm535) TEST BETIGI - SD kartin KOKUNDE durur, sadece test cihazi.
# Stok "application" bu dosyayi gorunce UI'yi acmaz, bunu calistirir. tm535 UI'nin
# yerini alir ve mpp_app'i kendisi baslatir. Karti cikarip acinca cihaz stok olur.
D=/mnt/extsd/tm535
mkdir -p "$D"
export LD_LIBRARY_PATH=/usr/lib/eyesee-mpp
cp "$D/carplay.ini" /mnt/UDISK/carplay.ini 2>/dev/null
# vfat'ta calistirma izni olmayabilir: /tmp'ye kopyala
cp "$D/tm535" /tmp/tm535 && chmod +x /tmp/tm535
exec /tmp/tm535 > "$D/out.log" 2>&1
