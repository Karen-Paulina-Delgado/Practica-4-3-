# Encoder_MDC100

Control y medición de velocidad de un motor BLDC **Anaheim BLWR231D-36V-4000-2500DI** con una **NUCLEO-F334R8** y el driver **Anaheim MDC100-050101**.

- La velocidad se fija desde la PC: escribes un valor de **0 a 100** en el monitor serie y la STM32 lo convierte en voltaje con el **DAC** (PA4 → JP3 del driver).
- La velocidad real se mide con el **encoder** del motor (canales A, B e Index) y se imprime cada 100 ms:

```
rpm: 2410.2 | w: 252.4 rad/s | cuentas/vuelta: 10000 | vueltas: 88 | vel: 50 % (2.40 V)
```

La descripción completa del funcionamiento está en [`docs/DESCRIPCION.md`](docs/DESCRIPCION.md).

## Conexiones

![Diagrama de conexiones](docs/Diagrama_de_conexiones.png)

| Desde | Hacia |
|---|---|
| Fuente + (20–30 V) | MDC100 TB2 VDC |
| Fuente − | MDC100 TB2 GND |
| MDC100 BRAKE | MDC100 GND (con un cable) |
| MDC100 DIRECTION, ENABLE | Sin conectar |
| MDC100 JP3-1 (+4 V) | **Sin conectar** (nunca a la Nucleo) |
| MDC100 JP3-2 (cursor) | Nucleo **A2** (PA4, DAC1_OUT1) |
| MDC100 JP3-3 (GND) | Nucleo **GND** |
| Motor (fases y Hall) | MDC100 TB1 |
| Encoder 5V / GND | Nucleo 5V / GND |
| Encoder Canal A | Nucleo **D5** (PB4, TIM3_CH1) |
| Encoder Canal B | Nucleo **D4** (PB5, TIM3_CH2) |
| Encoder Index | Nucleo **D3** (PB3, EXTI3) |
| Nucleo USB | PC |

## Uso

1. Carga el programa (abajo).
2. Abre un monitor serie en el puerto **STLink Virtual COM Port**, a **115200** baudios, con fin de línea **CRLF**.
3. Escribe un número de 0 a 100 y pulsa Enter. `0` = 1.5 V (velocidad mínima), `100` = 3.3 V (≈ 80 % de la velocidad máxima del driver).

## Compilar y cargar

Desde la terminal de VS Code (con la extensión STM32CubeIDE for Visual Studio Code), en la carpeta del proyecto:

```
cube cmake --preset Debug
cube cmake --build --preset Debug
cube programmer -c port=SWD -w build/Debug/Encoder_MDC100.elf -v -rst
```

Sin compilar: `Encoder_MDC100.bin` (en la raíz) ya está compilado. Se carga con

```
cube programmer -c port=SWD -w Encoder_MDC100.bin 0x08000000 -v -rst
```

o arrastrándolo a la unidad USB **NODE_F334R8** que aparece al conectar la Nucleo.

## Estructura

| Archivo | Qué es |
|---|---|
| `Core/Src/main.c` | Programa: encoder, cálculo de velocidad, DAC y comandos por serie |
| `Core/Src/stm32f3xx_hal_msp.c` | Pines de TIM3, USART2 y DAC1 |
| `Core/Src/stm32f3xx_it.c` | Interrupciones (SysTick, Index, USART2) |
| `Encoder_MDC100.ioc` | Configuración de STM32CubeMX |
| `docs/` | Diagrama de conexiones y descripción |

El código propio está dentro de los bloques `USER CODE`, así que CubeMX lo conserva al regenerar. Si abres el `.ioc`, revisa antes de generar que estén activos **DAC1 → OUT1** (buffer Enable) y la interrupción de **USART2**.

## Configuración

- Reloj: HSI 8 MHz → PLL → 64 MHz.
- TIM3: modo encoder TI1 y TI2 (x4), 16 bits, filtro 6 → 10 000 cuentas por vuelta.
- DAC1 canal 1 (PA4) con buffer: 0–100 % → 1.5–3.3 V.
- USART2 (PA2/PA3): 115200 8N1, recepción por interrupción.
- LD2 (PA5): parpadea cada 500 ms mientras el programa corre.
