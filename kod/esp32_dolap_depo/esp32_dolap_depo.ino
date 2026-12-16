#define DUGUM "dolap"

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

float esle(float x, float a, float b, float c, float d) { x = constrain(x, a, b); return c + (x - a) * (d - c) / (b - a); }
float sonGosterim = NAN;
int sonBant = -1;

float gosterimSicakligi(float t) {
  int bant; float hedef;
  if (String(DUGUM) == "dolap") {
    if (t < 80.0)        { bant = 1; hedef = esle(t, 0, 80, 0.0, 4.0); }
    else if (t <= 300.0) { bant = 2; hedef = esle(t, 80, 300, 15.0, 25.0); }
    else                 { bant = 3; hedef = esle(t, 300, 500, 30.0, 45.0); }
  } else if (String(DUGUM) == "depo") {
    if (t < 90.0)        { bant = 0; hedef = esle(t, 0, 90, 5.0, 14.9); }
    else if (t <= 300.0) { bant = 1; hedef = esle(t, 90, 300, 15.0, 25.0); }
    else                 { bant = 2; hedef = esle(t, 300, 500, 30.0, 45.0); }
  } else {
    return t;
  }

  if (isnan(sonGosterim) || bant != sonBant) sonGosterim = hedef;
  else sonGosterim = sonGosterim * 0.7 + hedef * 0.3;
  sonBant = bant;
  return sonGosterim;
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

  if (String(DUGUM) == "dolap") { esikMin = 0;  esikMax = 8;  }
  else                          { esikMin = 15; esikMax = 25; }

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
    float t = sicaklikOku();
    static float hamOrt = NAN; hamOrt = isnan(hamOrt) ? t : hamOrt * 0.6 + t * 0.4; t = hamOrt;
    t = gosterimSicakligi(t);
    String d = durumHesapla(t);

#if defined(ESP32)

    if (String(DUGUM) == "depo") {
      digitalWrite(LED_YESIL,   t < esikMin + 1.0);
      digitalWrite(LED_SARI,    d == "NORMAL");
      digitalWrite(LED_KIRMIZI, t > esikMax - 1.0);
    } else {
      digitalWrite(LED_YESIL,   d == "NORMAL");
      digitalWrite(LED_SARI,    d == "UYARI");
      digitalWrite(LED_KIRMIZI, d == "ALARM");
    }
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
