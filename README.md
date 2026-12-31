# PocketSensor

PocketSensor connects the motion sensors of an EverDrive GBA PRO cartridge to games on the Analogue Pocket.
The game starts from the SD card of the Pocket.
The cartridge stays in the cartridge slot and supplies the tilt and rotation data.

## Contents

| Item | Location |
| --- | --- |
| The file for the EverDrive | [rom/pocketsensor.gba](rom/pocketsensor.gba) |
| How to install and use PocketSensor | [docs/installation.md](docs/installation.md) |
| How to do a check of the sensors | [docs/diagnostics.md](docs/diagnostics.md) |
| How to read the sensors in your GBA program | [docs/sensor-data.md](docs/sensor-data.md) |
| How to add PocketSensor to a core | [docs/core-integration.md](docs/core-integration.md) |
| Words and rules for these documents | [docs/language.md](docs/language.md) |

## Games

| Game | System | Movement |
| --- | --- | --- |
| Yoshi's Universal Gravitation (Yoshi Topsy-Turvy) | GBA | Tilt |
| Koro Koro Puzzle Happy Panechu! | GBA | Tilt |
| WarioWare: Twisted! | GBA | Rotation |
| Kirby Tilt 'n' Tumble | GBC | Tilt |
| Zapper games, for example Duck Hunt | NES | Tilt, to aim |

The Zapper is a light gun, and the original Zapper games do not use a tilt sensor.
The NES core changes the tilt into the aim of the Zapper.

## Cores

| Core | Games | Status |
| --- | --- | --- |
| [GBC and GBGBC](https://github.com/GrouchoGlasses42/openfpga-GBC) by GrouchoGlasses42 | Kirby Tilt 'n' Tumble | Version 1.8.0 and later |
| [NES](https://github.com/GrouchoGlasses42/openfpga-NES) by GrouchoGlasses42 | Zapper games | Version 1.3.0 and later |
| [GBC Plus](https://github.com/florianalber/gbc-plus) by florianalber | Kirby Tilt 'n' Tumble | Pull request |
| [GBA, sensor build](https://github.com/GrouchoGlasses42/openfpga-GBA/releases) by GrouchoGlasses42 | The three GBA games | Version 2.0.0-sensor.1 and later |
| [GBA](https://github.com/mincer-ray/openfpga-GBA) by mincer-ray | The three GBA games | Pull request |

A core with the status "Pull request" does not have PocketSensor in its releases at this time.

## Operation

1. The core reads the game code and finds a game that uses a sensor. The NES core uses the **Use Zapper** setting as an alternative.
2. The core starts `pocketsensor.gba` on the EverDrive. This step takes less than 1 second.
3. The EverDrive sets its sensors to on.
4. The core reads the sensors and gives the data to the game.

The core does not use the data in `pocketsensor.gba`.
The EverDrive must start a file before it sets its sensors to on, and this file is for that function only.

## Code

| Directory | Contents |
| --- | --- |
| `src/fpga` | The FPGA modules that control the cartridge |
| `src/rom` | The source code of `pocketsensor.gba` |
| `sim` | The simulation of the FPGA modules |
| `tools` | The build script, the launch script generator and the language check |

## Status

These items were tested on an Analogue Pocket with EverDrive firmware 26.1026:

- The three GBA games and Kirby Tilt 'n' Tumble.
- Duck Hunt.
- Tilt and rotation at the same time.

## Licenses

The license of this project is in [LICENSE](LICENSE).
The licenses of third-party software are in [THIRD-PARTY.md](THIRD-PARTY.md).
