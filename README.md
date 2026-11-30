# GPS · GSM · MQTT Tracker

![GPS, GSM ve MQTT veri akışını gösteren proje kapağı](docs/images/overview.png)

[![Firmware and tests](https://github.com/Ucnekb/gps-gsm-mqtt-tracker/actions/workflows/ci.yml/badge.svg)](https://github.com/Ucnekb/gps-gsm-mqtt-tracker/actions/workflows/ci.yml)
![Arduino Uno ve Mega](https://img.shields.io/badge/Arduino-Uno%20%7C%20Mega-00878F)
![Lisans MIT](https://img.shields.io/badge/license-MIT-67E8C4)

GPS konumunu GSM/GPRS üzerinden MQTT broker'a gönderen, MQTT komutlarıyla dahili LED'i kontrol eden Arduino firmware projesi. Eski `sketch_oct14a` çalışmasının tamamlanmış ve belgelenmiş sürümüdür.

**Doğrulama sınırı:** Uno ve Mega için derleme ve bilgisayarda çalışan C++ testleri yapılmıştır. Fiziksel kart, SIM, GPS veya canlı GSM bağlantısıyla saha testi yapılmamıştır. Aşağıdaki görseller açıklayıcı şemalardır; gerçek donanım fotoğrafı değildir.

## Neler var?

- Cihaza özel MQTT konuları ve kullanıcı adı/parola desteği.
- Varsayılan 10 saniyelik yayın; geçerli ve en fazla 5 saniyelik konum denetimi.
- Geçersiz/eski konumu atlama; geçersiz hız ve yükseklik için JSON `null`.
- Ağ kaybında 2 → 4 → 8 → 16 → 32 → 60 saniye yeniden deneme.
- 90 saniyelik şebeke kayıt süresi sınırı; ana döngüde sonsuz bağlantı beklemesi yok.
- Retained `online`/`offline` durumu, MQTT Last Will ve LED durum geri bildirimi.
- Sabit boyutlu uygulama tamponları, taşma kontrollü JSON ve `millis()` taşmasına dayanıklı zamanlama.
- İki kart için CI derlemesi, C++ testleri, bağlantı şemaları ve donanım doğrulama listesi.

> Modem kütüphanesindeki AT/TCP çağrıları senkrondur ve saniyeler sürebilir. Uygulamanın durum makinesi, tüm sistemi kesintisiz veya gerçek zamanlı yapmaz. Bağlantı kurulunca yeniden taze GPS konumu beklenir.

## Donanım

| Bileşen | Açıklama |
| --- | --- |
| Arduino Mega 2560 | Önerilen hedef; GPS, modem ve USB için ayrı UART ve daha fazla SRAM |
| Arduino Uno R3 | Uyumluluk hedefi; aşağıdaki UART ve bellek sınırlamalarını okuyun |
| FONA uyumlu SIM800/808 GSM/GPRS kartı | `Adafruit FONA Library` ile çalışan AT arayüzü; entegre GPS yerine harici GPS kullanılır |
| Harici NMEA GPS | Varsayılan 9600 baud; RMC/GGA cümleleri etkin olmalı |
| SIM + GSM anteni | Operatörde etkin 2G/GPRS ve veri paketi gerekir; bölgenizdeki desteği operatörden doğrulayın |
| Modeme uygun ayrı güç kaynağı | Kart üreticisinin voltaj, akım ve pil gereksinimlerine uyun |

**Güç/lojik:** Adafruit FONA'nın `Vio` pini lojik referansıdır; modem beslemesi değildir. FONA için üreticinin önerdiği LiPo bağlantısını kullanın; Arduino'nun 5 V/3.3 V çıkışından modem beslemeyin. Bare SIM800L, FONA breakout ve Kapadokya shield'ın güç/lojik pinleri aynı kabul edilemez. GPS VCC'yi kendi modülünün veri sayfasına göre bağlayın. Tüm kartların GND bağlantısı ortak olmalıdır. [FONA pinleri ve güç bilgisi](https://learn.adafruit.com/adafruit-fona-mini-gsm-gprs-cellular-phone-module/pinouts).

## Bağlantı şeması

![Mega ve Uno için UART, reset ve ortak toprak bağlantıları](docs/images/wiring.png)

| Sinyal | Mega 2560 | Uno R3 |
| --- | --- | --- |
| GPS TX → Arduino RX | D19 / `Serial1 RX` | D0 / `Serial RX` |
| GPS RX | Bağlantı gerekmez | Bağlantı gerekmez |
| Modem TX → Arduino RX | D17 / `Serial2 RX` | D10 / SoftwareSerial RX |
| Modem RX ← Arduino TX | D16 / `Serial2 TX` | D11 / SoftwareSerial TX |
| Modem RST | D4 | D4 |
| LED | Dahili D13 | Dahili D13 |
| GND | Tüm GND'ler ortak | Tüm GND'ler ortak |
| USB seri konsol | 115200 baud | GPS ile paylaşıldığı için uygulama logları kapalı |

**Uno:** Kod yüklerken GPS TX–D0 kablosunu çıkarın. Çalıştırırken USB seri dönüştürücünün TX hattı da D0'ı sürebilir; güvenilir kurulumda USB UART TX hattını izole edin veya kartı USB veri bağlantısı olmadan besleyin. Serial Monitor'dan veri göndermeyin. SoftwareSerial, GPS alımında karakter kaybına neden olabilir; kütüphane sağlama toplamı ve konum yaşı kontrolü bozuk/eski verilerin yayınlanmasını engeller, kayıpsız alım sağlamaz. Yeni kurulum için Mega önerilir.

Shield kullanıyorsanız sabit UART pinlerini/jumper ayarlarını bu tabloya uygun yönlendirin. RST ile PWRKEY aynı pin değildir. Modem önceden açık, anten takılı ve SIM PIN kilidi kapalı olmalıdır; otomatik SIM PIN denemesi veya PWRKEY kontrolü uygulanmaz.

## Hızlı kurulum

### Arduino IDE

1. Depoyu indirin ve `firmware/GpsGsmTracker/GpsGsmTracker.ino` dosyasını açın.
2. Boards Manager'dan **Arduino AVR Boards 1.8.6** kurun.
3. Library Manager'dan aşağıdaki sürümleri kurun:

   | Kütüphane | Sürüm |
   | --- | --- |
   | Adafruit FONA Library | 1.3.13 |
   | PubSubClient | 2.8 |
   | TinyGPSPlus | 1.0.3 |

4. Aynı klasördeki `Config.example.h` dosyasını `Config.local.h` adıyla kopyalayın.
5. APN, broker adresi ve hesap bilgilerinizi yerel dosyaya yazın:

   ```cpp
   #define TRACKER_DEVICE_ID 741UL
   #define TRACKER_APN "internet"  // Operatörünüzün APN değeri
   #define TRACKER_MQTT_HOST "mqtt.example.invalid"  // Kendi broker adresinizle değiştirin
   #define TRACKER_MQTT_PORT 1883
   #define TRACKER_MQTT_USER ""
   #define TRACKER_MQTT_PASSWORD ""
   ```

6. Kart ve portu seçip derleyin/yükleyin. Mega'da seri monitörü 115200 baud açın.
7. GPS'i açık gökyüzü görecek konuma yerleştirip ilk fix'i bekleyin.

`mqtt.example.invalid` bir yer tutucudur: değiştirilmeden firmware ağa bağlanmaz, LED 250 ms aralıklarla yanıp söner. `Config.local.h` Git tarafından dışlanır. Broker'a internetteki rastgele bir public sunucuyu yazmayın; erişimini kontrol ettiğiniz bir broker kullanın. GSM modemi bilgisayardaki `localhost` adresine erişemez.

### Tekrarlanabilir komut satırı derlemesi

Python 3.9+ ve [Arduino CLI](https://arduino.github.io/arduino-cli/) gerekir. Arduino IDE'nin Windows kurulumundaki CLI da otomatik bulunur; gerekirse `ARDUINO_CLI` ortam değişkenini tanımlayın.

```sh
git clone https://github.com/Ucnekb/gps-gsm-mqtt-tracker.git
cd gps-gsm-mqtt-tracker
python scripts/build.py --install
python scripts/test.py
python scripts/check_docs.py
```

Araç zinciri ve bağımlılıklar proje içindeki `.build/` klasörüne kurulur; mevcut Arduino kütüphanelerinizi değiştirmez. Sonraki derlemelerde `--install` gerekmez. `scripts/test.py` için g++, clang++ veya Windows'ta Visual Studio C++ araçları gerekir.

Derlenen `.hex` ve `.elf` dosyaları `.build/bin/uno/` ve `.build/bin/mega2560/` altındadır. CI çıktıları **Actions → Firmware and tests → Artifacts** bölümünden indirilir. Public örnek ayarlarla derlenen dosyaların broker ayarı yapılmamıştır; gerçek kullanımda `Config.local.h` ile yeniden derleyin.

## MQTT sözleşmesi

`741` örnek cihaz kimliğidir. Her cihaz için farklı kimlik kullanın; aynı kimlik aynı MQTT client ID ve konulara yol açar.

| Konu | Yön | QoS / retained | İçerik |
| --- | --- | --- | --- |
| `trackers/741/location` | Cihaz → broker | 0 / hayır | Konum JSON'u |
| `trackers/741/led/set` | Broker → cihaz | Abonelik 1 | Tam olarak `on` veya `off` |
| `trackers/741/led/state` | Cihaz → broker | 0 / evet | Uygulanan `on` / `off` durumu |
| `trackers/741/status` | Cihaz → broker | Online 0; Last Will 1 / evet | `online` / `offline` |

Örnek veri (dokümantasyon içindir):

```json
{"deviceID":741,"latitude":48.117300,"longitude":11.516667,"altitude":545.40,"speed":41.48,"fixAgeMs":20}
```

Enlem/boylam derece, yükseklik metre, hız km/sa, `fixAgeMs` alıcıdaki son geçerli konumun yaşıdır. GPS UTC zamanı veya ölçümün buluta varış zamanı değildir. Geçersiz yükseklik/hız `null` olur. Konum yoksa mesaj üretilmez; cihazın `online` olması GPS fix'i olduğu anlamına gelmez.

```sh
# Kendi broker/kimlik bilgilerinizi kullanın.
mosquitto_sub -h BROKER -u USER -P PASSWORD -t 'trackers/741/#' -v
mosquitto_pub -h BROKER -u USER -P PASSWORD -t 'trackers/741/led/set' -m on -q 1
mosquitto_pub -h BROKER -u USER -P PASSWORD -t 'trackers/741/led/set' -m off -q 1
```

Komutları `-r` ile retained göndermeyin; aksi halde broker eski komutu yeniden bağlanmada tekrar iletebilir. LED durumu fiziksel kart resetinde `off` başlar. QoS 0 konum yayını broker onayı, yeniden teslim veya kesintide kayıt garantisi vermez; yerel konum kuyruğu yoktur. Last Will'in görünmesi broker'ın bağlantı kaybını algılamasına bağlıdır.

## Bağlantı yaşam döngüsü

![Modem başlatma, kayıt, GPRS, MQTT, çevrimiçi ve geri çekilme durumları](docs/images/lifecycle.png)

Başlangıçta modem sıfırlanır; yerel veya roaming şebeke kaydı kabul edilir. GPRS ve MQTT kurulduğunda LED komut aboneliği tekrar oluşturulur. Başarısızlıkta TCP kapatılır, kademeli bekleme başlar ve modem yeniden başlatılır. Bağlantı sonrası eski GPS örneği atılır; yeni bir geçerli konum beklenir.

## Doğrulama ve sınırlamalar

`tests/` içinde zaman taşması, yeniden deneme tavanı, ilk/eski/geçersiz fix, negatif/0 koordinatlar, JSON tampon sınırları, eksik alanlar, komut uzunlukları ve FONA Client adaptörünün okuma/yazma davranışı test edilir. Testler gerçek AT yanıtlarını veya operatör şebekesini taklit eden tam bir modem simülasyonu değildir.

- [Test kapsamı, bellek ölçümleri ve fiziksel doğrulama listesi](docs/VALIDATION.md)
- [Sorun giderme](docs/TROUBLESHOOTING.md)
- [MQTT ve erişim sınırları](SECURITY.md)

**Bu taşıma TLS uygulamaz.** Kullanıcı adı, parola ve konumlar TCP üzerinde şifrelenmez; yalnızca portu 8883 yapmak TLS eklemez. Kullanımı kontrollü bir demo/özel ağ ile sınırlayın; gerçek dağıtım için doğrulanmış TLS taşıması veya operatör özel APN/VPN altyapısı gerekir. Varsayılan örnekler gerçek broker, parola veya özel konum içermez.

## Dizinler

```text
firmware/GpsGsmTracker/  Arduino sketch, yapılandırma, saf C++ çekirdek, TCP adaptörü
tests/                   C++ davranış testleri ve test doubles
scripts/                 Derleme, test ve belge doğrulama araçları
docs/images/             Düzenlenebilir SVG'ler ve README için PNG çıktıları
.github/workflows/       Uno/Mega derlemeleri ve testler
```

## Kaynaklar ve lisans

- [Adafruit FONA kaynak kodu](https://github.com/adafruit/Adafruit_FONA) ve [bağlantı kılavuzu](https://learn.adafruit.com/adafruit-fona-mini-gsm-gprs-cellular-phone-module/wiring)
- [PubSubClient 2.8 API](https://pubsubclient.knolleary.net/api)
- [TinyGPSPlus](https://github.com/mikalhart/TinyGPSPlus)
- [Arduino Mega resmi seri port eşlemesi](https://store.arduino.cc/products/arduino-mega-2560-rev3)

Proje kodu ve özgün şemalar [MIT](LICENSE) lisanslıdır. Bağımlılıklar kendi lisanslarıyla kullanılır; kaynakları bu depoya kopyalanmaz. Yazar: **Kubilay Karakaya**.
