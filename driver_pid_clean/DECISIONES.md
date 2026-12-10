# Port a NUCLEO-F334R8 — retrabajo de hardware y decisiones abiertas

Esta carpeta contiene el port directo de `reference/arduino/pid_motor.ino` a la NUCLEO-F334R8. El controlador se comporta igual que el original, con las mismas ganancias, el mismo algoritmo, los mismos mensajes y los mismos nombres de variables y funciones. Un test de host lo compara paso a paso contra una transcripción literal del `.ino` (diferencia máxima de mando: 7.6e-6 V).

No se agregó ninguna función nueva. Abajo se listan los cambios de hardware que pide el cambio de micro y los riesgos identificados, con sus opciones y su costo, para decidir cuáles aplicar.

## 1. Qué cambia respecto al Arduino

Solo lo necesario para el cambio de micro, o lo que pide la SPEC para el port:

| Aspecto | Arduino Mega | Este port | Motivo |
|---|---|---|---|
| Periodo de control | `millis()` en `loop()`; `dt` medido (20–26 ms) | Interrupción de TIM6 cada 20 ms; `dt = PERIODO_MS · 0.001` fijo | Las ganancias se ajustaron para 20 ms |
| PWM | ~490 Hz, 256 pasos, `analogWrite(255 - pwmMotor)` | 1 kHz, 1000 pasos; el BJT se invierte con la polaridad LOW del canal | Mismo mando en volts y más resolución |
| ADC | 10 bits, referencia `V_ADC` = 4.91 V | 12 bits, `V_ADC` = 3.3 V y constante `TACHO_DIVIDER_GAIN` | El ADC de la STM32 llega a 3.3 V (ver §2) |
| `RPM_MAX` | `= RPM_CAL` | 222 rpm, independiente | Recalibrar no cambia el límite de la consola |
| Consola | `Serial`, bloqueante | USART2 por interrupción, sin bloquear el lazo | Mismos mensajes y mismo protocolo. Se rechazan las líneas con `x`/`X`, porque `strtof` de la STM32 acepta hexadecimal y el AVR no |
| Reporte | Último campo `analogWrite=` | Último campo `CCR=` (0–1000) | Ya no hay inversión en software |

Sin cambios: `KP`, `KI`, `KD`, el filtro de la derivada (0.08 s), el anti-windup, la saturación a `min(V_MAX, V_FUENTE)` y el paro inmediato con `0`.

## 2. Retrabajo de hardware

| # | Cambio | Referencia (esquemático rev. C) | ¿Necesario? | Por qué |
|---|---|---|---|---|
| 1 | Divisor en la entrada del ADC: **R20 = 22 kΩ en serie, R21 = 10 kΩ a GND** | R20 / R21, hoja 2 | **Sí** | PA0 es un pin TTa: opera hasta VDDA + 0.3 V = 3.6 V y su máximo absoluto es 4.0 V (DS9994, tablas 16 y 19). El acondicionador entrega ~3.6 V a 222 rpm, justo en el límite de operación, y el ADC satura en 3.3 V, que equivale a ~203 rpm: arriba de eso el lazo ve una velocidad menor a la real y lleva el motor al tope. Con el divisor, ~1.13 V a 222 rpm, y < 3.75 V aunque un TL082 se sature en +12 V. |
| 2 | 1N5817 o 1N5819 de PA0 (cátodo) a GND (ánodo) | Nota de la hoja 2 (sustituye a D2 BAT54S de la rev. B) | Opcional | Con el divisor del punto 1 ya no hace falta clamp hacia +3V3. Este diodo cubre solo una falla negativa de U2B; sin él, R20 limita la corriente a ~0.4 mA, dentro de los ±5 mA que admite PA0. |
| 3 | Pull-up de 10 kΩ de PC7 a +3V3 | R3, hoja 1 | Recomendado | Mientras el MCU está en reset o se está programando, el pin del PWM queda flotando: Q2 se corta y el motor recibe los 26 V. En el Mega pasaba lo mismo durante el reset. Con R3, el motor se queda apagado. |
| 4 | Verificar R9 y que U1A y U2B no compartan salida | R9, hoja 2 | **Sí, antes de calibrar** | R9 no aparece en el diagrama de Proteus. Si R9 ≠ R10, la ganancia del acondicionador no es +0.5; si dos salidas están unidas, los TL082 pueden dañarse. |
| 5 | Tierras de 3.3 V, 12 V, ±12 V y 26 V unidas en estrella | Hojas 1 y 2 | Igual que antes | Confirmar en el armado. |
| 6 | 100 nF de PA0 a GND | Nota de la hoja 2 | Opcional | Mejora el muestreo del ADC con la impedancia del divisor. |

**Cambio respecto a la rev. B del esquemático:** ahí eran R20 = 10 kΩ / R21 = 22 kΩ + D2 BAT54S. El BAT54S es SMD y difícil de conseguir; intercambiando las dos resistencias se prescinde de él sin componentes nuevos. Costo: menos resolución (~1400 cuentas a 222 rpm en lugar de ~3070; el Mega tenía ~750). La impedancia vista por el ADC no cambia (~6.9 kΩ).

**Sin cambios:** motor, fuente, driver (Q1, Q2, R1, R2, D1) y acondicionador. Con lógica de 3.3 V, la corriente de base es (3.3 − 0.7) V / 800 Ω ≈ 3.2 mA y Q2 sigue saturando.

**Costo total:** 3 resistencias (R3, R20, R21), más un diodo y un capacitor opcionales, todos de agujero pasante.

**Calibración:** el divisor y el ADC de 3.3 V cambian la escala, así que hay que volver a medir `V_ADC`, `TACHO_DIVIDER_GAIN`, `V_CERO`, `V_CAL` y `RPM_CAL` en `App/config/app_config.h`. Si no se recalibra, cambia la ganancia efectiva del lazo sin tocar las K. El procedimiento está en `README.md` (raíz), sección "Calibración".

## 3. Riesgos identificados y opciones

| Riesgo | Qué puede pasar | Opción | Costo | ¿Cambia las K? | En este port |
|---|---|---|---|---|---|
| Banda suelta o tacómetro desconectado | La medición se queda en 0, el integrador sube a 24 V y el motor queda a tope sin control | Detector: mando ≥ 80 % del tope durante > 2 s con velocidad < 5 % de `RPM_MAX` → apagar el motor y avisar. Hay una implementación de referencia con test en `../driver_pid/App/core/tacho_model.c` (`tacho_loss_update`) | ~20 líneas | No | No incluido (igual que el original) |
| Reloj distinto tras regenerar el `.ioc` | Si CubeMX deja SYSCLK en 64 MHz (valor por defecto de la NUCLEO), TIM6 da 44.4 Hz en vez de 50 Hz: el `dt` real deja de ser 20 ms y cambia la ganancia efectiva sin aviso | Revisar `docs/IOC_CONFIG.md` después de cada regeneración, o comprobar la frecuencia de TIM6 al arrancar (referencia: `timing_is_valid` en `../driver_pid/App/app.c`) | Revisión, o ~20 líneas | No | El `.ioc` está verificado; sin comprobación al arrancar |
| Calibración pendiente | Escala de rpm incorrecta → cambia la ganancia efectiva | Procedimiento de calibración del README | Tiempo de banco | Indirectamente | Constantes marcadas `TODO: remeasure` |
| Sobrevoltaje en PA0 | Lectura saturada; posible daño del pin | §2, puntos 1 y 2 | Hardware | No | Depende del hardware |
| PC7 flotando en reset | Motor a 26 V durante el reset o la programación | §2, punto 3 | Hardware | No | Depende del hardware. El firmware arranca el PWM con `CCR = 0` |
| Firmware colgado | El PWM se queda con el último ciclo de trabajo | Watchdog IWDG (~100 ms), refrescado en el lazo principal | Configuración en CubeMX + 1 línea | No | No incluido |
| Pausar el MCU con el depurador | TIM3 sigue sacando el último ciclo de trabajo con el lazo detenido | Cortar los 26 V antes de pausar | Práctica de banco | No | — |
| Falla de lectura del ADC | No se puede controlar sin medición | En ese tick se apaga el PWM; si la HAL falla al arrancar, `Error_Handler()` | — | No | Incluido |
| Subir la frecuencia del PWM | R1 carga la compuerta de Q1 lento; Q1 se calienta en zona lineal | Mantener ≤ 1–2 kHz | — | No | 1 kHz en el `.ioc` |

## 4. Mejoras a futuro

`docs/RIESGOS_MEJORAS.md` §2 lista nueve mejoras (encoder, subir el corte del filtro, driver de compuerta, sensor de corriente, observador, identificación del modelo con CSV, IWDG, VREFINT, capacitor en PA0) e indica cuáles cambian las K. Las que dicen "sí" requieren volver a sintonizar en el banco.

## 5. Referencias

- `README.md` (raíz): cableado, calibración paso a paso, uso de la consola y checklist de banco.
- `hardware/Esquematico PID motor STM32.pdf`: esquemático rev. C.
- `docs/LECCIONES.md`: por qué las ganancias son las que son y para qué sistema valen.
- `docs/SPEC.md`, `docs/IOC_CONFIG.md`, `docs/RIESGOS_MEJORAS.md`, `docs/MAPPING.md`.
- `driver_pid/`: la misma base, con el detector de tacómetro perdido y la comprobación de relojes al arrancar ya integrados, como referencia.
