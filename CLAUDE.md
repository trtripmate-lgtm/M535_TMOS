# M535 / Ride Play Basic V3 — Proje Yasası (TMOS Migration)

Bu dosya her oturumda otomatik okunur. Ayrıntılar `docs/` altındadır; burada yalnızca kurallar ve yönlendirmeler var.
Referans TMOS mimarisi: `C:\Users\murat\Projects\M669_new` (tek süreçli `tmapp` / TMOS).

## Okuma sırası (yeni oturumda)
1. `docs/00_INDEKS.md` — **giriş noktası:** "Hızlı durum" (son imaj, donanım/bölüm haritası, bekleyenler) ve tüm belgelerin haritası.
2. `docs/YAPILACAKLAR.md` — açık konular ve TMOS geçiş fazları.

Oturum sonunda: yapılan işi en az `docs/00_INDEKS.md` "Hızlı durum" bölümüne yaz ki bir sonraki oturum tekrar aramak zorunda kalmasın.

## Ürün kapsamı (M535 / Ride Play Basic V3)
- **Hedef:** M669 (Ride Play Elite) üzerinde geliştirilen TMOS (`tmapp`) deneyimini daha basit donanımlı **Ride Play Basic V3 (M535)** cihazına taşımak.
- **Donanım farkları:**
  - Kamera (AHD/MIPI DVR), GPS ve yerleşik 433 MHz TPMS **yok**.
  - İleride TPMS eklenebilir: donanımda BLE TPMS (yazılımda `ble_search_open` izleri mevcut) veya harici 433 MHz modül eklenirse Elite (`M669_new`) ile ortak TPMS katmanı değerlendirilecek.
  - Ekran: **480×854** (dikey/döndürülmüş framebuffer `/dev/fb0`, `FBIOPAN_DISPLAY`).
  - Kablosuz: **AIC8800** (`aic8800_bsp.ko`, `aic8800_btlpm.ko`, `aic8800_fdrv.ko`).
  - Bağlantı yığını: `eyesee-mpp` + `libCarPlay.so` / `libandroidauto.so` / `libAirPlay.so` / `libgmirror.so` + `gocsdk`.
  - C kütüphanesi: **`ld-musl-armhf.so.1`** (`M669_new` ile aynı `musl-armhf` ABI; derleme WSL `Tmapp_test` `/home/murat/musl-arm` ile uyumlu).

## Taban ve sürüm
- **Stok taban:** `Firmwares/stock/full_img.upgrade` (`RidePlayBasicV3.zip` içinden, `16.777.277 B` = 16 MiB SPI NOR + 61 B son ek `503V5UI3_V3.0.480x854_BAL-R050C2S7002_mtc.TP2804.202610141750`, SHA256 `D61D723CCA56E17AC92ABE43938C2B06C3AA889A5A00EEAC49DC5679EB977372`).
- **Sürüm şeması:** `M535v<MAJOR>.<MINOR>.<NNN>` (veya `V3_<sürüm>`), çıktı: `Firmwares/M535v<sürüm>_TMOS.upgrade` (FAT32 `full_img.upgrade` formatı).
- **Masaüstü Aracı:** `C:\Users\murat\Projects\TMOS_Support_App\` (`manifest/models.json` → `"v3"`, `mode: fat32_file`, `target_name: full_img.upgrade`).

## Derleme ve güvenlik kuralları
- Derleme yalnızca WSL **`Tmapp_test`** dağıtımında (musl araç zinciri: `/home/murat/musl-arm`).
- **Üretim Güvenliği & Anti-RE (`TM_PROD=1` + `TM_ACT_REQUIRED=1`):** Üretim imajlarında sembol gizleme (`strip -s`, `--dynamic-list`), ADB/UART kabuk kapatma ve `TMOTA02` şifreli OTA kuralları `M669_new` ile uyumlu tutulur.
- **Kullanıcı istemeden imaj üretme.** Önce kaynak/tasarım değişikliğini anlat, onay al, sonra derle.
- **Arayüz standardı:** `M669_new` hibrit tema (`tm_hybrid_assets.h`, gece/gündüz + renk paletleri, Türkçe karakterli fontlar) 480×854 (854×480) çözünürlüğe uyarlanır.

## Kanıt ve dosya kuralları
- Bilinmeyen bir donanım/yazılım davranışında tahmin yürütme; önce stok ikili (`extracted/rootfs1`, `extracted/rootfs2`), log veya cihaz testiyle doğrula.
- Geçici dosyalar proje köküne değil `scratchpad/` klasörüne yazılır.
- Kullanıcıya dosya yollarını tam olarak yaz; kısa ve doğrudan yanıt ver, onay gerektiren adımda net soru sor.

## Çalışma ortamı (kural)
- Her şey yerelde yapılır: kod, test, varlık üretimi, derleme (WSL `Tmapp_test`), SD kart `D:`. Bulutta işlem yapılmaz.
- Cevaplar kısa ve Türkçe. Kullanıcıya cihazda shell komutu çalıştırtılmaz (cihaz ekranı/log ile).
- Tasarım dosyaları `docs/tasarim/`. Oturum sonunda `docs/00_INDEKS.md` devir notu güncellenir.

