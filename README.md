# ❄️ TermoNFC

### IoT Tabanlı Çok Noktalı Soğuk Zincir İzleme ve Uyarı Sistemi

Eczane ilaç buzdolapları, aşı dolapları ve restoran soğuk depoları için geliştirilmiş, **internet üzerinden izlenebilen ve kontrol edilebilen** düşük maliyetli bir sıcaklık takip sistemi.

> Sakarya Üniversitesi · BSM 313 Nesnelerin İnterneti dönem projesi · Aralık 2026

![Node-RED paneli](docs/gorseller/dashboard-normal.png)

## Öne çıkan özellikler

- 🌡️ **3 noktada sürekli ölçüm:** ESP32 ile soğutucu dolap ve depo/raf, NodeMCU ile ortam ve uyarı paneli
- ☁️ **Güvenli bulut haberleşmesi:** EMQX Cloud üzerinde MQTT, TLS (8883) ve kullanıcı/şifre ile kimlik doğrulama
- 📊 **Canlı web paneli:** Node-RED Dashboard ile göstergeler, son 1 saatlik grafik ve durum bilgisi
- 🎛️ **Uzaktan kontrol:** Eşik değerleri panelden değiştirilir, kartlar yeni eşiği kod yeniden yüklenmeden anında alır
- 🚨 **Anlık bildirim:** ALARM durumuna geçişte Telegram grubuna mesaj gider, alarm uzaktan susturulabilir
- 📱 **NFC ile saha kontrolü:** Etikete telefonu dokundurunca bölümün anlık ve geçmiş verisi açılır, kontrol kaydı Telegram'a düşer
- 💡 **Yerel LED uyarısı:** İnternet kesilse bile her düğüm durumunu LED'lerle gösterir

## Sistem mimarisi

![Bileşen diyagramı](docs/uml/component.png)

| Katman | Bileşen |
|---|---|
| Algılama | 2 × ESP32 (dolap, depo) + 1 × NodeMCU (panel), LM35 sensörler, LED'ler |
| Ağ ve bulut | EMQX Cloud Serverless (MQTT broker, TLS) |
| Uygulama | Node-RED: dashboard, kural motoru, `/kontrol` HTTP uç noktası |
| Kullanıcı | Web paneli, Telegram Bot API, NFC etiketler |

### MQTT konuları

| Konu | Yön | İçerik |
|---|---|---|
| `sau-sz-ekip7/soguk/<düğüm>/sicaklik` | Kart → Bulut | 5 saniyede bir sıcaklık (°C) |
| `sau-sz-ekip7/soguk/<düğüm>/durum` | Kart → Bulut | `NORMAL` / `UYARI` / `ALARM`, sadece değişince, retained |
| `sau-sz-ekip7/soguk/<düğüm>/esik` | Bulut → Kart | `"min,max"`, retained |

`<düğüm>` değerleri: `dolap`, `depo`, `panel`

### Durum mantığı

- Sıcaklık eşik aralığının dışındaysa → **ALARM**
- Sınırlardan birine 1 °C'den yakınsa → **UYARI**
- Diğer durumlarda → **NORMAL**

Durum sadece değiştiğinde yayınlanır. Telegram mesajı sadece ALARM'a geçiş anında gider, böylece gereksiz bildirim oluşmaz.

## Donanım

| Düğüm | Kart | LM35 | LED'ler (220 Ω) |
|---|---|---|---|
| Soğutucu dolap | ESP32 | 5V, GPIO34, GND | GPIO25, GPIO26, GPIO27 |
| Depo / raf | ESP32 | 5V, GPIO34, GND | GPIO25, GPIO26, GPIO27 |
| Uyarı paneli | NodeMCU v3 | VIN, A0, GND | D1/D2 dolap, D5/D6 depo, D7 ortam |

| ESP32 düğümü | NodeMCU uyarı paneli |
|---|---|
| ![ESP32 devresi](docs/gorseller/devre-esp32-dolap-depo.jpg) | ![NodeMCU devresi](docs/gorseller/devre-nodemcu-panel.jpg) |

### Maket

![Maket](docs/gorseller/maket.jpg)

## Ekran görüntüleri

**Alarm anı:** Depo sıcaklığı eşiğin altına düştüğünde

![Alarm](docs/gorseller/dashboard-alarm.png)

**Telegram bildirimleri ve NFC kontrol kayıtları**

![Telegram](docs/gorseller/telegram-mesajlar.png)

**NFC etiketleri okutulunca telefonda açılan sayfalar**

![NFC](docs/gorseller/nfc-sayfalar.jpg)

**Node-RED akışı**

![Node-RED akışı](docs/gorseller/nodered-akis.png)

## UML diyagramları

| Kullanım durumu | Aktivite |
|---|---|
| ![Use case](docs/uml/usecase.png) | ![Aktivite](docs/uml/activity.png) |

**Sıralama diyagramı:** ölçüm, alarm ve uzaktan kontrol

![Sequence](docs/uml/sequence.png)

## Kurulum

1. **Arduino IDE** üzerine kart paketlerini kurun: `esp32` (Espressif) ve `esp8266` (ESP8266 Community).
2. Kütüphane Yöneticisi'nden **PubSubClient**'ı kurun.
3. `kod/esp32_dolap_depo/esp32_dolap_depo.ino` dosyasında WiFi ve MQTT bilgilerini doldurun.
   - Dolap kartı için `#define DUGUM "dolap"`, depo kartı için `#define DUGUM "depo"` yapıp yükleyin.
4. `kod/nodemcu_panel/nodemcu_panel.ino` dosyasını NodeMCU'ya yükleyin.
5. Node-RED'e `node-red-dashboard` eklentisini kurun ve akışı yapılandırın: MQTT girişleri, panel, eşik gönderimi, Telegram ve `/kontrol` uç noktası.
6. NFC etiketlerine `http://<sunucu-ip>:1880/kontrol?nokta=dolap|depo|panel` adreslerini yazın.

> 🔒 Kodlardaki WiFi, MQTT kullanıcı/şifre ve broker adresi bilgileri güvenlik nedeniyle gizlenmiştir.

## LM35 hakkında not

Testlerde elimizdeki LM35 sensörlerinin gerçekçi olmayan değerler okuduğu görüldü (oda sıcaklığında 1–4 °C ya da 300 °C üzeri). Sistemin geri kalanını gösterebilmek için yazılıma açıkça belirtilmiş bir **senaryo dönüşümü** eklendi. Bu dönüşüm ham okumadaki değişimi gerçekçi bir sıcaklık aralığına eşler. Panelde görülen değerler bu nedenle temsili değerlerdir. Ayrıntılar raporun 6.1 bölümünde. Gerçek kullanımda sağlam bir LM35 ya da DS18B20 ile bu dönüşüm kaldırılmalıdır.

## İş modeli ve büyük veri

- Business Model Canvas: hedef kitle eczaneler, aile sağlığı merkezleri, restoran ve oteller (ayrıntılar raporda)
- Büyük veri altyapısı önerisi: EMQX kümesi → Apache Kafka → Spark Streaming / InfluxDB → veri gölü (S3 + Parquet) → Spark MLlib → Grafana. Ayrıntılar raporun 9. bölümünde.

![BMC](docs/gorseller/bmc.png)

## Maliyet

| Kalem | Adet | Toplam (TL) |
|---|---|---|
| ESP32 düğüm seti (kart, LM35, LED, direnç, breadboard, jumper, NFC) | 2 | 1.000 |
| NodeMCU düğüm seti | 1 | 300 |
| Maket malzemesi (köpük kutu, buz aküsü) | 1 | 350 |
| EMQX Cloud, Node-RED, Telegram Bot API | – | 0 |
| **Toplam** | | **1.650** |

## Dokümanlar

- 📄 [Proje raporu (PDF)](docs/soguk-zincir-proje-raporu.pdf)
