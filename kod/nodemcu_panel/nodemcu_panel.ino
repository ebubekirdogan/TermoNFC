#define DUGUM "panel"

const char* WIFI_AD    = "WIFI_ADI";
const char* WIFI_SIFRE = "WIFI_SIFRESI";

const char* MQTT_HOST      = "xxxxxxxx.eu-central-1.emqxsl.com";
const char* MQTT_KULLANICI = "MQTT_KULLANICI";
const char* MQTT_SIFRE     = "MQTT_SIFRESI";

#define ONEK "sau-sz-ekip7"

float KALIBRASYON = 0.0;

#if defined(ESP32)
  #include <WiFi.h>
  const int LM35_PIN = 34;
#else
  #include <ESP8266WiFi.h>
  const int LM35_PIN = A0;
#endif
#include <WiFiClientSecure.h>
#include <PubSubClient.h>

#if defined(ESP32)
  const int LED_YESIL = 25, LED_SARI = 26, LED_KIRMIZI = 27;
#else
  const int P_DOLAP_Y = D1, P_DOLAP_K = D2;
  const int P_DEPO_Y  = D5, P_DEPO_K  = D6;
  const int P_ORTAM_K = D7;
#endif

WiFiClient agDuz;
WiFiClientSecure agGuvenli;
PubSubClient mqtt;
bool guvenli() { return strlen(MQTT_KULLANICI) > 0; }

float esikMin, esikMax;
String sonDurum = "";
unsigned long sonGonderim = 0;

String konu(const char* ek) { return String(ONEK "/soguk/") + DUGUM + "/" + ek; }

float sicaklikOku() {
  long toplam = 0;
  for (int i = 0; i < 20; i++) {
#if defined(ESP32)
    toplam += analogReadMilliVolts(LM35_PIN);
#else
    toplam += (long)analogRead(LM35_PIN) * 3300L / 1023L;
#endif
    delay(5);
  }
  float mV = toplam / 20.0;
  return mV / 10.0 + KALIBRASYON;
}

float donustur(float ham) {
  if (ham <= 5.0) return 15.0 + (ham < 0 ? 0 : ham) * 2.0;
  float v = 26.0 + (ham - 5.0) * 2.0;
  return v > 45.0 ? 45.0 : v;
}

String durumHesapla(float t) {
  if (t < esikMin || t > esikMax)               return "ALARM";
  if (t < esikMin + 1.0 || t > esikMax - 1.0)   return "UYARI";
  return "NORMAL";
}

void ikiLed(int yesil, int kirmizi, String d) {
  digitalWrite(yesil,   d != "ALARM");
  digitalWrite(kirmizi, d != "NORMAL");
}

void mesajGeldi(char* topic, byte* payload, unsigned int len) {
  String k = topic, m;
  for (unsigned int i = 0; i < len; i++) m += (char)payload[i];
  Serial.println("MQTT <- " + k + " : " + m);

  if (k == konu("esik")) {
    int v = m.indexOf(',');
    if (v > 0) {
      esikMin = m.substring(0, v).toFloat();
      esikMax = m.substring(v + 1).toFloat();
      Serial.printf("Yeni esik: %.1f - %.1f\n", esikMin, esikMax);
    }
  }
#if !defined(ESP32)
  if (k == ONEK "/soguk/dolap/durum") ikiLed(P_DOLAP_Y, P_DOLAP_K, m);
  if (k == ONEK "/soguk/depo/durum")  ikiLed(P_DEPO_Y,  P_DEPO_K,  m);
#endif
}

void wifiBaglan() {
  WiFi.begin(WIFI_AD, WIFI_SIFRE);
  Serial.print("WiFi baglaniyor");
  while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }
  Serial.println("\nWiFi tamam, IP: " + WiFi.localIP().toString());
}

void mqttBaglan() {
  while (!mqtt.connected()) {
    String id = String("sz-") + DUGUM + "-" + String(random(0xffff), HEX);
    Serial.print("MQTT baglaniyor... ");
    bool ok = guvenli() ? mqtt.connect(id.c_str(), MQTT_KULLANICI, MQTT_SIFRE)
                        : mqtt.connect(id.c_str());
    if (ok) {
      Serial.println("tamam");
      mqtt.subscribe(konu("esik").c_str());
#if !defined(ESP32)
      mqtt.subscribe(ONEK "/soguk/dolap/durum");
      mqtt.subscribe(ONEK "/soguk/depo/durum");
#endif
    } else {
      Serial.printf("hata kodu %d, 3 sn sonra tekrar\n", mqtt.state());
      delay(3000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  delay(200);

  if      (String(DUGUM) == "dolap") { esikMin = 2;  esikMax = 8;  }
  else if (String(DUGUM) == "panel") { esikMin = 15; esikMax = 25; }
  else                               { esikMin = 15; esikMax = 25; }

#if defined(ESP32)
  pinMode(LED_YESIL, OUTPUT); pinMode(LED_SARI, OUTPUT); pinMode(LED_KIRMIZI, OUTPUT);
  analogSetPinAttenuation(LM35_PIN, ADC_11db);
#else
  int p[] = {P_DOLAP_Y, P_DOLAP_K, P_DEPO_Y, P_DEPO_K, P_ORTAM_K};
  for (int i = 0; i < 5; i++) pinMode(p[i], OUTPUT);
#endif

  wifiBaglan();
  if (guvenli()) { agGuvenli.setInsecure(); mqtt.setClient(agGuvenli); mqtt.setServer(MQTT_HOST, 8883); }
  else           { mqtt.setClient(agDuz);     mqtt.setServer(MQTT_HOST, 1883); }
  mqtt.setCallback(mesajGeldi);
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) wifiBaglan();
  if (!mqtt.connected()) mqttBaglan();
  mqtt.loop();

  if (millis() - sonGonderim > 5000) {
    sonGonderim = millis();
    float ham = sicaklikOku();
    float t = donustur(ham);
    String d = durumHesapla(t);

#if defined(ESP32)
    digitalWrite(LED_YESIL,   d == "NORMAL");
    digitalWrite(LED_SARI,    d == "UYARI");
    digitalWrite(LED_KIRMIZI, d == "ALARM");
#else
    digitalWrite(P_ORTAM_K, d == "ALARM");
#endif

    char buf[10]; dtostrf(t, 4, 1, buf);
    mqtt.publish(konu("sicaklik").c_str(), buf);
    if (d != sonDurum) {
      mqtt.publish(konu("durum").c_str(), d.c_str(), true);
      sonDurum = d;
    }
    Serial.printf("[%s] %.1f C  -> %s  (esik %.1f-%.1f)\n", DUGUM, t, d.c_str(), esikMin, esikMax);
  }
}
