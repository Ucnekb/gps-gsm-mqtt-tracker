# Sorun giderme

| Belirti | Kontrol |
| --- | --- |
| LED sürekli hızlı yanıp sönüyor | `Config.local.h`, gerçek broker adresi, APN ve MQTT tampon ayırma sonucu. Yer tutucu host ile bağlantı denenmez. |
| Modem bulunmuyor | Ayrı modem gücü, ortak GND, TX/RX yönü, baud hızı, RST/PWRKEY ayrımı ve modem açık durumu. |
| Şebeke kaydı zaman aşımına uğruyor | SIM PIN kilidini kapatın; anten, SIM veri paketi, 2G desteği ve kapsama alanını kontrol edin. |
| GPRS açılamıyor | Operatörün APN/kullanıcı/parolasını doğrulayın; modem gücünü yük altında kontrol edin. |
| MQTT bağlanmıyor | Host <=39 karakter, DNS, port, kullanıcı/parola, broker ACL ve dış ağdan erişim. `localhost` modemden bilgisayarınıza işaret etmez. |
| `online` var, konum yok | Açık gökyüzünde GPS fix bekleyin; RMC/GGA, GPS baud hızı ve TX→RX bağlantısını kontrol edin. Eski veya geçersiz fix yayınlanmaz. |
| Yükseklik/hız `null` | İlgili NMEA alanı henüz geçerli/taze değildir. RMC hız, GGA yükseklik içerir. |
| LED komutu çalışmıyor | Cihaz kimliği ve `trackers/ID/led/set` konusunu doğrulayın; küçük harfle tam `on`/`off` gönderin. Boşluk/satır sonu eklemeyin. |
| Uno yükleme hatası | GPS TX–D0 kablosunu çıkarıp yükleyin. Yeniden çalıştırmadan önce bağlantıyı geri kurun ve USB UART TX hattını izole edin. |
| Uno arada reset oluyor/veri kaçırıyor | Güç, SRAM, SoftwareSerial ve USB UART çakışmasını inceleyin. Uno çok sınırlı SRAM'e sahiptir; Mega ile deneyin. |
| Kesinti sonrası `offline` gecikiyor | Broker'ın MQTT keepalive/bağlantı kaybı algılama süresini bekleyin; anlık durum garantisi yoktur. |

Mega seri monitör 115200 baud'dur. Uno'da `Serial` GPS'e ayrıldığı için uygulama logları kapalıdır. Üçüncü taraf kütüphane debug çıktısını Uno'da etkinleştirmeyin.

Modem çağrıları sırasında seri tampon dolabilir. Bu proje kayıpsız GNSS kayıt cihazı değildir. Fiziksel sistemde kararlı güç, uygun seri portlar ve [donanım doğrulama listesi](VALIDATION.md) ile test yapın.
