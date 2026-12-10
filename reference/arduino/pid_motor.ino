//Arduino Mega 2560. Monitor serial: 115200, Nueva linea.
// Envia las rpm deseadas. Envia 0 para apagar.
#include <Arduino.h>
#include <stdlib.h>
#include <math.h>

const byte PIN_PWM = 9;
const byte PIN_TACO = A0;
const float V_ADC = 4.91f;       // Referencia DEFAULT del Mega. Ajustar al valor medido.
const float V_CERO = 0.007f;      // A0 con el eje detenido
const float V_CAL = 3.6f;      // Voltaje de calibracion con el eje girando
const float RPM_CAL = 222.0f;   // Sustituir por las rpm medidas al mismo tiempo
const float RPM_MAX = RPM_CAL;  // Limite para comandos de esta prueba

const float V_FUENTE = 26.0f;   // Voltaje real que alimenta el motor
const float V_MAX = 24.0f;      // Tope del mando promedio solicitado
const float KP = 0.0618f;          // Ganancias iniciales para probar solo P
const float KI = 1.3720f;
const float KD = 0.0081f;
const unsigned long PERIODO_MS = 20;

float refRPM = 0, voltaje = 0, rpm = 0, errorRad = 0;
float omegaAnterior = 0, derivada = 0, integralV = 0;
float mandoLibre = 0, mandoV = 0;
int pwmMotor = 0;
unsigned long ultimoControl = 0, ultimoReporte = 0;

void leerConsola() {
  static char linea[20];
  static byte n = 0;
  static bool larga = false;
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') {
      if (n == 0 && !larga) continue;  // Tambien admite CR+LF
      linea[n] = '\0';
      char *fin;
      float valor = strtod(linea, &fin);
      if (!larga && fin != linea && *fin == '\0' && valor >= 0 && valor <= RPM_MAX) {
        refRPM = valor;
        if (refRPM == 0) {
          integralV = 0;
          analogWrite(PIN_PWM, 255);  // Paro inmediato al recibir 0
        }
        Serial.print(F("Referencia aceptada (rpm): "));
        Serial.println(refRPM);
      } else {
        Serial.println(F("Referencia invalida. Envia solo un numero en el rango."));
      }
      n = 0;
      larga = false;
    } else if (n < sizeof(linea) - 1) {
      linea[n++] = c;
    } else {
      larga = true;
    }
  }
}

void actualizarControl(float dt) {
  // 1. Promediar ocho lecturas y convertir cuentas del ADC a voltios.
  unsigned int suma = 0;
  for (byte i = 0; i < 8; i++) suma += analogRead(PIN_TACO);
  voltaje = suma * V_ADC / (8.0f * 1023.0f);
  rpm = max(0.0f, voltaje - V_CERO) * RPM_CAL / (V_CAL - V_CERO);

  // 2. La consola usa rpm. El PID trabaja en rad/s y entrega voltios.
  const float rpmARad = 2.0f * PI / 60.0f;
  float omega = rpm * rpmARad;
  errorRad = (refRPM - rpm) * rpmARad;

  // 3. Derivar la velocidad medida y filtrar el ruido con tau = 0.08 s.
  float pendiente = (omega - omegaAnterior) / dt;
  derivada += dt / (0.08f + dt) * (pendiente - derivada);
  omegaAnterior = omega;

  float limite = min(V_MAX, V_FUENTE);
  if (refRPM == 0) {
    integralV = 0;
    mandoLibre = 0;
    mandoV = 0;
  } else {
    float pd = KP * errorRad - KD * derivada;
    float incremento = KI * errorRad * dt;
    float actual = pd + integralV;
    // Frenar la acumulacion si la integral empuja mas hacia la saturacion.
    if ((incremento > 0 && actual < limite) || (incremento < 0 && actual > 0)) {
      integralV += constrain(incremento, min(0.0f, -actual), max(0.0f, limite - actual));
    }
    mandoLibre = pd + integralV;
    mandoV = constrain(mandoLibre, 0.0f, limite);
  }

  // 4. Escalar a 8 bits y aplicar una sola inversion por el BJT.
  pwmMotor = (int)(255.0f * mandoV / V_FUENTE + 0.5f);
  analogWrite(PIN_PWM, 255 - pwmMotor);
}

void setup() {
  digitalWrite(PIN_PWM, HIGH);  // Preparar nivel de apagado antes de activar la salida
  pinMode(PIN_PWM, OUTPUT);
  analogReference(DEFAULT);
  Serial.begin(115200);
  Serial.print(F("PID listo. Envia rpm entre 0 y "));
  Serial.println(RPM_MAX);
  ultimoControl = millis();
}

void loop() {
  leerConsola();
  unsigned long ahora = millis();
  unsigned long transcurrido = ahora - ultimoControl;
  if (transcurrido >= PERIODO_MS) {
    ultimoControl = ahora;
    actualizarControl(transcurrido * 0.001f);
  }
  if (ahora - ultimoReporte >= 250) {
    ultimoReporte = ahora;
    Serial.print(F("Ref=")); Serial.print(refRPM, 1);
    Serial.print(F(" rpm | A0=")); Serial.print(voltaje, 3);
    Serial.print(F(" V | Med=")); Serial.print(rpm, 1);
    Serial.print(F(" rpm | Error=")); Serial.print(errorRad, 2);
    Serial.print(F(" rad/s | PID libre=")); Serial.print(mandoLibre, 2);
    Serial.print(F(" V | Mando=")); Serial.print(mandoV, 2);
    Serial.print(F(" V | PWM motor=")); Serial.print(pwmMotor * 100.0f / 255.0f, 1);
    Serial.print(F("% | analogWrite=")); Serial.println(255 - pwmMotor);
  }
}