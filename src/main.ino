#include <Arduino.h>
#include <QTRSensors.h>

// ============================================
// CONFIGURACIÓN DE PINES
// ============================================

// Pines del sensor QTR-8A (8 sensores analógicos)
const uint8_t SENSOR_PINS[] = {36, 39, 34, 35, 32, 33, 25, 26};
const uint8_t NUM_SENSORS = 8;

// Pines del motor izquierdo (sin usar EN, PWM directo en IN)
#define MOTOR_IZQ_IN1 27  // PWM adelante motor izquierdo
#define MOTOR_IZQ_IN2 14  // PWM atrás motor izquierdo

// Pines del motor derecho (sin usar EN, PWM directo en IN)
#define MOTOR_DER_IN1 13  // PWM adelante motor derecho
#define MOTOR_DER_IN2 4   // PWM atrás motor derecho (GPIO 4 es más seguro que 15)

// LED indicador de calibración
#define LED_BUILTIN 2

// ============================================
// CONFIGURACIÓN DEL SISTEMA
// ============================================

// Velocidad base de los motores (0-255)
#define VELOCIDAD_BASE 150

// Constantes del controlador PID
#define KP 0.15  // Constante proporcional
#define KD 1.0   // Constante derivativa
#define KI 0.0   // Constante integral (normalmente 0 para línea)

// Configuración PWM (4 canales: 2 por motor)
#define PWM_FREQ 5000     // Frecuencia PWM en Hz
#define PWM_RESOLUTION 8  // Resolución de 8 bits (0-255)
#define PWM_CHANNEL_IZQ_IN1 0  // Canal PWM para motor izq IN1
#define PWM_CHANNEL_IZQ_IN2 1  // Canal PWM para motor izq IN2
#define PWM_CHANNEL_DER_IN1 2  // Canal PWM para motor der IN1
#define PWM_CHANNEL_DER_IN2 3  // Canal PWM para motor der IN2

// ============================================
// VARIABLES GLOBALES
// ============================================

QTRSensors qtr;
uint16_t sensorValues[NUM_SENSORS];

// Variables PID
int lastError = 0;
int integral = 0;

// Estado de calibración
bool calibracionCompletada = false;

// ============================================
// FUNCIONES DE INICIALIZACIÓN
// ============================================

void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n=== Seguidor de Línea ESP32 + QTR-8A ===");
  
  // Configurar LED
  pinMode(LED_BUILTIN, OUTPUT);
  
  // Inicializar sensor QTR-8A
  initSensor();
  
  // Inicializar motores
  initMotores();
  
  // Calibrar sensor
  calibrarSensor();
  
  Serial.println("=== Sistema inicializado ===\n");
  Serial.println("¡Iniciando seguimiento de línea!");
}

void initSensor() {
  Serial.print("Inicializando sensor QTR-8A... ");
  
  // Configurar los pines del sensor
  qtr.setTypeAnalog();
  qtr.setSensorPins(SENSOR_PINS, NUM_SENSORS);
  
  // Ajustar resolución del ADC del ESP32 a 12 bits (0-4095) explícitamente
  analogReadResolution(12);
  
  Serial.println("OK");
}

void initMotores() {
  Serial.print("Inicializando motores (PWM en pines IN)... ");
  
  // Configurar 4 canales PWM (uno por cada pin IN)
  ledcSetup(PWM_CHANNEL_IZQ_IN1, PWM_FREQ, PWM_RESOLUTION);
  ledcSetup(PWM_CHANNEL_IZQ_IN2, PWM_FREQ, PWM_RESOLUTION);
  ledcSetup(PWM_CHANNEL_DER_IN1, PWM_FREQ, PWM_RESOLUTION);
  ledcSetup(PWM_CHANNEL_DER_IN2, PWM_FREQ, PWM_RESOLUTION);
  
  // Asociar canales PWM a los pines IN
  ledcAttachPin(MOTOR_IZQ_IN1, PWM_CHANNEL_IZQ_IN1);
  ledcAttachPin(MOTOR_IZQ_IN2, PWM_CHANNEL_IZQ_IN2);
  ledcAttachPin(MOTOR_DER_IN1, PWM_CHANNEL_DER_IN1);
  ledcAttachPin(MOTOR_DER_IN2, PWM_CHANNEL_DER_IN2);
  
  // Detener motores inicialmente
  detenerMotores();
  
  Serial.println("OK");
  Serial.println("NOTA: Los pines EN del puente H deben estar en HIGH (usa jumpers)");
}

void calibrarSensor() {
  Serial.println("\n=== Iniciando calibración del sensor ===");
  Serial.println("Mueve el robot sobre la línea durante 10 segundos...");
  Serial.println("El LED parpadeará durante la calibración\n");
  
  digitalWrite(LED_BUILTIN, HIGH);
  
  // Calibración durante 10 segundos (2500ms * 4 = 10 segundos)
  for (uint16_t i = 0; i < 400; i++) {
    qtr.calibrate();
    
    // Parpadear LED para indicar calibración
    if (i % 50 == 0) {
      digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
    }
    
    delay(25);
  }
  
  digitalWrite(LED_BUILTIN, LOW);
  
  Serial.println("=== Calibración completada ===\n");
  
  // Mostrar valores de calibración
  Serial.println("Valores mínimos calibrados:");
  for (uint8_t i = 0; i < NUM_SENSORS; i++) {
    Serial.print(qtr.calibrationOn.minimum[i]);
    Serial.print(" ");
  }
  Serial.println();
  
  Serial.println("Valores máximos calibrados:");
  for (uint8_t i = 0; i < NUM_SENSORS; i++) {
    Serial.print(qtr.calibrationOn.maximum[i]);
    Serial.print(" ");
  }
  Serial.println("\n");
  
  calibracionCompletada = true;
  
  delay(1000);
}

// ============================================
// FUNCIONES DE CONTROL DE MOTORES
// ============================================

void moverMotorIzquierdo(int velocidad) {
  // velocidad: -255 (atrás máximo) a 255 (adelante máximo)
  if (velocidad >= 0) {
    // Adelante: PWM en IN1, IN2 apagado
    ledcWrite(PWM_CHANNEL_IZQ_IN1, velocidad);
    ledcWrite(PWM_CHANNEL_IZQ_IN2, 0);
  } else {
    // Atrás: PWM en IN2, IN1 apagado
    ledcWrite(PWM_CHANNEL_IZQ_IN1, 0);
    ledcWrite(PWM_CHANNEL_IZQ_IN2, -velocidad);
  }
}

void moverMotorDerecho(int velocidad) {
  // velocidad: -255 (atrás máximo) a 255 (adelante máximo)
  if (velocidad >= 0) {
    // Adelante: PWM en IN1, IN2 apagado
    ledcWrite(PWM_CHANNEL_DER_IN1, velocidad);
    ledcWrite(PWM_CHANNEL_DER_IN2, 0);
  } else {
    // Atrás: PWM en IN2, IN1 apagado
    ledcWrite(PWM_CHANNEL_DER_IN1, 0);
    ledcWrite(PWM_CHANNEL_DER_IN2, -velocidad);
  }
}

void detenerMotores() {
  // Apagar todos los canales PWM
  ledcWrite(PWM_CHANNEL_IZQ_IN1, 0);
  ledcWrite(PWM_CHANNEL_IZQ_IN2, 0);
  ledcWrite(PWM_CHANNEL_DER_IN1, 0);
  ledcWrite(PWM_CHANNEL_DER_IN2, 0);
}

// ============================================
// CONTROL PID DEL SEGUIDOR DE LÍNEA
// ============================================

// La lógica principal se ha movido a computarPID() y al loop() para manejar intersecciones


// ============================================
// FUNCIÓN PARA MOSTRAR VALORES DE SENSORES
// ============================================

void mostrarSensores() {
  Serial.print("Sensores: ");
  for (uint8_t i = 0; i < NUM_SENSORS; i++) {
    Serial.print(sensorValues[i]);
    Serial.print("\t");
  }
  Serial.println();
}

// ============================================
// LOOP PRINCIPAL
// ============================================

// Umbral para considerar que un sensor ve negro (0-1000 calibrado)
// 0 = Blanco perfecto (mínimo calibrado)
// 1000 = Negro perfecto (máximo calibrado)
// Usamos 800 para ser estrictos y evitar sombras
#define UMBRAL_NEGRO 800

bool esInterseccion() {
  int sensoresEnNegro = 0;
  // Verificar cuántos sensores están viendo negro profundo
  for (uint8_t i = 0; i < NUM_SENSORS; i++) {
    if (sensorValues[i] > UMBRAL_NEGRO) {
      sensoresEnNegro++;
    }
  }
  // Si más de 6 sensores ven negro, es una T o cruz segura
  // (ajustar a 5 si la línea es delgada o 7 si es muy ancha)
  return sensoresEnNegro > 6;
}

void manejarInterseccion() {
  Serial.println("Intersección detectada (T) - Deteniendo permanentemente hasta intervención manual...");
  
  // 1. Detenerse por completo
  detenerMotores();
  
  // 2. ESPERAR BLOQUEADO hasta que el usuario mueva el robot fuera de la T
  // El robot no se moverá ni un milímetro hasta que detecte una línea normal
  // (es decir, hasta que dejemos de ver la intersección masiva)
  
  unsigned long lastStopDebugTime = 0;
  
  while (esInterseccion()) {
    // Leer sensores continuamente para saber si ya nos movieron
    qtr.readLineBlack(sensorValues);
    
    // Debug mientras está detenido
    if (millis() - lastStopDebugTime > 500) {
      lastStopDebugTime = millis();
      Serial.print("[DETENIDO] Sensores: ");
      for (uint8_t i = 0; i < NUM_SENSORS; i++) {
        Serial.print(sensorValues[i]);
        Serial.print('\t');
      }
      Serial.println(" -> Esperando salir de T...");
    }
    
    // Parpadeo rápido para indicar "ESTOY EN PAUSA / ERROR"
    digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
    delay(100); 
  }
  
  // Apagar LED al salir
  digitalWrite(LED_BUILTIN, LOW);
  
  // 3. Pequeña pausa de seguridad antes de arrancar de nuevo
  delay(500);
  Serial.println("Intersección despejada. Reanudando seguimiento...");
}

// Variables globales adicionales
unsigned long lastDebugTime = 0;

void loop() {
  if (calibracionCompletada) {
    // 1. Leer sensores y posición actual
    uint16_t position = qtr.readLineBlack(sensorValues);
    
    // Debug periódico cada 500ms
    if (millis() - lastDebugTime > 500) {
      lastDebugTime = millis();
      Serial.print("Pos: ");
      Serial.print(position);
      Serial.print(" | Sensores: ");
      for (uint8_t i = 0; i < NUM_SENSORS; i++) {
        Serial.print(sensorValues[i]);
        Serial.print('\t');
      }
      Serial.print(" | T detected: ");
      Serial.println(esInterseccion() ? "SI" : "NO");
    }

    // 2. Verificar si estamos en una T
    if (esInterseccion()) {
      // DEBUG: Mostrar por qué paró
      Serial.print("¡PARADA POR T! Valores: ");
      for (uint8_t i = 0; i < NUM_SENSORS; i++) {
        Serial.print(sensorValues[i]);
        Serial.print("\t");
      }
      Serial.println();
      
      manejarInterseccion();
    } else {
      // 3. Si no es T, seguir línea normalmente
      // Pasamos la posición que ya leímos para no leer dos veces
      computarPID(position);
    }
    
    // Pequeño delay para estabilidad
    delay(2);
  } else {
    // Si no está calibrado, detener motores
    detenerMotores();
  }
}

// Nueva función que recibe la posición ya leída
void computarPID(uint16_t position) {
  // Calcular error (0 = centro está en 3500)
  int error = position - 3500;
  
  // Componente proporcional
  float P = error * KP;
  
  // Componente integral
  integral += error;
  float I = integral * KI;
  
  // Componente derivativa
  int derivative = error - lastError;
  float D = derivative * KD;
  
  // Calcular corrección PID
  int correccion = P + I + D;
  
  // Limitar corrección
  correccion = constrain(correccion, -255, 255);
  
  // Calcular velocidades de cada motor
  // NOTA: Signos invertidos para corregir dirección de giro (Si huye, invertir +/-)
  int velocidadIzq = VELOCIDAD_BASE - correccion;
  int velocidadDer = VELOCIDAD_BASE + correccion;
  
  // Limitar velocidades
  velocidadIzq = constrain(velocidadIzq, -255, 255);
  velocidadDer = constrain(velocidadDer, -255, 255);
  
  // Aplicar velocidades a los motores
  moverMotorIzquierdo(velocidadIzq);
  moverMotorDerecho(velocidadDer);
  
  // Guardar error para siguiente iteración
  lastError = error;
}

// ============================================
// FUNCIONES OPCIONALES
// ============================================

/**
 * Función para recalibrar el sensor (llamar si es necesario)
 */
void recalibrar() {
  calibracionCompletada = false;
  calibrarSensor();
}

/**
 * Función para cambiar velocidad base durante ejecución
 */
void cambiarVelocidadBase(int nuevaVelocidad) {
  // No implementada en este ejemplo, pero se puede usar
  // modificando la constante VELOCIDAD_BASE
}

