# Installation and use

## Necessary items

- An Analogue Pocket.
- An EverDrive GBA PRO with a microSD card.
- A core that has the **Sensor Cart (EverDrive)** setting.
- The game file.

## Prepare the EverDrive

1. Connect the EverDrive microSD card to your computer.
2. Copy `rom/pocketsensor.gba` to the root of the card.
3. Eject the card, and put it in the EverDrive.

**CAUTION: Do not change the name of the file, and do not put it in a folder. The core cannot find it if you do.**

## Prepare the Pocket

1. Connect the Pocket SD card to your computer.
2. Copy the core to the card.
3. Copy the game file to the card.
4. Eject the card, and put it in the Pocket.

## Start a game

1. Set the Pocket to off.
2. Put the EverDrive in the cartridge slot.
3. Set the Pocket to on.
4. Start the core.
5. Make sure that **Sensor Cart (EverDrive)** is **On** in the core settings.
6. Load the game from the Pocket SD card.

**NOTE:** Do not use **Play Cartridge** with the EverDrive. The core cannot start the EverDrive menu.

## Move the Pocket

| Game | Movement |
| --- | --- |
| Yoshi's Universal Gravitation | Tilt the Pocket to the left and to the right. |
| Koro Koro Puzzle | Tilt the Pocket in all directions. |
| WarioWare: Twisted! | Turn the Pocket as you turn a steering wheel. Tilt has no effect. |
| Kirby Tilt 'n' Tumble | Tilt the Pocket in all directions. Move it up quickly to jump. |

## Settings for Kirby Tilt 'n' Tumble

The GBC core has these settings:

| Setting | Function |
| --- | --- |
| **Tilt Sensitivity %** | Changes the effect of the tilt. The value 100 is equal to the original cartridge. |
| **Invert Tilt X** | Changes left to right, and right to left. |
| **Invert Tilt Y** | Changes up to down, and down to up. |
| **Swap Tilt Axes** | Exchanges the two axes. |

## If a game does not move

1. Make sure that `pocketsensor.gba` is in the root of the EverDrive microSD card.
2. Make sure that **Sensor Cart (EverDrive)** is **On**.
3. Set the Pocket to off, then set it to on. Start the game again.
4. For Yoshi's Universal Gravitation, do the calibration in the game options.
5. For WarioWare: Twisted!, turn the Pocket. Do not tilt it.
6. Do the procedure in [diagnostics.md](diagnostics.md).

If there is no EverDrive in the slot, the game starts, but it does not get sensor data.
