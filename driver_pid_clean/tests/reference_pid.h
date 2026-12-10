/* Original Arduino controller, transcribed for the equivalence test. */
#ifndef REFERENCE_PID_H
#define REFERENCE_PID_H

extern float refRPM, voltaje, rpm, errorRad;
extern float omegaAnterior, derivada, integralV;
extern float mandoLibre, mandoV;
extern int pwmMotor;

void reference_reset(void);
void reference_set_ref(float valor);
void reference_actualizarControl(float rpm_medido, float dt);

#endif
