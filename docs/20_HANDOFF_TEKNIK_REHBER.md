# 20 — M535 (Ride Play Basic V3) TMOS Handoff ve Teknik Başvuru Rehberi

> **Amaç:** Bu belge, projeyi devralacak herhangi bir mühendis veya yapay zeka ajanının sıfırdan bağlam aramadan **derleme, varlık (font/ikon) üretimi, SquashFS imaj paketleme, ADB/MTD4 flashlama, Wi-Fi OTA yayını, UI tasarım şablonları ve protokol ayrıntılarını** eksiksiz uygulayabilmesi için tek kaynak (Single Source of Truth) olarak hazırlanmıştır.
> **Son güncelleme:** 23 Aralık 2026 — Aktif canlı sürüm: **`v1.2.12`** (11 tema / 5 adaptif sahne `408,3 KB`, `SC_SKY` dağ sınırı + hareketli güneş/ay, 5 sekmeli baloncuk çerçeveli `tm_settings.inc`, `UTC±HH:MM` 30 dk saat dilimi + 10 dk yuvarlama, `TM_LANG_N = 995` 9 dil tam çeviri, `wota_draw_wrap()` OTA changelog; `usr.upgrade`: `6.348.861 B` / `~584 KB` boş, `app.gz`: `365.550 B` / `~155 KB` boş). Tanıtım özeti: **`docs/30_URUN_TANITIM_VE_OZELLIKLER_OZETI.md`**.

---

## 1. Donanım ve Sistem Mimarisi Özeti

| Özellik | Değer / Ayrıntı |
| --- | --- |
| **Ürün / Kart** | Ride Play Basic V3 (**M535**), 5" ekran, kamera yok, GPS yok, 433 MHz yok (BLE TPMS altyapısı opsiyonel) |
| **İşlemci / RAM** | **Allwinner V851S** (ARMv7 hard-float), ~128 MB RAM (`~72 MB` Linux görünür), Linux `4.9.191`, `musl-armhf` (`/lib/ld-musl-armhf.so.1`) |
| **Ekran (`/dev/fb0`)** | Fiziksel `480×854` portre çift tampon (`nbuf=2`, `FBIOPAN_DISPLAY`); TMOS tuvali `854×480` yatay (`CW=854, CH=480`), yazılım CW döndürme + kısmi `flush_rect()` |
| **Dokunmatik** | `sitronix_ts_i2c` (`/dev/input/event3`), ~2.86 sn'de hazır; ABS aralığı `479×853` bildirse de gelen koordinatlar doğrudan yatay `0..853 × 0..479` (1:1 eşleme). **Kritik not:** Sitronix basılı tutulurken her pakette `ABS_MT_TRACKING_ID >= 0` (`p_down=1`) yollar → `tm535.c` içinde `else if (p_down && (!touching || g_focus_mode))` korunmalıdır, yoksa 2 sn basılı tutma bozulur. |
| **Wi-Fi / BT** | AIC8800 (`aic8800_bsp/btlpm/fdrv.ko`), `wpa_supplicant` + `/sbin/wpa_cli` + `/sbin/udhcpc`, Bluetooth için stok `gocsdk` (`/dev/ttyS2`) |
| **SPI NOR Flash (`/proc/mtd`)** | `mtd0..mtd2`: Boot0 / U-Boot / DTB / Kernel (**ASLA DOKUNMA**)<br>`mtd3` (`rootfs`, `0x3f0000` = `4.128.768 B`): `/` kök dosya sistemi (SquashFS XZ)<br>`mtd4` (`extend`, `0x7a0000` = `7.995.392 B`): `0x000000..0x69FFFF` Base `/usr` SquashFS (maks `6.62 MB`), **`0x6A0000..0x71FFFF` TMOS Slot A (512 KB)**, **`0x720000..0x79FFFF` TMOS Slot B (512 KB)** |
| **Mimari Prensip (v1.2.0+ A/B)** | `/usr/bin/application` küçük C başlatıcısıdır (`tm_launcher`, 66 KB); `/usr/bin/tm535_base` Base yedeğidir. Açılışta Slot A/B başlıkları (`tm_slot_hdr_t` + SHA-256) kontrol edilir; geçerli en yeni slot `/lib/libz.so.1` ile `/tmp/tm535`'e açılıp çalıştırılır (15 sn içinde çökerse diğer slota veya `tm535_base`'e otomatik düşer). Sonraki OTA'larda yalnızca **`~277 KB app.gz`** pasif slota atomik yazılır (~3 sn, brick riski ~0). Stok `mpp_app` ve `gocsdk` **aynen kalır**. |
| **GitHub Depoları** | Kaynak kod: `https://github.com/trtripmate-lgtm/M535_TMOS` (`main`)<br>OTA sunucu: `https://github.com/trtripmate-lgtm/OTA` (`m535/latest.json` + GitHub Releases) |

---

## 2. Proje Dosya Haritası

| Yol | Görevi |
| --- | --- |
| `tools/tm535/tm_ab.h` | A/B slot sabitleri (`TM_SLOT_A_OFF=0x6A0000`, `TM_SLOT_B_OFF=0x720000`, `TM_BASE_VER=100213`), 64 B `tm_slot_hdr_t`, gömülü saf-C SHA-256 ve başlık okuma/FNV doğrulama |
| `tools/tm535/tm_launcher.c` | `/usr/bin/application` A/B başlatıcı: Slot A/B seçimi, SHA-256 doğrulama, `/lib/libz.so.1` (`dlopen`) ile `/tmp/tm535` açma, 15 sn crash watchdog + otomatik rollback → `/usr/bin/tm535_base` |
| `tools/tm535/tm535.c` | Ana uygulama: `fb0` çift tampon + `flush_alpha()` (açılış fade-in) + `flush_rect()` (CarPlay TM Kokpit kısmi çizim), `sitronix_ts_i2c` okuma, UDP `127.0.0.1:7080` motor istemcisi, `/tmp/tui_msg` sunucusu (`0x1004`/`0x2095` CarPlay Home dönüşü), `fix_carplay_ini()`, ana olay döngüsü |
| `tools/tm535/ui/tm_scene.inc` | Yaşayan manzara tema motoru (`6: Kanyon`, `7: Sahil Yolu`, `8: Çam Ormanı`, `9: Otoyol`, `10: Uydu`): **17 dosya (`408,3 KB` ham)** — her temada 2 taban JPG (`gunduz` + `gece` `q=70`) + tek `maske_on.png` (+ Sahil `maske_su.png` + ortak `motor.png`); **`SC_SKY[4][427]`** dağ/deniz sınırı, **`sc_tint_sky()`** sabah/gün batımı dikey gradyanı, **`sc_draw_celestial()`** 15 dk adımlı hareketli güneş/ay (kraterli), `F_S220` / `F_S116` saat |
| `tools/tm535/ui/tm_solar.inc` | Evrensel saat dilimi (`g_tz_half`: `-24..+28`, `30 dk` adım, varsayılan `+6 = UTC+03:00`) + GPS/sensörsüz 96° sivil alacakaranlık NOAA hesabı (`tm_solar_calc`, `10 dk` yuvarlamalı; `tm_year < 124` ise sabit saat yedeği) |
| `tools/tm535/ui/tm_settings.inc` | Yeni 5 sekmeli baloncuk çerçeveli Ayarlar (`hy_settings_bubble_5()` + `hy_fillet()`): `Görünüm` (önbellekli önizleme + 12 renk + 11 tema), `Işık` (gün/gece eğrisi + `UTC±HH:MM` saat dilimi + `snap10_step()` + 2×10 parlaklık), `Sürüş` (kıvrımlı mola yolu + motor + `Odak` + `TPMS`), `CarPlay` (mini harita + sürüklenebilir çentik + 3 kart), `Sistem` (inline `PG_LANG/PG_UPD/PG_INFO/PG_SD/PG_RST`; `SUB_WOTA` korundu) |
| `tools/tm535/ui/stb_image.h` | Tek dosyalık public-domain JPEG/PNG okuyucu (`STBI_ONLY_JPEG`, `STBI_ONLY_PNG`) |
| `tools/tm535/ui/tm_ui.inc` | Tüm TMOS arayüzü: 12 renk × 2 görünüm (Gece/Gündüz), **`bri_now()` / `bri_send()` / `bri_set()`** ışık mantığı (`H_BRI` modu bozmadan `+10`), **11 temiz tema** (`0: Ufuk`, `1: Teknik Çizim`, `2: Hibrit`, `3: Karbon`, `4: Blok`, `5: Old School`, `6: Kanyon`, `7: Sahil Yolu`, `8: Çam Ormanı`, `9: Otoyol`, `10: Uydu`), 3D gölge/cam/doku ilkelleri, `M_MENU`, `M_RIDEPLAY`, `M_CARPLAY` TM Kokpit çentiği, `cfg_load`/`cfg_save` (22 alan), `sysmon_poll` |
| `tools/tm535/ui/tm_wota.inc` | Sürüm sabitleri (`M535_VER_STR`, `M535_VER_CODE`), Wi-Fi tarama (`wpa_cli`), 854×480 dokunmatik QWERTY klavye, OpenSSL 1.1 HTTPS istemcisi, GitHub `m535/latest.json` kontrolü, **UTF-8 kelime kaydırmalı `wota_draw_wrap()` (4 satır changelog)**, pasif A/B slot atomik flashlama |
| `tools/tm535/ui/tm_lang.h` | 9 dil paketi (`en/de/fr/it/es/pt/nl/pl/ru` + `tr`, **`TM_LANG_N = 995`**), 32-bit FNV-1a sıralı ikili arama, `TR("...")` makrosu |
| `tools/tm535/ui/gen_assets.py` | Font (`F_B14..F_B34`, `F_S40`, `F_S56`) ve ikon (`IC_*`, gerçek Apple / Android Auto / Odak vektörleri dahil) üreteci → `ui_assets.h` |
| `tools/tm535/ui/ui_assets.h` | `gen_assets.py` tarafından üretilen gömülü 8-bit alfa glif ve ikon tabloları |
| `tools/tm535/build.sh` | WSL `Tmapp_test` içinde `musl-armhf` çapraz derleme betiği → `tools/tm535/sd/tm535/tm535` |
| `tools/repack_v3.py` | Stok `extracted/part2.sqfs` üzerine `tm535` + `cp_home.png` + `carplay.ini` koyup gereksiz stok araçları çıkararak `Firmwares/M535v<ver>_usr.upgrade` (`SquashFS XZ 256K` + `1024 B` hizalama + `61 B` ASCII trailer) üretir |
| `tools/repack_rootfs.py` | Opsiyonel `/dev/mtd3` (`rootfs1`) temizleyici: 11 gereksiz kamera `.ko` modülü, `S50telnet` ve boot `upgrade` kontrolünü çıkarır → `Firmwares/M535_rootfs_clean.sqfs` (henüz flashlanmadı, hazır bekliyor) |
| `scratchpad/mtd_flash` | Cihazda `/dev/mtd4` üzerine `MEMGETINFO` + `MEMERASE` + 4 KB yazma & geri-okuma doğrulamalı ARMv7 flash aracı |

---

## 3. Motor Protokolü (`mpp_app` ↔ `tm535`)

### 3.1 UI → Motor (UDP JSON `127.0.0.1:7080`, her komut yeni soket)
| `cmd` | İşlev | Örnek / Not |
| --- | --- | --- |
| `0` | Motor hazır sorgusu (`ret:1`) | Açılışta cevap gelene kadar beklenir (~2.1 sn) |
| `49` | Telefon bağlantı durumu (`ret:1`) | `0` = bağlı değil; `(v & 0xF) == 2` = Apple CarPlay bağlı; `((v >> 4) & 0xF) >= 1` = Android Auto bağlı (300 ms'de bir sorgulanır) |
| `94` | Link modu (`ret:2, juices_mode:0\|1`) | `0` = Apple CarPlay, `1` = Android Auto (açılışta `INIT_CMDS` ve `M_RIDEPLAY` 2 sn basılı tutma ile ayarlanır) |
| `50` | Yansıtma başlatma modu (`ret:1, value:3`) | CarPlay ve Android Auto'nun ikisinde de `value:3` kullanılır |
| `56` | Yansıtma oturumunu hazırla/sıfırla | Mod değişimi ve CarPlay başlatma öncesi |
| `40` / `51` | CarPlay / Android Auto video katmanını aç | `cmd:40`: CarPlay için `img_w:864, img_h:480`; **Android Auto için `img_w:1280, img_h:736`** (`win_w:854, win_h:480`) |
| `52` | Yansıtmadan çık (`ret:2`) | `stop_carplay()` — ana menüye döner |
| `53` | Yansıtma dokunma iletimi | `{"cmd":53,"ret":2,"st":0\|1\|2,"x":X,"y":Y}` (`1`=bas, `2`=sürükle, `0`=bırak) |
| `64` | Ekran arka ışık parlaklığı (`value:1..100`) | **KRİTİK:** `value:0` göndermek `mgr0` ekranını kalıcı kapatır! Odak Modu için `value:1` + tam siyah `0xFF000000` kullanılır. `/dev/disp` `0x104`/`0x105` bu çekirdekte desteklenmez. |
| `153` | Gece modu bildirimi (`value:0\|1`) | CarPlay'e gece/gündüz harita teması bildirir |

### 3.2 Motor → UI (Unix Socket `/tmp/tui_msg`)
- `tm535` sunucu olarak `/tmp/tui_msg` soketini açar; `mpp_app` bağlanıp 12 baytlık `{ uint32_t cmd, uint32_t a, uint32_t b }` paketleri gönderir.
- **`0x1004`** (cihazda canlı doğrulandı: `04 10 00 00`, 4 bayt) ve `0x2095` / `0x200a` / `0x200b`: CarPlay içindeki TripMate Home ikonuna basıldığında gelir → `mode == M_CARPLAY` iken `stop_carplay()` çağrılır.
- **CarPlay Home İkonu:** `libCarPlay.so` ayarları kalıcı `/mnt/UDISK/carplay.ini` dosyasından okur. `fix_carplay_ini()` açılışta `oemIconPath = /usr/bin/cp_home.png` ve `oemIconLabel = TripMate` satırlarını garanti altına alır.

---

## 4. Tasarım Şablonları ve Görsel Kurallar (M669_new Referanslı 5" 854×480)

### 4.1 Renk Sistemi ve Görünüm
- **12 vurgu rengi** (`THEME_SWATCH[12]`) × **Gece / Gündüz / Otomatik** (`g_theme_mode`: `0=Otomatik`, `1=Gece`, `2=Gündüz`).
- **Parlaklık kuralı:** Alt dock `IŞIK` tuşu her dokunuşta `+10%` artar (`10..100 → 10`). `< 50%` iken Gece, `>= 50%` iken Gündüz teması aktif olur. Dokunuşta üstte 10 segmentli M669 `PARLAKLIK` banner'ı (`show_bri_banner`) 2.6 sn görünür.
- **Gece modu saatleri:** 10 dakikalık adımlarla (`00:00..23:50`) ayarlanır; `cfg_load()` eski değerleri 10 dk'ya yuvarlar.

### 4.2 3D Derinlik, Doku ve Bileşen İlkelleri (`tm_ui.inc`)
- **`hz_bg()` + `hz_bg_tex(style)`:** Önbellekli dikey gradyan + tema bazlı üst-merkez radyal vurgu parlaması + doku katmanı (`0`: düz, `1`: karbon fiber örgü, `2`: teknik ızgara, `3`: yarış şeritleri).
- **`tm_card(x, y, w, h, r, bg, border, bw)`:** 3 katmanlı yumuşak alt gölge + üst iç cam parlaması (1 px highlight) + kenarlık.
- **`hz_well(...)` / `hz_conic_ring(...)`:** İkon yuvaları ve konik metalik halka (Kronograf teması).
- **Üst BİLGİ & PARLAKLIK Banner'ı (`draw_toast`):** Ekranın üst ortasında (`y=12, h=58`) 3D gölgeli kapsül, sol renkli şerit + etiket (`BİLGİ` / `PARLAKLIK`) + metin veya 10 segmentli çubuk.
- **Bağlı Ayarlar Baloncuğu (`hy_settings_bubble` + `hy_fillet`):** Ayarlarda sol sekmeler (`EKRAN`, `SÜRÜŞ`, `SİSTEM`) ile sağ ayar kutusu birleşik klasör sekmesi oluşturur; birleşim köşeleri 3×3 alt-piksel yumuşatmalı iç bükey yaylarla (`hy_fillet`) çizilir.
- **Geri Butonu (`ST_BACK_R`):** `84×58` px (5" ekranda eldivenle kolay basım).

### 4.3 Ana Ekran Düzeni (12 Tema — 5 Yeni V3 Flagship + 7 Klasik TMOS)
- **5 V3 Flagship Gece/Gündüz Teması (`g_dash = 0..4`):**
  - `0: Ufuk` (**varsayılan**) — Alaca karanlık / berrak sabah dağ ufku + buzlu cam `Ride Play` + yüzen 4'lü dock
  - `1: Lamba Saat (Nixie)` — 4 smoked-glass Nixie vakum tüpü + katot tel kafes + pirinç çerçeveli `Ride Play` + 4 gömülü metal hap düğme (Gündüz: Leica Silver Chrome)
  - `2: Otoyol` — 3D perspektif sisli gece/gündüz otoban + şerit çizgileri + uzak stop parlaması
  - `3: Motorsport` — OLED siyah / seramik gündüz + 37 çizgili dakika cetveli + gömülü 4'lü dock
  - `4: Teknik Çizim` — Prusya mavisi / mimar kağıdı 24 px CAD ızgarası + kumpas cetveli + köşe `+` artıları + `ÖLÇEK 1:1`
  - **Ortak V3 yapısı:** Sağ üstte standart `Trip Mate` logosu (`logo()`), solda `F_S96` dev saat + Türkçe tarih + Mola çubuğu, sağda **tek güçlü `Ride Play · Kablosuz Yansıtma` (`IC_cast_48`) kartı** (ana ekranda Apple/Android logosu yok; dokununca bağlıysa direkt yansıtmaya geçer, değilse `M_RIDEPLAY` seçim ekranını açar), altta 4'lü dock (`PARLAKLIK · MOLA · ODAK · AYARLAR`).
- **7 Klasik TMOS Teması (`g_dash = 5..11`):** `Hibrit`, `Klasik`, `Sport HUD`, `Karbon`, `Kronograf`, `Enstrüman`, `Blok`.
- **Tema Seçimi (`SUB_DASHSEL`):** Şematik kutular yerine her temanın gerçek çizim motoruyla canlı çizilmiş **`480×270` minyatür önizlemesi** (`render_dash_preview`) gösterilir.
- **Odaklanma Modu (`g_focus_mode`):** `ODAK` tuşuna 2 sn basılı tutunca `cmd:64 value:1` + tek seferlik tam siyah `0xFF000000` çizimi + çizim döngüsü durur (`zero redraw`). 1000 ms koruma sonrası yeni dokunuşla (`st == 1`) veya fiziksel tuşla uyanır.

### 4.4 Ride Play Seçim Ekranı (`M_RIDEPLAY`) ve CarPlay TM Kokpit
- **`M_RIDEPLAY`:** Apple CarPlay ve Android Auto kartları (gerçek vektör ikonlar `IC_apple_48`, `IC_android_48`; ikon arkası sade/dairesiz), canlı `/mnt/UDISK/bt_conf.ini` (`localname`) & `/mnt/UDISK/carplay.ini` (`deviceId`). Farklı moda geçmek için **2 sn basılı tutma**, bağlıysa (`cmd:49 == 2`) dokununca veya otomatik yansıtma.
- **TM Kokpit Çentiği (`draw_carplay_notch` + `carplay_notch_update`):**
  - iPhone X tarzı ters kavisli üst çentik: `NOTCH_H = 56`, `NOTCH_W = 192` (Mola + TPMS birlikteyse `316`), `NOTCH_FR = 16`, `F_B28` kalın yazı.
  - Sürükleme: `flush_rect()` ile yalnızca eski+yeni çentik şeridi (`~34×` daha az piksel, `<1 ms`, `FBIOPAN_DISPLAY` yok) güncellenir; dokunma paketleri birleştirilir. Tıklayınca ana menüye döner, sürükleyince `g_notch_cx` kaydedilir.

- **Yüzen Kısayol Tuşu (`g_float_btn`):** CarPlay/AA üstünde `60×60` px koyu cam + vurgu halkalı, sürüklenebilir kısayol butonu (`FB_DEF_X=815, FB_DEF_Y=103`, `tm_cfg`'ye kalıcı kaydedilir, `flush_rect()` ile `<1 ms` sürüklenir, dokununca ana menüye döner).

### 4.5 Kalıcı Ayar Dosyası (`/mnt/UDISK/tm_cfg`)
Format (19 tamsayı alanı):
```text
TM535_V2 g_dash g_theme_color g_theme_mode g_bri g_night_start g_night_end g_night_bri g_float_btn g_cockpit_mola g_break_idx g_lang g_auto_cp g_notch_cx g_focus_enabled g_tpms_enabled g_cockpit_tpms g_link_mode g_fb_x g_fb_y
```

---

## 5. Derleme, Varlık Üretimi ve İmaj Paketleme

> **Ortam kuralı:** Çapraz derleme ve SquashFS paketleme **WSL `Tmapp_test`** içinde; font/ikon (`ui_assets.h`) üretimi `PIL + fontTools` kurulu olan **WSL `Ubuntu`** içinde yapılır. Windows kabuğu PowerShell 5.1'dir (`&&` yerine `;` kullan).

### 5.1 Varlık (`ui_assets.h`) Yenileme (yalnız `gen_assets.py` değişirse)
```powershell
wsl -d Ubuntu -- python3 /mnt/c/Users/murat/Projects/M535_TMOS/tools/tm535/ui/gen_assets.py
```

### 5.2 Derleme (`tm535` + `tm_launcher`) ve İmaj Paketleme (`_usr.upgrade` + `_app.gz`)
1. `tools/tm535/ui/tm_wota.inc` içinde `M535_VER_STR` ve `M535_VER_CODE` değerlerini artır. (Base bellek düzeni değişmedikçe `tools/tm535/tm_ab.h` içindeki `TM_BASE_VER` `100200u` olarak kalır.)
2. Derle ve paketle:
```powershell
wsl -d Tmapp_test -- sh -c "cd /mnt/c/Users/murat/Projects/M535_TMOS && sh tools/tm535/build.sh"
wsl -d Tmapp_test -u root -- python3 /mnt/c/Users/murat/Projects/M535_TMOS/tools/repack_v3.py 1.2.0
```
- Çıktılar:
  - `Firmwares/M535v1.2.0_usr.upgrade` (`SquashFS XZ 256K`, `1024 B` hizalı + `61 B` ASCII trailer, maks `6.946.816 B` = `0x6A0000` Slot A sınırı öncesi).
  - `Firmwares/M535v1.2.0_app.gz` (`~277 KB` sıkıştırılmış `tm535`, maks `524.160 B` = `512 KB - 64 B` slot başlığı).
- **C hex kaçış uyarısı kuralı:** UTF-8 `\x..` ardından `0-9, a-f, A-F` harfi geliyorsa C dizesini böl: `"\xC4\xB0" "F"`. Derlemede **0 uyarı** hedeflenir.

---

## 6. Cihaza Yükleme (ADB Flash) ve Doğrulama

### 6.1 ADB Üzerinden `/dev/mtd4` Canlı Flashlama
```powershell
$adb = "C:\Users\murat\SW\platform-tools\adb.exe"
& $adb push "C:\Users\murat\Projects\M535_TMOS\scratchpad\mtd_flash" /tmp/mtd_flash
& $adb push "C:\Users\murat\Projects\M535_TMOS\Firmwares\M535v1.0.26_usr.upgrade" /tmp/usr.sqfs
& $adb shell "chmod +x /tmp/mtd_flash && /tmp/mtd_flash /tmp/usr.sqfs /dev/mtd4 && reboot"
```
> **Not:** Stok `/bin/upgrade` aracı `mtd4`'te yazma hatası verebildiğinden kalıcı yazma için her zaman `mtd_flash` (veya TMOS içindeki Wi-Fi/SD OTA `wota_flash_mtd4` fonksiyonu) kullanılır.

### 6.2 Açılış Doğrulama
```powershell
$adb = "C:\Users\murat\SW\platform-tools\adb.exe"
& $adb wait-for-device
& $adb shell "mount | grep extend; ps | grep -E 'application|mpp_app|gocsdk'; cat /mnt/UDISK/tm_cfg"
```
Beklenen: `/dev/by-name/extend on /usr type squashfs`, `application`, `mpp_app`, `gocsdk` süreçlerinin hepsi ayakta.

---

## 7. Wi-Fi OTA & Masaüstü Uygulaması Yayın Süreci (`trtripmate-lgtm/OTA`)

Cihazdaki `tm_wota.inc`, `https://raw.githubusercontent.com/trtripmate-lgtm/OTA/main/m535/latest.json` dosyasını; `TMOS_Support_App` masaüstü uygulaması ise `sd_creator/models.json` dosyasını okur.

### 7.1 Yeni Sürüm Yayınlama (2-Katmanlı Hibrit A/B)
1. `trtripmate-lgtm/OTA` deposunda yeni bir GitHub Release oluştur (etiket örn. `M535v1.2.1`) ve şu dosyaları asset olarak yükle:
   - `Firmwares/M535v<ver>_app.gz` (~277 KB, hızlı A/B OTA için)
   - `Firmwares/M535v<ver>_usr.upgrade` (~5.6 MB, eski cihazlardan yükseltme & SD/USB kurulum için)
   - İlk kurulum/kurtarma gerekiyorsa `M535_rootfs_clean.sqfs` + `mtd_flash`
2. `m535/latest.json` dosyasını güncelle (`tm_wota.inc` alan adları):
```json
{
  "ver_code": 100201,
  "ver_str": "1.2.1",
  "min_base_ver": 100200,
  "url": "https://github.com/trtripmate-lgtm/OTA/releases/download/M535v1.2.1/M535v1.2.1_usr.upgrade",
  "app_url": "https://github.com/trtripmate-lgtm/OTA/releases/download/M535v1.2.1/M535v1.2.1_app.gz",
  "app_sha256": "<APP_GZ_SHA256_LOWERCASE>",
  "changelog": "Kisa surum notu"
}
```
3. **Otomatik Seçim Mantığı (`wota_check_thread` / `wota_download_thread`):**
   - Cihazda `v1.2.0+` Base (`TMOS_BASE_VER >= min_base_ver`) kuruluysa yalnızca `app_url` (`~277 KB`) indirilir, `wota_flash_ab_slot()` ile pasif 512 KB slota (Slot A ↔ Slot B) SHA-256 doğrulamalı ve atomik yazılır (~3 sn).
   - Cihazda eski Base (`v1.1.2` veya öncesi) varsa otomatik olarak `url` (`M535v<ver>_usr.upgrade`) ile tam `/dev/mtd4` güncellemesi (`wota_flash_mtd4`) yapılır.
4. `sd_creator/models.json` içindeki `v3` girdisini (`ver`, `file`, `url`, `sha256`, `rootfs_*`, `flasher_url`) güncelle; böylece `TMOS_Support_App` (USB ADB & SD Kart) yeni sürümü otomatik görür.

### 7.2 Güncel Yayın (`v1.2.0`, 17 Aralık 2026)
- **GitHub Release:** `https://github.com/trtripmate-lgtm/OTA/releases/tag/M535v1.2.0`
- **`M535_TMOS` commit:** `23da488` (`main`)
- **`TMOS_Support_App` handoff:** `C:\Users\murat\Projects\TMOS_Support_App\M535.md`

---

## 8. SD Kart Biçimlendirme (`SUB_SDFMT`)

- Stok `mpp_app` gibi `/usr/sbin/newfs_msdos -F 32 -n 2 -O allwinner -L TRIPMATE <dev>` kullanılır (BusyBox `mkfs.vfat` FAT32 için güvenilmezdir).
- Adımlar: `umount / -f / -l` → 4 MB sıfırlama (`dd conv=fsync`) → `newfs_msdos -F 32` → `BLKFLSBUF` (`0x1261`) → `mount -t vfat` → `/mnt/extsd` boş dizin (`leftover == 0`) ve yazma (`.tm_fmt_ok`) doğrulaması. Hata ayıklama günlüğü: `/tmp/sdfmt.log`.

---

## 9. Bilinen Açık Konular / Sonraki Adımlar

1. **Rootfs1 (`/dev/mtd3`) temizliği (TAMAMLANDI ✓):** `tools/repack_rootfs.py` ile üretilen `Firmwares/M535_rootfs_clean.sqfs` (`3.862.528 B`, SHA256 `4226AABF...`) `/dev/mtd3`'e yazıldı (9 kamera sensör `.ko`, `S01logging`, `S11dev`, `S20urandom`, `S40network`, `S50telnet`, boot `upgrade` kaldırıldı; `vin_io` + `vin_v4l2` `/dev/media0` için korundu; `application` öncelikli, `adbd` ve SD mount paralel).
2. **Android Auto saha testi (TAMAMLANDI ✓):** `v1.0.31` ile `cmd:94 juices_mode=1` + `cmd:49` üst nibble algılama + `cmd:40` `1280×736` ölçekleme cihazda gerçek Android telefonla tam ekran temiz doğrulandı.
3. **Wi-Fi OTA & Masaüstü Kurulum Eşitleme (TAMAMLANDI ✓):** `trtripmate-lgtm/OTA` deposunda `M535v1.1.2` release (`M535v1.1.2_usr.upgrade`, `M535_rootfs_clean.sqfs`, `mtd_flash`), `m535/latest.json` ve `sd_creator/models.json` yayınlandı. `C:\Users\murat\Projects\TMOS_Support_App` (`v1.4.0.0`) üzerinden hem **USB Kablo (ADB)** hem **SD Kart (`usr.upgrade`)** kurulumu desteklenir.
4. **BLE TPMS entegrasyonu (kalan tek donanım özelliği):** UI tarafı (`g_tpms_enabled`, `SUB_TPMS`, ana ekran kartları, TM Kokpit TPMS satırı) hazır; `mpp_app` BLE TPMS verisini (`mpp_msg_get_tire_pressure_data`) okuyan köprü eklenecek.
