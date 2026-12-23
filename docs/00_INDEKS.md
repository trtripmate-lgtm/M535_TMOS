# 00 — M535 / Ride Play Basic V3 TMOS Doküman İndeksi

> **Oturum girişi / Handoff:** Yeni oturumda önce bu dosyanın "Hızlı durum" bölümünü ve tam teknik başvuru / derleme / OTA / tasarım şablonu rehberi olan **`docs/20_HANDOFF_TEKNIK_REHBER.md`** dosyasını oku.

## Hızlı durum (son güncelleme: 15 Aralık 2026)

- **Proje klasörü:** `C:\Users\murat\Projects\M535_TMOS` (`M669_new` şablonuna göre yapılandırıldı).
- **Stok kaynak:** `G:\Drive'ım\işler güçler\RKNPRO\Ürünler-Marka\TripMate\SW\K-Play\Ride Play Basic V3 M535\RidePlayBasicV3.zip` → `Firmwares/stock/full_img.upgrade` olarak çıkarıldı.
  - Boyut: `16.777.277 B` (`16 MiB` SPI NOR imajı + `61 B` son ek: `503V5UI3_V3.0.480x854_BAL-R050C2S7002_mtc.TP2804.202610141750`).
  - SHA256: `D61D723CCA56E17AC92ABE43938C2B06C3AA889A5A00EEAC49DC5679EB977372`.
- **Çıkarılan stok bölümler:**
  - `0x000000`–`0x3FFFFF`: Boot0 (`eGON.BT0`), U-Boot, DTB, Kernel (`uImage`).
  - `0x400000` (`extracted/part1.sqfs` → `extracted/rootfs1`): `/` kök dosya sistemi (SquashFS XZ, 256K blok, `3.862.382 B` / `0x3aef6e`).
  - `0x7F0000` (`extracted/part2.sqfs` → `extracted/rootfs2`): `/usr` bölümü (SquashFS XZ, 256K blok, `7.724.086 B` / `0x75dc36`).

### Stok Donanım & Yazılım Özeti (`[K]` ikili/rootfs incelemesi)

- **Çekirdek:** Linux `4.9.191` (`lib/modules/4.9.191/`), Allwinner `sunxi` / `eyesee-mpp`.
- **ABI / libc:** `ld-musl-armhf.so.1` (`M669_new` ile aynı `musl-armhf` araç zinciri).
- **Ekran:** `480×854` (`/dev/fb0`, `FBIOPAN_DISPLAY`).
- **Dokunmatik:** Modüller arasında `goodix.ko`, `jadard_touch.ko`, `sitronix-ts.ko` ve `/usr/lib/ts/` (`libts.so.0.9.0`) bulunuyor; hangi sürücünün aktif olduğu U-Boot/DTB ve `S10udev` ile doğrulanacak.
- **Wi-Fi / BT:** AIC8800 (`aic8800_bsp.ko`, `aic8800_btlpm.ko`, `aic8800_fdrv.ko`) + `gocsdk`.
- **Ana Uygulama:** `/usr/bin/application` (`1.169.672 B`, dinamik bağımlılıklar: `libz.so.1`, `libuapi.so`, `libawion.so`, `libgcc_s.so.1`, `libc.so`) + `/usr/bin/res.disk`.
- **CarPlay / Android Auto:** `libCarPlay.so`, `libandroidauto.so`, `libAirPlay.so`, `libgmirror.so`, `libGbtsDriver.so` (`eyesee-mpp` altında; `libzlink-main.so` yok).
- **TPMS durumu:** Üründe kamera portu/GPS/433 MHz yok; `application` içinde BLE TPMS logları (`[TPMS_LOG] ble_search_open`, `mpp_msg_get_tire_pressure_data`) mevcut.
- **Kamera notu:** Stok yazılım kameralı donanımı da destekliyor (`/mnt/extsd/Front|Rear`, TP2804/TP9953 sürücüleri). TMOS kameraya hazır yapılır, menüde kamera yer almaz (`TM_CAMERA=0`).
- **Mimari karar:** tmapp `application`'ın yerini alır; `mpp_app` + `gocsdk` aynen kalır. Ayrıntı: `docs/10_m535_stok_mimari_bulgulari.md`.
- **Bekleyen iş (22 Aralık 2026 — yarın devam):**
  - **Tamamlananlar:** `v1.2.8` (2-JPG adaptif sahne, `28→16` dosya, `/usr` boş alan `~600 KB`) ve `v1.2.9` (`SC_SKY` dağ sınırı + `sc_tint_sky` gün batımı + hareketli güneş/ay, OTA yayınlandı: `M535v1.2.9`, `min_base_ver: 100208`, `main`: `bf413f3`).
  - **Yarım / commit edilmedi (yerel `tm_ui.inc` + `tm535.c`, derlenmedi):** Ayarlar 1. adım (**Işık mantığı**): `bri_now()` / `bri_send()` / `bri_set()` eklendi (`apply_bri()` kalktı), `H_BRI` otomatik modu bozmadan aktif parlaklığı `+10` artırıyor, `snap10_step()` ile gece başlangıç/bitiş saatleri `10 dk` katlarına yuvarlanıyor (`17:59 → 18:00`).
  - **Yarın yapılacak (Ayarlar 2–4. adımlar):** Handoff `yeni_ekranlar/GEMINI_HANDOFF_ayarlar.md` (`ayarlar_onizleme/`): **mevcut baloncuk çerçeve yapısı (`hy_settings_bubble()` + `hy_fillet()`) korunacak**, sağda 5 yeni sekme içi tasarım (`Görünüm`, `Işık`, `Sürüş`, `CarPlay`, `Sistem`) uygulanacak. `Işık > Güneşe göre` dakika ofseti yerine sade **bölge odaklı** (`Doğu / Orta / Batı` gibi) yapılacak.
- **Sıradaki adım:** Bkz. "Devir notu (15 Aralık 2026)" aşağıda. Derleme yalnızca "derle" denince.

### Devir notu (15 Aralık 2026) — yerel çalışmaya geçiş

**Çalışma kuralı:** Her şey bu bilgisayarda (yerel). Derleme WSL `Tmapp_test`; SD kart `D:`. Bulutta kod/derleme/dosya üretimi yok. Sen "derle" demeden derleme/imaj/binary yok.

**tm535 spike (`tools/tm535/`) — cihazda çalışıyor:**

- Tek süreç tmapp, fb0'a yazıyor (480x854 çift tampon, yazılım CW döndürme + FBIOPAN), ilk kare 22 ms, motor ~2.1 sn'de hazır.
- `mpp_app` + `gocsdk` stok kalıyor; tmapp, mpp_app ile UDP JSON 127.0.0.1:7080 ve unix `/tmp/tui_msg` ile konuşuyor.
- **Dokunma:** sitronix_ts_i2c, açılıştan ~2.86 sn sonra `/dev/input/event3` olarak çıkıyor. Sürücü ABS aralığını dikey (479x853) bildiriyor ama gelen değerler yatay UI koordinatı (0..853 x 0..479) -> 1:1 eşleme eklendi.
- **CarPlay:** düğmeyle başlıyor (cmd 56 -> 50{value 3} -> 40 -> 51), çıkış cmd 52{ret 2}. Stok uygulama cmd 49'u ~300 ms'de sorgular, cevap "2" olunca hemen cmd 56 gönderir -> otomatik başlatma eklendi (cmd49=2, kilit: cmd49=0 olunca yeniden silahlanır). Eski loglar: `scratchpad/log02/application-*.log`.
- **Stok çizim mantığı:** /dev/ion tampon -> CPU ile 854x480 çizim -> G2D (ioctl 0x55) ile döndürüp fb0 arka yarısına kopya (değişen dikdörtgen) -> FBIOPAN_DISPLAY (yoffset 0/854).
- **Son derlenen binary (`tools/tm535/sd/tm535/tm535`):** SHA256 `D658960BC16AD7E8981585A44B7A9DCE4E9B555BB6B16295C91B4310EB309B4F` (`16.12.2026 12:03`), `TM535_V2` ayar başlığı + 10 dk yuvarlama (`18:01` hatası düzeltildi) + 5" kutu/yazı iyileştirmeleri + sürüklenebilir iPhone X tarzı TM Kokpit çentiği + TripMate `cp_home.png`/`carplay.ini` + 12 dil + %10 parlaklık/tema geçişi ile **DERLENDİ**.
  - **Ana Ekran Temaları (`g_dash`):** 3 TMOS gösterge teması (`Hibrit`, `Klasik`, `Sport HUD`) — GPS ve kamera olmadan M535'e uyarlandı (`Mola Sayacı`, `Ride Play`, `TPMS bekleniyor`, alt dock: `PARLAKLIK`, `OTOMATİK/GECE/GÜNDÜZ`, `RIDE PLAY`, `AYARLAR`).
  - **Ayarlar & M669 Alt Sayfa Düzeni (`M_SETTINGS` + `M_SUB`):** Sol `EKRAN` / `SÜRÜŞ` / `SİSTEM` sekmeleri; her karo kendi 2-kartlı alt sayfasını açar:
    - `EKRAN`: **Tema Seçimi** (`<`/`>` + önizleme + `İLERİ`), **Renk & Görünüm** (12 TMOS renk + 3 görünüm + `KAYDET`), **Gece Modu** (başlangıç/bitiş saati + gece parlaklığı), **Kısayol Tuşu** (CarPlay üstü yüzen buton aç/kapat), **TM Kokpit** (CarPlay üstünde yalnız mola süresi çentiği aç/kapat).
    - `SÜRÜŞ`: **Mola Hatırlatıcı** (`Kapalı / 30..120 dk`), **Lastik Basıncı** (TPMS bekleniyor).
    - `SİSTEM`: **Dil** (`Türkçe` / `English`), **Sistem Bilgisi**, **Yazılım Güncelleme**, **SD Biçimlendir**, **Fabrika Ayarları** (onaylı sıfırlama).
  - **Çoklu Dil (`tools/tm535/ui/tm_lang.h`):** `M669_new` dil paketi (797 metin × 9 dil: `en/de/fr/it/es/pt/nl/pl/ru` + `tr`, Çince/Japonca EN yedek) eklendi; `ui_assets.h` (`373.258 B`) Latin-Ext ve Kiril glifleriyle güncellendi.
  - **Parlaklık & Gece Modu:** Parlaklık butonu her dokunuşta %10 artar (`10..100 -> 10`), `<= %50` gece / `> %50` gündüz teması uygular; Gece Modu saat aralığı 10 dk adımlarla ayarlanır.

**Sıradaki işler:**

1. `D:` SD kartı takılınca `tools/tm535/sd/*` dosyalarını `D:\` üzerine kopyalamak ve cihazda ana ekran temalarını, ayar alt sayfalarını, yüzen kısayolu ve TM Kokpit mola çentiğini doğrulamak.
2. Grafik motoru: M669 `rootfs/extres/tm/tmapp.c` çizim fonksiyonları + `tools/hibrit/gen_hybrid_assets.py` yaklaşımıyla M535 boyutlarında font/ikon tabloları, `tools/tm535/ui/` altında. ikon çizimi için `convert` (ImageMagick) yeterli, `rsvg-convert` yok.
3. Ayrıntılı özet: `docs/11_oturum_ozeti_tasarim_ve_kararlar.md`. Ekranlar: `docs/tasarim/` (canvas dosyaları + `gen_tasarim.py` + `M535_TMOS_ekranlar.png`): Ana ekran, Ayarlar (EKRAN/SÜRÜŞ/SİSTEM), Mobil bağlantı, CarPlay, dokunmalı 10 adım parlaklık. Tema: Hibrit (turuncu/cyan x gece/gündüz). Logo `tools/hibrit/tm_mark.png` (M669_new).
4. Ayar içeriği: EKRAN: Tema Rengi, Menü Tipi, Gece Modu, Kısayol Tuşu, TM Kokpit. SÜRÜŞ: Mola Hatırlatıcı, Lastik Basıncı (TPMS). SİSTEM: Dil, Tarih, Saat, Wi-Fi, Aktivasyon, Fabrika Ayarları, Güncelleme, Sistem Bilgisi, SD Biçimlendir. KAYIT sekmesi kamera destekli ürünlerde eklenecek.
5. Ertelenen: açılış/servis sırası optimizasyonu (Wi-Fi+BT birlikte hazır), SoC kesin model (V851S ailesi, ~128 MB), Android Auto testi, `usr.upgrade` repack aracı, stok ROM'dan tam bağımsız imaj (M669 gibi, sona).

## İmaj Durum Tablosu

| İmaj | Ne içerir | Derlendi | Cihaz testi | Not |
| --- | --- | --- | --- | --- |
| `Firmwares/M535v1.2.11_usr.upgrade` + `M535v1.2.11_app.gz` | **Yeni 5 Sekmeli Baloncuk Çerçeveli Ayarlar Menüsü (`tm_settings.inc`) + Saat Dilimi (`UTC±HH:MM`, 30 dk adım) + 10 dk Yuvarlanan Gün Doğumu/Batımı**: `hy_settings_bubble_5()` + `hy_fillet()` korundu; `Görünüm` (önbellekli önizleme + 12 renk + 11 tema), `Işık` (gün/gece eğrisi + `Saat dilimi` + 2×10 parlaklık), `Sürüş` (kıvrımlı mola yolu + motor + `Odak` + `TPMS`), `CarPlay` (mini harita + sürüklenebilir çentik + 3 kart), `Sistem` (inline alt sayfalar, `SUB_WOTA` korundu). `usr.upgrade`: `6.344.765 B` (`~588 KB` boş); `app.gz`: **`358.608 B`** (`~162 KB` boş, hızlı A/B OTA `min_base_ver: 100208`) | evet (`23.12.2026`) | Test bekliyor | Güncel hızlı A/B OTA |
| `Firmwares/M535v1.2.10_usr.upgrade` + `M535v1.2.10_app.gz` | **Işık mantığı (`bri_now`/`bri_send`/`bri_set`) + `H_BRI` modu bozmadan `+10` + `snap10_step()` (`10 dk` yuvarlama)**: gece açılış, `Odak` dönüşü ve `Hep gece` parlaklığı düzeltildi. `usr.upgrade`: `6.332.477 B` (`614.339 B` boş), SHA256 `18F386FE...`; `app.gz`: **`349.376 B`** (`~171 KB` boş, hızlı A/B OTA `min_base_ver: 100208`), SHA256 `6F6BF832...` | evet (`23.12.2026`) | **OTA Yayınlandı (`M535v1.2.10`)** | Önceki A/B OTA |
| `Firmwares/M535v1.2.9_usr.upgrade` + `M535v1.2.9_app.gz` | **Güneş/Ay Dağ Sınırı (`SC_SKY[4][427]`, 1.7 KB) + Gökyüzü Yeniden Boyama (`sc_tint_sky`)**: Güneş ve ay hiçbir temada dağın önünde kalmaz; Sahil'de güneş deniz ufkundan doğar; gün batımı mordan turuncu-pembeye geçer; `Uydu` değişmedi. `usr.upgrade`: `6.332.477 B` (`614.339 B` boş), SHA256 `7566A91F...`; `app.gz`: **`349.396 B`** (`~171 KB` boş, hızlı A/B OTA `min_base_ver: 100208`), SHA256 `346DDDB9...` | evet (`22.12.2026`) | **OTA Yayınlandı (`M535v1.2.9`)** | Önceki A/B OTA |
| `Firmwares/M535v1.2.8_usr.upgrade` + `M535v1.2.8_app.gz` | **2-JPG Adaptif Sahne + Kodla Hareketli Güneş/Ay + Turuncu Şafak/Gün Batımı Filtresi**: 5 temanın tamamı **28 → 16 dosyaya** indirildi (`gunduz_taban.jpg` + `gece_taban.jpg` `q=70`, tek `maske_on.png`, `sabah`/`gunbatimi` JPG'leri kalktı); C'de `sc_load_base()` sıcak turuncu-amber dikey gradyan + `sc_draw_celestial()` 15 dk adımlı **yarım doğan/batan turuncu güneş**, gündüz güneşi ve kraterli ay (`maske_on.png` arkasında). `usr.upgrade`: **`6.332.477 B` (`614.339 B` / ~600 KB boş! — `v1.2.7`'ye göre `557 KB` kazanç)**, SHA256 `37DC84A9...`; `app.gz`: **`348.853 B`** (`~171 KB` boş), SHA256 `5DBA9CC1...` | evet (`22.12.2026`) | **OTA Yayınlandı (`M535v1.2.8`)** | Güncel Base (**0 uyarı**) |
| `Firmwares/M535v1.2.7_usr.upgrade` + `M535v1.2.7_app.gz` | **96° sivil alacakaranlık + `g_solar_ofs` (`-60..+90 dk`, varsayılan `+30 dk`)** + `Çam Ormanı`, `Otoyol`, `Uydu` temaları (`11` tema, `TM_LANG_N=918`). `usr.upgrade`: `6.889.533 B` (`57.283 B` boş), `app.gz`: `346.607 B` | evet (`22.12.2026`) | **OTA Yayınlandı (`M535v1.2.7`)** | Önceki Base |
| `Firmwares/M535v1.2.6_usr.upgrade` + `M535v1.2.6_app.gz` | **Evrensel Saat Dilimi (`g_tz_half`, 30 dk adım) + NOAA Güneş Bazlı Otomatik Gece Modu (`tm_solar.inc`)** + `SUB_NIGHT` seçici | evet (`22.12.2026`) | **OTA Yayınlandı** | Önceki |
| `Firmwares/M535v1.2.5_usr.upgrade` + `M535v1.2.5_app.gz` | **Yeni `Sahil Yolu` teması (`g_dash = 7`, suya hareketsiz dalgalı saat yansıması + mavi tabela `#0F55B0` + 101 konumlu mola motoru)** + `Kanyon` (`8` temiz tema, `TM_LANG_N = 901`). `usr.upgrade`: `6.381.629 B` (`~552 KB` boş), `app.gz`: **`333.004 B`** (`~187 KB` boş) | evet (`22.12.2026`) | **Cihazda doğrulandı ✓** | Güncel canlı Base + App |
| `Firmwares/M535v1.2.4_usr.upgrade` + `M535v1.2.4_app.gz` | **9 Dil Tam Çeviri (`+86` anahtar, `TM_LANG_N = 899`)**: tüm toast/bilgi mesajları, alt ayar sayfaları, tema ad/açıklamaları ve Wi-Fi OTA tuşları `TR()` ile sarıldı (`app.gz`: `331.423 B`) | evet (`22.12.2026`) | **OTA ✓** | Önceki |
| `Firmwares/M535v1.2.3_usr.upgrade` + `M535v1.2.3_app.gz` | **Kanyon saati %20 küçültüldü (`F_S274 → F_S220`)** (`app.gz`: `321.434 B`, hızlı A/B OTA) | evet (`22.12.2026`) | **OTA ✓** | Önceki |
| `Firmwares/M535v1.2.2_usr.upgrade` + `M535v1.2.2_app.gz` | **Yeni `Kanyon` sahnesi (`stb_image.h` + 4 ışık döngüsü + mola motoru)** + **7 eski tema kaldırıldı** (`Lamba Saat`, `Otoyol`, `Motorsport`, `Klasik`, `Sport HUD`, `Kronograf`, `Enstrüman`) → `7` temiz tema (`usr.upgrade`: `6.135.869 B`, `app.gz`: `324.760 B`) | evet (`22.12.2026`) | **Cihazda doğrulandı ✓** | Önceki Base |
| `Firmwares/M535v1.2.1_usr.upgrade` + `M535v1.2.1_app.gz` | **Orijinal V3 görünümüne sadık `Old School` (Gece/Gündüz) teması** (`app.gz`: `285.874 B`, ilk hızlı A/B OTA) | evet (`17.12.2026`) | **OTA ✓** | Önceki |
| `Firmwares/M535v1.2.0_usr.upgrade` + `M535v1.2.0_app.gz` | **2-Katmanlı Hibrit A/B OTA (`v1.2.0`)**: `/usr/bin/application` (`tm_launcher`, 66 KB, SHA-256 + 15 sn crash rollback) + `/usr/bin/tm535_base` + `/dev/mtd4` kuyruğunda **Slot A (`0x6A0000`) / Slot B (`0x720000`)** (512 KB × 2) + pasif slot atomik OTA flasher + `Sistem Bilgisi` aktif slot göstergesi (`usr.upgrade`: `5.877.821 B`, `app.gz`: **`283.938 B` / 277 KB**, 20.7× daha küçük) | evet (`17.12.2026`) | **OTA Yayınlandı (`M535v1.2.0`)** | Önceki A/B Base |
| `Firmwares/M535v1.1.2_usr.upgrade` | v1.1.1 + **Tüm 12 temada standart sağ-üst `Trip Mate` logosu (`logo()`)** + **`Motorsport` Gece/Gündüz düzen tutarlılığı** (`5.865.533 B`, SHA256 `C467C8C1...`) | evet (`17.12.2026`) | **Flash + OTA + Support App ✓** (`M535v1.1.2`) | Önceki |
| `Firmwares/M535v1.1.1_usr.upgrade` | v1.1.0 + **5 tam V3 Flagship Gece/Gündüz teması** (`0: Ufuk` varsayılan, `1: Lamba Saat / Nixie` cam vakum tüplü, `2: Otoyol` perspektif otoban, `3: Motorsport`, `4: Teknik Çizim` + eski 7 tema = **12 tema**) + **`Enstrüman` Ride Play karanlık daire kaldırıldı** (`5.865.533 B`, SHA256 `90CB8570...`) | evet (`17.12.2026`) | **Flash'tan açıldı ✓** (`mtd_flash`) | Önceki |
| `Firmwares/M535v1.1.0_usr.upgrade` | v1.0.31 + **3 yeni V3 Flagship Gece/Gündüz teması** (`Motorsport`, `Teknik Çizim`, `Ufuk` — `F_S96` dev saat, dakika cetveli, tek `Ride Play · Kablosuz Yansıtma` `IC_cast_48` kartı, 4'lü dock) + **Tema Seçimi ekranında gerçek canlı `480×270` minyatür önizleme** (`10` tema, `5.861.437 B`, SHA256 `593230E0...`) | evet (`17.12.2026`) | **Flash'tan açıldı ✓** (`mtd_flash`) | Önceki |
| `Firmwares/M535v1.0.31_usr.upgrade` | v1.0.30 + **Android Auto görüntü ölçekleme düzeltmesi** (`cmd:40` Android Auto `1280×736` / CarPlay `864×480` — CarPlay + Android Auto ikisi de tam ekran doğrulandı ✓, `5.857.341 B`, SHA256 `9B258E2D...`) | evet (`16.12.2026`) | **Flash + OTA ✓** (`M535v1.0.31`) | Önceki |
| `Firmwares/M535v1.0.30_usr.upgrade` | v1.0.29 + **Android Auto protokol düzeltmesi** (`cmd:94 juices_mode=0/1` + `cmd:50 value:3` + `cmd:49` üst nibble `(v>>4)&0xF >= 1` algılama) + **ilk kareyle paralel erken `mpp_app` / BT / Wi-Fi başlatma** (`5.857.341 B`, SHA256 `4D8D933C...`) | evet (`16.12.2026`) | **Flash'tan açıldı ✓** (`mtd_flash`) | Önceki |
| `Firmwares/M535_rootfs_clean.sqfs` | Optimize edilmiş `/` (`mtd3`): 9 kamera sensör `.ko` + 5 no-op/telnet servisi kaldırıldı (`vin_io`/`vin_v4l2` `/dev/media0` için korundu), `S10udev` `3 sn` timeout, `application` öncelikli + `adbd`/SD paralel (`3.862.528 B`, SHA256 `4226AABF...`) | evet (`16.12.2026`) | **Flash'tan açıldı ✓** (`mtd_flash` → `/dev/mtd3`) | Güncel kalıcı rootfs1 |
| `Firmwares/M535v1.0.29_usr.upgrade` | v1.0.28 + **Yüzen kısayol tuşu varsayılan konumu `(815, 103)` (canlı `/dev/fb0` ölçümü) + `tm_cfg` kalıcı kayıt (`g_fb_x`, `g_fb_y`)** (`5.857.341 B`, SHA256 `78131B10...`) | evet (`16.12.2026`) | **Flash'tan açıldı ✓** (`mtd_flash`) | Önceki |
| `Firmwares/M535v1.0.28_usr.upgrade` | v1.0.27 + **CarPlay TripMate Home kesin dönüş (`0x1004` yakalandı ✓)** + **tüm ayar kutularında tek tip gölgeli gri çerçeve (`T.line`)** + **CarPlay üstü sürüklenebilir yüzen kısayol tuşu (`g_float_btn`, `flush_rect` <1 ms)** (`5.857.341 B`, SHA256 `8296BF43...`) | evet (`16.12.2026`) | **Flash'tan açıldı ✓** (`mtd_flash`) | Önceki |
| `Firmwares/M535v1.0.27_usr.upgrade` | v1.0.26 + **Bağlıyken ana ekrandan Ride Play'e tıklayınca doğrudan yansıtmaya geçiş** + **`/tmp/tui_msg` 4-bayt tarama (`0x2095`/`0x2096`/`0x2009`/`0x200a`/`0x200b`) + `/tmp/tui_events.log` tanı kaydı** (`5.853.245 B`, SHA256 `62A31484...`) | evet (`16.12.2026`) | **Flash'tan açıldı ✓** (`mtd_flash`) | Önceki |
| `Firmwares/M535v1.0.26_usr.upgrade` | v1.0.25 + **5" ekranda rahat okunabilir büyütülmüş TM Kokpit** (`NOTCH_H=56`, `NOTCH_W=192/316`, `NOTCH_FR=16`, `F_B28` kalın font + büyütülmüş önizleme) + **`docs/20_HANDOFF_TEKNIK_REHBER.md`** tam handoff rehberi (`5.853.245 B`, SHA256 `DDA6F0C2...`) | evet (`16.12.2026`) | **Flash'tan açıldı ✓** (`mtd_flash`) | Önceki |
| `Firmwares/M535v1.0.25_usr.upgrade` | v1.0.24 + **CarPlay Home ikonu & dönüş düzeltmesi** (`fix_carplay_ini` ile `/mnt/UDISK/carplay.ini` → `/usr/bin/cp_home.png` + `/tmp/tui_msg` `0x2095`/`0x200a`/`0x200b` → `stop_carplay()`) + **stok Allwinner `/usr/sbin/newfs_msdos -F 32` ile gerçek FAT32 SD biçimlendirme & boş dizin doğrulaması** (`5.857.341 B`, SHA256 `9093B669...`) | evet (`16.12.2026`) | **Flash'tan açıldı ✓** (`mtd_flash`) | Önceki |
| `Firmwares/M535v1.0.24_usr.upgrade` | v1.0.23 + **CarPlay TM Kokpit kısmi (dirty-rect) çizim (`flush_rect` + `carplay_notch_update` + dokunma olay birleştirme):** tam ekran 854×480 döndürme ve `FBIOPAN_DISPLAY` beklemesi kaldırıldı (~34× daha az piksel, <1 ms akıcı sürükleme + canlı mola dakika güncellemesi, `5.853.245 B`, SHA256 `042D6AD0...`) | evet (`16.12.2026`) | **Flash'tan açıldı ✓** (`mtd_flash`) | Önceki |
| `Firmwares/M535v1.0.23_usr.upgrade` | v1.0.22 + **Ayarlar baloncuğu düzeltmesi:** 3×3 yumuşatmalı iç bükey köşe yayları (`hy_fillet`) + `sel == 0/2` tam hizalama (`5.853.245 B`, SHA256 `31C2793D...`) | evet (`16.12.2026`) | **Flash'tan açıldı ✓** (`mtd_flash`) | Önceki |
| `Firmwares/M535v1.0.22_usr.upgrade` | v1.0.21 + **M669 üst BİLGİ & 10 parçalı PARLAKLIK banner'ı** + **ayarlarda aktif sekme bağlı çerçeveli baloncuk (`hy_settings_bubble`)** + **TM Kokpit yan yana `Açık / Kapalı / Ortala` ve canlı CarPlay önizleme** (`5.853.245 B`, SHA256 `C39D0680...`) | evet (`16.12.2026`) | **Flash'tan açıldı ✓** (`mtd_flash`) | Önceki |
| `Firmwares/M535v1.0.21_usr.upgrade` | v1.0.20 + **3 butonlu geniş alt dock** (`IŞIK`, `ODAK`, `AYARLAR`) + **TPMS kapalıyken 7 temada Gece/Gündüz Görünüm kartı** + **4 MB sıfırlama + `BLKFLSBUF` + yazma doğrulamalı SD biçimlendirme** (`5.853.245 B`, SHA256 `DC5E818F...`) | evet (`16.12.2026`) | **Flash'tan açıldı ✓** (`mtd_flash`) | Önceki |
| `Firmwares/M535v1.0.20_usr.upgrade` | v1.0.19 + **Premium görsel yükseltme:** 3 katmanlı yumuşak gölge + üst cam parlaması, cam efektli yüzen alt dock & üst durum kapsülü, gerçek **Apple / Android Auto / Odak** vektör ikonları + `F_B14` mikro tipografi (`5.853.245 B`, SHA256 `05017FA9...`) | evet (`16.12.2026`) | **Flash'tan açıldı ✓** (`mtd_flash`) | Önceki |
| `Firmwares/M535v1.0.19_usr.upgrade` | v1.0.18 + **Ride Play ikon arkasındaki dairesel koyu zemin (`hz_disc_rad`) kaldırıldı** (`5.840.957 B`, SHA256 `0B58A84A...`) | evet (`16.12.2026`) | **Flash'tan açıldı ✓** (`mtd_flash`) | Önceki |
| `Firmwares/M535v1.0.18_usr.upgrade` | v1.0.17 + **M669 tarzı 2 sn basılı tutarak CarPlay/Android Auto mod geçişi + bağlantı bekleme + `cmd:49=2` gelince otomatik yansıtma** (`5.840.957 B`, SHA256 `EBB0CDB2...`) | evet (`16.12.2026`) | **Flash'tan açıldı ✓** (`mtd_flash`) | Önceki |
| `Firmwares/M535v1.0.17_usr.upgrade` | v1.0.16 + **Ride Play seçim ekranı (`M_RIDEPLAY`: Apple CarPlay / Android Auto + canlı `bt_conf.ini` BT Adı & `carplay.ini` Cihaz ID)** + **90 dk fabrika mola ayarı** + **%20 büyütülmüş geri butonu (`84x58`)** (`5.840.957 B`, SHA256 `23D7B5BB...`) | evet (`16.12.2026`) | **Flash'tan açıldı ✓** (`mtd_flash`) | Önceki |
| `Firmwares/M535v1.0.16_usr.upgrade` | v1.0.15 + **7 dokulu M669 teması** (`Hibrit`, `Klasik`, `Sport HUD`, `Karbon`, `Kronograf`, `Enstrüman`, `Blok` — karbon fiber örgü, teknik ızgara, yarış şeritleri + `1/7..7/7` 3D önizleme, `5.836.861 B`, SHA256 `4D255AAF...`) | evet (`16.12.2026`) | **Flash'tan açıldı ✓** (`mtd_flash`) | Önceki |
| `Firmwares/M535v1.0.15_usr.upgrade` | v1.0.14 + **Tam siyah + çizimsiz Odak Modu** (`cmd:64 value:1` + `1000 ms` uyanma koruması + zero redraw) + **güçlendirilmiş 3D kart derinliği & `hz_bg` radyal vurgu parlaması** (`5.836.861 B`, SHA256 `DE352970...`) | evet (`16.12.2026`) | **Flash'tan açıldı ✓** (`mtd_flash`) | Önceki |
| `Firmwares/M535v1.0.14_usr.upgrade` | v1.0.13 + **Basitleştirilmiş Odaklanma Modu** (`/dev/disp` ioctl yok; `cmd:64 value:1` min arka ışık + siyah ekran + dokununca `cmd:64` parlaklık ve arayüz geri gelir, `5.836.861 B`, SHA256 `B7ACC4A8...`) | evet (`16.12.2026`) | **Flash'tan açıldı ✓** (`mtd_flash`) | Önceki |
| `Firmwares/M535v1.0.13_usr.upgrade` | v1.0.12 + **BusyBox `mkfs.vfat` düzeltmesi** (`-n TRIPMATE` + `umount -f/-l`) + **3D gölgeli `tm_card` tasarım bütünlüğü** (toast, parlaklık, mola modalı, gece/TPMS/SD/sıfırlama uyarı kutuları, `5.836.861 B`, SHA256 `7D643129...`) | evet (`16.12.2026`) | **Flash'tan açıldı ✓** (`mtd_flash`) | Önceki |
| `Firmwares/M535v1.0.12_usr.upgrade` | v1.0.11 + **2 sn basılı tutma düzeltmesi** (`p_down && (!touching \|\| g_focus_mode)` ile `g_press_ms` sıfırlanmaz, `5.836.861 B`, SHA256 `017511D5...`) | evet (`16.12.2026`) | **Flash'tan açıldı ✓** (`mtd_flash`) | Önceki |
| `Firmwares/M535v1.0.11_usr.upgrade` | v1.0.10 + **Odaklanma Modu uyanma düzeltmesi** (yalnız yeni dokunuş `st == 1` uyandırır; `st == 2` / parmak kaldırma uyandırmaz, `5.836.861 B`, SHA256 `730548B8...`) | evet (`16.12.2026`) | **Flash'tan açıldı ✓** (`mtd_flash`) | Önceki |
| `Firmwares/M535v1.0.10_usr.upgrade` | v1.0.9 + **SD Biçimlendir açıldı** (`/sbin/mkfs.vfat -F 32`) + **Dil paketleri tamamlandı** (`TM_LANG_N = 813`, 22 yeni çeviri × 9 dil, `5.836.861 B`, SHA256 `2E9492E7...`) | evet (`16.12.2026`) | **Flash'tan açıldı ✓** (`mtd_flash`) | Cihazda kurulu sürüm |
| `Firmwares/M535v1.0.9_usr.upgrade` | v1.0.8 + **Wi-Fi OTA istemcisi (`tm_wota.inc`)** + QWERTY klavye + OpenSSL 1.1 (`libssl.so.1.1`) + `/dev/mtd4` canlı flashlama + `trtripmate-lgtm/OTA` (`m535/latest.json` + GitHub Release `M535v1.0.9`, `5.832.765 B`, SHA256 `5EC1AD60...`) | evet (`16.12.2026`) | **Flash'tan açıldı ✓** (`mtd_flash`) | Önceki |
| `Firmwares/M535v1.0.8_usr.upgrade` | v1.0.7 + **Odak modu uyanma düzeltmesi** (`p_down` ESD reset sonrası da tetiklenir; `350 ms` sonra her dokunuş/tuş uyandırır) + **Sürüş > TPMS aç/kapa (varsayılan Kapalı)** + **TPMS açıkken TM Kokpit'te Mola ve TPMS ayrı seçenekli** (`5.820.477 B`, SHA256 `AA569F67...`) | evet (`16.12.2026`) | **Flash'tan açıldı ✓** (`mtd_flash`) | Önceki |
| `Firmwares/M535v1.0.7_usr.upgrade` | v1.0.6 + **Odaklanma Modu düzeltmesi:** `/dev/disp` `0x103`/`0x102` (`DISP_LCD_SET_BRIGHTNESS=0` → `pwm-9 duty: 0 ns`, uyanışta önceki değer geri yüklenir; `mgr0` ve dokunmatik aktif kalır, `5.820.477 B`, SHA256 `2DEEA775...`) | evet (`16.12.2026`) | **Flash'tan açıldı ✓** (`mtd_flash`) | Önceki |
| `Firmwares/M535v1.0.6_usr.upgrade` | v1.0.5 + `Sistem Bilgisi` içinde **1 Hz kaynak izleyicisi varsayılan KAPALI** (`g_sm_on = 0`, tuşla açılır, `5.820.477 B`, SHA256 `389B68A0...`) | evet (`16.12.2026`) | **Flash'tan açıldı ✓** (`mtd_flash`) | Önceki |
| `Firmwares/M535v1.0.5_usr.upgrade` | v1.0.4 + **Odaklanma Modu** (`EKRAN` sekmesi + ana ekran `ODAK` tuşuna **2 sn basılı tutunca** `/dev/disp` `0x105` + `cmd:64=0` ile ekran ışığı kapatma, dokununca uyanma) + **%50 parlaklıkta gündüz modu** (`< 50` gece / `>= 50` gündüz, `5.820.477 B`, SHA256 `11E2A378...`) | evet (`16.12.2026`) | **Flash'tan açıldı ✓** (`mtd_flash`) | Önceki |
| `Firmwares/M535v1.0.4_usr.upgrade` | v1.0.3 + `Sistem Bilgisi` içinde **Allwinner V851S** düzeltmesi + M669 tarzı 3 ayrı canlı bölüm (**CPU / Sıcaklık / RAM** değer + bar + 30 sn 1 Hz grafik, `5.820.477 B`, SHA256 `6F6B626C...`) | evet (`16.12.2026`) | **Flash'tan açıldı ✓** (`mtd_flash`) | Önceki |
| `Firmwares/M535v1.0.3_usr.upgrade` | v1.0.2 + **Açılış fade-in (`flush_alpha`, 8 adım × 12 ms)** ile doğrudan 3D ana ekrana yumuşak geçiş (`5.820.477 B`, SHA256 `991E1135...`) | evet (`16.12.2026`) | **Flash'tan açıldı ✓** (`mtd_flash`) | Önceki |
| `Firmwares/M535v1.0.2_usr.upgrade` | v1.0.1 + `Sistem Bilgisi` içinde **1 Hz canlı CPU / RAM / Sıcaklık (`thermal_zone0`) + 30 sn grafik + `1 Hz İZLEME` aç/kapat** (`5.820.477 B`, SHA256 `9C651848...`) | evet (`16.12.2026`) | **Flash'tan açıldı ✓** (ADB `mtd_flash`) | Önceki |
| `Firmwares/M535v1.0.1_usr.upgrade` | 3D derinlik + fırçalanmış doku + konik halka (`hz_bg`, `tm_card`, `hz_conic_ring`, `hz_well`) + `F_S40` `.-/` + TripMate `cp_home.png`/`carplay.ini` (`5.816.381 B`, SHA256 `6C368A3F...`) | evet (`16.12.2026`) | **Flash'tan açıldı ✓** (`mtd_flash`) | Önceki |
| `Firmwares/M535v1.0.0_usr.upgrade` | İlk kalıcı `/usr` (`mtd4`) TMOS imajı (`tm535` → `/usr/bin/application`, `cp_home.png`, `carplay.ini`, kamera/test araçları temizlendi, `5.816.381 B`, SHA256 `42E52553...`) | evet (`16.12.2026`) | **Flash'tan açıldı ✓** (ADB `dd` → `/dev/mtdblock4`) | `/bin/upgrade` `mtd4`'ü silip (`0xFF`) yazım hatası verdi; ADB `dd bs=4096` ile yazınca `extend` `/usr` bağlandı ve `application` + `mpp_app` + `gocsdk` SD kartsız açıldı |
| `Firmwares/stock/full_img.upgrade` | Stok Ride Play Basic V3 (`503V5UI3_V3.0.480x854...`) | stok | referans | Taban imaj |

## Klasör Yapısı

- `Firmwares/stock/` — Orijinal stok imajlar
- `extracted/` — Açılmış SquashFS bölümleri (`rootfs1` = `/`, `rootfs2` = `/usr`)
- `rootfs/` — Özelleştirilecek kök dosya sistemi çalışma alanı
- `newui/` — TMOS (`tmapp`) kaynak kodları ve 480×854/854×480 arayüz varlıkları
- `tools/` — Paketleme (`full_img.upgrade` oluşturma/doğrulama), derleme ve yama betikleri
- `docs/` — Teknik belgeler ve yapılacaklar (`10_m535_stok_mimari_bulgulari.md`)
- `scratchpad/` — Geçici test/önizleme çıktıları

### Devir notu (16 Aralik 2026) — grafik motoru ilk adim

- SD testi OK: CarPlay otomatik baslatma + dokunma 1:1 calisiyor (derlenen binary sha `eac00597...`).
- Yazildi, DERLENMEDI: `tools/tm535/ui/gen_assets.py` + `tm535.c` icinde Ana ekran (turuncu gece, kartlar/dugmeler/saat/logo, dokunma, kare-flush logu).
- ENGEL: bu makinede Python/Pillow/rsvg-convert/ImageMagick yok -> `ui_assets.h` uretilemedi. Cozum: Pillow+fontTools kurulumu (WSL Ubuntu apt/pip veya Windows Python) + ikon icin rsvg-convert veya ImageMagick; sonra jenerator, sonra "derle".
- Acik soru: Parlaklik penceresi ("sonrasinda..." yarim kalan cumle).

### Parlaklık davranışı (M669_new `rootfs/extres/tm/tmapp.c` referansı; M535'e uygulanacak, ilk deneme DEĞİL)

- Kullanıcı kararı: M535 parlaklık düğmesi/penceresi M669_new gibi çalışır.
- M669 davranışı: düğmeye her dokunuş parlaklığı **+10** artırır, 100'den sonra **10'a sarar** (`g_brightness_val`, 10..100); anında `AwSystemClient::SetBrightnessLevel(client, true, v)` (dlsym) ile uygulanır.
- Dokunuşta `hy_banner` tarzı küçük bildirim/çubuk "PARLAKLIK" + seviye gösterilir, ~3 sn sonra kendiliğinden kapanır (`g_overlay_bar_timer`); sürükleme yok (M669'daki `navi_bar_apply_x` sürükleme çubuğu M535 kararında YOK).
- Gece modu: ayrı `g_night_bri`; gece penceresinde (`night_window_now()`) o değer uygulanır, ayrıca ayarlardan (f_night) seçilebilir.
- M535'te doğrulanacak: parlaklık API'si (stokta `application` hangi arayüzü kullanıyor: AwSystemClient/libuapi veya backlight sysfs/PWM) — `extracted/rootfs*` ikili incelemesiyle.
