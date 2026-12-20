# EIT16 Rev B | Standalone phantom scanner

This four-layer carrier takes a Raspberry Pi Pico 2 with headers. The Pico supplies USB, regulation, control, PWM and ADC. Once programmed it can scan from a USB power bank with no computer. It keeps a rolling frame in RAM. Power loss erases it. A USB host is needed to retrieve data. There is no display, file storage, reconstruction or wireless link.

**Passive floating resistor and RC phantoms only.** No galvanic isolation, independent fault protection or certification. Do not connect this prototype to living subjects, donor tissue or clinical/perfusion equipment. Ex vivo work requires a separate assessment of grounding, leakage, DC and single faults. The ARM link is functional control only.

## Build and assembly

Open EIT.kicad_pro in KiCad 10. Board.png shows the bare board. The fabrication directory contains four copper layers, masks, top legend, outline and plated drills. Stack F signals / In1 GND / In2 3.3 V / B signals. Nominal 1.6 mm FR4, 157.48 × 111.76 mm. Check the stack, drill registration and component fit before ordering. No mounting holes. Support on insulating edge rails.

- Hand assembly. Use metal film resistors, 10.16 mm pitch. Prefer 0.1% for R2 and R12–17, 1% elsewhere. Use nonpolar capacitors ≥10 V, 5 mm pitch, body at most 7 × 4.5 mm. Use film for C14, matched C0G if available for C11–12, X7R for bypass. Fit U1–4 in 15.24 mm wide PDIP24 and U5–7 in 7.62 mm DIP8, all notches up. Verify CD74HC4067E availability before ordering. A wide SOIC CD74HC4067M96 needs a separately checked 1:1 adapter. No sourcing or fit check has been performed.
- J2 and J3 are two 1×20 female sockets on 17.78 mm centres. Insert a non-wireless Pico 2 with USB toward the board edge. J2 first pad takes Pico pin 1, J3 first pad takes Pico pin 40. Confirm clearance around C11 and C12 with actual parts. The module is represented electrically by its sockets. NC numbers in BOM.csv refer to unused physical module pins.
- J1 pins 1–16 map to electrodes E01–E16. J4 exposes filtered excitation, midpoint, shunt high side and ground in that order. J5 links GP17 to active-high disable. Remove J5 during assembly or rewiring. The 10 kΩ pull-up disables all muxes with J5 open. GP0–15 directly encode the Adjacent.csv word with GP0 as bit zero. GP16 is PWM. GP26 and GP27 measure current and voltage respectively.

## Instrument model

The design preserves the 1 kHz four-terminal experiment in section 3.3 of J. van Steenbergen’s UT thesis and adds a 16-contact scan. Its component choices are independent of the original breadboard. This is a sequential, low-speed design.

GP16 produces a 250 kHz PWM carrier with 250 duty steps per 1 kHz period. R8/R9 and C8/C9 smooth the signal, U6 buffers excitation and midpoint. C14 and R1 couple and limit the drive. The source is resistive, so measure the actual current in R2 for every state. At nominal 3.3 V, 0.99 V peak before filtering and 3 kΩ load, expect roughly 36 µA RMS ignoring switch resistance. This is a nominal estimate only.

U7A produces MID + 11 × (IS − MID). U5 buffers the sense pair and U7B produces approximately MID + 9.90 × (VP − VN), including R4 and R5. The 330 Ω and 4.7 nF networks isolate the ADC inputs. The 1 MΩ bias paths and mux capacitance introduce loading. Long tracks, digital feedthrough, ADC noise and sense-channel saturation need bench characterization. Start with short leads.

## Firmware and output

Use Raspberry Pi Pico SDK 2.x with RP2350 support and Arm GCC. Set PICO_SDK_PATH to a complete SDK checkout. From firmware run

    cmake -S . -B build -DPICO_BOARD=pico2
    cmake --build build

Copy build/eit16.uf2 to the BOOTSEL volume. The code targets a 150 MHz system clock and 48 MHz ADC clock. The LED toggles after each drive group. USB CDC commands are single lowercase characters. Send t for one 0x2130 measurement, s to restart scanning or f for the latest rolling frame. BUSY means a frame is still filling. END terminates a successful frame dump. USB output pauses scanning with switches disabled.

Each CSV row contains a hexadecimal state word, acquisition timestamp in microseconds modulo 2^32, decimal flags, then 100 interleaved I,V pairs. Divide each sum by 8 for mean ADC counts. Flag bits with values 1, 2, 4 and 8 indicate ADC error, near-rail sample, FIFO overflow and expired excitation respectively. Discard flagged rows. The flags cannot detect an open electrode reliably.

Each drive pair gets a 250 ms burst, including 100 ms initial settling and 13 sense windows of 2 ms settling plus 8 ms measurement. This gives about 4 seconds per frame before overhead. The ADC alternates at 200 k conversions/s total. Voltage follows current by 5 µs. With the negative-exponent DFT convention, multiply the voltage/current fundamental ratio by exp(−j 2π f × 5 µs) and by 1000 × 11 / 9.90099 Ω. Calibrate the residual complex gain against a known impedance. The timing correction at 1 kHz is −1.8 degrees. Preserve the word and timestamp because a rolling frame may start at any drive pair.

## Acceptance checks

1. Leave J5 open. Verify supply, 1.65 V midpoint, filtered waveform at J4 and disabled muxes. Power down before wiring. Connect E01—1 kΩ—E02—1 kΩ—E03—1 kΩ—E04. Fit J5 and power up. Send t. Expect a positive transfer near 1 kΩ after calibration. Check several captures for clipping and repeatability.
2. Place 100 nF across the middle resistor. The ideal transfer at 1 kHz is 717 − j450 Ω. Add series contact resistors of 0.9 and 1.5 kΩ and measure residual errors.
3. Build a ring of 16 equal 1 kΩ resistors with one electrode per node. The ideal adjacent transfer is −62.5 Ω in the supplied orientation. Check all 208 readings for reciprocity, rotational symmetry and drift. Quantify noise before interpreting small changes. No real-time imaging claim is implied.

KiCad ERC, DRC and parity checks passed. The passive pin-block symbols cannot verify analog function. The native host_test.c test verified folding and flags, and its 208 words matched Adjacent.csv. The Pico SDK build, USB interface, waveform, ADC timing and accuracy remain untested. No physical board has been assembled.

References
- https://datasheets.raspberrypi.com/pico/pico-2-datasheet.pdf
- https://www.raspberrypi.com/documentation/pico-sdk/hardware.html
- https://www.ti.com/lit/ds/symlink/cd74hc4067.pdf
- https://www.microchip.com/en-us/product/mcp6022
