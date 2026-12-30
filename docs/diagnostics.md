# Diagnostics

`pocketsensor.gba` is also a diagnostic program.
It shows the sensor data on the screen of the Pocket.

## Start the program

1. Copy `pocketsensor.gba` to `Assets/gba/common/` on the Pocket SD card.
2. Make sure that the same file is in the root of the EverDrive microSD card.
3. Put the EverDrive in the Pocket.
4. Start the GBA core, and load `pocketsensor.gba`.

If the screen shows only a description of the file, the core does not have PocketSensor, or **Sensor Cart (EverDrive)** is **Off**.

## Buttons

| Button | Function |
| --- | --- |
| A | Starts the tilt sensor and shows its data |
| B | Starts the rotation sensor and shows its data |
| L | Starts the two sensors and shows their data |
| START | Finds the sensor registers and records their data |
| R | Shows data about the cartridge |
| SELECT | Stops the sensors |

Push B to go back from the data screen.

## Do a check of the tilt sensor

1. Push A.
2. Put the Pocket on a level table. X and Y must be approximately `3C0`.
3. Tilt the Pocket to the left and to the right. X must change.
4. Tilt the Pocket forward and rearward. Y must change.

## Do a check of the rotation sensor

1. Push B in the menu.
2. Do not move the Pocket. The raw value must be approximately `0D80`.
3. Turn the Pocket as you turn a steering wheel. The value must change.

**NOTE:** The raw value on this screen is two times the value that a game reads.

## Error messages

The screen shows `bridge error` and one of these messages if the start is not successful:

| Message | Cause |
| --- | --- |
| `no signature` | The cartridge does not answer. |
| `rx timeout` | The cartridge does not complete a command. |
| `bad status key` | The answer of the cartridge is not correct. |
| `status error` | The cartridge refuses a command. A possible cause is that `pocketsensor.gba` is not on the microSD card. |

## Do a check of the microSD card

1. Push R in the menu.
2. Find the line `pocketsensor.gba on SD`. The line must show `yes`.

## Get the log

The program writes a log to its save file.

1. Stop the core from the Pocket menu.
2. Connect the Pocket SD card to your computer.
3. Copy `Saves/gba/common/pocketsensor.sav`.
4. Open the file in a text editor. The log is at the start of the file.

The program erases the log each time it starts.
