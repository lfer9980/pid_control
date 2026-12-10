# driver_pid_clean — port directo a NUCLEO-F334R8

Port de `reference/arduino/pid_motor.ino`: mismo comportamiento, mismas ganancias, mismos nombres. Retrabajo de hardware y decisiones abiertas en [`DECISIONES.md`](DECISIONES.md).

```
driver_pid_clean/
├── README.md                  este archivo
├── DECISIONES.md              retrabajo de hardware, riesgos y opciones
├── driver_pid.ioc             configuración de CubeMX (docs/IOC_CONFIG.md)
├── CMakeLists.txt             fuentes de App/, -Wall -Wextra, -u _printf_float
├── Core/                      generado por CubeMX; solo se toca dentro de USER CODE
│   └── Src/main.c             llama a app_init() y app_loop()
├── Drivers/                   HAL y CMSIS (copiados por CubeMX)
├── App/
│   ├── app.c / app.h          setup() y loop() del original: leerConsola(), actualizarControl(), reporte
│   ├── app_strings.h          mensajes de la consola
│   ├── config/app_config.h    constantes: KP, KI, KD, V_CERO, V_CAL, RPM_CAL, V_FUENTE, ...
│   ├── core/                  C puro, sin HAL (se prueba en la PC)
│   │   ├── pid_controller.*   PI-D + anti-windup + saturación
│   │   ├── tacho_model.*      cuentas del ADC → voltaje → rpm
│   │   ├── command_parser.*   línea de la consola → referencia
│   │   └── units.h            rpmARad
│   └── adapters/              HAL: ADC (PA0), PWM (TIM3_CH2, PC7), UART (USART2)
└── tests/                     equivalencia contra el original, parser y conversiones
```

```sh
cmake --preset Debug && cmake --build --preset Debug   # compilar
cd tests && make                                       # tests de host
```
