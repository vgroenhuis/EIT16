# EIT16

16-electrode electrical impedance tomography research prototypes. Start with [Rev C](RevC/README.md) for the ESP32-C5 design.

| Revision | Acquisition | Files |
|---|---|---|
| A | Analog Discovery 3 interface | [Guide](RevA/README.md) · [Schematic](RevA/Schematic.pdf) |
| B | Raspberry Pi Pico 2, sequential sampling | [Guide](RevB/README.md) · [Schematic](RevB/Schematic.pdf) |
| C | ESP32-C5, dual ADS131M08, AD9833 | [Guide](RevC/README.md) · [Schematic](RevC/Schematic.pdf) |

![Rev C bare PCB](RevC/Board.png)

Open EIT.kicad_pro in the corresponding directory with KiCad 10. Download [the interactive viewer](viewer/EIT16-viewer.html) and open it locally to compare all three revisions. Component geometry is approximate.

The boards are for floating passive electrical phantoms only. No human, animal, clinical or perfusion-system connection. No isolation or validated fault protection. Hardware performance and firmware builds are unverified. Review the design before ordering.

Run the synthetic receiver test with `python3 RevC/bench.py --test`. Keep Wi-Fi configuration and captures outside version control.
