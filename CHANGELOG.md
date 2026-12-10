# Changelog

Cambios del port del control PID de velocidad (Arduino Mega 2560 → NUCLEO-F334R8). Formato basado en [Keep a Changelog](https://keepachangelog.com/es-ES/1.1.0/).

Nada de lo siguiente se ha probado todavía en el banco: la verificación está en la checklist del [README](README.md#checklist-de-verificación-en-banco).

## [1.0.0] — 2026-12-09

### Firmware

- **`driver_pid_clean/`**: port directo del `.ino`, con sus nombres (`refRPM`, `errorRad`, `integralV`, `mandoV`, `KP`, `V_CERO`, `PERIODO_MS`, `leerConsola()`, `actualizarControl()`…). Mismo comportamiento; solo cambia lo que obliga el cambio de micro. Los riesgos y el retrabajo de hardware están en [`driver_pid_clean/DECISIONES.md`](driver_pid_clean/DECISIONES.md).
- **`driver_pid/`**: la misma base con nombres en inglés y unidades en el nombre, más dos capas de seguridad opcionales: detector de tacómetro perdido (paro en ≤ 3 s) y comprobación de relojes al arrancar.
- Comunes a las dos:
  - Arquitectura de puertos y adaptadores: `App/core` (C puro, sin HAL), `App/adapters` (ADC, PWM, UART) y `App/app.c` (orquestación).
  - PI-D sin cambios: KP = 0.0618, KI = 1.3720, KD = 0.0081, Ts = 20 ms, τd = 0.08 s, mando limitado a 24 V sobre 26 V.
  - Ts fijo con TIM6 a 50 Hz; el control corre en el lazo principal, a partir de la bandera del timer.
  - PWM en TIM3_CH2 (PC7, AF2) a 1 kHz y 1000 pasos. La inversión del 2N2222 se resuelve con la polaridad LOW del canal: `CCR = 0` deja el pin en ALTO, es decir, el motor apagado.
  - ADC1_IN1 (PA0), 12 bits, muestreo de 181.5 ciclos y promedio de 8 muestras.
  - Consola USART2 a 115200 baudios: recepción por interrupción a un buffer circular y transmisión no bloqueante. Rechaza el hexadecimal, igual que el original.
  - Reloj a 72 MHz desde el HSE en bypass del ST-LINK (8 MHz × 9).
- `.ioc` configurado con CubeMX CLI y verificado contra DS9994 y RM0364 ([`docs/IOC_CONFIG.md`](docs/IOC_CONFIG.md)).

### Tests de host

- `tests/` (para `driver_pid/`) y `driver_pid_clean/tests/`:
  - equivalencia del PID contra una transcripción literal del original (diferencia máxima < 1e-5 V);
  - parser de la consola;
  - conversiones;
  - detector de tacómetro perdido (solo `driver_pid/`).

### Hardware (esquemático rev. C)

- R3 = 10 kΩ de PC7 a +3V3: el motor queda apagado durante el reset y la programación.
- Divisor en PA0: R20 = 22 kΩ en serie, R21 = 10 kΩ a GND (×0.3125, ~1.13 V a 222 rpm). Aunque un TL082 se sature en +12 V, PA0 queda en < 3.75 V, sin clamp.
- Opcionales: 1N5817 de PA0 a GND y 100 nF en PA0.

### Documentación

- [`README.md`](README.md):
  - cableado;
  - cambios de hardware;
  - compilación y flasheo;
  - calibración con los nombres de las dos versiones;
  - consola;
  - alcance de las ganancias;
  - checklist de banco.
- [`docs/MAPPING.md`](docs/MAPPING.md): cada elemento del `.ino` → su lugar en el port, comportamientos implícitos, defectos del original, decisiones y estado de los riesgos RI1–RI9.
- Correcciones en `docs/LECCIONES.md`, `docs/SPEC.md` y `docs/RIESGOS_MEJORAS.md`:
  - unidad de KD: V·s²/rad;
  - plazo de paro por tacómetro perdido: ≤ 3 s;
  - rechazo del hexadecimal;
  - trampas encontradas durante el port: relojes por defecto de la NUCLEO, preload del CCR, `strtof` de newlib, overrun de la UART y debugger detenido.

- `docs/motor_fisica_matematica.html`: sección "Hoja de referencia" con los componentes clave, el mapa del código original línea por línea, sus variables con unidad, la deuda técnica clasificada por origen y severidad (22 puntos), lo que el original hace bien y las implementaciones pendientes.
- `docs/Sistema de control proyecto 2 (completo).docx`: el reporte completo, con resumen, abstract, secciones III (implementación), IV (resultados) y referencias, y correcciones en el cálculo por asignación de polos (comentadas en el documento). La sección de mediciones en banco queda con huecos marcados en amarillo. El docx original no se modificó.

### Cambiado respecto a la rev. B del esquemático

- El divisor pasa de R20 10 kΩ / R21 22 kΩ + D2 BAT54S a R20 22 kΩ / R21 10 kΩ sin BAT54S (SMD, difícil de conseguir). Se pierde resolución: ~1400 cuentas a 222 rpm en lugar de ~3070; el Mega tenía ~750.
- Se retira la alternativa R6 = 3.9 kΩ, porque necesitaba clamp.
- `TACHO_DIVIDER_GAIN` pasa de 22/32 a 10/32 en las dos versiones.

### Pendiente

- Montar el hardware: R3, R20/R21 y la verificación de R9 (RI7).
- Calibrar `V_ADC`, `TACHO_DIVIDER_GAIN`, `V_CERO`, `V_CAL` y `RPM_CAL` (en `driver_pid/`: `ADC_VREF_V`, `TACHO_V_ZERO_V`, `TACHO_V_CAL_V` y `TACHO_RPM_CAL_RPM`).
- Ejecutar la checklist de banco.
