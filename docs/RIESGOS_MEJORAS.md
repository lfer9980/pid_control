# Riesgos, mejoras y errores detectados

Revisión del sistema original (Arduino Mega + driver 2N2222/IRFZ44N + tacómetro analógico) y de su port a NUCLEO-F334R8.

Referencias cruzadas:

- `docs/LECCIONES.md` — modelo, polos y fundamento del controlador.
- `docs/SPEC.md` — requisitos del port.
- `hardware/Esquematico PID motor STM32.pdf` — hojas 1 y 2.
- `docs/MAPPING.md` §10 — dónde quedó mitigado cada riesgo en el firmware, con detalle.

La columna **¿Cambia las K?** indica si el punto altera la dinámica del lazo. Según `CLAUDE.md`, todo lo que diga "sí" queda **fuera del alcance del port** y requiere volver a validar las ganancias en el banco.

## 1. Riesgos

Cosas que pueden dañar hardware o dejar el motor sin control.

| ID | Riesgo | Consecuencia | Mitigación | Dónde | ¿Cambia las K? | Estado |
|---|---|---|---|---|---|---|
| RI1 | El acondicionador entrega ~3.6 V a 222 rpm, y los TL082 a ±12 V pueden sacar hasta ~±10 V en falla | Lectura saturada sobre 3.3 V; el pin PA0 puede dañarse | Divisor R20 22 kΩ (serie) / R21 10 kΩ (a GND): ≈ 1.13 V a 222 rpm y < 3.75 V con un TL082 saturado en +12 V (máx. absoluto 4.0 V), sin clamp. Opcional: 1N5817 de PA0 a GND para fallas negativas | Esquemático hoja 2; `core/tacho_model.c` | No (recalibrar) | Pendiente de hardware |
| RI2 | Pin PWM flotante durante el reset o la programación | El BJT queda cortado → la compuerta sube a 12 V → motor a 26 V completos | Pull-up R3 de 10 kΩ en PC7 + pull-up interno + `CCR = 0` antes de habilitar el canal (con el canal deshabilitado el pin queda en Hi-Z, RM0364 tabla 73) | Hoja 1; `adapters/motor_pwm.c` | No | Pendiente de hardware |
| RI3 | Banda suelta o tacómetro desconectado | El error nunca baja, el integrador se va a 24 V y el motor queda sin control | Detector: mando ≥ 80 % del tope por > 2 s con velocidad < 5 % → apagar y reportar falla | `core/tacho_model.c` (`tacho_loss_update`), llamado desde `app.c` | No | Mitigado; verificar en banco |
| RI4 | Subir la frecuencia del PWM | R1 (10 kΩ) carga la compuerta del IRFZ44N lento; el MOSFET pasa tiempo en zona lineal y se calienta | Mantener ≤ 1–2 kHz (SPEC: 1 kHz) | `.ioc`; `app.c` lo comprueba al arrancar | No | Mitigado |
| RI5 | Tierras no unidas | El PWM y el ADC no tienen referencia común; comportamiento errático | Unir 3.3 V, 12 V, ±12 V y 26 V en un punto (estrella) | Hojas 1 y 2 | No | Verificar en el armado |
| RI6 | No recalibrar `V_ZERO` y `V_CAL` tras agregar el divisor y cambiar a un ADC de 3.3 V | La conversión a rpm queda mal escalada → **cambia la ganancia efectiva del lazo sin tocar las K** | Procedimiento de calibración del README; constantes marcadas `TODO: remeasure` | `app_config.h` | Indirectamente | Pendiente |
| RI7 | La segunda etapa inversora del Proteus no es clara: no se ve su resistencia de entrada (R9) y parecen unirse dos salidas | Ganancia distinta de la supuesta, o dos salidas de op-amp en corto | Verificar en el protoboard el valor de R9 y que U1A y U2B no compartan salida | Hoja 2 | Indirectamente | Verificar |
| RI8 | La función alterna de PC7 (TIM3_CH2) y el reloj de los timers no están verificados | PWM sin salida o a otra frecuencia | Verificado: AF2 (DS9994 + DB de CubeMX), timers de APB1 a 72 MHz (RM0364 §8.2.10); el firmware mide TIM6/TIM3 al arrancar | `.ioc`; `docs/IOC_CONFIG.md`; `app.c` | No | Mitigado |
| RI9 | Detener el MCU con el depurador | TIM3 puede seguir sacando el último ciclo de trabajo con el lazo detenido | No depurar con el motor energizado, o cortar los 26 V antes de pausar | Banco | No | Práctica |

## 2. Mejoras

Ordenadas por impacto.

| ID | Mejora | Beneficio | Costo / nota | ¿Cambia las K? |
|---|---|---|---|---|
| M1 | Cambiar el tacómetro analógico por un encoder (en *encoder mode* del timer) | Medición digital, sin filtro de 0.75 Hz, sin ruido de escobillas; elimina el elemento más lento del lazo | Encoder + acople mecánico | **Sí** |
| M2 | Subir el corte del Sallen-Key a ~5–10 Hz (capacitores más chicos) | El modelo y el banco coinciden; el diseño por asignación de polos se vuelve útil | Un par de capacitores; más rizo en la medición | **Sí** |
| M3 | Driver de compuerta (p. ej. TC4420) o MOSFET de nivel lógico en lugar del pull-up de 10 kΩ | Conmutación rápida; permite un PWM de ~20 kHz (inaudible) con menos calor | Un CI más | No (si el mando se mantiene en volts) |
| M4 | Medir corriente (shunt + amplificador, o INA219) | Habilita la realimentación de estados del reporte, protección por sobrecorriente o lazos en cascada | Hardware + canal de ADC | Sí, si se usa en el control |
| M5 | Observador de estados (estimar *i* a partir de ω y del modelo) | Realimentación de estados sin sensor de corriente | Solo firmware; depende de la calidad del modelo | Sí |
| M6 | Registrar escalones en CSV e identificar el modelo en MATLAB | Corrige el ~10 % de error en b y J (el modelo predice 244 rpm a 26 V; el banco midió 222) | Solo firmware + MATLAB | No (mejora el análisis) |
| M7 | IWDG (watchdog independiente) | Si el firmware se cuelga, el MCU se reinicia y el pull-up deja el motor apagado | Configuración | No |
| M8 | Usar VREFINT para medir VDDA real | La conversión del ADC no depende de suponer 3.3 V exactos | Firmware | No |
| M9 | Capacitor de 100 nF en PA0 | Mejor muestreo del ADC con la impedancia del divisor | Un capacitor | No |

## 3. Errores detectados

### En el diseño y el reporte

| ID | Error | Efecto | Corrección |
|---|---|---|---|
| E1 | El diseño por asignación de polos supuso que se podía medir la corriente | La K del reporte, [−0.969, −1.390] para polos en −1 y −170, no se podía implementar → prueba y error | Documentar el PID como realimentación de estados equivalente (ver `LECCIONES.md` §2) |
| E2 | El modelo de diseño omitió el filtro del tacómetro | El sistema real tiene al menos 6 polos; los polos diseñados no describían el banco | Incluir el filtro en el modelo, o aplicar M1 o M2 |
| E3 | El reporte describe realimentación de estados, pero el código es un PID | Incongruencia entre lo documentado y lo implementado | Presentar los polos obtenidos por ingeniería inversa (−1.30, −86.2, −362.3) y validar con el modelo completo |
| E4 | Errata: "α₀ − a₀ = 9999.8" | Número incorrecto en el reporte | 170 − 30 000 = −29 830 (coincide con Kc) |
| E5 | b y J salieron de un solo punto de operación y de una estimación de τ | ~10 % de error en la velocidad final predicha | M6 |
| E6 | La matriz B aparece como fila [0, 1/L] | Notación inconsistente | B es columna: [0; 1/L] |

### En el código original

| ID | Error | Corrección en el port |
|---|---|---|
| E7 | Comentario "Ganancias iniciales para probar solo P" desactualizado | Eliminarlo; documentar el origen de las K |
| E8 | `RPM_MAX = RPM_CAL`: el límite de la consola depende de la calibración | Constantes independientes |
| E9 | El `dt` se mide con `millis()` en el `loop()`, con jitter | Periodo fijo de 20 ms con TIM6 |
| E10 | Variables en español, sin unidades y globales | Identificadores en inglés con unidad en el nombre; estado del PID en una `struct` |
| E11 | La inversión del BJT (`255 - pwm`) está en la lógica de aplicación | Polaridad LOW del canal del timer, en un solo lugar |
| E12 | No hay protección si se pierde la señal del tacómetro | RI3 de este documento |

## 4. Lo que se hizo bien (conservar)

- **PI-D:** la derivada actúa sobre la medición; no hay pico de voltaje al cambiar la referencia.
- **Derivada filtrada** (τ = 80 ms) y Kd pequeña: limita el ruido del tacómetro.
- **Anti-windup por integración condicional:** correcto y con límite simétrico.
- **El PID trabaja en unidades físicas** (rad/s → V): es lo que permite portarlo sin cambiar las K.
- **Paro inmediato con referencia 0**, sin esperar al siguiente ciclo.
- **Consola robusta:** tolera CR+LF, rechaza líneas largas y basura después del número.
- **Diodo freewheeling** agregado al detectar el calentamiento del MOSFET.
