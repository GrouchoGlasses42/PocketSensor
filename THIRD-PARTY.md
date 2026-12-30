# Third-party software

| Software | Used for | License |
| --- | --- | --- |
| [krikzz/gba-pro-pub](https://github.com/krikzz/gba-pro-pub) | The launch sequence in `tools/gen_script.py` and the commands in `src/rom/main.c` follow `edio/source/everdrive.c` | MIT, below |
| [libgba](https://github.com/devkitPro/libgba) | Linked into `rom/pocketsensor.gba` | GNU Library GPL, version 2 or later |
| [newlib](https://sourceware.org/newlib/) | Linked into `rom/pocketsensor.gba` (devkitARM C library) | BSD-style licenses |
| [GBATEK](https://problemkaputt.de/gbatek.htm) | Description of the tilt and gyro cartridges | Reference only |

EverDrive is a product of Krikzz. Analogue Pocket is a product of Analogue.
This project is not connected to them, or to Nintendo.

## krikzz/gba-pro-pub

MIT License

Copyright (c) 2026 krikzz

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
