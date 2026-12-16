# M535 / Ride Play Basic V3 — TMOS Geçiş Yol Haritası

## Aşama 1: Tam TMOS Menü Yapısı ve Katmanları (SD Test Aşaması)
- [x] `tm535` spike: framebuffer (`fb0` CW döndürme), `sitronix_ts_i2c` 1:1 dokunma, `mpp_app` UDP 7080 + `/tmp/tui_msg`, CarPlay başlat/durdur + `auto_armed`.
- [x] Hibrit Tema Motoru: 12 TMOS renk paleti × Gece/Gündüz, 3 px çerçeve, A8 font/ikonlar (`ui_assets.h`), temel Ayarlar (`EKRAN`/`SÜRÜŞ`/`SİSTEM`), Parlaklık çubuğu (`cmd 64`), Mola Hatırlatıcısı (`M_BREAK_MODAL`), `/mnt/UDISK/tm_cfg` kalıcılığı.
- [ ] **Android Auto & Kablosuz Bağlantı:** AA başlatma/durdurma komut dizisini (`cmd` 56/50/40/51 veya AA karşılığı) cihaz loguyla doğrulayıp `H_AA` kartını çalışır hale getirmek.
- [ ] **Ayarlar Alt Sayfaları (M669 TMOS uyumlu):**
  - `EKRAN`: Gece Modu saat aralığı & gece parlaklığı alt sayfası, Kısayol Tuşu, TM Kokpit.
  - `SÜRÜŞ`: Mola Hatırlatıcı alt sayfası, Lastik Basıncı (BLE TPMS `mpp_msg_get_tire_pressure_data` veya opsiyonel 433 MHz).
  - `SİSTEM`: Dil seçimi (`TR`/`EN`), Tarih & Saat, Wi-Fi (AP durumu/şifre), Aktivasyon (`TM_ACT_REQUIRED=1`), Fabrika Ayarları, Güncelleme, SD Biçimlendir, Sistem Bilgisi.
- [ ] **Performans & Donanım:** G2D (`ioctl 0x55`) donanım döndürme + dirty-rect (flush süresini düşürmek), `/tmp/tui_msg` BT/arama olayları ve fiziksel tuş (`event0`/`event1`) eşlemesi.

## Aşama 2: Gömülü Hale Getirme (Kalıcı İmaj & Üretim Güvenliği)
- [ ] **`tools/repack_v3.py` (`usr.upgrade`):** `extracted/rootfs2` (`/usr`) içinden stok `application` + `res.disk` çıkarılıp yerine `tmapp` konur; SquashFS XZ (256K blok) + 61 bayt sürüm son eki ile `usr.upgrade` üretilir (bootloader/kernel'e dokunmaz, güvenli kalıcı test).
- [ ] **Üretim Güvenliği (`TM_PROD=1` + `TM_ACT_REQUIRED=1`):**
  - `tmapp` sembol temizleme (`strip -s`, `--dynamic-list`).
  - Test kapılarının kapatılması (`my_debug.sh`, `backdoor.sh`, `adbd`, `telnetd`, UART root shell).
- [ ] **Tam İmaj & OTA:** `full_img.upgrade` + `TMOTA02` şifreli OTA paketi ve `TMOS_Support_App` (`v3` manifesti) yayını.
