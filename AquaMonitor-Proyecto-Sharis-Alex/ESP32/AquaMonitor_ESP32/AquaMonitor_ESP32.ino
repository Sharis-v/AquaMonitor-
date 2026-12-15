#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>

// =========================================================================
// 1. CONFIGURACIÓN PRINCIPAL
// =========================================================================
const char* WIFI_SSID     = "INFINITUM2A2E";
const char* WIFI_PASSWORD = "GYuHpfHGT2";

const char* MQTT_BROKER   = "broker.emqx.io";
const int   MQTT_PORT     = 1883;

#define MODO_SIMULACION false

// =========================================================================
// 2. TÓPICOS MQTT
// =========================================================================
const char* TOPIC_NIVEL     = "sharis/tinaco/nivel";
const char* TOPIC_DISTANCIA = "sharis/tinaco/distancia";
const char* TOPIC_ESTADO    = "sharis/tinaco/estado";
const char* TOPIC_BOMBA     = "sharis/tinaco/bomba";

// =========================================================================
// 3. PINES DE HARDWARE Y CALIBRACIÓN
// =========================================================================
const int PIN_TRIG  = 5;
const int PIN_ECHO  = 18;
const int PIN_LED   = 26;
const int PIN_BOMBA = 27;

// Ajusta estos valores a tu distancia real (en cm) desde el sensor
const float DISTANCIA_VACIO_CM = 30.0; // 0% de nivel
const float DISTANCIA_LLENO_CM = 3.0;  // 100% de nivel

// =========================================================================
// 4. VARIABLES DE CONTROL Y ESTADO
// =========================================================================
WiFiClient espClient;
PubSubClient client(espClient);

String modoControl    = "AUTO";
bool   bombaEncendida = false;
int    umbralMinimo   = 25;
int    umbralMaximo   = 95;

float  nivelActual     = 0.0;
float  distanciaActual = 0.0;
String motivoEstado    = "INICIALIZANDO";

unsigned long ultimoEnvioMs = 0;
const unsigned long INTERVALO_ENVIO_MS = 2000;

void aplicarEstadoBomba(bool encender, String motivo) {
  if (encender && nivelActual >= 100.0) {
    encender = false;
    motivo = "BLOQUEO_SEGURIDAD_100%";
  }

  bombaEncendida = encender;
  motivoEstado   = motivo;

  // Tarjeta Steren ARD-345: LOW = encendida, HIGH = apagada
  uint8_t nivelPinRele = bombaEncendida ? LOW : HIGH;
  digitalWrite(PIN_BOMBA, nivelPinRele);
  digitalWrite(PIN_LED,   bombaEncendida ? HIGH : LOW);

  Serial.print("[RELE] bombaEncendida=");
  Serial.print(bombaEncendida ? "TRUE" : "FALSE");
  Serial.print(" | PIN_BOMBA=");
  Serial.print(nivelPinRele == LOW ? "LOW(ON)" : "HIGH(OFF)");
  Serial.print(" | Motivo=");
  Serial.println(motivoEstado);
}

void callbackMQTT(char* topic, byte* payload, unsigned int length) {
  String mensaje = "";
  for (unsigned int i = 0; i < length; i++) {
    mensaje += (char)payload[i];
  }
  mensaje.trim();

  Serial.print("[MQTT <-] Topico: ");
  Serial.print(topic);
  Serial.print(" | Mensaje: ");
  Serial.println(mensaje);

  if (String(topic) == TOPIC_BOMBA) {
    if (mensaje == "AUTO") {
      modoControl = "AUTO";
      motivoEstado = "MODO_AUTO_ACTIVO";
    } else if (mensaje == "MANUAL_ON" || mensaje == "ON") {
      modoControl = "MANUAL";
      aplicarEstadoBomba(true, "MANUAL_ENCENDIDA");
    } else if (mensaje == "MANUAL_OFF" || mensaje == "OFF") {
      modoControl = "MANUAL";
      aplicarEstadoBomba(false, "MANUAL_APAGADA");
    } else if (mensaje.startsWith("MIN:")) {
      int val = mensaje.substring(4).toInt();
      if (val >= 5 && val < umbralMaximo) umbralMinimo = val;
    } else if (mensaje.startsWith("MAX:")) {
      int val = mensaje.substring(4).toInt();
      if (val > umbralMinimo && val <= 100) umbralMaximo = val;
    }
  }
}

void conectarWiFi() {
  if (WiFi.status() == WL_CONNECTED) return;

  aplicarEstadoBomba(false, "MODO_SEGURO_SIN_WIFI");

  Serial.print("Conectando a WiFi: ");
  Serial.println(WIFI_SSID);
  WiFi.disconnect(true);
  delay(200);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  int intentos = 0;
  while (WiFi.status() != WL_CONNECTED && intentos < 30) {
    delay(500);
    Serial.print(".");
    intentos++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi conectado. IP: " + WiFi.localIP().toString());
  } else {
    Serial.println("\nError de conexion WiFi. Reintentando...");
  }
}

void reconectarMQTT() {
  if (client.connected()) return;

  String clientId = "ESP32_Tinaco_Sharis_" + String((uint32_t)ESP.getEfuseMac(), HEX);
  Serial.print("Conectando a broker.emqx.io como ");
  Serial.print(clientId);
  Serial.print("... ");

  if (client.connect(clientId.c_str())) {
    Serial.println("Conectado!");
    client.subscribe(TOPIC_BOMBA);
    client.publish(TOPIC_ESTADO, "ESP32_CONECTADA");
  } else {
    Serial.print("Fallo, rc=");
    Serial.println(client.state());
  }
}

void actualizarMedicion() {
#if MODO_SIMULACION
  if (bombaEncendida) {
    nivelActual += 4.5;
    if (nivelActual > 100.0) nivelActual = 100.0;
  } else {
    nivelActual -= 2.0;
    if (nivelActual < 0.0) nivelActual = 0.0;
  }
  distanciaActual = DISTANCIA_VACIO_CM - ((nivelActual / 100.0) * (DISTANCIA_VACIO_CM - DISTANCIA_LLENO_CM));
#else
  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);

  long duracion = pulseIn(PIN_ECHO, HIGH, 30000);
  if (duracion == 0) {
    Serial.println("[SENSOR] Sin eco (duracion=0)");
    aplicarEstadoBomba(false, "ERROR_SENSOR_HC_SR04");
    return;
  }

  distanciaActual = (duracion * 0.0343) / 2.0;
  float distAcotada = constrain(distanciaActual, DISTANCIA_LLENO_CM, DISTANCIA_VACIO_CM);
  nivelActual = ((DISTANCIA_VACIO_CM - distAcotada) / (DISTANCIA_VACIO_CM - DISTANCIA_LLENO_CM)) * 100.0;

  if (motivoEstado == "ERROR_SENSOR_HC_SR04") {
    motivoEstado = "SENSOR_RECUPERADO";
  }
#endif
}

void evaluarLogicaControl() {
  if (motivoEstado == "ERROR_SENSOR_HC_SR04") return;

  if (modoControl == "AUTO") {
    if (!bombaEncendida && nivelActual <= umbralMinimo) {
      aplicarEstadoBomba(true, "AUTO_LLENANDO");
    } else if (bombaEncendida && nivelActual >= umbralMaximo) {
      aplicarEstadoBomba(false, "AUTO_NIVEL_OPTIMO");
    } else {
      motivoEstado = bombaEncendida ? "AUTO_BOMBA_ON" : "AUTO_EN_ESPERA";
    }
  } else {
    if (bombaEncendida && nivelActual >= 100.0) {
      aplicarEstadoBomba(false, "SEGURIDAD_LLENO_100%");
    } else {
      motivoEstado = bombaEncendida ? "MANUAL_BOMBA_ON" : "MANUAL_BOMBA_OFF";
    }
  }
}

void setup() {
  Serial.begin(115200);
  delay(500);

  pinMode(PIN_TRIG,  OUTPUT);
  pinMode(PIN_ECHO,  INPUT);
  pinMode(PIN_LED,   OUTPUT);
  pinMode(PIN_BOMBA, OUTPUT);

  aplicarEstadoBomba(false, "ARRANQUE_SEGURO");

  conectarWiFi();
  client.setServer(MQTT_BROKER, MQTT_PORT);
  client.setCallback(callbackMQTT);
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    conectarWiFi();
  }

  if (WiFi.status() == WL_CONNECTED && !client.connected()) {
    reconectarMQTT();
  }

  client.loop();

  unsigned long ahora = millis();
  if (ahora - ultimoEnvioMs >= INTERVALO_ENVIO_MS) {
    ultimoEnvioMs = ahora;

    actualizarMedicion();
    evaluarLogicaControl();

    String strNivel     = String((int)round(nivelActual));
    String strDistancia = String(distanciaActual, 1);
    String tagSim       = MODO_SIMULACION ? " [SIM]" : "";
    String strEstado    = motivoEstado + tagSim;

    Serial.print("[DIAG] Modo=");
    Serial.print(modoControl);
    Serial.print(" | Min=");
    Serial.print(umbralMinimo);
    Serial.print("% | Max=");
    Serial.print(umbralMaximo);
    Serial.print("% | Dist=");
    Serial.print(strDistancia);
    Serial.print("cm | Nivel=");
    Serial.print(strNivel);
    Serial.print("% | Bomba=");
    Serial.print(bombaEncendida ? "ON" : "OFF");
    Serial.print(" | Estado=");
    Serial.println(strEstado);

    if (client.connected()) {
      client.publish(TOPIC_NIVEL,     strNivel.c_str());
      client.publish(TOPIC_DISTANCIA, strDistancia.c_str());
      client.publish(TOPIC_ESTADO,    strEstado.c_str());
    }
  }
}