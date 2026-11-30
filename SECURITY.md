# MQTT erişim ve taşıma sınırları

Bu sürüm `Adafruit_FONA` TCP taşıması kullanır ve TLS/sertifika doğrulaması uygulamaz. MQTT kullanıcı adı/parolası erişim kontrolüne yardımcı olur, iletişimi şifrelemez. Portu 8883'e değiştirmek bu davranışı değiştirmez.

- Kontrol ettiğiniz bir broker ve her cihaz için ayrı kimlik kullanın.
- Broker ACL'lerini yalnızca ilgili `trackers/ID/` konularına sınırlandırın; anonim yazmayı kapatın.
- Gerçek saha kullanımı için doğrulanmış TLS taşıması veya özel APN/VPN gibi uygun altyapı tasarlayın. Yalnızca broker önüne TLS proxy koymak modem–proxy arasındaki açık TCP hattını korumaz.
- `Config.local.h` derleme girdisidir ve Git'e eklenmez. Parola, APN hesabı veya gerçek takip konumlarını issue, ekran görüntüsü ve örnek dosyalarda paylaşmayın. `.hex` çıktıları da derlenmiş ayarları içerir.
- LED komutları yalnızca küçük harfle tam `on`/`off` kabul eder; bu çıkışı bir güvenlik veya acil durdurma mekanizması olarak kullanmayın.

Hassas bir bulgu için public issue içine kimlik bilgisi veya gerçek konum koymayın. Önce tekrar üretimi sahte/test verileriyle sadeleştirin ve ilgili sırrı iptal edin.
