const int RPWM = 9;
const int LPWM = 10;
const int R_EN = 7;
const int L_EN = 8;

const int SENSOR_RPM = 2;     // Pin de interrupcion en Arduino Uno
const int PULSOS_POR_VUELTA = 1;

volatile unsigned long contadorPulsos = 0;

unsigned long ultimoCalculo = 0;
unsigned long ultimoReporte = 0;
int rpm = 0;
int speedValue = 0;

void contarPulso() {
  contadorPulsos++;
}

void setup() {
  pinMode(RPWM, OUTPUT);
  pinMode(LPWM, OUTPUT);
  pinMode(R_EN, OUTPUT);
  pinMode(L_EN, OUTPUT);

  pinMode(SENSOR_RPM, INPUT_PULLUP);

  digitalWrite(R_EN, HIGH);
  digitalWrite(L_EN, HIGH);

  analogWrite(RPWM, 0);
  analogWrite(LPWM, 0);

  Serial.begin(9600);
  attachInterrupt(digitalPinToInterrupt(SENSOR_RPM), contarPulso, FALLING);

  Serial.println("Envia un numero del 0 al 9 para velocidad");
}

void loop() {
  if (Serial.available() > 0) {
    char c = Serial.read();

    if (c >= '0' && c <= '9') {
      int nivel = c - '0';
      speedValue = map(nivel, 0, 9, 0, 255);

      analogWrite(LPWM, 0);
      analogWrite(RPWM, speedValue);

      Serial.print("Nivel: ");
      Serial.print(nivel);
      Serial.print("  PWM: ");
      Serial.println(speedValue);
    }
  }

  if (millis() - ultimoCalculo >= 1000) {
    noInterrupts();
    unsigned long pulsos = contadorPulsos;
    contadorPulsos = 0;
    interrupts();

    rpm = (pulsos * 60) / PULSOS_POR_VUELTA;
    ultimoCalculo = millis();
  }

  if (millis() - ultimoReporte >= 1000) {
    Serial.print("RPM: ");
    Serial.println(rpm);
    ultimoReporte = millis();
  }
}