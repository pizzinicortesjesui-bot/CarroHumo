// -*- coding: utf-8 -*-
// Raspberry Pi Pico W — Carrito + HC-SR04 + HTTP + Estrobos + Sensor de Humo
//
// Endpoints:
//   /                   -> "OK"
//   /ping               -> "pong"
//   /adelante /atras /girar_izquierda /girar_derecha /detener
//   /velocidad?v=0..255 -> cambia o muestra velocidad
//   /distancia          -> {"cm":<n>}
//   /humo               -> {"valor":<n>} (lectura del sensor de humo)
//
// NOTA: El pin ECHO del HC-SR04 entrega 5V. Usa divisor resistivo (p. ej. 10k + 10k).

#include <WiFi.h>
#include <WebServer.h>

// ------- WiFi -------
const char* WIFI_SSID = "Diseno_de_Interfaces";
const char* WIFI_PASS = "12345678";
WebServer server(80);

// ------- Motores -------
const int ENA = 7;  // GP7 - PWM Motor 1 (izquierdo)
const int IN1 = 6;  // GP6
const int IN2 = 5;  // GP5
const int ENB = 2;  // GP2 - PWM Motor 2 (derecho)
const int IN3 = 4;  // GP4
const int IN4 = 3;  // GP3
int VEL_BASE = 200; // velocidad base (0–255)

// ------- Ultrasonido (HC-SR04) -------
const int TRIG_PIN = 17;
const int ECHO_PIN = 16;

// ------- LEDs tipo estrobo -------
const int LED1 = 10;   // GP10
const int LED2 = 11;   // GP11
unsigned long ultimoEstrobo = 0;
bool estadoLED = false;

// ------- Sensor de humo (MQ-2 o MQ-135) -------
const int MQ_PIN = 26;   // GP26 - ADC0
int umbralHumo = 3500;   // Ajusta según tus lecturas (0–4095)
int valorHumo = 0;

// ------- Zumbador -------
const int BUZZER = 15;   // GP15

// --------------------------------------------------------------
inline void sendOK() { server.sendHeader("Connection", "close"); server.send(200, "text/plain", "OK"); }
inline void sendText(const String& s) { server.sendHeader("Connection", "close"); server.send(200, "text/plain", s); }

// ----------------- Motores -----------------
void setMotors(int left, int right) {
  int wl = constrain(abs(left), 0, 255);
  int wr = constrain(abs(right), 0, 255);

  // Izquierdo
  if (left > 0)      { digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);  }
  else if (left < 0) { digitalWrite(IN1, LOW);  digitalWrite(IN2, HIGH); }
  else               { digitalWrite(IN1, LOW);  digitalWrite(IN2, LOW);  }
  analogWrite(ENA, wl);

  // Derecho
  if (right > 0)      { digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);  }
  else if (right < 0) { digitalWrite(IN3, LOW);  digitalWrite(IN4, HIGH); }
  else                { digitalWrite(IN3, LOW);  digitalWrite(IN4, LOW);  }
  analogWrite(ENB, wr);
}

void detener()          { setMotors(0, 0); }
void adelante()         { setMotors(VEL_BASE, VEL_BASE); }
void atras()            { setMotors(-VEL_BASE, -VEL_BASE); }
void girar_izquierda()  { setMotors(-VEL_BASE, VEL_BASE); }
void girar_derecha()    { setMotors(VEL_BASE, -VEL_BASE); }

// ----------------- Ultrasonido -----------------
void initUltrasonico() {
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  digitalWrite(TRIG_PIN, LOW);
}

float leerDistanciaCM() {
  unsigned long us[5];
  for (int i = 0; i < 5; i++) {
    digitalWrite(TRIG_PIN, LOW);  delayMicroseconds(4);
    digitalWrite(TRIG_PIN, HIGH); delayMicroseconds(10);
    digitalWrite(TRIG_PIN, LOW);
    us[i] = pulseIn(ECHO_PIN, HIGH, 25000UL);
    delay(5);
  }
  for (int i=0;i<5;i++) for (int j=i+1;j<5;j++) if (us[j] < us[i]) { auto t=us[i]; us[i]=us[j]; us[j]=t; }
  unsigned long u = us[2];
  if (u == 0) return -1.0;
  return u / 58.0;
}

// ----------------- Sensor de humo -----------------
int leerHumo() {
  valorHumo = analogRead(MQ_PIN);
  return valorHumo;
}

// ----------------- LEDs tipo estrobo -----------------
void actualizarEstrobos() {
  unsigned long ahora = millis();
  if (ahora - ultimoEstrobo > 100) { // parpadeo cada 0.1 s
    ultimoEstrobo = ahora;
    estadoLED = !estadoLED;
    digitalWrite(LED1, estadoLED);
    digitalWrite(LED2, !estadoLED);
  }
}

// ----------------- Zumbador -----------------
void sonarBuzzer(bool on) {
  digitalWrite(BUZZER, on ? HIGH : LOW);
}

// ----------------- Handlers HTTP -----------------
void handleRoot()  { sendText("OK\n"); }
void handlePing()  { sendText("pong\n"); }
void handleAdelante()        { adelante();        sendOK(); }
void handleAtras()           { atras();           sendOK(); }
void handleGirarIzquierda()  { girar_izquierda(); sendOK(); }
void handleGirarDerecha()    { girar_derecha();   sendOK(); }
void handleDetener()         { detener();         sendOK(); }

void handleVelocidad() {
  if (server.hasArg("v")) {
    VEL_BASE = constrain(server.arg("v").toInt(), 0, 255);
  }
  sendText(String(VEL_BASE));
}

void handleDistancia() {
  float d = leerDistanciaCM();
  if (d < 0) server.send(503, "application/json", "{\"cm\":null}");
  else {
    char buf[16]; dtostrf(d, 0, 1, buf);
    String json = String("{\"cm\":") + buf + "}";
    server.send(200, "application/json", json);
  }
}

void handleHumo() {
  int valor = leerHumo();
  String json = String("{\"valor\":") + valor + "}";
  server.send(200, "application/json", json);
}

// ----------------- Setup / Loop -----------------
void setup() {
  Serial.begin(115200);
  delay(500);

  // Motores
  pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT); pinMode(ENA, OUTPUT);
  pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT); pinMode(ENB, OUTPUT);
  detener();

  // Ultrasonido
  initUltrasonico();

  // LEDs y buzzer
  pinMode(LED1, OUTPUT);
  pinMode(LED2, OUTPUT);
  pinMode(BUZZER, OUTPUT);
  digitalWrite(LED1, LOW);
  digitalWrite(LED2, LOW);
  digitalWrite(BUZZER, LOW);

  // WiFi
  WiFi.mode(WIFI_STA);
  #ifdef ARDUINO_ARCH_RP2040
    WiFi.setHostname("pico-car");
  #endif
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.print("Conectando a WiFi");
  while (WiFi.status() != WL_CONNECTED) { delay(300); Serial.print("."); }
  Serial.println();
  Serial.print("WiFi OK. IP: "); Serial.println(WiFi.localIP());

  // Endpoints
  server.on("/", handleRoot);
  server.on("/ping", handlePing);
  server.on("/adelante", handleAdelante);
  server.on("/atras", handleAtras);
  server.on("/girar_izquierda", handleGirarIzquierda);
  server.on("/girar_derecha", handleGirarDerecha);
  server.on("/detener", handleDetener);
  server.on("/velocidad", handleVelocidad);
  server.on("/distancia", handleDistancia);
  server.on("/humo", handleHumo);
  server.begin();

  Serial.println("HTTP server listo.");
}

void loop() {
  server.handleClient();
  actualizarEstrobos();

  // Leer humo constantemente
  int valor = leerHumo();
  if (valor > umbralHumo) {
    sonarBuzzer(true);
  } else {
    sonarBuzzer(false);
  }
}
