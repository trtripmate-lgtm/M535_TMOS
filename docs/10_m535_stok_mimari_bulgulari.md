# 10 — M535 stok mimari bulguları (statik analiz, 15 Aralık 2026)

> Kaynak: `full_img.upgrade` (TP2804, 14 Ekim) dosyasının statik incelemesi. Cihazda henüz doğrulanmadı; "[doğrulanacak]" olanlar logger ile teyit edilecek.

## Donanım ve önyükleme
- Allwinner V853 sınıfı, Tina Linux, çekirdek 4.9.191, musl-armhf (M669_new ile aynı araç zinciri).
- 16 MiB SPI-NOR: `boot-resource 512K | boot 2560K | rootfs 4032K | extend 7808K | env 128K`. `root=/dev/mtdblock3`, `init=/pseudo_init` (overlay).
- Açılışta önce U-Boot `bootlogo.jpg`'yi basar (`boot-resource`), 1-2 sn sonra çekirdek + `application` yüklenir. Bootloader normal çalışıyor.
- Ekran: DSI 2 şerit, `r050hx`, panel **480×854 dikey**, UI **854×480** çizer (G2D ile döndürür). fb0 = 480×854.
- Dokunmatik: DTB'de `sitronix_ts@55`, `swap-xy=1`, `reverse-x=1`. Goodix/jadard sürücüleri de imajda.
- Wi-Fi/BT: AIC8800 (+ atbm603x izi). Ses: ALSA.
- Kamera donanımı desteklenir (TP2804/TP9953/GC2083...; `/mnt/extsd/Front|Rear`, SD biçimlendirme). **Ürün kararı:** TMOS kameraya hazır yapılır, **menüde kamera yer almaz** (üründe port yok). Derleme bayrağı `TM_CAMERA=0`.

## Yazılım katmanları
- `/usr/bin/application` (1,17 MB, LVGL benzeri "tui" UI): yalnızca arayüz.
- `/usr/bin/mpp_app` (4,6 MB): CarPlay, Android Auto, AirPlay, gmirror, BT (gocsdk), ses, kamera, kayıt. Dokunmatik ve Wi-Fi modüllerini kendisi `insmod` eder.
- `libzlink-main.so` yok; M669'dan farklı yığın (eyesee-mpp + libCarPlay/libandroidauto/libAirPlay/libgmirror).
- UI → motor: JSON `{"cmd":N,"ret":..}`, UDP `127.0.0.1:7080`.
- Motor → UI: 12 baytlık `{cmd,a,b}` (veya 4 bayt) paketler, unix soket `/tmp/tui_msg`.
- Komut numaraları (statik, [doğrulanacak]): `0x33/0x34` CarPlay göster başlat/durdur, `0x35` dokunma `{st,x,y}`, `0x4c/0x4d` telefon, `0x69/0xa0-0xa2` medya, `0x5f-0x61` gmirror, `0x2e` bt_onoff, `0x66` wifi_onoff, `0x4` aktivasyon/device_type, `0x8c` lastik JSON.
- Ayar dosyası: `/mnt/UDISK/application.conf` (JSON).

## SD karttan test kapısı
`application` `main()`: argüman yoksa ve `/mnt/extsd/my_debug.sh` açılabiliyorsa → `system("/mnt/extsd/my_debug.sh")` çalıştırır ve **UI'yi başlatmadan çıkar** (return 0). Normal açılış `application /usr/bin/res.disk` ile aynıdır (`mpp_app &` bu yoldan başlar). `my_debug.sh` bu çağrıyı kendisi yaparak UI'yi, `mpp_app`'i ve `gocsdk`'yi LD_PRELOAD altında başlatır. `mpp_app` ayrıca `/mnt/extsd/backdoor.sh` kapısına bakar. **Müşteri imajında bu kapılar kapatılacak.**

## Güncelleme mekanizması (`/bin/upgrade`)
- `/mnt/extsd/full_img.upgrade` → MTD'lere silip yazar; bootloader dahil, brick riski var.
- `/mnt/extsd/usr.upgrade` → yalnızca `/usr` bölümü; **tercih edilen kalıcı yol**.
- `/mnt/extsd/bootlogo.jpg` desteklenir.
- Sürüm kontrolü: dosyanın son 61 baytı `application.conf`/`mpp_rtsp_rec.conf` sürümüyle eşleşirse yazmaz. **Checksum/imza yok**: bozuk dosya yine yazılır.

## USB ve kurtarma
- DTB `usbc0`: `usb_port_type=0` (device). Type-C'ye PC bağlanınca aygıt görünüyor, yani veri hatları bağlı.
- Stokta `adbd` ve `telnetd` açılışta başlıyor (VID `18d1`, PID `d002`). Test cihazına özel; müşteri imajında olmayacak.
- Boot0'da "early jump fel" ve U-Boot'ta `efex` var: flash bozulsa bile USB'den FEL kurtarma mümkün olmalı (PhoenixSuit / xfel). [doğrulanacak: FEL'e girişte aygıtın VID_1f3a PID_efe8 olarak görünmesi]
- Kural: bootloader'a dokunan imaj yazmadan önce flash yedeği (`my_debug.sh` bunu alır).

## Açık sorular
- Test cihazının sürüm soneki: `TP2804` mü `TP9953` mü.
- Tuş/GPIO haritası, ses mixer kontrol adları, video katman düzeni → logger çıktısından.
- 854×480 çizim + G2D döndürme, tmapp tarafında nasıl yapılacak.
- TPMS: BLE (`mpp_msg_get_tire_pressure_data`) mı, 433 MHz modül mü.

## Cihaz logu 1 (15 Aralık 2026, `scratchpad/log01`) — doğrulananlar
- Cihaz: V853 (`sun8iw21p1`), 128 MB RAM, flash bölümleri `uboot 1M | boot-resource 512K | boot 2560K | rootfs 4032K | extend 7808K | env 128K | UDISK 320K` (mtd0-6, toplam 16 MiB). `/mnt/extsd` vfat = `/dev/mmcblk0`. Cihazda `df` yok. ADB functionfs açılışta bağlı.
- Ses kartları: `audiocodec` ve `snddaudio0` (daudio0/I2S). Dahili hoparlör/buzzer yok; ses yolu logdaki `alsa` satırlarından çıkarılacak.
- Giriş aygıtları: `event0` PMIC güç tuşu, `event1` gpadc0/channel0 tuşları, `event2` gpadc0/channel1, `event3` `sitronix_ts_i2c` (dokunmatik).
- BT: `gocsdk /dev/ttyS2 <baud> &` (statikte ttyS3 sanılmıştı; doğrusu **ttyS2**). Wi-Fi: `wlan0` AP `192.168.169.1`, `hostapd` + `udhcpd` + `mdnsd`, `carplay.ini`/`androidauto.ini` `/tmp`'ye kopyalanır.
- UI → motor: her sorgu **yeni UDP soketi** (`{"cmd":N,"ret":R[,...]}` → `127.0.0.1:7080`), motor tek karakterlik düz metin cevap döner ("0","1","2"). UI ~1 sn'de bir ~20 durum sorgusu yollar (cmd 24-26,35,49,65,70,72-75,85-87,90,93,98,107,113). Motor → UI `/tmp/tui_msg` (SOCK_STREAM, UI dinler) yalnız olay anında, 4 bayt u32 (`0x100b`, `0x100d` görüldü).
- **CarPlay başlatma sırası (3 kez gözlendi):** `cmd 56` → `cmd 50 {"value":3}` → `cmd 40 {"x":0,"y":0,"win_w":854,"win_h":480,"img_w":864,"img_h":480}` → `cmd 51` (CarPlay göster). Çıkış: `cmd 52`.
- **Dokunma:** `{"cmd":53,"ret":2,"st":1|2,"x":..,"y":..}` — st 1 = basma, 2 = hareket; koordinat **854×480 UI uzayında**.
- BT AT komutları UI'dan: `{"cmd":10,"ret":1,"at":"AT#CC"}` (3 sn'de bir yoklama). Parlaklık `cmd 64 {"value":80}`, `cmd 153` {value 0/1}.
- Açık: flash yedeği alınamadı (`df` yok), Android Auto denenmedi, ses/BT çağrı ayrıntıları logdan okunacak.
