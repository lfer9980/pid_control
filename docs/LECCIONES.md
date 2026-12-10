# Lecciones aprendidas y fundamento del controlador

Este documento explica **por qué** el controlador es como es. Léelo antes de proponer cualquier cambio a las ganancias o al algoritmo.

## 1. Modelo del motor

Parámetros (del reporte del proyecto):

| Símbolo | Valor | Origen |
|---|---|---|
| R | 6.3 Ω | Medido |
| L | 0.035 H | Medido |
| Kt = Ke | 0.829 N·m/A = V·s/rad | Medido |
| b | 0.02465 N·m·s/rad | Calculado: Kt·I/ω con I = 0.69 A, ω = 23.25 rad/s |
| J | 8.0241e-4 kg·m² | Calculado a partir de τ ≈ 6 ms |

```
Eléctrica:  V = R·i + L·di/dt + Ke·ω
Mecánica:   J·dω/dt = Kt·i − b·ω

x = [ω; i]     A = [ −b/J   Kt/J ] = [ −30.72   1033.14 ]     B = [ 0; 1/L ] = [ 0; 28.571 ]
                   [ −Ke/L  −R/L ]   [ −23.69   −180.00 ]
```

Polos en lazo abierto: λ² + 210.72λ + 30 000 = 0 → **−105.36 ± 137.48j**, que asienta en ~40 ms.

Equivalente eléctrico: la inercia se comporta como un capacitor de J/Kt² ≈ 1168 µF, y la fricción como una resistencia de Kt²/b ≈ 27.9 Ω en paralelo con él. El motor es un RLC; los polos complejos son la energía que va y viene entre la inductancia y la inercia.

Ojo: el modelo predice ~244 rpm a 26 V y el banco midió 222 rpm. Hay un ~10 % de incertidumbre en los parámetros.

## 2. Las ganancias y sus polos (ingeniería inversa)

`KP = 0.0618 V/(rad/s)`, `KI = 1.3720 V/rad`, `KD = 0.0081 V·s²/rad` (actúa sobre dω/dt, en rad/s²). Se obtuvieron **a prueba y error en el banco**; KD se dejó casi en cero porque metía ruido.

El PI-D equivale exactamente a una realimentación de estados sobre `[ω, i, ∫e]`, porque `dω/dt = −(b/J)·ω + (Kt/J)·i`:

```
V = Kp·e + Ki·∫e − Kd·dω/dt   ⇔   K = [ Kp − Kd·b/J ,  Kd·Kt/J ,  −Ki ] = [ −0.1870, 8.3684, −1.3720 ]
```

Del lado contrario, de la K de estados se recupera el PID: `Kd = K2·J/Kt`, `Kp = K1 + Kd·b/J`, `Ki = −K3`.

| Modelo | Polos de lazo cerrado | Lectura |
|---|---|---|
| Ideal (motor + PID, continuo) | s³ + 449.82s² + 31 824s + 40 499 → **−1.30, −86.2, −362.3** | Dominante −1.30: τ ≈ 0.77 s |
| Completo (+ filtro del tacómetro + filtro de la D) | −2.29 ± 2.77j, −2.37, −12.2, −105.4 ± 137.5j | Dominantes −2.29 ± 2.77j (ζ ≈ 0.64): asienta (2 %) en ~1.4 s, sin sobrepaso apreciable |
| Completo, discretizado a 20 ms (ZOH) | Prácticamente igual al anterior | El muestreo no mueve los polos dominantes |

Resultado contraintuitivo: con el filtro, la velocidad real llega **antes** que con un sensor ideal (~1.4 s contra ~3 s). Mientras la medición va atrasada, el error parece mayor y la integral acumula de más. Aquí no produce sobrepaso, pero con más Ki o un filtro más lento ese mismo efecto se vuelve sobrepaso y oscilación; es probablemente lo que limitó la sintonización en el banco.

### Qué bloques del hardware entran al modelo

Regla: un bloque entra si su dinámica es comparable o más lenta que la del lazo. Si solo multiplica, o es mucho más rápido, se vuelve una constante.

| Bloque | Tipo | ¿Entra al modelo? |
|---|---|---|
| Driver (2N2222 + IRFZ44N) + PWM a 1 kHz | Interruptor de µs; periodo de 1 ms < L/R = 5.6 ms | No: ganancia fija 26 V × D, que el código deshace dividiendo entre 26 |
| Tacómetro G1 | Ganancia ≈ 0.31 V/(rad/s) (estimada) | No: la calibración la compensa |
| U1B + R15, R11, C1, C2‖C3 (Sallen-Key) | **Dinámica**: dos polos en ≈ −3.3 ± 3.3j (fc ≈ 0.75 Hz) | **Sí**: es el elemento más lento del lazo |
| U1A (×−0.5), U2B (×−1), divisor, ADC | Ganancias fijas | No: la calibración las compensa |

El diseño por asignación de polos del reporte pedía un polo dominante en −1; la sintonización manual quedó en −1.30. Llegaron casi al mismo lugar por caminos distintos.

## 3. Por qué no funcionó "dejar que la ecuación dicte"

1. **No hay sensor de corriente.** La realimentación de estados del reporte, K = [−0.969, −1.390] para polos en −1 y −170, necesita medir *i*.
2. **El elemento más lento no estaba en el modelo.** El Sallen-Key del tacómetro (R = 32 kΩ, C = 4.7 µF a tierra, 9.4 µF de realimentación → Butterworth, fc ≈ 0.75 Hz) tarda alrededor de 1 s en responder; el motor, 40 ms. El sistema real tiene al menos 6 polos, y un PID solo tiene 3 ganancias.
3. **Saturación y driver unidireccional** (0–24 V, sin freno ni reversa). Los polos rápidos exigen picos de voltaje imposibles.
4. **Muestreo de 20 ms**: polos más rápidos que unos −50 rad/s no tienen sentido práctico.
5. **La derivada amplifica el ruido.** En el modelo ideal KD equivale a 8.4 V/A de realimentación de corriente; en la realidad deriva el rizo del tacómetro.
6. **Los parámetros son aproximados** (~10 % de error en la velocidad final).

**La medición sí era la correcta.** Para controlar velocidad se mide velocidad. Las rutas para que la teoría coincida con el banco son: incluir el filtro en el modelo, subir su corte a unos 10 Hz, o usar un observador de corriente.

## 4. Trampas del port (todas encontradas en el análisis)

| Trampa | Consecuencia | Mitigación |
|---|---|---|
| Salida de 3.6 V a 222 rpm | Excede el ADC (3.3 V); con TL082 a ±12 V puede destruir el pin | Divisor R20 22k (serie) / R21 10k: ~1.13 V a 222 rpm y < 3.75 V aunque un TL082 se sature en +12 V, sin clamp |
| Pin flotante en reset | BJT cortado → motor a 26 V completos durante el reset o la programación | Pull-up de 10 kΩ en PC7 (R3) + pull-up interno + `CCR = 0` antes de habilitar el canal. Con el canal deshabilitado, TIM3 deja el pin en Hi-Z (RM0364 tabla 73) y lo sostiene el pull-up: no hace falta pasar por GPIO en ALTO |
| PWM a frecuencia alta | El pull-up de 10 kΩ carga la compuerta lento → MOSFET en zona lineal → calentamiento | ≤ 1–2 kHz |
| Inversión del BJT | Lógica al revés si se olvida | Polaridad LOW en el canal del timer, en un solo lugar |
| Banda suelta o tacómetro desconectado | El integrador se va a 24 V → motor sin control | Detector de pérdida de tacómetro |
| `printf("%f")` en newlib-nano | Imprime vacío | `-u _printf_float` o formateo en punto fijo |
| ADC sin calibrar / muestreo corto | Offset y error por la impedancia del divisor | `HAL_ADCEx_Calibration_Start` + 181.5 ciclos |
| Cambiar unidades del PID | Cambia la ganancia efectiva sin que nadie lo note | El PID solo ve rad/s → V; las conversiones van en adaptadores |
| Comentario "probar solo P" en el original | Engaña al lector: KI y KD sí están activas | Eliminar |
| Valores por defecto de la NUCLEO en CubeMX | SYSCLK a 64 MHz: TIM6 sale a 44.4 Hz y TIM3 a 888.9 Hz → Ts distinto al de las K, sin aviso | HSE bypass × 9 = 72 MHz (`docs/IOC_CONFIG.md`); el firmware mide TIM6/TIM3 al arrancar y no arranca el lazo si no cuadran |
| Preload de CCR activado | `CCR = 0` tarda hasta un periodo (1 ms) en apagar el motor | Preload desactivado en TIM3: el paro es inmediato |
| `strtof` de newlib | Acepta hexadecimal (`"0x64"` = 100), el `strtod` del AVR no | El parser rechaza líneas con `x`/`X` |
| Overrun de la UART | La HAL aborta la recepción y la consola deja de responder | Rearmar la recepción en `HAL_UART_ErrorCallback` |
| Esperar que la falla del tacómetro salte en 2 s | La ventana es de 2 s, pero la lectura filtrada tarda ~0.5 s en caer y la integral en llegar al 80 % | Esperar ≤ 3 s en banco |
| Pausar el MCU con el depurador | TIM3 sigue sacando el último ciclo de trabajo con el lazo detenido | Cortar los 26 V antes de pausar (RI9) |

## 5. Alcance: ¿para qué sistema valen estas ganancias?

Las K valen para **esta planta completa**, no solo para este motor: el motor (R, L, J, b, Kt), su carga (banda + tacómetro), la fuente de 26 V, el filtro de 0.75 Hz y el periodo de 20 ms. Lo que sí es reutilizable es la **estructura**: PI-D en unidades físicas, derivada filtrada, anti-windup, saturación y el procedimiento de diseño.

| Si cambias… | ¿Hay que volver a sintonizar? |
|---|---|
| El microcontrolador (Arduino → STM32) | No, si se conservan las unidades, Ts y la calibración |
| Los inversores, el divisor o el ADC | No; solo recalibrar `V_ZERO` / `V_CAL` |
| El voltaje de la fuente | No, si se actualiza `MOTOR_SUPPLY_V` (el driver se sigue deshaciendo bien); sí cambia el tope alcanzable |
| El motor, la carga o la inercia acoplada | Sí |
| Los capacitores del filtro o el sensor (p. ej. encoder) | Sí |
| El periodo de muestreo Ts | Sí (y revisar τd) |

El PID tolera variaciones moderadas (los parámetros ya tienen ~10 % de incertidumbre). Para otro sistema: identificar el modelo con un escalón (CSV → MATLAB), escoger polos, calcular K con el procedimiento de §2 y validar en el banco.

## 6. Glosario rápido

- **Polo (en control)**: valor λ con el que un modo del sistema evoluciona como e^(λt). La parte real dice qué tan rápido se apaga; la imaginaria, si oscila. No tiene nada que ver con los polos magnéticos del motor.
- **Eigenvector**: proporción en la que se mueven juntas las variables de estado (ω, i, ∫e) dentro de un modo.
  - Modo lento (−1.30): ≈ [1, 0.029, 0.77]; la corriente solo acompaña lo necesario contra la fricción.
  - Modo rápido (−362): ≈ [1, −0.32, 0.003]; es casi pura corriente.
- **Variable controlada / manipulada**: velocidad ω (rad/s) / voltaje promedio (V, aplicado como ciclo de trabajo).
- **PID vs PI-D**: mismos polos. En PI-D la derivada actúa sobre la medición y no sobre el error, lo que evita el pico de voltaje al cambiar la referencia. El código es PI-D.
