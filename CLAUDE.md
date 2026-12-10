# CLAUDE.md — Port del control PID de velocidad de motor DC a NUCLEO-F334R8

## Qué es este proyecto

Control de velocidad en lazo cerrado de un motor DC de 24–26 V. La referencia (rpm) llega por consola serial desde la PC; la velocidad se mide con un tacómetro analógico acoplado por banda; el actuador es un driver low-side (2N2222 + IRFZ44N) manejado por PWM.

El firmware original corre en un Arduino Mega 2560 (`reference/arduino/pid_motor.ino`). El objetivo es **portarlo a STM32 (NUCLEO-F334R8, STM32CubeIDE + HAL) con arquitectura profesional, sin cambiar el comportamiento del controlador**.

Documentos obligatorios antes de escribir código:

- `docs/SPEC.md` — hardware, pines, periféricos, protocolo de consola, criterios de aceptación.
- `docs/LECCIONES.md` — análisis del sistema, por qué las ganancias son las que son, y trampas conocidas.

## Restricciones duras (no negociables)

1. **Las ganancias no se tocan.** `KP = 0.0618`, `KI = 1.3720`, `KD = 0.0081`, periodo `Ts = 20 ms`, filtro de la derivada `tau_d = 0.08 s`, límite de mando `24 V` sobre fuente de `26 V`. Se obtuvieron experimentalmente en el banco y el análisis de polos depende de ellas. Si algo te hace pensar que deben cambiar, **detente y explícalo**; no lo cambies.
2. **El algoritmo de control es una equivalencia, no una reinterpretación.** PI-D (derivada sobre la medición, filtrada), integración condicional como anti-windup, saturación `[0, min(V_MAX, V_SUPPLY)]`, reset de la integral y paro inmediato cuando la referencia es 0. Debe pasar el test de equivalencia contra la implementación de referencia (ver SPEC §7).
3. **El PID trabaja en unidades físicas**: error en rad/s, salida en volts. Las conversiones de hardware (ADC → rad/s, V → ciclo de trabajo) viven fuera del PID. Así las ganancias son independientes del micro.
4. **Estado seguro = motor apagado = pin PWM en ALTO** (el BJT invierte). Ninguna ruta de arranque, error o referencia 0 puede dejar el pin en bajo sin control.
5. **No adivines periféricos.** Verifica cada función alterna de pin (p. ej. PC7 → TIM3_CH2) y cada reloj de timer contra el datasheet/RM0364 del STM32F334R8 o el `.ioc`. Si no puedes verificarlo, dilo.

## Arquitectura (puertos y adaptadores)

El núcleo es C puro, sin HAL, compilable y testeable en la PC. El hardware entra solo por adaptadores delgados.

```
pid-motor-stm32/
├── CLAUDE.md
├── README.md                  # cableado, calibración, uso de la consola
├── docs/                      # SPEC, LECCIONES, notas de diseño
├── reference/arduino/         # código original (solo lectura)
├── driver_pid_clean/          # port directo con los nombres del .ino (excepción a las convenciones de abajo); ver su DECISIONES.md
├── driver_pid/                # proyecto CubeMX, toolchain CMake (abre en STM32CubeIDE 2.x o VS Code)
│   ├── Core/                  # generado por CubeMX; solo se toca dentro de USER CODE
│   └── App/
│       ├── app.c / app.h              # orquestación: tick de control, tick de reporte
│       ├── config/app_config.h        # TODAS las constantes (ganancias, calibración, tiempos)
│       ├── core/                      # C puro, sin HAL
│       │   ├── pid_controller.c/.h    # PI-D + anti-windup + saturación
│       │   ├── tacho_model.c/.h       # volts → rad/s y rpm (calibración)
│       │   ├── command_parser.c/.h    # línea de texto → comando validado
│       │   └── units.h                # conversiones rpm ↔ rad/s
│       └── adapters/                  # dependen de HAL
│           ├── tacho_adc.c/.h         # ADC1 (PA0) → volts promediados
│           ├── motor_pwm.c/.h         # volts → CCR de TIM3_CH2, estado seguro
│           └── console_uart.c/.h      # USART2: RX por interrupción a ring buffer, TX de reportes
└── tests/                     # tests de host (gcc + Unity o asserts simples) para App/core
```

Reglas de dependencia: `core/` no incluye nada de `stm32*.h`. `adapters/` no contiene lógica de control. `app.c` es el único que conoce a ambos.

## Convenciones de código

- **Identificadores y comentarios en inglés.** Los mensajes de la consola para el usuario van en español, centralizados en un solo lugar (`app_strings.h` o similar).
- `snake_case`; prefijo por módulo (`pid_`, `tacho_`, `motor_pwm_`, `console_`).
- **Las unidades van en el nombre**: `speed_rad_s`, `ref_rpm`, `cmd_v`, `period_s`, `adc_counts`. Nada de variables sin unidad.
- Cero números mágicos: todo en `app_config.h` con comentario de origen (medido, calculado, de datasheet).
- Cada módulo con cabecera Doxygen: propósito, unidades, contexto de ejecución (ISR o main), si es reentrante.
- `float` de precisión simple (la F334 tiene FPU); usar sufijo `f` en literales. Sin `double`.
- Estado del PID en una `struct`, no en globales. Sin `static` ocultos que guarden estado de control.
- Nada de `printf` ni operaciones bloqueantes dentro de ISRs.

## Flujo de trabajo

1. Antes de implementar una fase, presenta el plan y espera confirmación.
2. Mantén `docs/MAPPING.md` actualizado: cada elemento del código Arduino → dónde vive ahora y por qué.
3. Corre los tests de host después de cada cambio en `App/core`.
4. No borres comportamiento del original sin anotarlo en `docs/MAPPING.md` como decisión explícita.

## Definición de terminado

- Compila sin warnings (`-Wall -Wextra`): `cmake --preset Debug && cmake --build --preset Debug` en `driver_pid/`.
- Los tests de host pasan, incluido el de equivalencia del PID.
- `README.md` explica cableado, calibración (`V_ZERO`, `V_CAL`, `RPM_CAL`) y uso de la consola.
- Lista de verificación en banco (SPEC §8) lista para ejecutar.
