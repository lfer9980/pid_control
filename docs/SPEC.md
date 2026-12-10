# SPEC — Control PID de velocidad de motor DC en NUCLEO-F334R8

## 1. Hardware

| Elemento | Detalle |
|---|---|
| MCU | STM32F334R8T6 en NUCLEO-F334R8, Cortex-M4F a 72 MHz, lógica de 3.3 V |
| Motor | DC, 26 V nominal, ~222 rpm (23.25 rad/s) a 26 V con la carga del banco |
| Driver | Low-side: pin → R2 800 Ω → base 2N2222; colector con pull-up R1 10 kΩ a 12 V → compuerta IRFZ44N; diodo freewheeling en el motor. **Invierte: pin ALTO = motor APAGADO** |
| Sensor | Tacómetro (generador DC) por banda → Sallen-Key pasa bajas (fc ≈ 0.75 Hz) → inversor ×(−0.5) → inversor ×(−1), con TL082 a ±12 V. Salida ≈ 3.6 V a 222 rpm, ≈ 0.007 V detenido |
| Consola | USART2 (PA2/PA3) por el ST-LINK Virtual COM Port, 115200 8N1 |

### Cambios de hardware requeridos para el port (documentar en README)

1. **Divisor en la entrada del ADC.** 3.6 V excede el rango del ADC (3.3 V) y los TL082 pueden sacar hasta ~±10.5 V en falla. Divisor: R20 = 22 kΩ (serie) / R21 = 10 kΩ (a GND), ×0.3125 → ~1.13 V a 222 rpm; con un TL082 saturado en +12 V, PA0 queda en < 3.75 V, bajo el máximo absoluto de 4.0 V (DS9994 tabla 16), así que no hace falta clamp. Impedancia vista por el ADC: ~6.9 kΩ. Opcional: 1N5817 de PA0 (cátodo) a GND para fallas negativas. (Sustituye al divisor 10k/22k + BAT54S de la rev. B del esquemático; el BAT54S es SMD y difícil de conseguir.)
2. **Pull-up de 10 kΩ de PC7 a 3.3 V**, para que el motor quede apagado mientras el MCU está en reset o programándose (pin flotante = BJT cortado = motor a 26 V).
3. Todas las tierras unidas (3.3 V, 12 V, ±12 V, 26 V).

## 2. Mapa de pines y periféricos

| Función | Arduino Mega | NUCLEO-F334R8 | Periférico |
|---|---|---|---|
| PWM al driver | D9, `analogWrite`, ~490 Hz, 8 bits | PC7 (header D9) | TIM3_CH2, AF2 (verificado: DS9994 y DB de CubeMX) |
| Tacómetro | A0, 10 bits, ref. 5 V | PA0 (header A0) | ADC1_IN1, 12 bits |
| Tick de control | `millis()` en `loop()` | — | TIM6, interrupción a 50 Hz |
| Consola | `Serial` 115200 | PA2/PA3 | USART2 (VCP) |

### Configuración del `.ioc` (aplicada y verificada: ver `docs/IOC_CONFIG.md`)

- **Reloj**: SYSCLK 72 MHz (HSE bypass 8 MHz del ST-LINK → PLL ×9). Confirmar el reloj de los timers de APB1 (×2 si el prescaler de APB1 ≠ 1).
- **TIM3_CH2 (PC7)**: PWM mode 1, PSC = 71, ARR = 999 → 1 kHz, 1000 pasos. **Polaridad del canal: LOW**, de modo que `CCR = 0` → salida siempre ALTA → motor apagado, y `CCR = duty·(ARR+1)` sin inversión manual en software.
  - **No subir la frecuencia por encima de ~1–2 kHz**: el pull-up de 10 kΩ carga la compuerta del IRFZ44N lento (decenas de µs) y el MOSFET se calentaría en zona lineal.
- **TIM6**: PSC = 7199, ARR = 199 → 50 Hz (Ts = 20 ms). Interrupción habilitada.
- **ADC1_IN1 (PA0)**: 12 bits, alineado a la derecha, tiempo de muestreo largo (181.5 ciclos o más; la impedancia del divisor es ~6.9 kΩ). Correr `HAL_ADCEx_Calibration_Start(&hadc1, ADC_SINGLE_ENDED)` antes del primer uso.
- **USART2**: 115200 8N1, RX por interrupción (un byte a la vez a un ring buffer) o DMA circular.
- **FPU**: hard float (`-mfloat-abi=hard -mfpu=fpv4-sp-d16`). Si se usa `printf` con floats, enlazar con `-u _printf_float`, o formatear en punto fijo.

## 3. Lazo de control (comportamiento a preservar)

Cada tick de 20 ms, en este orden:

1. **Medir**: promediar N = 8 muestras del ADC → volts en PA0 → volts del acondicionador (deshacer el divisor) → rpm:
   `rpm = max(0, v - V_ZERO) · RPM_CAL / (V_CAL - V_ZERO)`; luego `speed_rad_s = rpm · 2π/60`.
2. **Error**: `error_rad_s = (ref_rpm - rpm) · 2π/60`.
3. **Derivada de la medición, filtrada** (τ = 0.08 s):
   `slope = (speed - speed_prev) / Ts`; `deriv += Ts/(tau_d + Ts) · (slope - deriv)`; `speed_prev = speed`.
4. **Ley de control** con `limit = min(V_MAX, V_SUPPLY)`:
   - Si `ref_rpm == 0`: `integral = 0`, `cmd_free = 0`, `cmd = 0`.
   - Si no:
     ```
     pd   = KP·error - KD·deriv
     inc  = KI·error·Ts
     act  = pd + integral
     if ((inc > 0 && act < limit) || (inc < 0 && act > 0))
         integral += clamp(inc, min(0, -act), max(0, limit - act))
     cmd_free = pd + integral
     cmd      = clamp(cmd_free, 0, limit)
     ```
5. **Actuar**: `duty = cmd / V_SUPPLY`; `CCR = round(duty · (ARR+1))`.

Diferencias deliberadas respecto al original (anotar en `docs/MAPPING.md`):

- `Ts` es fijo (20 ms del timer) en lugar del `millis()` medido con jitter.
- Resolución de PWM: 1000 pasos en vez de 256. El mando en volts es el mismo.
- La inversión del BJT la hace la polaridad del timer, no `255 - pwm`.
- `RPM_MAX` se desacopla de `RPM_CAL` (en el original eran la misma constante).

## 4. Consola serial (protocolo)

- **Entrada**: una línea por comando, terminada en `\n` o `\r`; se toleran CR+LF y líneas vacías. Máximo 19 caracteres; si se excede, se descarta la línea y se responde que es inválida.
- **Comando**: un número decimal en `[0, RPM_MAX]`, parseado con `strtof`; se rechaza si hay basura después del número o si la línea contiene `x`/`X` (newlib acepta hexadecimal, `"0x64"`; el original no).
  - Válido → `Referencia aceptada (rpm): <valor>`
  - Inválido → `Referencia invalida. Envia solo un numero en el rango.`
  - `0` → paro **inmediato** (CCR = 0 en el mismo instante, sin esperar al siguiente tick) y reset de la integral.
- **Arranque**: `PID listo. Envia rpm entre 0 y <RPM_MAX>`.
- **Reporte cada 250 ms**, con los mismos campos que el original para poder comparar logs:
  `Ref=<rpm,1> rpm | A0=<V,3> V | Med=<rpm,1> rpm | Error=<rad/s,2> rad/s | PID libre=<V,2> V | Mando=<V,2> V | PWM motor=<%,1>% | CCR=<0..ARR>`
- **Opcional** (detrás de un `#define`): modo CSV (`t_ms,ref_rpm,rpm,cmd_v`) para graficar en MATLAB.
- El parseo de líneas (`command_parser`) es C puro y se testea en host. La ISR de UART solo encola bytes.

## 5. Calibración

Constantes en `app_config.h`, marcadas `TODO: remeasure`, porque cambian con el divisor y con el ADC de 3.3 V:

| Constante | Original (Mega) | Qué hacer |
|---|---|---|
| `ADC_VREF_V` | 4.91 | Medir VDDA real (~3.3 V) o calcularla con VREFINT |
| `TACHO_DIVIDER_GAIN` | — (no existía) | 10/(22+10) nominal; medir las resistencias reales |
| `TACHO_V_ZERO_V` | 0.007 V | Salida del acondicionador con el eje detenido |
| `TACHO_V_CAL_V` / `TACHO_RPM_CAL_RPM` | 3.6 V / 222 rpm | Par medido simultáneamente con un tacómetro de referencia |

Recomendación: definir `V_ZERO` y `V_CAL` **antes del divisor** (volts del acondicionador) y deshacer el divisor en `tacho_adc`, para que la calibración no dependa de las resistencias.

## 6. Seguridad

- Pull-up R3 de 10 kΩ en PC7 + pull-up interno; al inicializar el PWM, `CCR = 0` antes de habilitar el canal. Mientras el canal está deshabilitado, TIM3 deja el pin en Hi-Z (RM0364 tabla 73) y el pull-up lo mantiene en ALTO, igual que durante el reset.
- **Detección de tacómetro perdido** (nuevo, no altera las ganancias): si `cmd ≥ 0.8·limit` durante > 2 s y la velocidad medida es < 5 % de `RPM_MAX`, apagar el motor, poner la referencia en 0 y reportar `FALLA: sin señal de tacometro`. Motivo: con la banda suelta o el sensor desconectado, el integrador se va al tope y el motor queda a 24 V sin control.
- Opcional: IWDG con un periodo de unos 100 ms, refrescado desde el lazo principal.

## 7. Pruebas de host (`tests/`)

1. **Equivalencia del PID** — `tests/reference_pid.c` transcribe literalmente el `actualizarControl()` del Arduino (sin hardware). Se alimentan ambas implementaciones con las mismas secuencias de `(ref_rpm, rpm medido)` (escalón, rampa, saturación, ref → 0, error negativo) y se exige `|cmd_nuevo - cmd_ref| < 1e-4 V` en cada paso, con `dt = 0.02` fijo en ambas.
2. **Anti-windup**: con la salida saturada, la integral no crece; al bajar el error, el mando sale de la saturación sin retardo.
3. **Parser de consola**: `"150\n"`, `"150\r\n"`, `"\r\n"` (se ignora), `"abc"`, `"150x"`, `"-5"`, `"999"`, línea de 25 caracteres, `"0"`.
4. **Conversiones**: rpm ↔ rad/s; ADC → volts → rpm con valores conocidos.

## 8. Verificación en banco (checklist para el README)

1. Sin motor conectado: con el MCU en reset, PC7 está en ALTO (pull-up).
2. Osciloscopio en PC7: 1 kHz; con `0` el pin queda en ALTO constante.
3. Con el motor girando a mano o con fuente fija: PA0 nunca pasa de 3.0 V; recalibrar `V_ZERO` y `V_CAL`.
4. Escalón 0 → 150 rpm: comparar con `docs/motor_fisica_matematica.html` (modo «PID + sensor real») o MATLAB. El modelo predice que asienta (2 %) en ~1.4 s sin sobrepaso apreciable; desviaciones de ~10 % son esperables por la incertidumbre de los parámetros.
5. Desconectar el tacómetro en marcha: debe saltar la falla en ≤ 3 s (ventana del detector de 2 s, más ~0.5 s del filtro del tacómetro en caer y lo que tarda la integral en llegar a 0.8·limit).
