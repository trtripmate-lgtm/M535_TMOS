#!/usr/bin/env python3
"""
M535 rootfs1 (/dev/mtd3, 0x3f0000 = 4.128.768 B) temizleme ve paketleme araci.
Kamerasiz/GPS'siz M535 icin gereksiz 11 kamera sensor modulunu, S50telnet'i ve
acilis 'upgrade' cagrisini temizleyerek acilis suresini kisaltir.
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
    printf "Load mpp modules (M535 no-cam)\\n"
    insmod $MODULES_DIR/videobuf2-dma-contig.ko 2>/dev/null || true
}
stop() {
    rmmod $MODULES_DIR/videobuf2-dma-contig.ko 2>/dev/null || true
}
case "$1" in
    start) start ;;
    stop) stop ;;
    restart|reload) stop; start ;;
    *) echo "Usage: $0 {start|stop|restart}"; exit 1 ;;
esac
"""

def main():
    work = "/tmp/m535_r1_work"
    if os.path.exists(work):
        shutil.rmtree(work)
    subprocess.check_call(["unsquashfs", "-d", work, PART1])

    # 1. S00mpp: 11 kamera sensor modulunu kaldir
    s00 = os.path.join(work, "etc", "init.d", "S00mpp")
    with open(s00, "w", newline="\n") as f:
        f.write(S00MPP_CLEAN)
    os.chmod(s00, 0o755)

    # 2. S50telnet kaldir
    s50t = os.path.join(work, "etc", "init.d", "S50telnet")
    if os.path.exists(s50t):
        os.remove(s50t)

    # 3. rc.final icindeki 'upgrade' cagrisini kaldir (OTA/SD guncelleme tm535 icinde)
    rcf = os.path.join(work, "etc", "init.d", "rc.final")
    with open(rcf, "r") as f:
        txt = f.read()
    txt = txt.replace("\nupgrade\n", "\n# upgrade (tm535 OTA/SD aktif)\n")
    with open(rcf, "w", newline="\n") as f:
        f.write(txt)

    if os.path.exists(OUT_SQFS):
        os.remove(OUT_SQFS)
    subprocess.check_call([
        "mksquashfs", work, OUT_SQFS,
        "-comp", "xz", "-b", "262144", "-noappend", "-all-root"
    ])
    sz = os.path.getsize(OUT_SQFS)
    sha = hashlib.sha256(open(OUT_SQFS, "rb").read()).hexdigest().upper()
    print(f"OK: {OUT_SQFS}")
    print(f"Size: {sz} B / {MTD3_MAX} B (free: {MTD3_MAX - sz} B)")
    print(f"SHA256: {sha}")
    assert sz <= MTD3_MAX, f"Too large for mtd3: {sz} > {MTD3_MAX}"

if __name__ == "__main__":
    main()
