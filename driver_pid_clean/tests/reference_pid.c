/*
 * Literal transcription of actualizarControl() and of the reference-update
 * part of leerConsola() from reference/arduino/pid_motor.ino, for the host
 * equivalence test (docs/SPEC.md §7.1). Kept in the original's names and
 * style on purpose: DO NOT "clean up" this file.
 *
 * Only hardware calls are replaced:
 *  - step 1 (8x analogRead -> voltaje -> rpm) is replaced by an injected rpm;
 *  - analogWrite() calls are dropped (pwmMotor is still computed).
 * Constants are the original literals, NOT app_config.h, so the test also
 * proves app_config.h carries the same gains and limits.
 */
#include "reference_pid.h"

/* Arduino.h equivalents */
#define PI 3.1415926535897932384626433832795
#define min(a, b) ((a) < (b) ? (a) : (b))
#define max(a, b) ((a) > (b) ? (a) : (b))
#define constrain(amt, low, high) ((amt) < (low) ? (low) : ((amt) > (high) ? (high) : (amt)))

static const float V_FUENTE = 26.0f;
static const float V_MAX = 24.0f;
static const float KP = 0.0618f;
static const float KI = 1.3720f;
static const float KD = 0.0081f;

float refRPM = 0, voltaje = 0, rpm = 0, errorRad = 0;
float omegaAnterior = 0, derivada = 0, integralV = 0;
float mandoLibre = 0, mandoV = 0;
int pwmMotor = 0;

void reference_reset(void)
{
    refRPM = 0; voltaje = 0; rpm = 0; errorRad = 0;
    omegaAnterior = 0; derivada = 0; integralV = 0;
    mandoLibre = 0; mandoV = 0;
    pwmMotor = 0;
}

/* leerConsola(), lines 40-44, after validation. */
void reference_set_ref(float valor)
{
    refRPM = valor;
    if (refRPM == 0) {
        integralV = 0;
        /* analogWrite(PIN_PWM, 255);  Paro inmediato al recibir 0 */
    }
}

void reference_actualizarControl(float rpm_medido, float dt)
{
  // 1. (replaced) Promediar ocho lecturas y convertir cuentas del ADC a voltios.
  rpm = rpm_medido;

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
  /* analogWrite(PIN_PWM, 255 - pwmMotor); */
}
