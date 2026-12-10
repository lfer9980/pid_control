# Configuración de `driver_pid/driver_pid.ioc` (STM32CubeMX)

Aplicar sobre el `.ioc` existente (MCU STM32F334R8Tx). **No** usar los valores por defecto de la placa NUCLEO: dejan SYSCLK en 64 MHz (HSI) y los timers saldrían en 888.9 Hz y 44.4 Hz.

Fuentes de verificación: RM0364 Rev 4, DS9994 Rev 9, DB de CubeMX 6.18.1 (`/opt/stm32cubemx/db`), HAL F3 V1.11.6.

## Pinout

| Pin | Señal | Ajustes GPIO | Etiqueta | Verificado |
|---|---|---|---|---|
| PF0-OSC_IN | RCC → HSE: **BYPASS Clock Source** | — | — | MCO de 8 MHz del ST-LINK (`.ioc` de la placa: `HSE-External-Clock-Source`) |
| PC7 | **TIM3_CH2** | AF push-pull, **Pull-up**, velocidad Low | `MOTOR_PWM` | AF2: DS9994 tabla de AF + DB de CubeMX |
| PA0 | **ADC1_IN1** (Single-ended) | — | `TACHO` | DS9994 + DB de CubeMX |
| PA2 / PA3 | **USART2_TX / USART2_RX** | AF7 | — | DB de CubeMX |
| PA13 / PA14 | SYS → Debug: **Serial Wire** | — | — | Mantiene el SWD para depurar |

SYS → Timebase Source: **SysTick** (TIM6 queda libre para el lazo).

## Reloj (Clock Configuration)

| Parámetro | Valor |
|---|---|
| Fuente PLL | HSE (8 MHz bypass), PREDIV /1 |
| PLLMUL | ×9 → **SYSCLK 72 MHz** |
| AHB | /1 → HCLK 72 MHz |
| APB1 | **/2 → 36 MHz** (máx. 36 MHz, RM0364 §8.2). Timers APB1 = **72 MHz** (×2 porque el prescaler ≠ 1, RM0364 §8.2.10) |
| APB2 | /1 → 72 MHz |
| Latencia de flash | 2 WS (CubeMX la pone sola) |

## Periféricos

**TIM3** (PWM al driver, 1 kHz)

| Parámetro | Valor |
|---|---|
| Clock Source | Internal Clock |
| Channel2 | PWM Generation CH2 |
| Prescaler | **71** |
| Counter Mode | Up |
| Counter Period (ARR) | **999** → 72 MHz / 72 / 1000 = 1 kHz, 1000 pasos |
| auto-reload preload | Enable |
| PWM CH2 → Mode | **PWM mode 1** |
| PWM CH2 → Pulse | **0** |
| PWM CH2 → Output compare preload | **Disable** (CCR = 0 apaga en el acto, sin esperar el fin del periodo) |
| PWM CH2 → Fast Mode | Disable |
| PWM CH2 → **CH Polarity** | **Low** (la inversión del BJT; CCR = 0 → pin ALTO → motor apagado) |
| NVIC | ninguna |

**TIM6** (tick de control, 50 Hz)

| Parámetro | Valor |
|---|---|
| Activated | ✔ |
| Prescaler | **7199** |
| Counter Period | **199** → 72 MHz / 7200 / 200 = 50 Hz |
| auto-reload preload | Enable |
| NVIC | **TIM6 global and DAC1 underrun error interrupts: Enabled** |

**ADC1** (tacómetro)

| Parámetro | Valor |
|---|---|
| IN1 | Single-ended |
| Clock Prescaler | **Synchronous clock mode divided by 1** (72 MHz; AHB /1 es requisito, RM0364 §8.2.8) |
| Resolution / Data Alignment | 12 bits / Right |
| Scan / Continuous / Discontinuous | Disabled / Disabled / Disabled |
| DMA Continuous Requests | Disabled |
| End Of Conversion Selection | End of single conversion |
| Overrun behaviour | Overrun data overwritten |
| Low Power Auto Wait | Disabled |
| Regular conversions | 1 conversión, External Trigger: **Regular Conversion launched by software** |
| Rank 1 | Channel 1, **Sampling Time 181.5 Cycles** (DS9994 tabla 65: RAIN máx. 15–22 kΩ a 12 bits; el divisor da ~6.9 kΩ) |
| NVIC | ninguna |

**USART2** (consola por el VCP del ST-LINK)

| Parámetro | Valor |
|---|---|
| Mode | Asynchronous |
| Baud / Word / Parity / Stop | **115200 / 8 bits / None / 1** |
| Data Direction | Receive and Transmit |
| Over Sampling | 16 |
| NVIC | **USART2 global interrupt: Enabled** |

## NVIC

| Interrupción | Preemption priority | Por qué |
|---|---|---|
| USART2 | 5 | Recibir antes de que haya overrun (1 byte cada 87 µs) |
| TIM6_DAC1 | 6 | Solo levanta una bandera |
| SysTick | 15 (por defecto) | |

## Project Manager

- Toolchain: **CMake** (sin cambios). "Keep User Code when re-generating": activado (ya lo está).
- Code Generator: "Copy only the necessary library files" está bien: al activar ADC/TIM/UART, CubeMX copia esos módulos de la HAL.
