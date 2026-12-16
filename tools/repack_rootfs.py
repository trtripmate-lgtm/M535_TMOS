#!/usr/bin/env python3
"""
M535 rootfs1 (/dev/mtd3, 0x3f0000 = 4.128.768 B) temizleme ve acilis optimizasyonu.
- S00mpp: 11 kullanilmayan kamera sensor modulu kaldirilir (yalniz videobuf2-dma-contig.ko kalir)
- S01logging, S11dev, S20urandom, S40network, S50telnet (no-op / gereksiz) kaldirilir
- S10udev: settle timeout 30 -> 3 sn
- S50usb: adbd arka planda baslatilir (ADB tam calisir, acilisi bloklamaz)
- rc.final: 'upgrade' kaldirilir, 'application' hemen baslatilir, SD mount + adbd paralel calisir

Kullanim (WSL Tmapp_test root):
  python3 /mnt/c/Users/murat/Projects/M535_TMOS/tools/repack_rootfs.py
"""
import os
import shutil
import subprocess
import hashlib

ROOT = "/mnt/c/Users/murat/Projects/M535_TMOS"
PART1 = os.path.join(ROOT, "extracted", "part1.sqfs")
OUT_SQFS = os.path.join(ROOT, "Firmwares", "M535_rootfs_clean.sqfs")
MTD3_MAX = 0x3F0000  # 4.128.768 B

S00MPP_CLEAN = """#!/bin/sh
MODULES_DIR="/lib/modules/`uname -r`"
start() {
    insmod $MODULES_DIR/videobuf2-dma-contig.ko 2>/dev/null || true
    insmod $MODULES_DIR/vin_io.ko 2>/dev/null || true
    insmod $MODULES_DIR/vin_v4l2.ko 2>/dev/null || true
}
stop() {
    rmmod $MODULES_DIR/vin_v4l2.ko 2>/dev/null || true
    rmmod $MODULES_DIR/vin_io.ko 2>/dev/null || true
    rmmod $MODULES_DIR/videobuf2-dma-contig.ko 2>/dev/null || true
}
case "$1" in
    start) start ;;
    stop) stop ;;
    restart|reload) stop; start ;;
    *) echo "Usage: $0 {start|stop|restart}"; exit 1 ;;
esac
"""

S50USB_FAST = """#!/bin/sh
case "$1" in
    start) /etc/init.d/adbd start >/dev/null 2>&1 & ;;
    stop) ;;
    restart|reload) /etc/init.d/adbd start >/dev/null 2>&1 & ;;
    *) echo "Usage: $0 {start|stop|restart}"; exit 1 ;;
esac
exit 0
"""

RC_FINAL_FAST = """#!/bin/sh
export LD_LIBRARY_PATH=/usr/lib/eyesee-mpp:${LD_LIBRARY_PATH}

[ -x /etc/init.d/S00mpp ] && /etc/init.d/S00mpp start
[ -x /etc/init.d/S10udev ] && /etc/init.d/S10udev start
[ -x /etc/init.d/S41netparam ] && /etc/init.d/S41netparam start

# TMOS uygulamasini hemen baslat
application > /dev/null 2>&1 &

# USB ADB ve SD kart baglamayi arka planda paralel calistir
[ -x /etc/init.d/S50usb ] && /etc/init.d/S50usb start
(
    if [ -z "$(grep '\\<vfat\\>' /proc/mounts)" ]; then
        ! /bin/mount -t vfat /dev/mmcblk0 /mnt/extsd 2>/dev/null &&
        /bin/mount -t vfat /dev/mmcblk0p1 /mnt/extsd 2>/dev/null
    fi
) &
"""

def main():
    work = "/tmp/m535_r1_work"
    if os.path.exists(work):
        shutil.rmtree(work)
    subprocess.check_call(["unsquashfs", "-d", work, PART1])

    initd = os.path.join(work, "etc", "init.d")

    # 1. S00mpp temizle (11 kamera sensor .ko kaldir)
    s00 = os.path.join(initd, "S00mpp")
    with open(s00, "w", newline="\n") as f:
        f.write(S00MPP_CLEAN)
    os.chmod(s00, 0o755)

    # 2. No-op ve gereksiz servisleri kaldir
    for dead in ["S01logging", "S11dev", "S20urandom", "S40network", "S50telnet"]:
        p = os.path.join(initd, dead)
        if os.path.exists(p):
            os.remove(p)

    # 3. S10udev settle timeout 30 -> 3
    s10 = os.path.join(initd, "S10udev")
    if os.path.exists(s10):
        txt = open(s10).read().replace("--timeout=30", "--timeout=3")
        with open(s10, "w", newline="\n") as f:
            f.write(txt)
        os.chmod(s10, 0o755)

    # 4. S50usb arka planda adbd baslatsin
    s50u = os.path.join(initd, "S50usb")
    with open(s50u, "w", newline="\n") as f:
        f.write(S50USB_FAST)
    os.chmod(s50u, 0o755)

    # 5. rc.final hizlandir (upgrade yok, application hemen, adbd+SD paralel)
    rcf = os.path.join(initd, "rc.final")
    with open(rcf, "w", newline="\n") as f:
        f.write(RC_FINAL_FAST)
    os.chmod(rcf, 0o755)

    if os.path.exists(OUT_SQFS):
        os.remove(OUT_SQFS)
    subprocess.check_call([
        "mksquashfs", work, OUT_SQFS,
        "-comp", "xz", "-b", "262144", "-noappend", "-all-root"
    ])
    sz = os.path.getsize(OUT_SQFS)
    data = open(OUT_SQFS, "rb").read()
    assert data[:4] == b"hsqs", "SquashFS magic hatali!"
    sha = hashlib.sha256(data).hexdigest().upper()
    print(f"OK: {OUT_SQFS}")
    print(f"Size: {sz} B / {MTD3_MAX} B (free: {MTD3_MAX - sz} B)")
    print(f"SHA256: {sha}")
    assert sz <= MTD3_MAX, f"Too large for mtd3: {sz} > {MTD3_MAX}"

if __name__ == "__main__":
    main()
