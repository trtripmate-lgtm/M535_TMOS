# tm535 - M535 minimal TMOS spike (TEST)

Stok `application` yerine calisir. mpp_app + gocsdk stoktan aynen kalir.

## Ne yapar
- Acilista motoru beklemeden ilk kareyi cizer (log: FIRST_FRAME), sonra mpp_app'i baslatir.
- 854x480 tuvali fb0'a (480x854 portre) yazilimla cevirir.
- Sitronix dokunmatigi okur, ham ve donusturulmus koordinati ekrana ve loga yazar.
- CARPLAY dugmesi: komut 56,50,40,51 gonderir; CarPlay'de ekran seffaf, sag ustte EXIT.
- CarPlay icinde dokunmalar komut 53 ile motora iletilir.

## Test bayraklari (SD:/tm535/ icine bos dosya, sadece test)
ROT_CCW (ekran yonu ters), TS_SWAP, TS_FLIPX, TS_FLIPY (dokunmatik)

## Log
SD:/tm535/tm535.log  (FIRST_FRAME, ENGINE hazir, TOUCH araligi, TS ..., STAT ..., TUI event)

## UI (ana ekran, turuncu gece) — DERLENDİ (`8A365FC0...`, 16.12.2026)
- `ui/gen_assets.py` -> `ui/ui_assets.h` (font A8 glif + ikon A8 + logo). Gerekli: Pillow, fontTools, rsvg-convert veya ImageMagick.
  `python3 tools/tm535/ui/gen_assets.py C:\Users\murat\Projects\M669_new\tools\hibrit tools/tm535/ui/ui_assets.h`
- `ui_assets.h` yoksa `tm535.c` derlenmez (build.sh once uretici calismali).
- Loga her kare: `FRAME mode= draw= flush= ms`; ekranda sol altta draw/flush suresi. Dokunma: `HOME tap <id>`.
