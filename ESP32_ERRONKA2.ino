#include <TFT_eSPI.h>
#include <DHTesp.h>
#include <WiFi.h>
#include <HTTPClient.h>

// --------------------- TFT ------------------------
TFT_eSPI tft = TFT_eSPI();
#define SCREEN_WIDTH 320
#define SCREEN_HEIGHT 240

// -------------------- SENSORES --------------------
#define DHTPIN    22
#define SOUND_AO  35
#define PIR_PIN   27

DHTesp dht;

// -------------------- WIFI ------------------------
const char* ssid     = "WIFI_ESP32";
const char* password = "Burdinola123$$";

// -------------------- API PHP ---------------------
const char* serverURL = "http://192.168.137.1/guardar.php";

// -------------------- VALORES ---------------------
float lastTemp = NAN;
float lastHum  = NAN;
int   lastSound  = 0;
int   lastDetect = 0;
int   lastPIR    = 0;

const int SOUND_THRESHOLD = 1500;

// --------------------------------------------------
// DIBUJAR PANTALLA (FONDO NEGRO, LETRAS BLANCAS)
void printScreen() {
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextSize(1);

  int cx = SCREEN_WIDTH / 2;

  tft.drawCentreString("Temp: " + (isnan(lastTemp) ? String("--.-") : String(lastTemp, 1)) + " C", cx, 20, 4);
  tft.drawCentreString("Hum:  " + (isnan(lastHum)  ? String("--.-") : String(lastHum, 1)) + " %", cx, 60, 4);
  tft.drawCentreString("Sound: " + String(lastSound), cx, 100, 4);
  tft.drawCentreString("Detect: " + String(lastDetect ? "YES" : "NO"), cx, 140, 4);
  tft.drawCentreString("Motion: " + String(lastPIR ? "YES" : "NO"), cx, 180, 4);

  String wifiTxt = (WiFi.status() == WL_CONNECTED)
                   ? "" + WiFi.localIP().toString()
                   : "WiFi: NO CONNECTION";

  tft.drawCentreString(wifiTxt, cx, 215, 4);
}

// --------------------------------------------------
// CONECTAR WIFI
void connectWifi() {
  Serial.println("Conectando a WiFi...");
  WiFi.begin(ssid, password);
  int cont = 0;

  while (WiFi.status() != WL_CONNECTED && cont < 30) {
    delay(500);
    Serial.print(".");
    cont++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi CONECTADO");
    Serial.print("IP: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("\nNO se pudo conectar a WiFi");
  }

  printScreen();
}

// --------------------------------------------------
// ENVIAR DATOS A PHP -> MARIADB
void sendToServer(float temp, float hum, int sound, int detect, int pir) {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("No se envia: WiFi NO conectado");
    return;
  }

  HTTPClient http;
  Serial.print("Conectando a: ");
  Serial.println(serverURL);

  http.begin(serverURL);
  http.addHeader("Content-Type", "application/x-www-form-urlencoded");

  String data =
    "temperatura=" + String(temp) +
    "&humedad="   + String(hum) +
    "&sonido="    + String(sound) +
    "&detect="    + String(detect) +
    "&pir="       + String(pir);

  Serial.print("POST data: ");
  Serial.println(data);

  int code = http.POST(data);
  Serial.print("Respuesta servidor (HTTP code): ");
  Serial.println(code);

  String respuesta = http.getString();
  Serial.print("Cuerpo respuesta: ");
  Serial.println(respuesta);

  http.end();
}

// --------------------------------------------------
void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n\n===== ESP32 INICIANDO =====");

  tft.init();
  tft.setRotation(1);

  dht.setup(DHTPIN, DHTesp::DHT11);
  pinMode(PIR_PIN, INPUT);

  connectWifi();
  delay(1500);
  printScreen();
}

// --------------------------------------------------
unsigned long lastMillis = 0;
const unsigned long interval = 10000; // cada 60 s

void loop() {
  if (millis() - lastMillis >= interval) {
    lastMillis = millis();

    Serial.println("\n--- LOOP ---");

    // ----------- DHT -----------
    float t = dht.getTemperature();
    float h = dht.getHumidity();

    if (!isnan(t) && !isnan(h)) {
      lastTemp = t;
      lastHum  = h;
      Serial.print("Temp: ");
      Serial.print(lastTemp);
      Serial.print("  Hum: ");
      Serial.println(lastHum);
    } else {
      Serial.println("ERROR leyendo DHT11");
    }

    // ----------- SONIDO --------
    lastSound  = analogRead(SOUND_AO);
    lastDetect = (lastSound > SOUND_THRESHOLD) ? 1 : 0;
    Serial.print("Sound: ");
    Serial.print(lastSound);
    Serial.print("  Detect: ");
    Serial.println(lastDetect);

    // ----------- PIR -----------
    lastPIR = digitalRead(PIR_PIN);
    Serial.print("PIR: ");
    Serial.println(lastPIR);

    // ----------- ENVIAR --------
    if (!isnan(lastTemp) && !isnan(lastHum)) {
      Serial.println("Enviando datos al servidor...");
      sendToServer(lastTemp, lastHum, lastSound, lastDetect, lastPIR);
    } else {
      Serial.println("No se envian datos porque temp/hum son NaN");
    }

    // ----------- TFT -----------
    printScreen();
  }
}
