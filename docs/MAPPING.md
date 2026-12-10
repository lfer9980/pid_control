# MAPPING — Arduino `pid_motor.ino` → NUCLEO-F334R8

Mapa de cada elemento del firmware original (`reference/arduino/pid_motor.ino`) a su lugar en el port, con la razón. Las líneas `L<n>` se refieren al `.ino`.

Estado: **Fase 5 terminada (estado final del port)**. Firmware integrado y compilando sin warnings con `-Wall -Wextra` (Release: 36 KB de flash, 3.4 KB de RAM); tests de host en verde; `README.md` con cableado, calibración, consola y checklist. Pendiente: cambios de hardware y verificación en banco (ver §10).

Leyenda de la columna *Clase*: **cfg** = configuración (fija por diseño), **cal** = calibración (se remide en banco), **est** = estado (cambia en ejecución), **hw** = asignación de hardware (vive en el `.ioc`).

---

## 1. Constantes

| Original (línea) | Valor | Nuevo nombre | Tipo | Destino | Clase | Notas |
|---|---|---|---|---|---|---|
| `PIN_PWM` (L7) | 9 | `MOTOR_PWM` (PC7, TIM3_CH2, AF2) | — | `.ioc` / `main.h` | hw | AF2 verificado en la DB de CubeMX (`GPIO-STM32F333_gpio_v1_0_Modes.xml`). Header D9 del Nucleo. |
| `PIN_TACO` (L8) | A0 | `TACHO_ADC` (PA0, ADC1_IN1) | — | `.ioc` | hw | Verificado en `STM32F334R(6-8)Tx.xml`. Header A0. |
| `V_ADC` (L9) | 4.91 V | `ADC_VREF_V` | `float` | `app_config.h` | cal | 3.3f nominal, `TODO: remeasure` (VDDA real). |
| — (no existía) | — | `TACHO_DIVIDER_GAIN` | `float` | `app_config.h` | cal | 10/(22+10) nominal; medir resistencias. |
| `1023.0f` (L64) | 1023 | `ADC_FULL_SCALE_COUNTS` | `float` | `app_config.h` | cfg | 4095 (12 bits). Ver defecto D4. |
| `8` muestras (L63–64) | 8 | `TACHO_ADC_SAMPLES` | `uint32_t` | `app_config.h` | cfg | |
| `V_CERO` (L10) | 0.007 V | `TACHO_V_ZERO_V` | `float` | `app_config.h` | cal | Volts del acondicionador (antes del divisor), `TODO: remeasure`. |
| `V_CAL` (L11) | 3.6 V | `TACHO_V_CAL_V` | `float` | `app_config.h` | cal | Idem. |
| `RPM_CAL` (L12) | 222 rpm | `TACHO_RPM_CAL_RPM` | `float` | `app_config.h` | cal | Par medido junto con `TACHO_V_CAL_V`. |
| `RPM_MAX` (L13) | `= RPM_CAL` | `REF_MAX_RPM` | `float` | `app_config.h` | cfg | **Desacoplado**: 222.0f literal. Ver D2. |
| `V_FUENTE` (L15) | 26 V | `MOTOR_SUPPLY_V` | `float` | `app_config.h` | cfg (medido) | |
| `V_MAX` (L16) | 24 V | `PID_CMD_MAX_V` | `float` | `app_config.h` | cfg | `limit = min(PID_CMD_MAX_V, MOTOR_SUPPLY_V)`. |
| `KP` (L17) | 0.0618 | `PID_KP_V_PER_RAD_S` | `float` | `app_config.h` | cfg | **Intocable.** Unidad V·s/rad = V/(rad/s). |
| `KI` (L18) | 1.3720 | `PID_KI_V_PER_RAD` | `float` | `app_config.h` | cfg | **Intocable.** Unidad V/rad. |
| `KD` (L19) | 0.0081 | `PID_KD_V_PER_RAD_S2` | `float` | `app_config.h` | cfg | **Intocable.** Unidad V·s²/rad (ver discrepancia X1). |
| `0.08f` (L74) | 0.08 s | `PID_DERIV_TAU_S` | `float` | `app_config.h` | cfg | **Intocable.** |
| `PERIODO_MS` (L20) | 20 ms | `CONTROL_PERIOD_S` | `float` | `app_config.h` | cfg | 0.020f; debe coincidir con TIM6 (PSC/ARR). |
| `250` (L117) | 250 ms | `REPORT_PERIOD_MS` | `uint32_t` | `app_config.h` | cfg | |
| `2*PI/60` (L68) | — | `UNITS_RPM_TO_RAD_S` | `float` | `core/units.h` | cfg | Más `units_rpm_to_rad_s()` / `units_rad_s_to_rpm()`. |
| `255` (L95–96) | 8 bits | `MOTOR_PWM_PERIOD_COUNTS` (= ARR+1 = 1000) | `uint32_t` | `app_config.h` | cfg | Ver diferencia deliberada M2. |
| `115200` (L103) | — | USART2 115200 8N1 | — | `.ioc` | hw | |
| `linea[20]` (L29) | 19 chars + `\0` | `CMD_LINE_MAX_CHARS` (= 19) | `uint32_t` | `app_config.h` | cfg | |

## 2. Variables globales y estáticas

| Original (línea) | Nuevo | Tipo | Destino | Clase | Notas |
|---|---|---|---|---|---|
| `refRPM` (L22) | `ref_rpm` | `float` | `app.c` (estado de la app) | est | La consola trabaja en rpm. El PID recibe rad/s. |
| `voltaje` (L22) | `tacho_v` | `float` | `app.c` (snapshot para el reporte) | est | Volts del acondicionador (divisor deshecho). Ver decisión P3. |
| `rpm` (L22) | `speed_rpm` | `float` | `app.c` | est | Salida de `tacho_model`. |
| `errorRad` (L22) | `pid.error_rad_s` | `float` | `pid_controller_t` | est | Se guarda solo para el reporte. |
| `omegaAnterior` (L23) | `pid.speed_prev_rad_s` | `float` | `pid_controller_t` | est | Arranca en 0 (igual que el original, ver I9). |
| `derivada` (L23) | `pid.deriv_rad_s2` | `float` | `pid_controller_t` | est | |
| `integralV` (L23) | `pid.integral_v` | `float` | `pid_controller_t` | est | |
| `mandoLibre` (L24) | `pid.cmd_free_v` | `float` | `pid_controller_t` | est | Solo para el reporte. |
| `mandoV` (L24) | `pid.cmd_v` | `float` | `pid_controller_t` | est | Salida del PID. |
| `pwmMotor` (L25) | `pwm_ccr_counts` | `uint32_t` | `motor_pwm` (último CCR escrito) | est | 0..1000 en vez de 0..255. |
| `ultimoControl` (L26) | — (eliminado) | — | — | — | Lo sustituye la interrupción de TIM6. |
| `ultimoReporte` (L26) | `last_report_ms` | `uint32_t` | `app.c` | est | Con `HAL_GetTick()`. |
| `static n` (L30) | `parser.len` | `uint32_t` | `command_parser_t` | est | Estado en struct, no en `static`. |
| `static larga` (L31) | `parser.overflow` | `bool` | `command_parser_t` | est | |
| `static linea` (L29) | `parser.buf[CMD_LINE_MAX_CHARS + 1]` | `char[]` | `command_parser_t` | est | |

Locales de `actualizarControl`: `suma` → `sum_counts` (`uint32_t`, en `tacho_adc`), `omega` → `speed_rad_s`, `pendiente` → `slope_rad_s2`, `limite` → `limit_v`, `pd` → `pd_v`, `incremento` → `inc_v`, `actual` → `act_v`, `rpmARad` → `UNITS_RPM_TO_RAD_S`.

## 3. Funciones

| Original | Qué hace | Contexto original | Destino | Contexto nuevo |
|---|---|---|---|---|
| `leerConsola()` (L28–58) | Lee bytes, arma la línea, la parsea con `strtod`, valida rango, aplica la referencia, paro inmediato con 0, responde | `loop()` | **(a)** `console_uart`: RX por IRQ → ring buffer. **(b)** `command_parser_feed()`: byte → {nada, línea válida + valor, línea inválida}. **(c)** `app.c`: aplica ref, paro inmediato, mensaje. | (a) ISR, solo encola. (b)(c) main loop. |
| `actualizarControl(dt)` (L60–97) | Mide ADC ×8 → V → rpm; error en rad/s; derivada filtrada; PI-D con anti-windup; escala a PWM e invierte | `loop()`, cada ≥ 20 ms | `tacho_adc_read_v()` → `tacho_model_v_to_rpm()` → `pid_update()` → `motor_pwm_set_v()`, orquestado por `app_control_tick()` | main loop, disparado por bandera de TIM6 (decisión P2). |
| `setup()` (L99–107) | Pin en ALTO antes de salida, ADC, Serial, mensaje inicial | arranque | `app_init()` llamado desde `USER CODE 2` de `main.c` | main, una vez. |
| `loop()` (L109–128) | Planificador cooperativo: consola, control cada 20 ms, reporte cada 250 ms | main | `app_loop()` + `HAL_TIM_PeriodElapsedCallback` (TIM6 solo levanta bandera) | main + ISR mínima. |
| Bloque de reporte (L117–127) | Imprime 8 campos | `loop()` | `app_report()` (formato) + `console_uart_write()` (TX no bloqueante) | main. |
| `max`, `min`, `constrain` (macros Arduino) | Saturación | — | `static inline` en `pid_controller.c` (`clampf`, `fminf`/`fmaxf`) | Puras. |

## 4. Comportamientos implícitos que hay que preservar

| # | Comportamiento | Dónde (orig.) | Cómo se preserva |
|---|---|---|---|
| I1 | **`0` = paro inmediato**: integral a 0 y pin en ALTO en el mismo instante, sin esperar el tick. | L41–44 | `app.c` llama `pid_reset_integral()` + `motor_pwm_force_off()` (CCR = 0) al aceptar 0. |
| I2 | Con `ref == 0`, cada tick: integral = 0, `cmd_free = 0`, `cmd = 0`. | L78–81 | Rama idéntica en `pid_update()`. |
| I3 | **La derivada se actualiza en todos los ticks, aun con `ref == 0`** (y `speed_prev` también). Al volver a arrancar, la D ya está "al día". | L73–75 antes de L78 | Pasos 3 antes del 4 en `pid_update()`, sin condicionar. |
| I4 | La integral **no** se resetea al cambiar entre referencias distintas de 0. | L40 | `app.c` solo resetea con 0. |
| I5 | Orden exacto del anti-windup: `pd`, `inc`, `act = pd + integral` (integral *anterior*), condición, `clamp(inc, min(0,-act), max(0, limit-act))`, luego `cmd_free = pd + integral` (nueva). | L83–91 | Transcrito línea a línea; lo vigila el test de equivalencia. |
| I6 | `rpm = max(0, v - V_ZERO)·…`: nunca negativa; **sin tope superior**. | L65 | `tacho_model_v_to_rpm()`. |
| I7 | El error se calcula en rpm y luego se convierte: `(ref_rpm - rpm)·2π/60`. | L70 | Equivalente a `ref_rad_s - speed_rad_s` (diferencia de redondeo ~1e-7, dentro de la tolerancia 1e-4). |
| I8 | Redondeo de PWM *half-up*: `(int)(x + 0.5f)`. | L95 | `CCR = (uint32_t)(duty·1000 + 0.5f)`, saturado a `[0, ARR+1]`. |
| I9 | Estado inicial todo en 0 (incl. `speed_prev`): el primer tick ve una "pendiente" de `speed/dt` si el eje ya gira. | L22–24 | `pid_init()` pone todo en 0. Se conserva (no afecta al mando con `ref = 0`). |
| I10 | Consola: termina en `\n` **o** `\r`; CR+LF y líneas vacías se ignoran (`n == 0 && !larga`). | L34–35 | `command_parser_feed()`. |
| I11 | Línea de > 19 caracteres: se siguen descartando bytes hasta el fin de línea y luego se responde *inválida* (una sola vez). | L52–56, L39 | Bandera `overflow` en el parser. |
| I12 | Validación: `strtod` consumió algo (`fin != linea`), no hay basura (`*fin == '\0'`), `0 ≤ v ≤ RPM_MAX`. Espacios **al inicio** se aceptan (`" 150"`), **al final** no (`"150 "`). `"+150"`, `"1e2"`, `"-0"` se aceptan; `"nan"` se rechaza. | L38–39 | `strtof` + mismas condiciones. Ver X5 (hex/inf). |
| I13 | En AVR `double` = `float` de 32 bits, así que `strtod` del original ya daba precisión simple: `strtof` es la equivalencia exacta. | L38 | `strtof`. |
| I14 | El eco de la referencia y el mensaje inicial usan `Serial.println(float)` → **2 decimales** (`150.00`, `222.00`). | L46, L105 | Mismo formato. |
| I15 | Reporte: mismos campos, mismo orden, mismos decimales (1, 3, 1, 2, 2, 2, 1). | L119–126 | `app_report()`; último campo cambia (ver M3). |
| I16 | La consola se atiende **antes** que el control en cada vuelta del loop. | L110 | `app_loop()` en el mismo orden. |
| I17 | Pin en ALTO **antes** de configurarlo como salida. | L100–101 | Pull-up externo de 10 kΩ + pull-up interno en PC7; CCR = 0 antes de habilitar el canal (X11). |

## 5. Defectos u olores del original y decisión

| # | Defecto | Decisión |
|---|---|---|
| D1 | Comentario "Ganancias iniciales para probar solo P" (L17): falso, KI y KD están activas. | Eliminar. |
| D2 | `RPM_MAX = RPM_CAL`: al recalibrar cambia el límite de la consola sin querer. | `REF_MAX_RPM = 222.0f` independiente. |
| D3 | `dt` medido con `millis()`: resolución de 1 ms y jitter por los `Serial.print` bloqueantes del reporte (≈ 120 bytes a 115200 con buffer TX de 64 B → el loop se puede trabar ~5 ms). `dt` real ∈ [20, ~26] ms. | `Ts = 0.020f` fijo, tick de TIM6. Diferencia deliberada M1. |
| D4 | Escala del ADC con `/1023` (idiom Arduino; lo correcto sería `/1024`). Se absorbe en la calibración. | `/4095` (convención de ST, `__HAL_ADC_CALC_DATA_TO_VOLTAGE`). Absorbido igual por `V_ZERO`/`V_CAL`. |
| D5 | Números mágicos (`0.08f`, `8`, `250`, `255`, `2π/60`). | Todo a `app_config.h` / `units.h`. |
| D6 | Todo el estado en globales + `static` dentro de `leerConsola`. | `pid_controller_t`, `command_parser_t`, contexto de `app`. |
| D7 | El paro inmediato no actualiza `mandoV`/`pwmMotor`: el reporte puede mostrar el mando viejo hasta el siguiente tick (≤ 20 ms). | Se conserva (no afecta al motor). |
| D8 | Sin detección de tacómetro perdido: banda suelta → integral a 24 V → motor sin control. | Detector nuevo (SPEC §6), fuera del PID. |
| D9 | `unsigned int suma` es de 16 bits en AVR: 8 × 1023 cabe, pero con más muestras desbordaría. | `uint32_t`. |
| D10 | `min`/`max`/`constrain` son macros con doble evaluación. | Funciones `static inline`. |
| D11 | `Serial.print` bloqueante. | TX no bloqueante (ring buffer + IRQ/DMA); si se llena, se descarta el reporte, nunca se bloquea el lazo. |
| D12 | `ref == 0` es comparación exacta de float. Es correcta aquí (el valor viene del parser, `0`/`0.0`/`-0` dan exactamente ±0). | Se conserva para equivalencia. |
| D13 | Comentarios en español. | Código y comentarios en inglés; mensajes al usuario en español en `app_strings.h`. |

## 6. Diferencias deliberadas (port)

| # | Cambio | Por qué |
|---|---|---|
| M1 | `Ts` fijo de 20 ms por TIM6 en vez de `millis()` medido. | Elimina jitter (D3). El test de equivalencia usa `dt = 0.02` en ambos. |
| M2 | PWM 1 kHz, 1000 pasos (antes ~490 Hz, 256). | Más resolución; ≤ 2 kHz por la carga lenta de la compuerta. El mando en volts no cambia. |
| M3 | Último campo del reporte: `analogWrite=<255-pwm>` → `CCR=<0..ARR>`. `PWM motor=%` se calcula de `CCR/(ARR+1)`. | La inversión ya no existe en software (la hace la polaridad del canal). |
| M4 | Inversión del BJT por polaridad LOW de TIM3_CH2, no `255 - pwm`. | Un solo lugar; `CCR = 0` = ALTO = apagado. |
| M5 | `RPM_MAX` desacoplado de `RPM_CAL`. | D2. |
| M6 | Divisor R20 22k / R21 10k (sin clamp); `V_ZERO`/`V_CAL` en volts del acondicionador; `tacho_adc` deshace el divisor. | ADC de 3.3 V; la calibración no depende de las resistencias. |
| M7 | Detector de tacómetro perdido. | D8. No toca el PID. |
| M8 | Escala ADC `/4095` en lugar de `/1023`. | D4. |

## 7. Discrepancias encontradas (código ↔ SPEC ↔ LECCIONES)

| # | Dónde | Discrepancia | Propuesta |
|---|---|---|---|
| X1 | LECCIONES §2 | Dice `KD = 0.0081 V·s/rad`. Con `V = KD·dω/dt` (rad/s²) la unidad es **V·s²/rad**. El valor no cambia, solo la unidad escrita. | **Resuelto**: LECCIONES §2 dice V·s²/rad. |
| X2 | SPEC §6 vs §8.5 | El detector exige la condición **durante > 2 s**, pero la checklist pide que la falla salte **en ≤ 2 s**. Además, tras desconectar, la medición tarda en caer (filtro de 0.75 Hz, ~0.3–0.5 s hasta < 5 %) y la integral tarda en llegar a 0.8·limit. Estimado realista: **~2.5–3 s**. | **Resuelto**: SPEC §8.5 y README dicen "≤ 3 s"; la ventana del detector se queda en 2 s. |
| X3 | SPEC §4 | Dice "mismos campos que el original", pero el último campo cambia (`analogWrite` → `CCR`). | Ya está implícito en §3; dejarlo explícito (M3). |
| X4 | SPEC §4 | No especifica decimales del eco `Referencia aceptada (rpm): <valor>` ni del mensaje de arranque. El original usa 2. | Usar 2 (I14). |
| X5 | SPEC §4 | `strtof` de newlib acepta hexadecimal (`"0x64"` → 100) e `"inf"`; el `strtod` de avr-libc no acepta hex. `"inf"` se rechaza por rango en ambos; `"0x64"` sería aceptado solo en el port. | **Resuelto**: se rechaza toda línea con `x`/`X` (con test); SPEC §4 lo dice. |
| X6 | SPEC §2 | Pide "TIM3_CH2 (verificar AF)". **Verificado**: PC7 = TIM3_CH2 en **AF2**; PA2/PA3 = USART2 TX/RX en **AF7**; PA0 = ADC1_IN1. Fuente: DB de STM32CubeMX 6.18.1 instalada (`/opt/stm32cubemx/db`), no el PDF del datasheet. | Ninguna. |
| X7 | SPEC §2 relojes | Correcto: con SYSCLK 72 MHz, APB1 máx. 36 MHz (÷2) → reloj de TIM3/TIM6 = 72 MHz → 1 kHz y 50 Hz con los PSC/ARR dados. **Ojo**: la configuración por defecto de la placa NUCLEO-F334R8 en CubeMX es **64 MHz** (HSI/2 × 16); si se usa, los PSC dan 888.9 Hz y 44.4 Hz. | En la fase 3 se usa HSE bypass × 9 = 72 MHz y se agrega una verificación en arranque (`HAL_RCC_GetPCLK1Freq()`) que mantiene el motor apagado si el reloj no es el esperado. |
| X8 | CLAUDE.md / PROMPT | Esperan `firmware/` con proyecto STM32CubeIDE; lo que existe es **`driver_pid/`**, generado por CubeMX con toolchain **CMake**. | **Resuelto** (P1): se queda `driver_pid/`; CLAUDE.md actualizado. |
| X9 | `driver_pid.ioc` | El `.ioc` está **vacío**: `board=custom`, HSI 8 MHz sin PLL, sin TIM3/TIM6/ADC1/USART2. | En la fase 3 te doy la tabla exacta para configurarlo. |
| X10 | `cmake/gcc-arm-none-eabi.cmake` | Tiene `-Wall` pero **no `-Wextra`** (requerido por la definición de terminado). Hard float ya está (`-mfpu=fpv4-sp-d16 -mfloat-abi=hard`). | Agregar `-Wextra` en `CMakeLists.txt` (archivo de usuario, CubeMX no lo regenera) en la fase 4. |
| X11 | SPEC §6 / fase 3 | **Verificado en RM0364 Rev 4 — resuelto.** Tabla 73 (p. 540): con `CCxE = 0` la salida OCx queda "*Output disabled (not driven by the timer: Hi-Z)*". §19.3.10 (p. 503): en PWM mode 1, "*If the compare value is 0 then OCxREF is held at '0'*" → con polaridad LOW, pin en ALTO constante. §9.3.1: tras el reset los pines están en *input floating*. Conclusión: entre `MX_TIM3_Init()` y `HAL_TIM_PWM_Start()` el pin no lo maneja el timer (Hi-Z) y lo sostiene el pull-up, igual que durante el reset. **No hay glitch en BAJO, siempre que el pull-up de 10 kΩ en PC7 esté instalado.** | Se descarta la secuencia "GPIO → AF". PC7 en AF2 configurado por CubeMX, con el pull-up interno de la GPIO activado como respaldo del externo. `motor_pwm_init()`: CCR = 0 antes de `HAL_TIM_PWM_Start()`. |

## 8. Decisiones abiertas (para confirmar)

- **P1 — Carpeta del firmware.** Recomiendo dejar `driver_pid/` (CMake) y poner `App/` dentro (`driver_pid/App/...`), agregándola a `driver_pid/CMakeLists.txt`; y actualizar CLAUDE.md para decir `driver_pid/`. Se puede abrir en STM32CubeIDE 2.x o en VS Code con la extensión de ST.
- **P2 — Dónde corre el control.** Recomiendo: la ISR de TIM6 solo levanta una bandera y el tick de control corre en el main loop (igual de cooperativo que el original). Ventajas: sin condiciones de carrera entre el paro inmediato (main) y el PID, ADC por *polling* fuera de ISR. El jitter queda en µs porque el TX es no bloqueante. `Ts` sigue siendo fijo.
- **P3 — Qué voltaje imprime `A0=`.** Recomiendo los volts **del acondicionador** (divisor deshecho), para que los logs sean comparables con los del Mega y con `V_CAL`.

## 9. Decisiones de la fase 4 (integración)

| # | Decisión | Por qué |
|---|---|---|
| F1 | El detector de tacómetro perdido vive en `core/tacho_model.c` (`tacho_loss_update`), con test de host (`tests/test_tacho_loss.c`). | Es lógica con contador y umbrales; en C puro se prueba en la PC. Se evalúa con el `cmd_v` y la medición del mismo tick, **antes** de escribir el PWM. |
| F2 | Al arrancar, `app_init()` calcula la frecuencia real de TIM6 y TIM3 a partir de PCLK1, PSC y ARR. Si TIM6 ≠ 50 Hz o TIM3 > 2 kHz, el motor se queda apagado y se imprime `FALLA: arranque…`. | El PID supone `Ts = 20 ms`; un `.ioc` mal regenerado (p. ej. reloj de 64 MHz) cambiaría la ganancia efectiva sin avisar (X7). |
| F3 | Si falla la lectura del ADC, el motor se apaga, la referencia pasa a 0 y se avisa una vez. | No controlar con una medición inventada. |
| F4 | El orden de cada vuelta de `app_loop()` es: consola → tick de control (bandera de TIM6) → reporte cada 250 ms. | El mismo que `loop()` del original (I16). |
| F5 | Los reportes y mensajes se formatean con `vsnprintf` + `-u _printf_float`. | Un enlace de una línea en vez de un formateador de punto fijo propio; cuesta ~10 KB de flash, que sobran. |
| F6 | Modo CSV e IWDG (opcionales en la SPEC) **no** implementados. | Nadie los pidió todavía; se agregan después si hacen falta. |

## 10. Riesgos de `docs/RIESGOS_MEJORAS.md` → dónde quedaron

Estados: **mitigado** (resuelto en firmware o configuración, con evidencia), **pendiente de hardware** (requiere montar algo), **verificar en banco** (requiere medir o una práctica en el banco).

| Riesgo | Dónde se mitiga | Estado |
|---|---|---|
| RI1 — Acondicionador a 3.6 V / TL082 a ±10 V en PA0 | Hardware: divisor R20 22 kΩ / R21 10 kΩ, sin clamp (esquemático rev. C, hoja 2; sustituye a 10k/22k + BAT54S de la rev. B). Firmware: `core/tacho_model.c` (`tacho_counts_to_v` deshace el divisor con `TACHO_DIVIDER_GAIN`), muestreo de 181.5 ciclos (`.ioc`, DS9994 tabla 65); `tests/test_conversions.c` comprueba < 3.0 V en PA0 en el punto de calibración. | **Pendiente de hardware** (firmware listo) |
| RI2 — PC7 flotante en reset/programación | Hardware: R3 (hoja 1). Firmware: `adapters/motor_pwm.c` (`motor_pwm_init`: CCR = 0 antes de habilitar el canal), pull-up interno de PC7 (`.ioc`); con el canal deshabilitado el timer deja el pin en Hi-Z (RM0364 tabla 73, ver X11). | **Pendiente de hardware** (R3) |
| RI3 — Banda suelta / tacómetro desconectado | `core/tacho_model.c` (`tacho_loss_update`), llamado desde `app.c` (`control_tick`) antes de escribir el PWM; `tests/test_tacho_loss.c`. | **Mitigado**; verificar en banco (checklist 5) |
| RI4 — PWM a frecuencia alta | `.ioc` (TIM3 1 kHz, `docs/IOC_CONFIG.md`); `app.c` (`timing_is_valid`) no arranca si TIM3 > `MOTOR_PWM_MAX_FREQ_HZ` (2 kHz, `app_config.h`). | **Mitigado** |
| RI5 — Tierras no unidas | Hardware (hojas 1 y 2: estrella cerca de la fuente de 26 V); README, "Cambios de hardware". | **Pendiente de hardware** |
| RI6 — No recalibrar tras el divisor y el ADC de 3.3 V | `config/app_config.h` (constantes `TODO: remeasure`); procedimiento en `README.md`, "Calibración". | **Verificar en banco** |
| RI7 — R9 de U2B ausente en Proteus / salidas unidas | Aviso al inicio de `README.md` y paso 0 de la calibración. No hay mitigación en firmware: la calibración compensa una ganancia distinta, pero no un corto. | **Verificar en banco** (antes de calibrar) |
| RI8 — AF de PC7 y reloj de timers sin verificar | Verificado: PC7 = TIM3_CH2 en AF2 (DS9994 + DB de CubeMX), timers de APB1 a 72 MHz (RM0364 §8.2.10), código generado revisado (`docs/IOC_CONFIG.md`, X6/X7). `app.c` (`timing_is_valid`) lo comprueba en cada arranque. | **Mitigado** |
| RI9 — Pausar el MCU con el depurador | Práctica de banco: aviso en `README.md` (cortar los 26 V antes de pausar). No se mitiga en firmware: congelar TIM3 en depuración dejaría el pin en el nivel del momento, que puede ser BAJO (motor encendido). | **Verificar en banco** (práctica) |
