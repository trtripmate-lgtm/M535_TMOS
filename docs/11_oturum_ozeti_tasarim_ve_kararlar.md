# M535 TMOS — oturum özeti (tasarım kararları, kurallar, bulgular)
Bu dosya bulut sohbetinin yerel karşılığıdır. Yeni oturum önce `CLAUDE.md`, `docs/00_INDEKS.md`, sonra bunu okur.

## Hedef
Ride Play Basic V3 (M535) için yeni TMOS: tek süreç `tmapp`, referans `M669_new`. Ekran 5", UI 854x480 yatay (panel 480x854 dikey), kamera portu ve GPS yok. Son hedef: stok ROM'dan hiçbir şey kalmaz (M669 gibi kendi imajı, tek tmapp).

## Kullanıcı kuralları (bozma)
- "derle" denmeden derleme/imaj/binary YOK. Derleme sadece yerel WSL `Tmapp_test` (musl `/home/murat/musl-arm`). Her derleme için yeni "derle".
- Adım adım git; hedef onaylanmadan dosya/derleme yok. Stok servislere dokunan değişiklik tek değişken, tek derleme.
- Müşteri imajı: `TM_PROD=1`, `TM_ACT_REQUIRED=1`; ADB, UART shell, telnet, debug scriptleri, gereksiz log, kullanıcıya görünen config/tuning txt dosyaları gönderilmez (tm535 test bayrakları/logu sadece test).
- Cihazda (Trip Mate) kullanıcıya shell komutu çalıştırtma. PC'de PowerShell/WSL komutu olur.
- Her şey yerelde; bulutta işlem yok. Cevaplar kısa, Türkçe.
- Kamera: TMOS kameraya hazır, `TM_CAMERA=0`, menüde kamera yok.
- BT MAC çıktılara yazılmaz.
- Computer-use terminalleri sadece "click" katmanı; yazdırmaya çalışma.

## Tasarım kararları (`docs/tasarim/`)
- Temel: M669 Hibrit tema yapısı. 14 pano 854x480: Main (turuncu/cyan x gece/gündüz), Ayarlar (EKRAN x4 tema, SÜRÜŞ, SİSTEM), Mobil, CarPlay, Parlaklık.
- Renkler: gece zemin #05070A (radial #0B0F16→#030507), kart #1A202B→#0C1016 kenar #2B3341, yazı #FFF, soluk #9AA4B2, iyi #34C759, uyarı #FFB000. Gündüz zemin #E4E8EC, kart #FFF→#EEF1F5 kenar #C3CAD3, yazı #07090C. Turuncu gece #FF8C00 / gündüz #E57A00; cyan gece #00D7FF / gündüz #00809D. Fontlar: Barlow, Saira Condensed, Montserrat.
- Ana ekran: solda SD-yok/Wi-Fi/BT işaretleri, ortada saat, sağda logo + "Trip Mate"; iki kart (Apple CarPlay, Android Auto); altta yuvarlak düğmeler: parlaklık, gece/gündüz, mola halkası ("60 dk"), ayarlar.
- Ayarlar: solda sekmeler EKRAN / SÜRÜŞ / SİSTEM, sağda 196x120 karolar.
  - EKRAN: Tema Rengi, Menü Tipi (Sekmeli), Gece Modu ("20 - 07"), Kısayol Tuşu, TM Kokpit. (KAYIT sekmesi yok; kamera destekli ürünlerde eklenebilir.)
  - SÜRÜŞ: Mola Hatırlatıcı, Lastik Basıncı (TPMS destekli ürün).
  - SİSTEM: Dil, Tarih, Saat, Wi-Fi, Aktivasyon, Fabrika Ayarları, Güncelleme, Sistem Bilgisi, SD Biçimlendir.
- Parlaklık: sürükle-bırak YOK. Güneş düğmesi küçük pencere açar (PARLAKLIK %50, 10 dokunmalı blok), M669 `Hibrit_Bildirim` gibi. Kullanıcının bu konudaki mesajı "sonrasında" diye yarım kaldı; sorulacak.
- Logo geçici; önerilen gerçek: `M669_new/tools/hibrit/tm_mark.png` (onaylanmadı).
- Yeniden üretim: `python3 docs/tasarim/gen_tasarim.py` → `docs/tasarim/canvas/`. Arkadaşa gösterilen görsel: `docs/tasarim/M535_TMOS_ekranlar.png`. Bulut tuvali (artifact) artık gerekmez.

## Teknik bulgular
- Cihaz: sun8iw21 (V85x ailesi, tek Cortex-A7), ~120 MB RAM, Tina Linux 4.9.191, musl-armhf. Çekirdek öncesi ~2.9 sn (M669 ile aynı).
- fb0 480x854 dikey, çift tampon (yres_virtual 1708), 32 bpp. Spike yazılımla CW döndürüyor (flush 16 ms). İlk kare 22 ms, motor ~2.1 sn.
- Stok çizim: ION tampon (CPU çizim 854x480) → fb0 ioctl 0x4630 + G2D ioctl 0x55 (döndür+kopya, değişen dikdörtgen) → FBIOPAN_DISPLAY (yoffset 0/854). Bizde G2D + dirty-rect ile flush düşürülebilir.
- Mimari: `mpp_app` + `gocsdk` stok kalıyor; tmapp ↔ mpp_app UDP JSON 127.0.0.1:7080 (komut başına yeni soket), olaylar unix `/tmp/tui_msg`.
- CarPlay: cmd 56 → 50{value 3} → 40{x0,y0,win_w854,win_h480,img_w864,img_h480} → 51; çıkış 52{ret 2}; dokunma `{"cmd":53,"ret":2,"st":1|2|0,"x","y"}`. Stok cmd 49'u ~300 ms'de sorgular; "2" olunca cmd 56 gönderir. Kaynağa otomatik başlatma eklendi.
- Dokunma: `sitronix_ts_i2c` ~2.86 sn'de event3. ABS aralığı dikey bildiriliyor ama değerler yatay UI koordinatı → 1:1 eşleme eklendi. gpadc anahtar aygıtları log'u dolduruyordu → filtrelendi.
- Güncelleme: `/bin/upgrade` (`full_img.upgrade`, `usr.upgrade`, `bootlogo.jpg` SD'den), imza kontrolü yok.
- Varlık hattı (M669): `tools/hibrit/gen_hybrid_assets.py` (PIL+fontTools, `rsvg-convert` gerekir). Bu makinede `rsvg-convert` yok; ImageMagick `convert` ile SVG path ikonları doğru çiziliyor (test edildi). Font/ikon boyutları M535'e göre küçülür (Saira ~28–46, Barlow ~22–40).

## Durum
- `tools/tm535/sd/tm535/tm535` (`67.064 B`, SHA256 `EAC005970A7FE969AAADDAE18CA9E7DC1F9C085FD3F510EE5C96FF7C1F554A7A`, `15.12.2026 16:31`) **DERLENDİ** ve `D:\tm535\tm535` üzerine kopyalandı. Dokunma 1:1 + gpadc log filtresi + CarPlay otomatik başlatma içerir; **cihaz testi bekleniyor**. Test: telefon bağlıyken ~15 sn'de CarPlay kendiliğinden başlamalı; ÇIKIŞ menüye dönmeli; loglar `scratchpad/tm535log3`.
- Sıradaki: grafik motoru canlı test (`tools/tm535/ui/`: varlık üretici, M669 çizim ilkelleri, ana ekran, kare/flush zaman logu), sonra Ayarlar/Mobil/Parlaklık, G2D.
- Ertelenen: servis sırası (Wi-Fi+BT birlikte), SoC kesin modeli, Android Auto testi, TPMS stratejisi, `usr.upgrade` repack aracı, `scratchpad/log02/flash` yedeği.

## Komutlar (PowerShell)
Derle: `wsl -d Tmapp_test -- sh -c "cd /mnt/c/Users/murat/Projects/M535_TMOS && sh tools/tm535/build.sh"`
SD'ye: `Copy-Item -Recurse -Force C:\Users\murat\Projects\M535_TMOS\tools\tm535\sd\* D:\` ve `Remove-Item D:\tm535\tm535.log, D:\tm535\out.log -ErrorAction SilentlyContinue`
Log: `New-Item -ItemType Directory -Force C:\Users\murat\Projects\M535_TMOS\scratchpad\tm535log3 | Out-Null; Copy-Item D:\tm535\* C:\Users\murat\Projects\M535_TMOS\scratchpad\tm535log3\`
