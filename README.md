# STM32 Bare-Metal Dual-Channel ADC with DMA Telemetry

## Overview
This repository contains a bare-metal, non-blocking analog telemetry pipeline for the STM32F4 microcontroller. It utilizes Direct Memory Access (DMA) to autonomously and continuously sample multiple analog sensors (a potentiometer and an LDR) without CPU intervention. This architecture is designed to maximize CPU availability for concurrent FreeRTOS tasks.

## Hardware Connections

| Component | Pin / Leg | Connection Target |
|---|---|---|
| **Potentiometer** | Outer Pin 1 | 3.3V |
| **Potentiometer** | Center Pin (Wiper) | PA0 |
| **Potentiometer** | Outer Pin 2 | GND |
| **LDR** | Leg 1 | 3.3V |
| **LDR** | Leg 2 | PA1  and 10kΩ Resistor to GND |

## Architectural Design

### 1. ADC Multiplexer Pipeline (`ADC_Init`)
The ADC multiplexer is configured to continuously sample Channel 0 (Potentiometer) and Channel 1 (LDR). To facilitate autonomous multi-channel sampling, `SCAN` mode is enabled to physically step through the multiplexer sequence, and `CONT` (Continuous) mode is enabled to automatically restart it. The sample time (`SMPR2`) is deliberately adjusted to 84 clock cycles to give the internal capacitor enough time to charge when reading the high-impedance LDR.

### 2. Autonomous Memory Routing (`ADC_DMA_Init`)
Data is routed directly from the ADC into system memory via a hardware pipeline on DMA2. The pipeline handles 16-bit payloads and is configured in Circular Mode with Memory Increment enabled. This ensures the DMA safely and continuously populates a 2-element volatile array (`adc_data[0]` and `adc_data[1]`) in an endless loop without overwriting adjacent memory regions or requiring CPU cycles.

## Hardware Constraints & Limitations

### 1. ADC Crosstalk (Charge Ghosting)
*   **The Issue:** When multiplexing between a low-impedance source (10k Potentiometer) and a high-impedance source (LDR), charge from the low-impedance channel remained on the ADC's internal sampling capacitor. This caused a ghosting effect where adjusting the potentiometer artificially shifted the LDR's digital reading.
*   **Resolution:** Increased the ADC sample time via the `SMPR2` register from the default 3 cycles to 84 cycles, providing adequate time for the internal capacitor to properly charge/discharge for high-impedance loads.
*   **Documentation:** See attached video log demonstrating the cross-reading bug before the `SMPR2` sampling rate fix.

### 2. DMA Single-Shot Oversights (`SCAN` & `CONT` Modes)
*   **The Issue:** By default, the STM32 ADC evaluates only `SQ1`. To enable circular DMA routing of multiple channels, the ADC must explicitly have `SCAN` mode enabled in `CR1` to physically step through the sequence, and `CONT` (Continuous) mode enabled in `CR2` to automatically restart the sequence.
*   **Resolution:** Configured `SCAN` and `CONT` bits to ensure continuous, autonomous DMA looping without CPU intervention.
*   **Documentation:** See attached video logs demonstrating the hardware behavior across three states:
    *   *State 1:* Neither `SCAN` nor `CONT` set (Pipeline fails to advance).
    *   *State 2:* Only `SCAN` set (Pipeline reads sequence once and halts).
    *   *State 3:* Normal working operation with both bits enabled.

## Testing & Verification
This driver is designed to be tested using the debugger rather than CPU-blocking print statements.
1. Flash the firmware to the STM32.
2. Enter live debug.
3. Add `adc_data` to the **Live Expressions** window.
4. Run the code. The 16-bit integer values in `adc_data[0]` and `adc_data[1]` will update continuously in real-time as the physical sensors are manipulated, while the CPU remains trapped in an empty `while(1)` loop.
