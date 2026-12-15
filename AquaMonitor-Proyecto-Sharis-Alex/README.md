# AquaMonitor ESP32 — Sistema Embebido de Monitoreo y Llenado Automatizado de Tinaco

**Autores:** Fernanda Sharis Montiel Valdivia
--Pucheta Gomez Francisco Alexander
**Unidad de Aprendizaje:** Embedded Systems (2026) — ESCOM / IPN  

---

## Descripción General

**AquaMonitor ESP32** es un sistema embebido IoT diseñado para automatizar el llenado de un tinaco o depósito de agua, prevenir desbordamientos y evitar el funcionamiento en seco de la bomba. El microcontrolador **ESP32-WROOM-32** mide continuamente la distancia hacia la superficie del agua mediante un sensor ultrasónico **HC-SR04 / Steren ARD-350**, calcula el porcentaje de llenado y controla una microbomba sumergible de `5 V` a través de un módulo de relevadores optoacoplado **Steren ARD-345**.

Adicionalmente, el sistema publica telemetría en tiempo real cada `2 segundos` mediante el protocolo **MQTT** (`broker.emqx.io`) hacia una interfaz web interactiva (`Web/Tinaco.html`), desde la cual el usuario puede supervisar el nivel y alternar entre **Modo Automático** (con histéresis de `25 %` a `95 %`) y **Control Manual** con corte de seguridad al `100 %`.

---

## Arquitectura del Sistema

```text
+-------------------------------------------------------------------+
|                   CAPA DE SUPERVISIÓN (WEB)                       |
|  Interfaz Web (Web/Tinaco.html)                                   |
|  - Visualización gráfica del nivel (%) y distancia (cm)           |
|  - Selector Modo Automático (25%-95%) / Manual ON / Manual OFF    |
+---------------------------------+---------------------------------+
                                  |
                     MQTT sobre WebSockets (WSS : 8084)
                                  v
+-------------------------------------------------------------------+
|                   CAPA DE MENSAJERÍA (BROKER)                     |
|  Broker Público EMQX (broker.emqx.io : 1883 / 8084)               |
|  - Tópicos telemetría: sharis/tinaco/{nivel, distancia, estado}   |
|  - Tópico de control:  sharis/tinaco/bomba                        |
+---------------------------------+---------------------------------+
                                  |
                        MQTT sobre TCP (Wi-Fi 2.4 GHz)
                                  v
+-------------------------------------------------------------------+
|                   CAPA EMBEBIDA (HARDWARE ESP32)                  |
|  Microcontrolador ESP32-WROOM-32 (38 pines)                       |
|  ├── Sensor Ultrasónico HC-SR04 / ARD-350                         |
|  │     ├── Trig -> GPIO 5 (Pin 29)                                |
|  │     └── Echo -> Divisor Resistivo (1 kΩ + 2.2 kΩ) -> GPIO 18   |
|  └── Actuación Hidráulica                                         |
|        ├── GPIO 27 (Pin 11) -> IN1 Relevador Steren ARD-345 (LOW) |
|        └── Canal K1 (COM / NO) -> Microbomba 5V + Fuente 5V DC    |
+-------------------------------------------------------------------+
```

---

## Mapa de Conexiones de Hardware (Pinout)

| Componente | Pin del Módulo | Conexión en ESP32 / Protoboard | Función Técnica |
| :--- | :--- | :--- | :--- |
| **Sensor Ultrasónico** | `VCC` | Línea `+5V` (`Vin` ESP32) | Alimentación del transductor ultrasónico |
| **Sensor Ultrasónico** | `GND` | Línea `GND` común | Referencia eléctrica común |
| **Sensor Ultrasónico** | `Trig` | `GPIO 5` (Pin 29) | Pulso de disparo de `10 µs` |
| **Sensor Ultrasónico** | `Echo` | Nodo medio de `1 kΩ` + `2.2 kΩ` -> `GPIO 18` (Pin 30) | Reduce pulso de `5 V` a `3.44 V` seguros para ESP32 |
| **Relevador ARD-345** | `VCC` | Línea `+5V` (`Vin` ESP32) | Alimentación de bobina y optoacopladores |
| **Relevador ARD-345** | `GND` | Línea `GND` común | Referencia de control |
| **Relevador ARD-345** | `IN1` | `GPIO 27` (Pin 11) | Señal de control activa en bajo (`LOW` = ON) |
| **Relevador K1 / Bomba** | `COM` y `NO` | `+5V` fuente externa -> `COM`; `NO` -> `+` Microbomba | Conmutación aislada de potencia para la bomba |

---

## Estructura del Repositorio

```text
AquaMonitor-Proyecto-Sharis/
├── README.md                                  # Documentación principal y arquitectura
├── ESP32/
│   └── AquaMonitor_ESP32/
│       └── AquaMonitor_ESP32.ino              # Firmware final en C++ (Arduino / ESP32)
├── Web/
│   └── Tinaco.html                            # Dashboard web MQTT en tiempo real
├── Docs/
│   ├── prueba_sensor_ultrasonico_divisor.md   # Diseño del divisor de voltaje y calibración
│   └── prueba_mqtt_y_control_bomba.md         # Protocolo de pruebas en seco e hidráulicas
├── Notas/
│   └── Bitacora_Desarrollo_AquaMonitor.txt    # Registro cronológico de avances y fallos resueltos
└── Reporte/
    └── Reporte_Proyecto_AquaMonitor_Sharis.docx # Reporte técnico completo alineado a rúbrica
```

---

## Ejecución Rápida

1. Abrir `ESP32/AquaMonitor_ESP32/AquaMonitor_ESP32.ino` en **Arduino IDE** (placa `ESP32 Dev Module`, velocidad `115200 baud`, librería `PubSubClient`).
2. Configurar credenciales Wi-Fi de `2.4 GHz` en `WIFI_SSID` y `WIFI_PASSWORD` y cargar el firmware a la placa.
3. Realizar la prueba en seco verificando en el Monitor Serie la conexión a `broker.emqx.io` y la conmutación del relevador `K1` al variar la distancia frente al sensor.
4. Abrir `Web/Tinaco.html` en cualquier navegador web para visualizar el porcentaje en tiempo real y probar los comandos `AUTO`, `MANUAL_ON` y `MANUAL_OFF`.
5. Sumergir la microbomba en el depósito inferior y energizar la fuente externa de `5 V` para la operación hidráulica.
