# EIT16 Rev C | ESP32-C5 parallel bench prototype

Open EIT.kicad_pro in KiCad 10. Board.png is the bare PCB. Schematic.pdf shows the pin blocks and net labels. BOM.csv lists nets in pin order. SMT.csv contains top-side placement coordinates in KiCad convention. Review placement origin, rotations and manufacturer substitutions with the assembler. The fabrication folder contains Gerbers and a mixed-plating drill file. Mechanical and electrical validation are pending. Do not release for volume assembly yet.

**Floating passive electrical phantoms only.** No galvanic isolation, independent fault protection, DC fault detection or certification. Keep away from patients, living subjects, donor material and clinical circuits. Any extension to ex vivo research requires separate electrical safety engineering and review.

## Assembly

168 × 108 mm, six layers, nominal 1.6 mm FR4. Front signals and components / ground / signals / signals / A33 power / rear signals. Minimum track and clearance 0.15 mm. Through vias 0.50/0.25 mm. Four 3.2 mm NPTH, centres 5 mm from each edge. Use insulated standoffs. Check the antenna clearance, standoffs and USB plug height against the actual module. Keep metal away from its antenna.

Fit J2/J3 with 16-position 2.54 mm female sockets 22.86 mm apart. Use an ESP32-C5-DevKitC-1 v1.2 with headers, antenna extending past the top of the carrier. J2 mates with Espressif J1, J3 with J3. Check header map on earlier units. Feed USB power through the DevKit. Confirm V5 at J2.14 before fitting the remaining ICs. U12 generates a separate 3.3 V board rail with common ground. J4 is a removable link between GPIO24 and the pulled-high switch disable input. Leave open until checkout. J5 exposes ground, MID, SIN, DRV, SHUNT and A33. J1 pins 1–16 map to electrodes E01–E16.

Use 0805 passives. Prefer thin-film 0.1% R1–32 and R45–48, ≤25 ppm/K for R48, 1% elsewhere. Choose 4.7 nF C0G 1% for C10–25, 1 µF nonpolar C42, X7R bypass capacitors rated ≥10 V with adequate biased capacitance. Y1 requires a 3.3 V 8.192 MHz CMOS oscillator with OE high, GND, OUT, VDD in pin order, Abracon ASE footprint, 3.2 × 2.5 mm. Confirm frequency, pinout, land patterns and availability before purchase. The module and jumper are manual installs. No vendor stock or order-specific BOM validation has been performed.

## Measurement path

Y1 clocks both ADS131M08s and the AD9833. U11 buffers the midpoint and amplifies the AC-coupled DDS output by three around MID. Let C42 settle before scanning. U1 and U2 connect DRV via 12 kΩ to the selected source and return through a 2 kΩ shunt to MID. For 0.30 V peak DDS and a purely resistive 3 kΩ path, the nominal current is about 37 µA RMS before switch losses. Actual current varies. The series resistor is not a regulated current source or fault guarantee. Shunt current may differ from injection due to parasitic paths.

U3–6 buffer all contacts continuously. Each converter input pair has 100 Ω per leg and 4.7 nF differential. U7 channels 0–7 read E01−E02 through E08−E09. U8 channels 0–6 read E09−E10 through E15−E16. U8 channel 7 reads SHUNT−MID. All samples have the same nominal time base. Confirm alignment on the bench. Each converter uses its own reference. Measure complex gain and phase per channel before summing. The E16−E01 reading is the negative sum of the 15 calibrated differences, with possible noise amplification and systematic error. Treat it separately. Unattached electrodes can float. No contact detector is included.

## Starter firmware

Use a C5-capable ESP-IDF environment. From firmware run idf.py set-target esp32c5, idf.py menuconfig, idf.py build and idf.py flash monitor. Source has not been compiled here. ESP-IDF and the board were unavailable. Use the EIT16 menu for frequency and destination. Blank SSID gives serial diagnostics only. A configured SSID uses 5 GHz only and WPA2-Personal compatible credentials. Enterprise authentication, campus device enrolment and firewall policy are site-specific. Keep sdkconfig and compiled credentials private. Use a trusted lab network and authorized receiver. UDP payloads have no application encryption or authentication. No UT server connection is configured.

GPIO6 clock, 7 MOSI, 2 MISO, 10/9 chip selects, 4/5 ready, 8 common SYNC, 0 FSYNC, 23 latch, 24 disable. Check strap levels on GPIO2/7 at power-up. ADC CS pull-ups and tri-state MISO are important. U9 sees every SPI clock but only updates on latch. Its low nibble selects source, high nibble return, zero based. Keep switches disabled while changing addresses. Verify with a logic analyzer before arming.

Default 1 kHz or optional 2 kHz. DDS programming uses 2^28 × f / 8192000. ADC CLOCK target FF8A, high resolution, OSR 512, external clock. Verify register readback and 8 kS/s DRDY before relying on data. Both 30-byte frames take 30 µs wire time at 16 MHz, with a 125 µs sample interval. The starter uses polling, 1.8 ms settling, common SYNC, six discarded sample pairs, 64 retained pairs and a task delay per drive group. Allow roughly 0.19–0.22 seconds per 16-drive frame under favorable conditions. Measure actual deadlines. Network interrupts, SPI overhead, SYNC timing and ADC FIFO alignment can invalidate groups. The queue decouples transmission but cannot prevent preemption. No high-rate or accuracy guarantee is implied.

## Bench validation

1. Run python bench.py --test using Python 3.10+. Host synthetic tests cover 208 measurements per frequency, ADC CRC errors, reordered and missing fragments. UDP loopback at 1 kHz returned 208 rows. These tests do not exercise the MCU or physical device.
2. With J4 removed, verify supplies, 1.65 V MID, DDS, DRV, shunt baseline and synchronized ADC timing. Check both SPI frames, oscillator shape, timing margin, RF pickup, common mode, clipping and settling. Test calibration by applying known floating differential signals through a fixture with drive disabled. Measure actual R48. The example decoder applies nominal gain only.
3. Connect a ring of 16 equal 1 kΩ resistors with one electrode per node. Fit J4 with power off. On an authorized receiver run python bench.py DEVICE_IPV4 > trial.csv in a fresh directory. It listens on UDP 5055 and creates capture.bin exclusively. Stop with Ctrl+C. Each group has four 978-byte datagrams. Each contains a little-endian header, fragment index and count, followed by 16 pairs of big-endian ADC frames. Reject incomplete scans. Flags 1, 2 and 4 indicate timeout, sample cadence and SPI deadline failures. A 32-bit microsecond timestamp wraps in about 72 minutes.
4. The expected non-drive adjacent transfer is −62.5 Ω in the selected orientation. Compare all rotations, reciprocal pairs, and the derived closing edge independently. Repeat with contact resistances and an RC perturbation. Record raw and calibrated errors, drift over six hours, missing groups and noise with Wi-Fi off and loaded. Characterize gain mismatch, leakage, crosstalk and aliasing. Revisit layout and input filtering if measured error is too high. No physical tests, analog simulation or signal-integrity simulation have been conducted. KiCad checks use passive pin blocks and establish connectivity only.

## Primary references
https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32c5/esp32-c5-devkitc-1/user_guide.html
https://docs.espressif.com/projects/esp-idf/en/latest/esp32c5/api-guides/wifi-driver/overview.html
https://www.ti.com/lit/ds/symlink/ads131m08.pdf
https://www.analog.com/media/en/technical-documentation/data-sheets/ad9833.pdf
https://www.ti.com/lit/ds/symlink/cd74hc4067.pdf
https://www.microchip.com/en-us/product/mcp6024
