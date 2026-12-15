# Documentación Técnica: Integración MQTT, Control de Relevador y Pruebas Hidráulicas

## 1. Objetivo
Validar la comunicación bidireccional entre el nodo embebido **ESP32**, el broker **EMQX** (`broker.emqx.io`) y la interfaz web `Tinaco.html`, así como el aislamiento eléctrico de la microbomba sumergible mediante el módulo de relevadores **Steren ARD-345**.

## 2. Arquitectura de Tópicos MQTT
| Tópico MQTT | Dirección | Formato / Payload | Descripción |
| :--- | :--- | :--- | :--- |
| `sharis/tinaco/nivel` | ESP32 $\rightarrow$ Web | Entero (`0` a `100`) | Porcentaje actual de llenado |
| `sharis/tinaco/distancia` | ESP32 $\rightarrow$ Web | Decimal (`20.0` a `3.5`) | Distancia medida en centímetros |
| `sharis/tinaco/estado` | ESP32 $\rightarrow$ Web | Texto descriptivo | Estado operativo o de seguridad del sistema |
| `sharis/tinaco/bomba` | Web $\rightarrow$ ESP32 | `AUTO`, `MANUAL_ON`, `MANUAL_OFF` | Comandos de control remoto desde navegador |

## 3. Etapa de Potencia y Lógica Inversa del Relevador
El módulo **Steren ARD-345** incorpora optoacopladores de aislamiento y opera con lógica **activa en bajo (`LOW`)**:
- `digitalWrite(PIN_BOMBA, LOW)` $\rightarrow$ Energiza la bobina de `K1`, enciende el LED indicador rojo y cierra el contacto `COM–NO`.
- `digitalWrite(PIN_BOMBA, HIGH)` $\rightarrow$ Desenergiza `K1` y abre el circuito de alimentación de la microbomba.

La microbomba de `5 V` se alimenta desde un cargador regulado externo de `5 V DC`, aislando completamente el ruido inductivo del motor respecto a la alimentación USB de la ESP32.

## 4. Protocolo de Pruebas Ejecutado
1. **Fase 1 — Prueba en seco (sin alimentación de bomba):** Se verificó en el Monitor Serie (`115200 baud`) la conexión Wi-Fi, la suscripción a `sharis/tinaco/bomba` y el accionamiento audible (clic) del relevador `K1` tanto al simular vaciado con la mano como al pulsar los botones en `Tinaco.html`.
2. **Fase 2 — Prueba de seguridad por desbordamiento:** Estando la bomba encendida en modo `MANUAL_ON`, se acercó un obstáculo a `3.5 cm` (`100 %`); el firmware ejecutó el corte inmediato (`SEGURIDAD_LLENO_100%`), anulando la orden manual para impedir derrames.
3. **Fase 3 — Prueba hidráulica con agua:** Con la microbomba sumergida en el depósito inferior y el sensor montado verticalmente sobre el recipiente superior, el sistema inició el bombeo por debajo del `25 %` y detuvo el flujo automáticamente al alcanzar el `95 %`.
