# Sensor data

This document tells you how a GBA program reads the sensors of an EverDrive GBA PRO.
The values are from measurements with EverDrive firmware 26.1026.
The addresses and the procedures are the same as in the original cartridges.

## Available data

| Data | Available |
| --- | --- |
| Tilt X | Yes |
| Tilt Y | Yes |
| Rotation in the plane of the screen | Yes |
| Acceleration Z | No |
| Rotation on the other two axes | No |

A program can read tilt and rotation at the same time.

## Set the sensors to on

If your program starts from the EverDrive menu:

1. Select your program in the EverDrive menu.
2. Open the context menu, and select **Configure**.
3. Set the tilt sensor, the gyro sensor or the two sensors to on.

If your program starts in a Pocket core, the core uses the game code to select the sensors.
The core sets the sensors to on only for the games in the [README](../README.md).

## Tilt

Use byte access only. The registers are in the SRAM area.

| Address | Access | Contents |
| --- | --- | --- |
| `0E008000h` | Write | Write `55h` to prepare a measurement. |
| `0E008100h` | Write | Write `AAh` to start a measurement. |
| `0E008200h` | Read | X, bits 7-0 |
| `0E008300h` | Read | Bits 3-0: X, bits 11-8. Bit 7: 1 when the measurement is complete. |
| `0E008400h` | Read | Y, bits 7-0 |
| `0E008500h` | Read | Bits 3-0: Y, bits 11-8 |

Do these steps for each measurement:

1. Write `55h` to `0E008000h`.
2. Write `AAh` to `0E008100h`.
3. Read `0E008300h` until bit 7 is 1.
4. Read the four data registers.

```c
#define REG8(a) (*(volatile unsigned char *)(a))

int tilt_read(int *x, int *y)
{
    int n = 10000;
    REG8(0x0E008000) = 0x55;
    REG8(0x0E008100) = 0xAA;
    while (!(REG8(0x0E008300) & 0x80))
        if (--n == 0) return 0;          /* no sensor */
    *x = REG8(0x0E008200) | (REG8(0x0E008300) & 15) << 8;
    *y = REG8(0x0E008400) | (REG8(0x0E008500) & 15) << 8;
    return 1;
}
```

| Condition | Value |
| --- | --- |
| Level | X and Y are `3C0h`. Measured limits on two cartridges: `3BEh` to `3C4h`. |
| 1 g on one axis | The value changes by approximately `E0h`. |
| Pocket on its bottom edge | Y decreases. |

**NOTE:** Quick movement also changes the value, because the sensor measures acceleration.

The cartridge has only four data registers.
They repeat at each `1000h` bytes from `0E008000h` to `0E00FFFFh`.

## Rotation

The rotation sensor uses the GPIO port of the cartridge.

| Address | Function |
| --- | --- |
| `080000C4h` | Data. Bit 0: start. Bit 1: clock. Bit 2: serial data. Bit 3: rumble. |
| `080000C6h` | Direction. A bit that is 1 is an output of the GBA. |
| `080000C8h` | Control. Write 1 to make the port readable. |

The sensor sends 16 bits. The first 4 bits have no data. The other 12 bits are the value, and the most important bit is first.

```c
#define REG16(a) (*(volatile unsigned short *)(a))

int gyro_read(void)
{
    int i, v = 0;
    REG16(0x080000C8) = 1;
    REG16(0x080000C6) = 0x0B;            /* bits 0, 1 and 3 are outputs */
    REG16(0x080000C4) = 1;               /* start a measurement */
    REG16(0x080000C4) = 0;
    for (i = 0; i < 16; i++) {
        REG16(0x080000C4) = 2;           /* clock high */
        v = v << 1 | (REG16(0x080000C4) >> 2 & 1);
        REG16(0x080000C4) = 0;           /* clock low */
    }
    return v & 0xFFF;
}
```

| Condition | Value |
| --- | --- |
| No rotation | `6C0h` |
| Quick rotation | Measured limits: `584h` to `88Bh` |

The value shows the speed of the rotation. It does not show the angle.
To get the angle, add the difference from `6C0h` at each measurement.

**NOTE:** Write 0 to bit 3 of the data register. The value 1 starts the rumble motor of some cartridges.
