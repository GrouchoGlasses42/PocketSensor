# Installation and use

## Necessary items

- An Analogue Pocket.
- An EverDrive GBA PRO with a microSD card.
- A core that has PocketSensor. Refer to the list in [README.md](../README.md).
- The game file.

## Prepare the EverDrive

1. Connect the EverDrive microSD card to your computer.
2. Copy `pocketsensor.gba` to the root of the card.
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
5. Load the game from the Pocket SD card.
6. Make sure that the sensor is on in the core settings:
   - GBA core: **Sensor Cart (EverDrive)** is **On**.
   - GBC cores: **Tilt Sensitivity %** is not 0.
   - NES core: **Use Zapper** is **On**, and **Tilt Sensitivity %** is not 0.

For the GBA and GBC cores, the default settings are correct. For the NES core, set **Use Zapper** to **On**.
The sensor starts some seconds after the game.

**NOTE:** Do not use **Play Cartridge** with the EverDrive. The core cannot start the EverDrive menu.

## Move the Pocket

| Game | Movement |
| --- | --- |
| Yoshi's Universal Gravitation | Tilt the Pocket to the left and to the right. |
| Koro Koro Puzzle | Tilt the Pocket in all directions. |
| WarioWare: Twisted! | Turn the Pocket as you turn a steering wheel. Tilt has no effect. |
| Kirby Tilt 'n' Tumble | Tilt the Pocket in all directions. Move it up quickly to jump. |
| Zapper games | Turn the Pocket as you turn a steering wheel to aim left and right. Tilt its top edge to aim up and down. |

## Settings for Kirby Tilt 'n' Tumble

**Tilt Sensitivity %** changes the effect of the tilt:

| Value | Effect |
| --- | --- |
| 100 | The default. It is equal to the original cartridge. |
| Less than 100 | You must tilt the Pocket more. |
| More than 100 | You must tilt the Pocket less. |
| 0 | The core does not use the sensor. |

## Aim the Zapper

1. Hold the Pocket in the position that you will use in the game.
2. Do not move the Pocket for some seconds. This position becomes the center of the screen.
3. Tilt the Pocket to move the reticle.
4. Push A to shoot.
5. Push R to make the position of the Pocket the center again.

You can also use the D-pad to move the reticle.
**Tilt Sensitivity %** changes the distance that the reticle moves. At 0, the core does not use the sensor.

## If a game does not move

1. Make sure that `pocketsensor.gba` is in the root of the EverDrive microSD card.
2. Make sure that the sensor is on in the core settings.
3. Set the Pocket to off, then set it to on. Start the game again.
4. For Yoshi's Universal Gravitation, do the calibration in the game options.
5. For WarioWare: Twisted!, turn the Pocket. Do not tilt it.
6. Do the procedure in [diagnostics.md](diagnostics.md).

If there is no EverDrive in the slot, the game starts, but it does not get sensor data.
