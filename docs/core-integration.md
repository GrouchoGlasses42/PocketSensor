# Core integration

This document tells you how to add PocketSensor to an openFPGA core.
The module `edgba_bridge` controls the cartridge slot.
It operates as the bus of a GBA.

## Files

| File | Contents |
| --- | --- |
| `src/fpga/edgba_bridge.sv` | `edgba_bridge`: the control of the cartridge |
| | `edgba_host_cdc`: clock domain crossing for data access |
| | `edgba_tilt_cdc`: clock domain crossing for tilt data |
| `src/fpga/mbc7_tilt.sv` | An example that changes tilt data to MBC7 data |

## Parameters

| Parameter | Usual value | Function |
| --- | --- | --- |
| `CLK_HZ` | 74250000 | The frequency of `clk` |
| `T` | 12 | The length of one bus phase in clock cycles. 12 cycles at 74.25 MHz are approximately 160 ns. |

## Primary ports

| Port | Direction | Function |
| --- | --- | --- |
| `enable` | Input | 1: the module controls the slot. 0: the module goes back to its initial condition. |
| `auto_setup` | Input | 1: the module starts the cartridge immediately after `enable`. |
| `cfg_tilt` | Input | 1: set the tilt sensor to on, and read it continuously. |
| `cfg_gyro` | Input | 1: set the rotation sensor to on, and permit GPIO access. |
| `diag` | Input | 1: permit access to the diagnostic registers. |
| `ready` | Output | 1: the cartridge is in game mode. |
| `gave_up` | Output | 1: the cartridge did not start. The core can use the slot again. |
| `gpio_fwd` | Output | 1: the core must send GPIO access to the cartridge. |
| `tilt_x`, `tilt_y` | Output | The last tilt data, 12 bits |
| `tilt_valid` | Output | 1: the tilt data is from the cartridge. |
| `host_*` | Input and output | One access to the ROM area at a time, with a request and an acknowledge |

## Connect the cartridge slot

| Pocket port | Signal |
| --- | --- |
| `cart_tran_bank3` | `ad_out[7:0]`, `ad_in[7:0]` |
| `cart_tran_bank2` | `ad_out[15:8]`, `ad_in[15:8]` |
| `cart_tran_bank1` | `ahi_out`, `ahi_in` |
| `cart_tran_bank0[7:4]` | `phi`, `wr_n`, `rd_n`, `cs_n` |
| `cart_tran_pin30` | `cs2_n` |

1. Connect `ad_oe` to the direction ports of bank 2 and bank 3.
2. Connect `ahi_oe` to the direction port of bank 1.
3. Set the direction ports of bank 0 and pin 30 to 1.
4. Set `cart_pin30_pwroff_reset` to 1.
5. Set the slot outputs to a safe condition when `enable` is 0 or `gave_up` is 1.

**CAUTION: Make sure that only one module controls the slot at a time. Two modules that drive the same pins can cause damage.**

## Supply power to the slot

Set bit 30 of `cartridge_adapter` in `core.json` to 1.
The Pocket then supplies power to the slot when a game starts from the SD card.
If bit 30 is 0, the cartridge can have no power, and the sensors do not operate.

The Pocket supplies this power at the end of the core reset (`reset_n` = 1).
Set `enable` to 1 only when `reset_n` is 1.
If `enable` is 1 before that, the cartridge does not receive the first command, and the start is slow.

## Use the tilt data

1. Set `cfg_tilt` to 1 for a tilt game.
2. Connect the tilt outputs to `edgba_tilt_cdc`.
3. Give the data to the game in the format of its original cartridge.
4. Before `tilt_valid` is 1, give the game the data for a level position.

The module reads the sensor at intervals of 4 ms.

## Use the rotation data

1. Set `cfg_gyro` to 1 for a rotation game.
2. When `gpio_fwd` is 1, send each GPIO write to the cartridge.
3. When `gpio_fwd` is 1, get each GPIO read from the cartridge.
4. Hold the CPU until the access is complete.

The GPIO addresses are `080000C4h` to `080000C8h`.
The port `host_addr` uses the halfword address. For `080000C4h`, it is `62h`.

## Start sequence and times

The module sends the same commands as the library of the cartridge manufacturer.
The script `tools/gen_script.py` contains the sequence.

| Event | Time |
| --- | --- |
| Usual start | 0.6 s to 0.7 s |
| Time before the start command is sent again, if there is no reply (maximum 3 times) | 2 s |
| Time between two attempts | 2 s |
| Maximum number of attempts | 4 |
| Time before `gave_up` when there is no cartridge | Approximately 90 s (calculated) |

## Change the file name

The name `pocketsensor.gba` is in the start sequence.

1. Change `ROM_NAME` in `tools/gen_script.py`.
2. Run `python3 tools/gen_script.py src/fpga/edgba_bridge.sv`.
3. Change the name in `sim/tb_edgba.sv`, and run the simulation.
4. Build the core again.

## Simulate the modules

Docker is necessary for the simulation.

1. Run `sim/run.sh`.
2. Make sure that each `DONE` line shows `fails=0`.

## Build the ROM

Docker is necessary for the build.

1. Run `tools/build_rom.sh`.
2. The script writes the new file to `rom/pocketsensor.gba`.

**NOTE:** The file must have a length of 131072 bytes. The start sequence contains this length.
