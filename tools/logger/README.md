# M535 logger (SD kartla stok yazılımı dinleme)

Amaç: Stok `application` + `mpp_app` + `gocsdk` çalışırken aralarındaki komutları, ses/BT/dokunmatik/GPIO çağrılarını kaydetmek. Sonra bu kayıtlardan tmapp'in motoru (CarPlay/AA) nasıl süreceğini çıkarırız. **Flash'a yazılmaz.** Kartı çıkarınca cihaz stok davranışına döner.

## Dosyalar
- `tmlog.c` – LD_PRELOAD logger (yalnızca `application`, `mpp_app`, `gocsdk` süreçlerini loglar)
- `my_debug.sh` – SD kökünde durur; stok UI'yi logger ile başlatır, bilgi toplar, flash yedeği alır
- `build.sh` – WSL `Tmapp_test` içinde derler, `sd/` klasörünü üretir (**"derle" denmeden çalıştırılmaz**)

## Kullanım
1. WSL: `cd /mnt/c/Users/murat/Projects/M535_TMOS && sh tools/logger/build.sh`
2. `tools/logger/sd/` içindekini SD kartın **köküne** kopyala (`my_debug.sh` + `tmlog\tmlog.so`).
3. Kartı cihaza tak, cihazı aç. UI normal açılır (logger arkada çalışır).
4. **İlk açılışta cihazı en az 3 dk açık bırak** (60. sn'de ikinci bilgi turu, 90. sn'de flash yedeği; `tmlog\flash\DONE` oluşur).
5. Aşağıdaki senaryoyu uygula. Kronometre başlat, her adımın dakikasını not et.
6. Cihazı kapat, kartı PC'ye tak, `tmlog\` klasörünü `M535_TMOS\scratchpad\log01\` altına kopyala.
7. Geri almak için: kartta `my_debug.sh` dosyasını sil/yeniden adlandır, ya da kartı çıkar.
   Logger'sız denemek için kartta `tmlog\NOPRELOAD` adlı boş dosya oluştur.

## Test senaryosu (adımlar arası ~15 sn bekle, dakikayı not et)
1. Ana ekran: dört köşeye sırayla dokun, ortaya dokun.
2. Ayarlar: parlaklık ve ses seviyesini değiştir (en düşük/en yüksek), geri al.
3. iPhone ile CarPlay bağla; müzik çal 20 sn, navigasyon aç 20 sn, ekrana dokun/kaydır.
4. Arama yap, cevapla, kapat.
5. CarPlay'den ana ekrana çık, tekrar gir.
6. Android Auto için 3-5'i tekrarla.
7. Varsa uzaktan kumanda / fiziksel tuşların hepsine bas.
8. BT'den telefon eşle, çağrı al.

## Dikkat
- Loglar telefon adı, SSID gibi veri içerebilir; paylaşma. "pass/psk/pwd/key=" geçen satırlar gizlenir, 7+ haneli rakamlar BT/komut satırlarında maskelenir.
- Süreç başına log üst sınırı ~6 MB; kart dolmaz. Kameralı donanımda kayıt başlarsa kartı yine de boş tut.
- Müşteri imajına **girmez**: `my_debug.sh` kapısı üretimde kapatılacak.
