#!/usr/bin/env python3
"""
M535 / Ride Play Basic V3 - usr.upgrade paketleyici (WSL Tmapp_test icinde calisir).
Yalnizca /usr (mtd4, 7808 KB = 7.995.392 B) bolumunu gunceller; bootloader/kernel/rootfs1'e dokunmaz.

Kullanim:
  wsl -d Tmapp_test -- python3 /mnt/c/Users/murat/Projects/M535_TMOS/tools/repack_v3.py [surum]
Ornek:
  wsl -d Tmapp_test -- python3 /mnt/c/Users/murat/Projects/M535_TMOS/tools/repack_v3.py 1.0.0
"""
import gzip
import hashlib
import os
import shutil
import subprocess
import sys

ROOT = "/mnt/c/Users/murat/Projects/M535_TMOS"
PART2_SQFS = os.path.join(ROOT, "extracted", "part2.sqfs")
TM535_BIN = os.path.join(ROOT, "tools", "tm535", "sd", "tm535", "tm535")
TM_LAUNCHER_BIN = os.path.join(ROOT, "tools", "tm535", "sd", "tm535", "tm_launcher")
CP_HOME_PNG = os.path.join(ROOT, "tools", "tm535", "sd", "tm535", "cp_home.png")
WORK_DIR = "/tmp/m535_usr_work"
OUT_SQFS = "/tmp/m535_usr_new.sqfs"

MTD4_MAX = 7808 * 1024       # 7.995.392 B (0x7A0000)
MTD4_BASE_MAX = 0x6A0000     # 6.946.816 B (Slot A 0x6A0000, Slot B 0x720000)
SLOT_MAX_GZ = 512 * 1024 - 64

ver = sys.argv[1] if len(sys.argv) > 1 else "1.0.0"
# 61 bayt ASCII son ek (/bin/upgrade: len % 1024, printable ASCII 0x20..0x7E)
trailer = f"M535_TMOS_V{ver}_480x854_BAL-R050C2S7002_mtc.202612161240".ljust(61, "0")[:61].encode("ascii")
assert all(0x20 <= b <= 0x7E for b in trailer), "Trailer printable ASCII olmali"

out_dir = os.path.join(ROOT, "Firmwares")
os.makedirs(out_dir, exist_ok=True)
out_img = os.path.join(out_dir, f"M535v{ver}_usr.upgrade")

# 1) Stok part2.sqfs'yi ext4 /tmp altina ac (symlink ve izinler bozulmasin)
if os.path.exists(WORK_DIR):
    shutil.rmtree(WORK_DIR)
subprocess.run(["unsquashfs", "-d", WORK_DIR, PART2_SQFS], check=True)

# 2) Stok UI ve gereksiz araclari cikar
remove_bins = [
    "bin/application",
    "bin/res.disk",
    "bin/htop",
    "bin/iperf",
    "bin/ramparser",
    "bin/gxplayer.exe",
    "bin/check_stream.sh",
    "bin/monitor-selfboot.sh",
    "bin/SHOW_FRONT.wav",
    "bin/SHOW_REAR.wav",
    "bin/OPEN_MIC.wav",
    "bin/CLOSE_MIC.wav",
    "bin/LOCK.wav",
    "bin/CAPTION.wav",
]
for rel in remove_bins:
    p = os.path.join(WORK_DIR, rel)
    if os.path.lexists(p):
        os.remove(p)

# 3) A/B Baslatici (/usr/bin/application) + Base TMOS (/usr/bin/tm535_base) yerlestir
dst_app = os.path.join(WORK_DIR, "bin", "application")
dst_base = os.path.join(WORK_DIR, "bin", "tm535_base")
assert os.path.exists(TM_LAUNCHER_BIN), f"tm_launcher bulunamadi: {TM_LAUNCHER_BIN}"
shutil.copy2(TM_LAUNCHER_BIN, dst_app)
os.chmod(dst_app, 0o755)
subprocess.run(["arm-linux-gnueabihf-strip", "-s", dst_app], check=False)

shutil.copy2(TM535_BIN, dst_base)
os.chmod(dst_base, 0o755)
subprocess.run(["arm-linux-gnueabihf-strip", "-s", dst_base], check=False)

# 3b) Hizli A/B OTA paketi (Firmwares/M535v<ver>_app.gz)
out_app_gz = os.path.join(out_dir, f"M535v{ver}_app.gz")
with open(dst_base, "rb") as fin:
    raw_tm535 = fin.read()
gz_data = gzip.compress(raw_tm535, compresslevel=9, mtime=0)
assert len(gz_data) <= SLOT_MAX_GZ, f"app.gz 512KB slot sinirini asti: {len(gz_data)} > {SLOT_MAX_GZ}"
with open(out_app_gz, "wb") as fg:
    fg.write(gz_data)
app_sha = hashlib.sha256(gz_data).hexdigest().upper()

# 4) TripMate CarPlay Home ikonu + carplay.ini
dst_cp = os.path.join(WORK_DIR, "bin", "cp_home.png")
if os.path.exists(CP_HOME_PNG):
    shutil.copy2(CP_HOME_PNG, dst_cp)
    os.chmod(dst_cp, 0o644)

ini_path = os.path.join(WORK_DIR, "bin", "carplay.ini")
if os.path.exists(ini_path):
    ini = open(ini_path, encoding="utf-8").read()
    ini = ini.replace("oemIconLabel=Home", "oemIconLabel=TripMate")
    open(ini_path, "w", encoding="utf-8").write(ini)

# 4b) Kanyon sahne katmanlari (/usr/share/tmos/kanyon/ + motor.png)
sc_src = os.path.join(ROOT, "yeni_ekranlar", "cihaz_katmanlari")
sc_dst = os.path.join(WORK_DIR, "share", "tmos")
kanyon_src = os.path.join(sc_src, "3_kanyon")
if os.path.isdir(kanyon_src):
    kanyon_dst = os.path.join(sc_dst, "kanyon")
    os.makedirs(kanyon_dst, exist_ok=True)
    for fn in ("sabah_taban.jpg", "gunduz_taban.jpg", "gunbatimi_taban.jpg", "gece_taban.jpg", "maske_on.png"):
        sf = os.path.join(kanyon_src, fn)
        if os.path.exists(sf):
            df = os.path.join(kanyon_dst, fn)
            shutil.copy2(sf, df)
            os.chmod(df, 0o644)
    mot_src = os.path.join(sc_src, "motor.png")
    if os.path.exists(mot_src):
        os.makedirs(sc_dst, exist_ok=True)
        mot_dst = os.path.join(sc_dst, "motor.png")
        shutil.copy2(mot_src, mot_dst)
        os.chmod(mot_dst, 0o644)

sahil_src = os.path.join(sc_src, "4_sahil_yolu")
if os.path.isdir(sahil_src):
    sahil_dst = os.path.join(sc_dst, "sahil")
    os.makedirs(sahil_dst, exist_ok=True)
    for fn in ("sabah_taban.jpg", "gunduz_taban.jpg", "gunbatimi_taban.jpg", "gece_taban.jpg", "maske_on.png", "maske_su.png"):
        sf = os.path.join(sahil_src, fn)
        if os.path.exists(sf):
            df = os.path.join(sahil_dst, fn)
            shutil.copy2(sf, df)
            os.chmod(df, 0o644)

orman_src = os.path.join(sc_src, "1_cam_ormani")
if os.path.isdir(orman_src):
    orman_dst = os.path.join(sc_dst, "orman")
    os.makedirs(orman_dst, exist_ok=True)
    for fn in ("sabah_taban.jpg", "gunduz_taban.jpg", "gunbatimi_taban.jpg", "gece_taban.jpg", "maske_on.png"):
        sf = os.path.join(orman_src, fn)
        if os.path.exists(sf):
            df = os.path.join(orman_dst, fn)
            shutil.copy2(sf, df)
            os.chmod(df, 0o644)

otoyol_src = os.path.join(sc_src, "2_otoyol")
if os.path.isdir(otoyol_src):
    otoyol_dst = os.path.join(sc_dst, "otoyol")
    os.makedirs(otoyol_dst, exist_ok=True)
    for fn in ("sabah_taban.jpg", "gunduz_taban.jpg", "gunbatimi_taban.jpg", "gece_taban.jpg",
               "sabah_on.png", "gunduz_on.png", "gunbatimi_on.png", "gece_on.png"):
        sf = os.path.join(otoyol_src, fn)
        if os.path.exists(sf):
            df = os.path.join(otoyol_dst, fn)
            shutil.copy2(sf, df)
            os.chmod(df, 0o644)

uydu_src = os.path.join(sc_src, "5_uydu")
if os.path.isdir(uydu_src):
    uydu_dst = os.path.join(sc_dst, "uydu")
    os.makedirs(uydu_dst, exist_ok=True)
    for fn in ("gunduz_taban.jpg", "gece_taban.jpg", "gunduz_on.png", "gece_on.png"):
        sf = os.path.join(uydu_src, fn)
        if os.path.exists(sf):
            df = os.path.join(uydu_dst, fn)
            shutil.copy2(sf, df)
            os.chmod(df, 0o644)

# 5) SquashFS XZ (256K blok) paketle
if os.path.exists(OUT_SQFS):
    os.remove(OUT_SQFS)
subprocess.run(
    ["mksquashfs", WORK_DIR, OUT_SQFS, "-comp", "xz", "-b", "262144", "-noappend", "-all-root"],
    check=True,
)

sq_data = open(OUT_SQFS, "rb").read()
assert sq_data[:4] == b"hsqs", "SquashFS magic hatali"

# 1024 bayta hizala + 61 bayt trailer ekle (upgrade: r4 = total_len % 1024)
pad = (1024 - (len(sq_data) % 1024)) % 1024
padded_len = len(sq_data) + pad
total_len = padded_len + len(trailer)
assert total_len <= MTD4_BASE_MAX, f"Base boyutu Slot A sinirini (0x6A0000) asti: {total_len} > {MTD4_BASE_MAX}"

with open(out_img, "wb") as f:
    f.write(sq_data)
    if pad:
        f.write(b"\xff" * pad)
    f.write(trailer)

sha = hashlib.sha256(open(out_img, "rb").read()).hexdigest().upper()
print(f"OK: {out_img}")
print(f"SquashFS: {len(sq_data)} B | Padded: {padded_len} B | Total (+61B): {total_len} B / {MTD4_BASE_MAX} B (Base bos: {MTD4_BASE_MAX - total_len} B)")
print(f"Trailer: {trailer.decode('ascii')}")
print(f"SHA256: {sha}")
print(f"OK A/B APP: {out_app_gz} ({len(gz_data)} B / {SLOT_MAX_GZ} B, raw={len(raw_tm535)} B)")
print(f"APP_SHA256: {app_sha}")
