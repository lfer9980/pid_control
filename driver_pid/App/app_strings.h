/**
 * @file    app_strings.h
 * @brief   Every user-facing console text (Spanish), in one place.
 *
 * Wording and decimals match reference/arduino/pid_motor.ino so logs can be
 * compared (docs/MAPPING.md I14, I15, M3). Lines end in CR+LF like
 * Serial.println().
 */
#ifndef APP_STRINGS_H
#define APP_STRINGS_H

#define STR_READY_FMT         "PID listo. Envia rpm entre 0 y %.2f\r\n"
#define STR_REF_ACCEPTED_FMT  "Referencia aceptada (rpm): %.2f\r\n"
#define STR_REF_INVALID       "Referencia invalida. Envia solo un numero en el rango.\r\n"
#define STR_REPORT_FMT                                                     \
    "Ref=%.1f rpm | A0=%.3f V | Med=%.1f rpm | Error=%.2f rad/s | "        \
    "PID libre=%.2f V | Mando=%.2f V | PWM motor=%.1f%% | CCR=%" PRIu32 "\r\n"
#define STR_FAULT_TACHO       "FALLA: sin señal de tacometro\r\n"
#define STR_FAULT_ADC         "FALLA: error al leer el ADC del tacometro\r\n"
#define STR_FAULT_INIT        "FALLA: arranque (reloj de timers o perifericos). Motor apagado.\r\n"

#endif /* APP_STRINGS_H */
