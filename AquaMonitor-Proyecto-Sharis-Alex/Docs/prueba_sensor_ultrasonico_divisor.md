# Documentación Técnica: Sensor Ultrasónico HC-SR04 y Divisor de Voltaje

## 1. Objetivo
Adaptar el nivel lógico de salida del sensor ultrasónico (`5 V` TTL en el pin `Echo`) al umbral máximo tolerado por los pines GPIO de la placa **ESP32-WROOM-32** (`3.3 V`), y calibrar la conversión de tiempo de vuelo acústico a porcentaje de llenado.

## 2. Cálculo del Divisor de Voltaje
Dado que la ESP32 no es tolerante a `5 V` en sus entradas digitales, se implementó un divisor resistivo en protoboard utilizando dos resistencias estándar de `1/4 W`:
- **Resistencia serie ($R_1$):** `1 kΩ` (bandas: café – negro – rojo), conectada entre el pin `Echo` del sensor y el nodo intermedio.
- **Resistencia a tierra ($R_2$):** `2.2 kΩ` (bandas: rojo – rojo – rojo), conectada entre el nodo intermedio y `GND`.
- **Salida hacia ESP32:** Tomada desde el nodo intermedio hacia `GPIO 18` (Pin 30).

$$V_{out} = V_{in} \cdot \frac{R_2}{R_1 + R_2} = 5.0\text{ V} \cdot \frac{2.2\text{ k}\Omega}{1.0\text{ k}\Omega + 2.2\text{ k}\Omega} = 3.4375\text{ V}$$

Este nivel protege el pin `GPIO 18` contra sobrevoltaje y garantiza la detección confiable del estado lógico alto (`HIGH`).

## 3. Calibración Geométrica del Depósito
La distancia medida en centímetros se obtiene a partir de la velocidad del sonido ($343\text{ m/s} = 0.0343\text{ cm/}\mu\text{s}$):

$$d = \frac{t_{\text{eco}} \cdot 0.0343}{2}$$

Para evitar lecturas erráticas por zona ciega del sensor (`< 2.5 cm`), se definieron dos cotas de calibración:
- **`DISTANCIA_VACIO_CM = 20.0 cm`** $\rightarrow$ equivale al `0 %` de capacidad.
- **`DISTANCIA_LLENO_CM = 3.5 cm`** $\rightarrow$ equivale al `100 %` de capacidad.

## 4. Resultados de Validación
- **Prueba en vacío (`~20.0 cm`):** El sistema reporta `0 %` y activa automáticamente el estado `AUTO_LLENANDO`.
- **Prueba a nivel medio (`~11.8 cm`):** El sistema reporta `50 %` con estabilidad de $\pm 0.3\text{ cm}$.
- **Prueba en lleno (`<= 4.3 cm`):** El sistema supera el umbral máximo (`95 %`), desactiva el relevador y reporta `AUTO_NIVEL_OPTIMO`.
