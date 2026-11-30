# Doğrulama kaydı

Tarih: 1 Aralık 2026. Son sürüm için ayrıca GitHub Actions sonucunu kontrol edin.

## Yazılım kontrolleri

- `python scripts/test.py`: gerçek `TrackerCore.h` ve `FonaClient.h` kodu host C++ derleyicisinde test edilir. Donanım bağımlılıkları test doubles ile değiştirilir.
- `python scripts/build.py --install`: Arduino AVR Boards 1.8.6; FONA 1.3.13; PubSubClient 2.8; TinyGPSPlus 1.0.3. Hem Uno hem Mega derlenir.
- `python scripts/check_docs.py`: yerel Markdown bağlantıları, SVG ve PNG dosyaları doğrulanır.

Çekirdek testleri: `millis()` taşması, backoff tavanı/sıfırlama, NUL'suz ve hatalı LED komutları, sabit nokta biçimi, negatif değerler, ilk/geçersiz/eski konum, eksik hız/yükseklik, 0/0 koordinatı ve JSON tampon sınırı.

Taşıma testleri: hostname sınırı, IPv4 biçimi, AT sorgularını azaltan önbellek, `peek`/`read`/`flush`/`stop`, başarısız okuma ve parçalı/başarısız yazma.

NMEA testleri: sabitlenmiş gerçek TinyGPSPlus kütüphanesine sentetik RMC/GGA/GN cümleleri verilir. Sağlama toplamı hatası ve `V` (fix yok) durumunda eski konumun yaşının yenilenmediği, `isUpdated` bayrağının okununca temizlendiği ve güney/batı koordinatları doğrulanır.

## Bellek

Derleyicinin raporladığı statik SRAM, MQTT'nin çalışma anında ayırdığı **256 bayt heap** alanını ve stack kullanımını kapsamaz. Uno'nun SRAM'i sınırlıdır; ek özellik/uzun kimlik bilgisi bellek kullanımını artırabilir. Mega önerilen hedeftir. Aşağıdaki sayılar public örnek ayarlarla ölçülür; kendi ayarlarınızla yeniden derleyin.

| Kart | Flash | Statik SRAM | Toplam SRAM |
| --- | --- | --- | --- |
| Uno R3 | 22532 bayt | 1385 bayt | 2048 bayt |
| Mega 2560 | 23512 bayt | 1596 bayt | 8192 bayt |

Sabitlenmiş üçüncü taraf kütüphaneler ve Arduino çekirdeği `--warnings all` ile kendi kaynaklarında uyarı üretebilir. Çekirdek/adaptör host testleri uyarıları hata sayarak derlenir; gerçek GPS kütüphanesinin test derlemesinde üçüncü taraf uyarıları hata sayılmaz.

## Fiziksel test durumu

**Yapılmadı:** bağlı kart bulunamadı. Derleme başarısı modem/GPS uyumluluğu, güç kararlılığı, SRAM'in sahadaki üst sınırı veya gerçek şebeke davranışı kanıtı değildir. Bu işaretler gerçek ölçüm yapılana kadar boş kalmalıdır.

- [ ] Modem kartı/pin yönü/lojik seviye ve güç gereksinimleri üretici belgesiyle eşleştirildi.
- [ ] Güç açılışında modem/GPS başlıyor; Mega USB konsol çıktısı doğru.
- [ ] Yerel ve gerekiyorsa roaming SIM ile 2G/GPRS kaydı gerçekleşiyor.
- [ ] Broker ACL/kimlik bilgisi hatasında firmware yeniden deniyor.
- [ ] Açık havada RMC/GGA ile gerçek konum, hız, yükseklik ölçülüyor.
- [ ] GPS çıkarılınca yaş eşiğinden sonra konum yayını kesiliyor.
- [ ] Güç/şebeke/broker kesilip geri geldiğinde otomatik toparlanıyor.
- [ ] Yeniden bağlanmada yeni GPS fix'i bekleniyor.
- [ ] `on`/`off` komutları ve `led/state` geri bildirimi eşleşiyor.
- [ ] Last Will ile `offline`, yeniden bağlantıda `online` gözleniyor.
- [ ] Uno'da USB UART ayrımı ve uzun süreli SRAM/seri veri kararlılığı ölçülüyor.
- [ ] 24 saat çalışma, farklı konumlar ve kötü sinyal koşulları kaydediliyor.
