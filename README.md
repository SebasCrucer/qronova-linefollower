# Seguidor de Línea ESP32 + QTR-8A

Sistema de seguidor de línea usando ESP32 y sensor QTR-8A de 8 canales con control PID para un seguimiento preciso y suave.

## 📋 Características

- ✅ Sensor **QTR-8A** de 8 canales analógicos
- ✅ Control **PID** (Proporcional-Integral-Derivativo)
- ✅ **Calibración automática** del sensor
- ✅ Control de motores mediante PWM
- ✅ Compatible con puentes H (L298N, TB6612, etc.)
- ✅ Velocidad y parámetros PID ajustables
- ✅ Debug por Serial Monitor

## 🔧 Hardware Requerido

- **ESP32** (cualquier variante)
- **Sensor QTR-8A** (8 sensores infrarrojos analógicos)
- **2 Motores DC** con reductora
- **Puente H** (L298N, TB6612FNG, DRV8833, etc.)
- **Ruedas y chasis** para robot seguidor de línea
- **Batería** (7.4V LiPo recomendada o 6V para motores)
- **Regulador de voltaje** (para alimentar ESP32 a 5V/3.3V)
- **Cables de conexión**

## 📌 Conexiones de Pines

### Sensor QTR-8A

| QTR-8A | ESP32 | Descripción |
|--------|-------|-------------|
| VCC    | 3.3V o 5V | Alimentación (ver datasheet) |
| GND    | GND   | Tierra |
| S1     | GPIO 36 (VP) | Sensor 1 (extremo izquierdo) |
| S2     | GPIO 39 (VN) | Sensor 2 |
| S3     | GPIO 34 | Sensor 3 |
| S4     | GPIO 35 | Sensor 4 |
| S5     | GPIO 32 | Sensor 5 |
| S6     | GPIO 33 | Sensor 6 |
| S7     | GPIO 25 | Sensor 7 |
| S8     | GPIO 26 | Sensor 8 (extremo derecho) |

**Nota:** Se usan pines ADC del ESP32 para lectura analógica.

### Motores y Puente H

**NOTA:** Este diseño **NO usa los pines EN** del puente H. El control de velocidad se hace mediante PWM en los pines IN.

#### Motor Izquierdo

| Función | ESP32 | Puente H | Descripción |
|---------|-------|----------|-------------|
| IN1 (PWM) | GPIO 27 | IN1 Motor A | PWM adelante |
| IN2 (PWM) | GPIO 14 | IN2 Motor A | PWM atrás |

#### Motor Derecho

| Función | ESP32 | Puente H | Descripción |
|---------|-------|----------|-------------|
| IN1 (PWM) | GPIO 13 | IN3 Motor B | PWM adelante |
| IN2 (PWM) | GPIO 4  | IN4 Motor B | PWM atrás |

#### Conexiones del Puente H (L298N como ejemplo)

| L298N | Conexión |
|-------|----------|
| VCC   | Batería + (6-12V para motores) |
| GND   | Batería - y GND ESP32 (tierra común) **CRÍTICO** |
| 5V    | **NO USAR** para ESP32 (alimenta ESP32 por USB separado) |
| **ENA**   | **Poner jumper en HIGH** (siempre habilitado) |
| IN1   | GPIO 27 (PWM adelante motor izq) |
| IN2   | GPIO 14 (PWM atrás motor izq) |
| OUT1  | Motor Izquierdo + |
| OUT2  | Motor Izquierdo - |
| **ENB**   | **Poner jumper en HIGH** (siempre habilitado) |
| IN3   | GPIO 13 (PWM adelante motor der) |
| IN4   | GPIO 4 (PWM atrás motor der) |
| OUT3  | Motor Derecho + |
| OUT4  | Motor Derecho - |

**⚠️ CRÍTICO para evitar Brownout:**
1. **Alimenta el ESP32 por USB** (no desde el L298N)
2. **Conecta GND común** entre ESP32, L298N y batería
3. **Pon jumpers en ENA y ENB** (pines EN siempre en HIGH)
4. **Batería separada** para los motores (6-12V, 1-2A mínimo)

#### Diagrama de conexión simplificado

```
        USB 5V                    Batería 6-12V
           |                            |
           |                            |
     ┌─────▼─────┐              ┌──────▼────────┐
     │   ESP32   │              │    L298N      │
     │           │              │               │
     │  GPIO 27──┼─────────────►│ IN1  [ENA=H]  │
     │  GPIO 14──┼─────────────►│ IN2   OUT1◄───┼──► Motor Izq
     │  GPIO 13──┼─────────────►│ IN3   OUT2◄───┼──►
     │  GPIO 4 ──┼─────────────►│ IN4  [ENB=H]  │
     │           │              │       OUT3◄───┼──► Motor Der
     │  GND ─────┼──────┬──────►│ GND   OUT4◄───┼──►
     └───────────┘      │       └───────────────┘
                        │
                   GND común ⚡ CRÍTICO
                   (Batería -)
```

**Leyenda:**
- `[ENA=H]` y `[ENB=H]` = Jumpers puestos (pines EN habilitados permanentemente)
- PWM se controla directamente desde GPIO 27, 14, 13, 15
- NO se usan cables desde ESP32 a ENA/ENB

## 📚 Librerías Requeridas

### PlatformIO (Recomendado)

El archivo `platformio.ini` ya incluye las dependencias:

```ini
[env:esp32dev]
platform = espressif32
board = esp32dev
framework = arduino
monitor_speed = 115200
lib_deps = 
    pololu/QTRSensors@^4.0.0
```

### Arduino IDE

Instalar desde el Library Manager:

1. **QTRSensors** - por Pololu
   - Buscar: "QTRSensors"
   - Versión: 4.0.0 o superior

## ⚙️ Configuración y Ajustes

### Pines (líneas 10-20)

Si necesitas cambiar los pines, modifica estas líneas:

```cpp
// Pines del sensor QTR-8A
const uint8_t SENSOR_PINS[] = {36, 39, 34, 35, 32, 33, 25, 26};

// Pines del motor izquierdo
#define MOTOR_IZQ_IN1 27
#define MOTOR_IZQ_IN2 14
#define MOTOR_IZQ_PWM 12

// Pines del motor derecho
#define MOTOR_DER_IN1 13
#define MOTOR_DER_IN2 15
#define MOTOR_DER_PWM 2
```

### Velocidad Base (línea 29)

Ajusta la velocidad base del robot (0-255):

```cpp
#define VELOCIDAD_BASE 150  // Rango: 0-255
```

- **100-120:** Velocidad baja (más control, ideal para curvas cerradas)
- **150-180:** Velocidad media (balanceada)
- **200-255:** Velocidad alta (rectas, requiere buen ajuste PID)

### Parámetros PID (líneas 32-34)

Estos valores controlan la respuesta del robot:

```cpp
#define KP 0.15  // Constante proporcional
#define KD 1.0   // Constante derivativa
#define KI 0.0   // Constante integral
```

#### ¿Cómo ajustar el PID?

1. **Empieza con:**
   - KP = 0.1
   - KD = 0
   - KI = 0

2. **Ajusta KP (Proporcional):**
   - Si el robot oscila mucho: **reduce KP** (ej: 0.05)
   - Si el robot no reacciona lo suficiente: **aumenta KP** (ej: 0.2)

3. **Ajusta KD (Derivativo):**
   - Añade KD gradualmente (ej: 0.5, 1.0, 2.0)
   - KD ayuda a suavizar las correcciones y reducir oscilaciones
   - Si el robot se vuelve inestable: **reduce KD**

4. **Ajusta KI (Integral):**
   - Normalmente no es necesario para seguidor de línea
   - Solo añadir si hay error constante (no centrado)
   - Valores muy pequeños (ej: 0.001, 0.01)

#### Valores recomendados según velocidad:

| Velocidad | KP | KD | KI | Comentario |
|-----------|----|----|----|----|
| 100-120 (lenta) | 0.1-0.15 | 0.5-1.0 | 0 | Ideal para comenzar |
| 150-180 (media) | 0.15-0.25 | 1.0-2.0 | 0 | Balanceado |
| 200-255 (rápida) | 0.2-0.4 | 2.0-5.0 | 0 | Requiere calibración fina |

### Configuración PWM (líneas 37-40)

```cpp
#define PWM_FREQ 5000     // Frecuencia PWM en Hz
#define PWM_RESOLUTION 8  // 8 bits (0-255)
#define PWM_CHANNEL_IZQ 0
#define PWM_CHANNEL_DER 1
```

- **PWM_FREQ:** 5000 Hz es adecuado para la mayoría de motores DC
- **PWM_RESOLUTION:** 8 bits permite valores 0-255

## 🚀 Instalación y Uso

### 1. Clonar o descargar el proyecto

```bash
cd qronova-linefollower
```

### 2. Instalar dependencias

Si usas PlatformIO, las librerías se instalarán automáticamente.

### 3. Armar el circuito

Sigue el diagrama de conexiones anterior.

### 4. Subir el código

- Seleccionar placa: **ESP32 Dev Module**
- Puerto COM correcto
- Upload

### 5. Calibración

1. **Abrir Serial Monitor** (115200 baud)
2. El robot pedirá calibración
3. **Durante 10 segundos:**
   - Mueve el robot lentamente sobre la línea
   - Asegúrate de que todos los sensores pasen sobre la línea
   - El LED del ESP32 parpadeará durante la calibración
4. Después de 10 segundos, el robot comenzará a seguir la línea automáticamente

### 6. Ajustes finos

Si el robot no sigue bien la línea:

1. **Primero:** Ajusta `VELOCIDAD_BASE` (reduce si oscila mucho)
2. **Luego:** Ajusta `KP` (aumenta si no reacciona, reduce si oscila)
3. **Finalmente:** Añade `KD` para suavizar (empieza con 0.5-1.0)

## 📊 Funcionamiento del Sistema

### Calibración Automática

- El sistema lee los valores máximos y mínimos de cada sensor
- Permite adaptarse a diferentes superficies e iluminación
- Duración: 10 segundos

### Lectura del Sensor

El QTR-8A retorna una posición ponderada (0-7000):
- **0:** Línea en el sensor 1 (extremo izquierdo)
- **3500:** Línea centrada (ideal)
- **7000:** Línea en el sensor 8 (extremo derecho)

### Control PID

```
Corrección = (Error × KP) + (Integral × KI) + (Derivada × KD)

Velocidad Motor Izquierdo = Velocidad Base + Corrección
Velocidad Motor Derecho = Velocidad Base - Corrección
```

**Ejemplo:**
- Si la línea está a la derecha (error +500)
- El motor izquierdo acelera
- El motor derecho desacelera
- El robot gira a la derecha para volver al centro

## 🔍 Debug y Monitor Serial

El código incluye una sección de debug comentada (línea 219-229).

Para ver los valores en tiempo real, descomenta estas líneas:

```cpp
Serial.print("Pos: ");
Serial.print(position);
Serial.print(" | Error: ");
Serial.print(error);
Serial.print(" | Corr: ");
Serial.print(correccion);
Serial.print(" | Izq: ");
Serial.print(velocidadIzq);
Serial.print(" | Der: ");
Serial.println(velocidadDer);
```

Verás en el Serial Monitor (115200 baud):

```
Pos: 3200 | Error: -300 | Corr: -45 | Izq: 105 | Der: 195
Pos: 3450 | Error: -50 | Corr: -7 | Izq: 143 | Der: 157
Pos: 3500 | Error: 0 | Corr: 0 | Izq: 150 | Der: 150
```

## 🐛 Troubleshooting

### ⚡ Brownout detector triggered (ESP32 se reinicia constantemente)

**Síntomas:** El ESP32 se reinicia en bucle mostrando "Brownout detector was triggered"

**Causa:** Insuficiente alimentación eléctrica - el ESP32 no recibe suficiente corriente.

**Soluciones CRÍTICAS:**

1. **✅ Alimentación dual (RECOMENDADO):**
   - ESP32: USB desde computadora/powerbank
   - Motores: Batería 6-12V separada (LiPo 7.4V o 6x AA)
   - **Conectar GND común** entre ambos

2. **✅ Batería adecuada para motores:**
   - Mínimo 1-2A de capacidad
   - 7.4V LiPo (2S) recomendado
   - 6-9V pilas alcalinas (6x AA o 9V)

3. **✅ NO alimentar ESP32 desde L298N:**
   - El pin 5V del L298N es insuficiente
   - Pérdida de voltaje en el regulador

4. **✅ Cable USB de calidad:**
   - Cables baratos tienen alta resistencia
   - Usar cable corto y grueso

5. **✅ Reducir consumo inicial:**
   - Bajar `VELOCIDAD_BASE` a 100-120
   - Probar sin motores primero

6. **Capacitor de bypass (opcional):**
   - 100-470µF entre 3.3V y GND del ESP32
   - Ayuda a filtrar picos de consumo

### El robot no sigue la línea

- **Verifica calibración:** Recalibra moviendo sobre toda la línea
- **Ajusta velocidad:** Reduce `VELOCIDAD_BASE`
- **Ajusta KP:** Empieza con valores bajos (0.1)
- **Verifica sensores:** Usa `mostrarSensores()` para ver lecturas

### El robot oscila mucho

- **Reduce KP:** Prueba valores más bajos (0.05-0.1)
- **Aumenta KD:** Añade amortiguamiento (0.5-1.5)
- **Reduce velocidad:** Baja `VELOCIDAD_BASE`

### El robot no reacciona lo suficiente

- **Aumenta KP:** Prueba valores más altos (0.2-0.3)
- **Verifica motores:** Asegúrate de que ambos funcionen igual
- **Verifica PWM:** Comprueba las conexiones del puente H

### Motores no se mueven o vibran

**Si los motores vibran o no giran correctamente:**

- **Verifica jumpers EN:** Los pines ENA y ENB deben tener jumpers (siempre en HIGH)
- **Verifica alimentación:** Brownout puede causar comportamiento errático
- **Verifica tierra común:** ESP32 y puente H deben compartir GND **CRÍTICO**
- **Prueba motores directo:** Conecta batería directamente para verificar funcionamiento
- **Verifica polaridad:** Puede que necesites invertir OUT+ y OUT-
- **Verifica código:** Asegúrate de usar la versión sin pines EN

**Si los motores no se mueven:**

- **Verifica alimentación:** Comprueba batería y puente H (voltaje suficiente)
- **Verifica jumpers:** ENA y ENB deben estar en posición HIGH
- **Verifica pines:** Comprueba conexiones IN1-IN4
- **Verifica batería:** Mínimo 6V y 1A de capacidad

### Sensor no calibra correctamente

- **Superficie:** Asegúrate de tener buen contraste (línea negra en blanco)
- **Altura:** El sensor debe estar a 3-5mm de la superficie
- **Tiempo:** Dale los 10 segundos completos de calibración
- **Movimiento:** Cubre todos los sensores sobre la línea

### Lectura de sensores errática

- **Altura del sensor:** Muy alto o muy bajo
- **Iluminación:** Evita luces muy fuertes o reflejos
- **Superficie:** Debe ser mate, no brillante
- **Alimentación:** Verifica voltaje estable del sensor

## 📈 Mejoras Futuras

Posibles mejoras que puedes implementar:

- [ ] Detección de intersecciones (todos los sensores ven negro)
- [ ] Detección de pérdida de línea
- [ ] Velocidad variable según curvatura
- [ ] Control PID adaptativo
- [ ] Modo de carrera (máxima velocidad)
- [ ] Almacenamiento de parámetros en EEPROM
- [ ] Control remoto vía WiFi/Bluetooth
- [ ] Telemetría en tiempo real
- [ ] Múltiples perfiles de pista

## 📝 Algoritmo Simplificado

```
1. Leer posición de la línea (0-7000)
2. Calcular error = posición - 3500
3. Calcular corrección PID
4. Aplicar corrección a los motores:
   - Motor izquierdo: velocidad_base + corrección
   - Motor derecho: velocidad_base - corrección
5. Repetir
```

## 📚 Referencias

- [QTRSensors Library - Pololu](https://github.com/pololu/qtr-sensors-arduino)
- [ESP32 PWM Tutorial](https://randomnerdtutorials.com/esp32-pwm-arduino-ide/)
- [PID Control Explained](https://www.ni.com/es-mx/innovations/white-papers/06/pid-theory-explained.html)

## 🎯 Consejos para Competencias

1. **Calibra antes de cada carrera**
2. **Ajusta velocidad según la pista** (más lenta para curvas cerradas)
3. **Prueba diferentes valores de PID** y guarda los mejores
4. **Mantén el centro de gravedad bajo**
5. **Usa neumáticos con buen agarre**
6. **Asegura bien todos los cables**
7. **Usa batería completamente cargada**

## 📄 Licencia

Este proyecto es de código abierto y puede ser usado libremente con fines educativos.

## 👨‍💻 Autor

Creado para el proyecto Qronova Line Follower

---

**¡Buena suerte con tu seguidor de línea! 🏁**

