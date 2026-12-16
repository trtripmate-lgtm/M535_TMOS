#!/bin/sh
# M535 TEST BETIGI - sadece test cihazi, SD kartin kok dizininde durur.
#
# Stok "application" argumansiz acilinca /mnt/extsd/my_debug.sh varsa UI'yi
# BASLATMAZ, bu betigi calistirip cikar. Bu yuzden betik UI'yi kendisi baslatir:
# "application /usr/bin/res.disk" stoktaki normal acilisla ayni cagridir (mpp_app'i
# ve gocsdk'yi application kendisi baslatir; LD_PRELOAD hepsine miras kalir).
# Karti cikarip yeniden acinca cihaz stok davranisina doner. Flash'a YAZMAZ.

SD=/mnt/extsd
L=$SD/tmlog
I=$L/info

mkdir -p "$I" 2>/dev/null
exec >> "$L/script.log" 2>&1
echo "== my_debug.sh basladi, uptime: $(cat /proc/uptime)"

# --- 1) Bilgi toplama (hizli, yazma yok) ------------------------------------
for f in cmdline mtd partitions mounts version cpuinfo meminfo interrupts iomem; do
	cat /proc/$f > "$I/proc_$f.txt" 2>&1
done
cat /proc/asound/cards          > "$I/asound_cards.txt"  2>&1
cat /proc/bus/input/devices     > "$I/input_devices.txt" 2>&1
lsmod                           > "$I/lsmod.txt"         2>&1
dmesg                           > "$I/dmesg_boot.txt"    2>&1
ls -l /dev /dev/input /dev/snd /dev/by-name > "$I/dev_list.txt" 2>&1
ps                              > "$I/ps_boot.txt"       2>&1
df                              > "$I/df.txt"            2>&1
cp /mnt/UDISK/application.conf "$I/" 2>/dev/null
ls -l /sys/class/gpio /sys/class/backlight /sys/class/leds /sys/class/pwm > "$I/sys_class.txt" 2>&1
mount -t debugfs none /sys/kernel/debug 2>/dev/null
cat /sys/kernel/debug/gpio > "$I/debugfs_gpio.txt" 2>&1
for p in /sys/kernel/debug/pinctrl/*/pinmux-pins; do
	cat "$p" >> "$I/pinmux_pins.txt" 2>&1
done

# --- 2) 60 sn sonra ikinci bilgi turu (ses/ag surucu yuklendikten sonra) ----
(
	sleep 60
	J=$L/info_60s
	mkdir -p "$J"
	dmesg > "$J/dmesg.txt" 2>&1
	lsmod > "$J/lsmod.txt" 2>&1
	ps > "$J/ps.txt" 2>&1
	cat /proc/asound/cards > "$J/asound_cards.txt" 2>&1
	cat /proc/bus/input/devices > "$J/input_devices.txt" 2>&1
	ls -l /dev/snd /dev/input > "$J/dev_list.txt" 2>&1
	amixer controls > "$J/amixer_controls.txt" 2>&1
	amixer scontents > "$J/amixer_scontents.txt" 2>&1
	aplay -l > "$J/aplay_l.txt" 2>&1
	arecord -l > "$J/arecord_l.txt" 2>&1
	ifconfig -a > "$J/ifconfig.txt" 2>&1
	mount > "$J/mount.txt" 2>&1
	cat /proc/net/dev > "$J/net_dev.txt" 2>&1
	cat /mnt/UDISK/application.conf > "$J/application.conf" 2>&1
) &

# --- 3) Flash yedegi (bir kez, 90 sn sonra, yer varsa) ----------------------
FREE=$(df -k "$SD" | tail -1 | awk '{print $4}')
if [ ! -f "$L/flash/DONE" ] && [ "${FREE:-0}" -gt 40000 ]; then
	(
		sleep 90
		mkdir -p "$L/flash"
		cp /proc/mtd "$L/flash/proc_mtd.txt" 2>/dev/null
		for p in /dev/mtdblock*; do
			n=${p##*/}
			cat "$p" > "$L/flash/$n.bin" 2>/dev/null
		done
		sync
		echo ok > "$L/flash/DONE"
	) &
fi

# --- 4) Logger'i yukle ve stok UI'yi baslat ---------------------------------
export LD_LIBRARY_PATH=/usr/lib/eyesee-mpp:$LD_LIBRARY_PATH
export TMLOG_DIR="$L"
PRE=""
if [ -f "$L/tmlog.so" ] && [ ! -f "$L/NOPRELOAD" ]; then
	cp "$L/tmlog.so" /tmp/tmlog.so 2>/dev/null
	# Yuklenemezse musl surecin acilisini bozabilir: once zararsiz bir surecte dene.
	if LD_PRELOAD=/tmp/tmlog.so /bin/sh -c ':' 2>/dev/null; then
		PRE=/tmp/tmlog.so
		echo "preload OK"
	else
		echo "preload YUKLENEMEDI, logger'siz devam"
	fi
fi
[ -n "$PRE" ] && export LD_PRELOAD="$PRE"

echo "application baslatiliyor (LD_PRELOAD=$LD_PRELOAD) uptime: $(cat /proc/uptime)"
/usr/bin/application /usr/bin/res.disk > /dev/null 2>&1
echo "application cikti rc=$? uptime: $(cat /proc/uptime)"
