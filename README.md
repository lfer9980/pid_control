# Control PID de velocidad de un motor DC — NUCLEO-F334R8

Lazo cerrado de velocidad para un motor DC de 26 V (~222 rpm). La referencia en rpm llega por consola serial; la velocidad se mide con un tacómetro analógico acoplado por banda; el actuador es un driver low-side (2N2222 + IRFZ44N) manejado por PWM.

Es el port del firmware original de Arduino Mega (`reference/arduino/pid_motor.ino`) a STM32 con HAL. **Las ganancias y el algoritmo son los mismos** (PI-D con derivada filtrada sobre la medición, anti-windup por integración condicional, saturación 0–24 V); un test de host lo comprueba contra una transcripción literal del original.

> [!WARNING]
> **Verificar R9 antes de calibrar (riesgo RI7).** La resistencia de entrada de U2B (R9, el inversor ×(−1) de la hoja 2) **no aparece en el diagrama original de Proteus**; el esquemático la supone de 10 kΩ. Mide en el armado su valor y que las salidas de U1A y U2B **no** estén unidas. Si R9 ≠ R10, la ganancia del acondicionador no es +0.5, y una salida en corto puede dañar los TL082. La calibración se hace después de esto.

## Documentos

| Documento | Qué contiene |
|---|---|
| [`docs/LECCIONES.md`](docs/LECCIONES.md) | Modelo del motor, por qué las ganancias son las que son (polos por ingeniería inversa), qué bloques del hardware entran al modelo, alcance de las ganancias y trampas del port. |
| [`docs/SPEC.md`](docs/SPEC.md) | Requisitos del port: hardware, pines, lazo de control a preservar, protocolo de consola, calibración, seguridad, pruebas y checklist de banco. |
| [`docs/RIESGOS_MEJORAS.md`](docs/RIESGOS_MEJORAS.md) | Riesgos RI1–RI9, mejoras M1–M9 (indicando cuáles cambian las K), errores E1–E12 y lo que se conserva. |
| [`docs/motor_fisica_matematica.html`](docs/motor_fisica_matematica.html) | Explicador interactivo (abrir en el navegador): del circuito equivalente a los polos, con tutorial, glosario de símbolos y simulación «PID + sensor real». Al final, una hoja de referencia (botón «Hoja de referencia», imprimible): componentes, mapa del código original, deuda técnica por origen y severidad, y pendientes. |
| [`hardware/Esquematico PID motor STM32.pdf`](<hardware/Esquematico PID motor STM32.pdf>) | Esquemático rev. C, 2 hojas carta: hoja 1 NUCLEO + driver de potencia + motor; hoja 2 tacómetro, acondicionamiento y protección del ADC. En rojo, los cambios respecto al Mega. |
| [`docs/MAPPING.md`](docs/MAPPING.md) | Cada elemento del `.ino` → dónde vive ahora y por qué; comportamientos preservados, diferencias deliberadas y estado de cada riesgo. |
| [`docs/IOC_CONFIG.md`](docs/IOC_CONFIG.md) | Configuración de CubeMX (relojes, pines, timers, ADC, USART, NVIC) con su fuente de verificación. |

## Estructura

```
.
├── README.md                     este archivo: cableado, calibración, consola, checklist
├── CLAUDE.md                     reglas del proyecto
├── CHANGELOG.md                  qué se implementó y qué cambió
├── reference/arduino/            firmware original del Arduino Mega (solo lectura)
├── driver_pid_clean/             port directo: mismo comportamiento y mismos nombres que el .ino
│   ├── DECISIONES.md             retrabajo de hardware, riesgos y opciones para decidir
│   ├── README.md                 estructura interna y comandos
│   ├── App/                      app.c (setup/loop), config/, core/ (C puro), adapters/ (HAL)
│   ├── Core/ Drivers/            generados por CubeMX
│   └── tests/                    equivalencia contra el original, parser, conversiones
├── driver_pid/                   misma base + capas de seguridad propuestas (detector de
│   │                             tacómetro perdido, comprobación de relojes al arrancar)
│   ├── App/                      igual que arriba, con nombres en inglés y unidades en el nombre
│   └── Core/ Drivers/
├── tests/                        tests de host de driver_pid/App/core
├── docs/
│   ├── SPEC.md                   requisitos del port
│   ├── LECCIONES.md              modelo, ganancias, alcance, trampas
│   ├── RIESGOS_MEJORAS.md        riesgos RI1–RI9, mejoras M1–M9, errores E1–E12
│   ├── MAPPING.md                cada elemento del .ino → dónde vive en driver_pid/
│   ├── IOC_CONFIG.md             configuración de CubeMX verificada
│   └── motor_fisica_matematica.html   explicador interactivo + hoja de referencia
└── hardware/
    └── Esquematico PID motor STM32.pdf   esquemático rev. C (2 hojas)
```

Ambas carpetas de firmware comparten el mismo `.ioc`, el mismo núcleo de control (mismas ganancias, mismo test de equivalencia) y el mismo cableado. Las secciones de abajo aplican a las dos, salvo donde se indica.

## Conexiones

Referencias del esquemático entre paréntesis. Todas las tierras (3.3 V, 12 V, ±12 V y 26 V) unidas en un solo punto, en estrella cerca de la fuente de 26 V.

```
NUCLEO-F334R8                                  Driver (hoja 1)
  CN5-2  D9  PC7  TIM3_CH2 ──┬── R2 800 Ω ──── base Q2 2N2222 (emisor a GND)
                             │                 colector Q2 ── R1 10 kΩ ── +12 V
                  +3V3 ── R3 10 kΩ (nuevo)     colector Q2 ── compuerta Q1 IRFZ44N
                                               drenador Q1 ── M1 (−) ; M1 (+) ── +26 V
                                               D1 en antiparalelo con M1

  CN8-1  A0  PA0  ADC1_IN1 ──┬── R21 10 kΩ ── GND             Acondicionador (hoja 2)
                             └── R20 22 kΩ ── salida U2B  ◄──  G1 → U1B Sallen-Key 0.75 Hz
                                              (≈ 3.6 V a 222 rpm     → U1A ×(−0.5) → U2B ×(−1)
                                               → ≈ 1.13 V en PA0)

  CN6-4  +3V3 ── R3              CN6-6  GND ── tierra común
  CN1    USB ST-LINK ── PC: consola USART2 (PA2/PA3), 115200 8N1, COM virtual
```

Lógica del driver: **PC7 en ALTO = Q2 satura = compuerta de Q1 a 0 V = motor apagado.** En firmware la inversión la hace la polaridad LOW del canal TIM3_CH2: `CCR = 0` → pin en ALTO constante.

## Cambios de hardware respecto al Mega

Obligatorios antes de conectar la NUCLEO (marcados en rojo en el esquemático):

1. **R3 = 10 kΩ de PC7 a +3V3** (hoja 1). Mantiene el motor apagado mientras el MCU está en reset o programándose: con el pin flotante, Q2 queda cortado y el motor recibe los 26 V completos (RI2). El firmware además activa el pull-up interno de PC7 y arranca el PWM con `CCR = 0`.
2. **Divisor en PA0: R20 = 22 kΩ en serie, R21 = 10 kΩ a GND** (hoja 2). El acondicionador entrega ~3.6 V a 222 rpm, por encima del rango del ADC (3.3 V), y un TL082 saturado puede sacar ~±10.5 V. Con este divisor (×0.3125), PA0 queda en ~1.13 V a 222 rpm y, aunque un TL082 se sature en +12 V, PA0 no pasa de 3.75 V (máximo absoluto: 4.0 V, DS9994 tabla 16): **no hace falta clamp** (RI1). La impedancia vista por el ADC sigue siendo ~6.9 kΩ. Resolución: ~1400 cuentas a 222 rpm (0.16 rpm por cuenta).
   - **Opcional:** un 1N5817/1N5819 de PA0 (cátodo) a GND (ánodo), por si U2B se satura en negativo (sin él, R20 limita la corriente a ~0.4 mA, dentro de los ±5 mA que admite PA0, pero la lectura se altera mientras dure la falla), y 100 nF de PA0 a GND (M9).
   - **Cambio respecto a la rev. B del esquemático:** ahí eran R20 = 10 kΩ / R21 = 22 kΩ + D2 BAT54S. La rev. C intercambia las dos resistencias y quita el BAT54S (SMD, difícil de conseguir), sin componentes nuevos.
3. **Tierras unidas** en estrella (RI5).

## Compilar y flashear

Requisitos: `arm-none-eabi-gcc`, CMake ≥ 3.22, Ninja. El proyecto también abre en STM32CubeIDE 2.x o en VS Code con la extensión de ST.

```sh
cd driver_pid                   # o driver_pid_clean
cmake --preset Debug            # o Release
cmake --build --preset Debug
arm-none-eabi-objcopy -O binary build/Debug/driver_pid.elf build/Debug/driver_pid.bin
st-flash write build/Debug/driver_pid.bin 0x08000000
```

Compila sin warnings con `-Wall -Wextra`. Tamaño: ~36 KB de flash en Release, ~51 KB en Debug (de 64 KB).

Si cambias el `.ioc` en CubeMX y regeneras, el código de `USER CODE` y `CMakeLists.txt` se conservan. Al arrancar, el firmware comprueba que TIM6 dé 50 Hz y TIM3 no pase de 2 kHz; si no, deja el motor apagado e imprime `FALLA: arranque…`.

## Tests de host

```sh
cd tests && make                     # driver_pid
cd driver_pid_clean/tests && make    # driver_pid_clean
```

Compila `App/core` con `gcc` en la PC y corre: equivalencia del PID contra `tests/reference_pid.c` (6 escenarios, |Δmando| < 1e-4 V en cada paso), anti-windup, parser de consola, conversiones y, en `driver_pid/`, el detector de tacómetro perdido. Córrelos después de cualquier cambio en `App/core` o en `app_config.h`.

## Calibración

Todas las constantes están en `App/config/app_config.h` de cada carpeta, marcadas `TODO: remeasure`. El voltaje en cero y el de calibración se definen en **volts del acondicionador** (salida de U2B, antes de R20), así que la calibración no depende del divisor. Calibrar mal cambia la ganancia efectiva del lazo sin tocar las K (RI6).

| `driver_pid_clean/` (nombres del `.ino`) | `driver_pid/` | Valor actual |
|---|---|---|
| `V_ADC` | `ADC_VREF_V` | 3.3 (nominal) |
| `TACHO_DIVIDER_GAIN` | `TACHO_DIVIDER_GAIN` | 10/(22+10) (nominal) |
| `V_CERO` | `TACHO_V_ZERO_V` | 0.007 V (medido en el Mega) |
| `V_CAL` / `RPM_CAL` | `TACHO_V_CAL_V` / `TACHO_RPM_CAL_RPM` | 3.6 V / 222 rpm (medido en el Mega) |

Procedimiento:

0. **Antes de calibrar:** verifica R9 y que U1A/U2B no compartan salida (aviso de arriba), y haz los cambios de hardware.
1. **`V_ADC` / `ADC_VREF_V`:** con la NUCLEO alimentada, mide con multímetro el +3V3 (CN6-4) contra GND.
2. **`TACHO_DIVIDER_GAIN`:** sin alimentación, mide R20 y R21; `R21 / (R20 + R21)` (nominal 10 / 32 = 0.3125).
3. **`V_CERO` / `TACHO_V_ZERO_V`:** motor detenido (referencia 0). Mide la salida de U2B (antes de R20) con el multímetro.
4. **`V_CAL` y `RPM_CAL` / `TACHO_V_CAL_V` y `TACHO_RPM_CAL_RPM`:** haz girar el motor a velocidad fija (p. ej. alimentado directo a 26 V, sin el driver) y mide **al mismo tiempo** la salida de U2B y las rpm con un tacómetro de referencia. Confirma que PA0 queda por debajo de 3.0 V.
5. Recompila, flashea y verifica: con el motor detenido, `A0=` del reporte debe coincidir con el multímetro en la salida de U2B (el reporte imprime volts del acondicionador, no del pin); con el motor a velocidad fija, `Med=` debe coincidir con el tacómetro de referencia.

`RPM_MAX` / `REF_MAX_RPM` (222 rpm, máximo aceptado por la consola) es independiente de la calibración; ajústalo a mano si el motor ya no alcanza esa velocidad.

## Uso de la consola

Terminal serie al COM virtual del ST-LINK, **115200 8N1**, fin de línea `\n`, `\r` o `\r\n`.

- Envía un número de rpm entre 0 y 222 (p. ej. `150`) → `Referencia aceptada (rpm): 150.00`
- Envía `0` → **paro inmediato** (PWM apagado en el acto y la integral en cero) → `Referencia aceptada (rpm): 0.00`
- Cualquier otra cosa (texto, negativo, fuera de rango, hexadecimal, espacio al final, más de 19 caracteres) → `Referencia invalida. Envia solo un numero en el rango.`

Al arrancar: `PID listo. Envia rpm entre 0 y 222.00`. Cada 250 ms, con los mismos campos que el Mega (valores de ejemplo):

```
Ref=150.0 rpm | A0=2.431 V | Med=149.6 rpm | Error=0.04 rad/s | PID libre=16.31 V | Mando=16.31 V | PWM motor=62.7% | CCR=627
```

`A0` = volts del acondicionador; `PID libre` = mando antes de saturar; `Mando` = mando aplicado (0–24 V); `CCR` = cuentas de TIM3 (0–1000; antes era `analogWrite=`).

Fallas, **solo en `driver_pid/`** (el motor se apaga y la referencia pasa a 0; envía una referencia nueva para rearrancar). `driver_pid_clean/` no las incluye: ver `driver_pid_clean/DECISIONES.md` §3.

| Mensaje | Causa |
|---|---|
| `FALLA: sin señal de tacometro` | Mando ≥ 80 % del tope durante > 2 s con velocidad < 5 % de 222 rpm: banda suelta o sensor desconectado (RI3). |
| `FALLA: error al leer el ADC del tacometro` | El ADC no respondió. |
| `FALLA: arranque (reloj de timers o perifericos). Motor apagado.` | Reloj o periféricos distintos de lo esperado; el firmware no arranca el lazo. Revisa el `.ioc` contra `docs/IOC_CONFIG.md`. |

> [!CAUTION]
> **No pauses el MCU con el depurador con los 26 V conectados** (RI9): TIM3 sigue sacando el último ciclo de trabajo con el lazo detenido. Corta los 26 V antes de depurar.

## Alcance de las ganancias

`KP = 0.0618`, `KI = 1.3720`, `KD = 0.0081`, `Ts = 20 ms`, `τd = 0.08 s` valen para **esta planta completa**: el motor y su carga (banda + tacómetro), la fuente de 26 V, el filtro de 0.75 Hz y el periodo de 20 ms. No hay que volver a sintonizar si cambias el microcontrolador (conservando unidades, Ts y calibración), los inversores, el divisor o el ADC (solo recalibrar), o el voltaje de la fuente (actualizando `MOTOR_SUPPLY_V`). **Sí** hay que volver a sintonizar si cambias el motor, la carga o la inercia, los capacitores del filtro o el sensor (p. ej. un encoder), o el periodo de muestreo. Detalle y procedimiento en [`docs/LECCIONES.md` §5](docs/LECCIONES.md).

## Checklist de verificación en banco

1. **Sin motor conectado**, con el MCU en reset (botón negro presionado): PC7 está en ALTO (R3).
2. **Osciloscopio en PC7:** 1 kHz; con `0` el pin queda en ALTO constante.
3. **Con el motor girando** (a mano o con fuente fija): PA0 nunca pasa de 3.0 V; recalibra `V_ZERO` y `V_CAL` (sección Calibración).
4. **Escalón 0 → 150 rpm:** compara con `docs/motor_fisica_matematica.html` (modo «PID + sensor real») o MATLAB. El modelo predice que asienta (2 %) en **~1.4 s, sin sobrepaso apreciable**; desviaciones de **±10 %** son esperables por la incertidumbre de los parámetros.
5. **Desconecta el tacómetro en marcha:** debe aparecer `FALLA: sin señal de tacometro` y el motor apagarse en **≤ 3 s** (ventana del detector de 2 s, más ~0.5 s hasta que la lectura filtrada cae y lo que tarda la integral en llegar al 80 % del tope).
