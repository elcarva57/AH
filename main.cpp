#include <Arduino.h>

// --- CONFIGURACIÓN DEL USUARIO ---
const float AVANCE_POR_VUELTA = 5.2;  // Cuántos cm avanza el techo por cada vuelta (Modifica este valor)
const float DISTANCIA_TOTAL = 200.0;  // Distancia total del recorrido en cm (Techo totalmente abierto)
const float DISTANCIA_FRENADO = 40.0; // Cm antes del final donde empezará a frenar (Ej: empieza a frenar a los 160cm)

const int PWM_MAX = 255; // Velocidad máxima de marcha (0 a 255)
const int PWM_MIN = 60;  // Velocidad mínima para que el motor tenga fuerza y no se cale

// --- PINES DEL ARDUINO ---
const int PIN_SENSOR = 2; // Sensor Hall magnético conectado al pin D2 (Sporta interrupciones)
const int R_EN = 7;
const int L_EN = 8;
const int RPWM = 5; // Pin PWM para ABRIR
const int LPWM = 6; // Pin PWM para CERRAR

// --- VARIABLES GLOBALES ---
volatile long pulsosEncoder = 0; // "volatile" porque se usa dentro de la interrupción
float distanciaActual = 0.0;
int velocidadActual = PWM_MAX;

// Función que se ejecuta cada vez que el imán pasa por el sensor
void contarPulso()
{
  // NOTA: Si el motor puede girar en ambos sentidos, aquí idealmente necesitarías un
  // codificador de doble canal (A y B) para saber si sumas o restas.
  // Si es de un solo imán, asumiremos que sumamos al abrir.
  pulsosEncoder++;
}

void setup()
{
  Serial.begin(9600);

  pinMode(R_EN, OUTPUT);
  pinMode(L_EN, OUTPUT);
  pinMode(RPWM, OUTPUT);
  pinMode(LPWM, OUTPUT);

  // Habilitamos el BTS7960
  digitalWrite(R_EN, HIGH);
  digitalWrite(L_EN, HIGH);

  // Configurar pin del sensor con resistencia Pull-Up interna
  pinMode(PIN_SENSOR, INPUT_PULLUP);
  // Interrupción: ejecuta 'contarPulso' cuando el pin pasa de HIGH a LOW (FALLING)
  attachInterrupt(digitalPinToInterrupt(PIN_SENSOR), contarPulso, FALLING);
}

void loop()
{
  // 1. Calcular distancia actual en base a los pulsos
  // (Asumiendo 1 pulso = 1 vuelta. Si tu imán está en el eje del motor y tiene reducción, divide por la reducción)
  distanciaActual = pulsosEncoder * AVANCE_POR_VUELTA;

  // 2. Controlar la velocidad según la distancia (Lógica de frenado)
  if (distanciaActual >= DISTANCIA_TOTAL)
  {
    // Techo completamente abierto -> Detener motor
    velocidadActual = 0;
    analogWrite(RPWM, 0);
    analogWrite(LPWM, 0);
    Serial.println("¡TECHO ABIERTO DEL TODO! Motor Detenido.");
  }
  else if (distanciaActual >= (DISTANCIA_TOTAL - DISTANCIA_FRENADO))
  {
    // El techo entró en la zona de frenado -> Calculamos velocidad proporcional
    float distanciaRestante = DISTANCIA_TOTAL - distanciaActual;

    // Regla de tres para mapear la distancia restante al rango de velocidad (PWM_MIN a PWM_MAX)
    velocidadActual = PWM_MIN + (distanciaRestante / DISTANCIA_FRENADO) * (PWM_MAX - PWM_MIN);

    // Asegurar que no baje del mínimo para que no se quede encallado por el peso
    if (velocidadActual < PWM_MIN)
      velocidadActual = PWM_MIN;

    analogWrite(RPWM, velocidadActual);
    analogWrite(LPWM, 0); // Sentido de apertura activo

    Serial.print("Frenando... Distancia: ");
    Serial.print(distanciaActual);
    Serial.print(" cm | PWM enviado: ");
    Serial.println(velocidadActual);
  }
  else
  {
    // Marcha normal a velocidad máxima
    velocidadActual = PWM_MAX;
    analogWrite(RPWM, velocidadActual);
    analogWrite(LPWM, 0);

    Serial.print("Abriendo... Distancia: ");
    Serial.print(distanciaActual);
    Serial.print(" cm | Velocidad: MAX");
  }

  delay(100); // Pequeña pausa para no saturar el monitor serie
}