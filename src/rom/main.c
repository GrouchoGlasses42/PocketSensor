// EverDrive GBA PRO sensor test for the openFPGA GBA core.
//
// Runs on the Pocket GBA core with "Sensor Cart (EverDrive)" on and an
// EverDrive GBA PRO in the cart slot. The core recognises this ROM by its
// game code (XEDT) and lets it reach the physical cart:
//   080000A0-AF  edgba_bridge registers (after the 4544h arm write to 080000AE)
//   08000090-97  bridge peek registers: any cart ROM address, bus timing,
//                and (bridge ED05) any byte of the cart's SRAM space
//   08000080-8F  raw EverDrive registers (FIFO, status, mode)
//   080000C4-C8  GPIO port, forwarded to the cart once the bridge enables it
//
// The same file must be copied to the EverDrive microSD as /pocketsensor.gba:
// the bridge launches it there so the cart turns its sensors on.
//
// Everything shown on screen is also written to SRAM, so the Pocket's .sav
// file for this ROM holds the full log (32 KiB).
//
// Protocol: krikzz/gba-pro-pub edio/source/everdrive.c (MIT).

#include <gba.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

const char save_tag[] __attribute__((used)) = "SRAM_V113";

// ---------------------------------------------------------------- hardware

#define ED_REG(o)   (*(vu16 *)(0x08000080 + (o)))
#define ED_FIFODATA ED_REG(0x00)
#define ED_FIFOSTAT ED_REG(0x02)
#define ED_SYSSTAT  ED_REG(0x04)
#define ED_CMODE    ED_REG(0x0E)

#define FIFO_CPU_BUSY 0x80      // set: nothing for the GBA to read
#define CMOD_MENU 0xAD
#define CMOD_GAME 0xAA
#define CMOD_TEST 0xAB

#define BR_REG(o)  (*(vu16 *)(0x080000A0 + (o)))
#define BR_STATUS  BR_REG(0x0)
#define BR_TILTX   BR_REG(0x2)
#define BR_TILTY   BR_REG(0x4)
#define BR_COUNT   BR_REG(0x6)
#define BR_STAT    BR_REG(0x8)
#define BR_SYS     BR_REG(0xA)
#define BR_MISC    BR_REG(0xC)
#define BR_CMD     BR_REG(0xE)  // write: command, read: version

#define BC_LAUNCH 0x01
#define BC_STOP   0x02
#define BC_TIL    0x04
#define BC_GYR    0x08
#define BC_RUN    0x10
#define BC_FWD    0x20
#define BC_POLL   0x40

// peek: cart ROM space at any address (halfword address, auto-increment)
#define PK_LO     (*(vu16 *)0x08000090)
#define PK_HI     (*(vu16 *)0x08000092)   // [7:0] A[23:16], [15] SRAM space (ED05)
#define PK_DATA   (*(vu16 *)0x08000094)
#define PK_TIME   (*(vu16 *)0x08000096)   // [5:0] bus phase in 13.5 ns clocks, [8] PHI on
#define T_DEFAULT 12
#define T_PHI     0x100

#define GPIO_DATA (*(vu16 *)0x080000C4)
#define GPIO_DIR  (*(vu16 *)0x080000C6)
#define GPIO_CTRL (*(vu16 *)0x080000C8)

#define LOG_SRAM ((vu8 *)0x0E000000)
#define LOG_SIZE  0x8000

static const char *state_names[] = {"idle", "script", "run", "error"};
static const char *err_names[] = {"none", "no signature", "rx timeout", "bad status key",
                                  "status error", "bad opcode"};

// ---------------------------------------------------------------- output

static u32 log_pos;

static void log_bytes(const char *s) {
    while (*s && log_pos < LOG_SIZE - 1) LOG_SRAM[log_pos++] = *s++;
    LOG_SRAM[log_pos] = 0;
}

// screen + log
static void say(const char *fmt, ...) {
    char buf[160];
    va_list ap;
    va_start(ap, fmt);
    vsniprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    iprintf("%s", buf);
    log_bytes(buf);
}

// log only (details that do not fit on screen)
static void note(const char *fmt, ...) {
    char buf[160];
    va_list ap;
    va_start(ap, fmt);
    vsniprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    log_bytes(buf);
}

static void cls(void) { iprintf("\x1b[2J"); }
static void at(int row, int col) { iprintf("\x1b[%d;%dH", row, col); }

// ---------------------------------------------------------------- time

static void timer_init(void) {
    REG_TM2CNT_H = 0;
    REG_TM3CNT_H = 0;
    REG_TM2CNT_L = 0;
    REG_TM3CNT_L = 0;
    REG_TM3CNT_H = TIMER_START | TIMER_COUNT;
    REG_TM2CNT_H = TIMER_START | 3;            // 16384 Hz
}

static u32 ticks(void) {
    u16 hi = REG_TM3CNT_L, lo = REG_TM2CNT_L;
    if (REG_TM3CNT_L != hi) { hi = REG_TM3CNT_L; lo = REG_TM2CNT_L; }
    return ((u32)hi << 16) | lo;
}

static u32 ms_since(u32 t0) { return ((ticks() - t0) * 1000u) >> 14; }

// ---------------------------------------------------------------- EverDrive raw

static void fifo_wr(u8 b) { ED_FIFODATA = b; }

static void fifo_wr_buf(const void *p, int n) {
    const u8 *b = p;
    while (n--) fifo_wr(*b++);
}

static int fifo_rd(u8 *b, u32 timeout_ms) {
    u32 t0 = ticks();
    while (ED_FIFOSTAT & FIFO_CPU_BUSY) {
        if (ms_since(t0) > timeout_ms) return -1;
    }
    *b = (u8)ED_FIFODATA;
    return 0;
}

static int fifo_rd_buf(void *p, int n, u32 timeout_ms) {
    u8 *b = p;
    while (n--) if (fifo_rd(b++, timeout_ms)) return -1;
    return 0;
}

static void fifo_flush(void) {
    int n = 2048;
    fifo_wr(0);
    fifo_wr(0);
    while (!(ED_FIFOSTAT & FIFO_CPU_BUSY) && n--) (void)ED_FIFODATA;
}

static void cmd_tx(u8 cmd) {
    u8 f[4] = {'+', '+' ^ 0xFF, cmd, cmd ^ 0xFF};
    fifo_wr_buf(f, 4);
}

static void tx_string(const char *s) {
    u16 n = strlen(s);
    fifo_wr(n & 0xFF);
    fifo_wr(n >> 8);
    fifo_wr_buf(s, n);
}

// returns status byte, 0x100 + code on transport errors
static int check_status(u8 reply[4]) {
    cmd_tx(0x10);
    if (fifo_rd_buf(reply, 4, 3000)) return 0x1FF;
    if (reply[0] != 0x5A) return 0x140;
    return reply[3];
}

static int sig_ok(u8 *v1, u8 *v2) {
    *v1 = (u8)ED_SYSSTAT;
    *v2 = (u8)ED_SYSSTAT;
    return (*v1 & 0xF0) == 0xA0 && (*v2 & 0xF0) == 0xA0 && ((*v1 ^ *v2) & 0x08);
}

// ---------------------------------------------------------------- peek

static void pk_seek(u32 byte_addr) {
    PK_LO = (byte_addr >> 1) & 0xFFFF;
    PK_HI = (byte_addr >> 17) & 0xFF;
}

static u16 pk_rd(u32 byte_addr) {
    pk_seek(byte_addr);
    return PK_DATA;
}

static void pk_wr(u32 byte_addr, u16 v) {
    pk_seek(byte_addr);
    PK_DATA = v;
}

// ---------------------------------------------------------------- bridge

static int bridge_arm(void) {
    *(vu16 *)0x080000AE = 0x4544;
    return BR_CMD;
}

static void bridge_show(void) {
    u16 st = BR_STATUS, stat = BR_STAT, sys = BR_SYS, misc = BR_MISC;
    u16 tx = BR_TILTX, ty = BR_TILTY, n = BR_COUNT;
    int s = st >> 14, e = (st >> 10) & 15;
    say("bridge %s", state_names[s]);
    if (s == 3 || e) say(": %s @%d", e < 6 ? err_names[e] : "?", st & 0x1FF);
    say("\n status %02X..%02X sys %02X/%02X r%d\n", stat >> 8, stat & 0xFF, sys >> 8, sys & 0xFF,
        misc >> 12);
    say(" tilt %s X=%03X Y=%03X n=%u to=%u\n", (tx & 0x8000) ? "ok" : "--", tx & 0xFFF, ty & 0xFFF, n,
        misc & 0xFF);
}

// Wait for the bridge launch script to finish. Returns final state.
static int bridge_wait(u32 timeout_ms) {
    u32 t0 = ticks();
    int last = -1;
    for (;;) {
        u16 st = BR_STATUS;
        int s = st >> 14;
        if (s != last) {
            note("[%lu ms] bridge state %s pc=%d\n", ms_since(t0), state_names[s], st & 0x1FF);
            last = s;
        }
        if (s != 1) return s;
        if (ms_since(t0) > timeout_ms) return s;
        VBlankIntrWait();
    }
}

// WarioWare-style gyro read through the forwarded GPIO port.
// pin0 latches a sample, pin1 clocks one bit out on pin2 per falling edge.
static u16 gyro_read(void) {
    u16 v = 0;
    int i;
    GPIO_CTRL = 1;
    GPIO_DIR = 0x0B;
    GPIO_DATA = 0x01;
    for (i = 0; i < 16; i++) {
        GPIO_DATA = 0x02;
        GPIO_DATA = 0x00;
        v = (v << 1) | ((GPIO_DATA >> 2) & 1);
    }
    return v;
}

// ---------------------------------------------------------------- probes

static void dump(const char *label, const u8 *b, int n) {
    int i;
    note("%s:", label);
    for (i = 0; i < n; i++) note("%s%02X", (i % 16) ? " " : "\n  ", b[i]);
    note("\n");
}

static void raw_probe(void) {
    u8 v1 = 0, v2 = 0, rep[4], buf[64];
    int i, st, ok = 0;

    say("-- raw probe --\n");
    ED_CMODE = CMOD_MENU;
    for (i = 0; i < 8; i++) {
        if (sig_ok(&v1, &v2)) ok++;
        note("SYSSTAT %02X %02X\n", v1, v2);
    }
    say("signature %d/8 (last %02X %02X)\n", ok, v1, v2);
    if (!ok) {
        // FFFF everywhere: nothing drives the bus. ROM-like data: cart in game mode.
        say("no EverDrive answer. bus 80-9E:\n");
        for (i = 0; i < 16; i++) say("%04X%s", ED_REG(i * 2), (i % 6 == 5) ? "\n" : " ");
        say("\n");
        return;
    }

    fifo_flush();
    st = check_status(rep);
    say("status %03X: %02X %02X %02X %02X\n", st, rep[0], rep[1], rep[2], rep[3]);
    if (st & 0x100) return;

    cmd_tx(0x26);   // CMD_SYS_INF
    if (fifo_rd_buf(buf, 64, 2000) == 0) {
        dump("sys_inf", buf, 64);
        say("fw %04X dev %02X boot %02X disk %02X\n", buf[40] | (buf[41] << 8), buf[50], buf[53], buf[55]);
    } else {
        say("sys_inf: timeout\n");
    }

    cmd_tx(0x2C);   // CMD_SUB_STATUS, SUB_STATUS_BOOT
    fifo_wr(3);
    if (fifo_rd(buf, 1000) == 0) say("boot sub-status %02X\n", buf[0]);

    cmd_tx(0x31);   // CMD_ROM_PATH, last ROM
    fifo_wr(0);
    if (fifo_rd_buf(buf, 2, 1000) == 0) {
        u16 n = buf[0] | (buf[1] << 8), k;
        char path[64];
        for (k = 0; k < n; k++) {
            u8 c = 0;
            fifo_rd(&c, 1000);
            if (k < sizeof path - 1) path[k] = c;
        }
        path[n < sizeof path - 1 ? n : sizeof path - 1] = 0;
        st = check_status(rep);
        say("last rom: %s\n", path);
        note("  (status %03X)\n", st);
    }

    cmd_tx(0xDA);   // CMD_F_FTEST
    tx_string("pocketsensor.gba");
    st = check_status(rep);
    say("pocketsensor.gba on SD: %s\n", st == 0 ? "yes" : "NO");
    note("  (status %03X)\n", st);

    cmd_tx(0x86);   // CMD_DEV, DEV_SCMD_HAN_STAT
    fifo_wr(0x24);
    if (fifo_rd_buf(buf, 16, 1000) == 0) {
        dump("han_stat", buf, 16);
        say("handlers brm%d rtc%d sol%d imu%d\n", buf[0], buf[1], buf[2], buf[3]);
    }
}

static void read_header(u8 *hdr, u32 from, u32 n) {
    u32 i;
    pk_seek(from);
    for (i = 0; i < n; i += 2) {
        u16 v = PK_DATA;
        hdr[i] = v;
        hdr[i + 1] = v >> 8;
    }
}

static int title_is_menu(void) {
    static const char want[10] = "EVERDRIVE";
    u8 t[10];
    read_header(t, 0xA0, sizeof t);
    return memcmp(t, want, sizeof t) == 0;
}

// At power-on the cart maps a 4 KiB boot ROM (title BOOT1). On a GBA that
// program writes this key to 08000080, waits until the title at 080000A0
// reads EVERDRIVE (the MCU has loaded menu.dat from the microSD), then
// soft-resets into the menu. Only the menu unlocks the registers.
static int boot_menu(void) {
    static const u16 key[] = {0x2B, 0xD4, 0x25, 0xDA, 0x00};
    static const u16 times[] = {T_DEFAULT, 30};
    u32 t0;
    int a, k;

    for (a = 0; a < (int)(sizeof times / sizeof times[0]); a++) {
        u16 last = 0;
        PK_TIME = times[a];
        for (k = 0; k < (int)(sizeof key / sizeof key[0]); k++) pk_wr(0x80, key[k]);
        PK_TIME = T_DEFAULT;
        say("boot key sent (T%d), waiting\n", times[a]);
        t0 = ticks();
        while (ms_since(t0) < 10000) {
            u16 w = pk_rd(0xA0);
            if (w != last) {
                note("  [%lu ms] A0=%04X %04X\n", ms_since(t0), w, PK_DATA);
                last = w;
            }
            if (title_is_menu()) {
                say("menu loaded after %lu ms\n", ms_since(t0));
                return 1;
            }
            VBlankIntrWait();
        }
    }
    say("cart did not load its menu\n");
    return 0;
}

// What ROM does the cart present, does the boot key bring up the menu, and
// does the CMODE write then unlock the registers? Everything goes through
// the peek registers, so the bus timing and PHI can be varied per attempt.
static int cold_probe(int boot) {
    static const struct { u16 time, val; } tries[] = {
        {T_DEFAULT, 0x00AD}, {T_DEFAULT | T_PHI, 0x00AD}, {30, 0x00AD}, {3, 0x00AD},
    };
    static const u32 marks[] = {0x000100, 0x001000, 0x020000, 0x100000, 0x200000,
                                0x7E0000, 0x800000, 0x1000000, 0x1FFFF00};
    u8 hdr[0xC0];
    u32 i, sum = 0, sum_menu = 0;
    int t, hit = -1;

    note("-- cart ROM --\n");
    PK_TIME = T_DEFAULT;
    read_header(hdr, 0, sizeof hdr);
    dump("header", hdr, sizeof hdr);
    say("title %.12s code %.4s\n", (char *)hdr + 0xA0, (char *)hdr + 0xAC);

    if (!title_is_menu() && !boot) {
        // leave BOOT1 to the bridge: the launch then runs exactly as for a game
        say("cart in BOOT1, the launch boots it\n");
        return 0;
    }
    if (!title_is_menu() && !boot_menu()) {
        read_header(hdr, 0, sizeof hdr);
        dump("header after key", hdr, sizeof hdr);
        return 0;
    }
    read_header(hdr, 0, sizeof hdr);
    dump("menu header", hdr, sizeof hdr);
    say("title %.12s code %.4s\n", (char *)hdr + 0xA0, (char *)hdr + 0xAC);

    // checksums over 128 KiB; menu.dat v26.1026 gives sumM 3A47A570
    pk_seek(0);
    for (i = 0; i < 0x20000; i += 2) {
        u16 v = PK_DATA;
        sum += v;
        if (i < 76964) sum_menu += v;
    }
    say("sum128K %08lX sumM %08lX\n", sum, sum_menu);
    for (i = 0; i < sizeof marks / sizeof marks[0]; i++) {
        u16 a = pk_rd(marks[i]), b = PK_DATA, c = PK_DATA, d = PK_DATA;
        note("@%07lX: %04X %04X %04X %04X\n", marks[i], a, b, c, d);
    }

    for (t = 0; t < (int)(sizeof tries / sizeof tries[0]); t++) {
        u8 v1, v2;
        u16 r[8];
        int k;
        PK_TIME = tries[t].time;
        pk_wr(0x8E, tries[t].val);
        PK_TIME = T_DEFAULT | (tries[t].time & T_PHI);
        v1 = pk_rd(0x84);
        v2 = pk_rd(0x84);
        pk_seek(0x80);
        for (k = 0; k < 8; k++) r[k] = PK_DATA;
        note("try T=%d phi=%d %04X: sys %02X %02X regs %04X %04X %04X %04X %04X %04X %04X %04X\n",
             tries[t].time & 63, tries[t].time >> 8, tries[t].val, v1, v2,
             r[0], r[1], r[2], r[3], r[4], r[5], r[6], r[7]);
        say("T%-2d %s %04X: %02X %02X %s\n", tries[t].time & 63, (tries[t].time & T_PHI) ? "phi" : "---",
            tries[t].val, v1, v2,
            ((v1 & 0xF0) == 0xA0 && (v2 & 0xF0) == 0xA0 && ((v1 ^ v2) & 8)) ? "OK" : "no");
        if ((v1 & 0xF0) == 0xA0 && (v2 & 0xF0) == 0xA0 && ((v1 ^ v2) & 8)) {
            hit = t;
            break;
        }
    }

    // did the writes change what the cart maps?
    pk_seek(0xA0);
    for (i = 0; i < 0x20; i += 2) {
        u16 v = PK_DATA;
        hdr[i] = v;
        hdr[i + 1] = v >> 8;
    }
    dump("header A0 after", hdr, 0x20);

    if (hit < 0) {
        PK_TIME = T_DEFAULT;
        say("registers stay locked\n");
        return 0;
    }
    // keep the timing that worked; the ED_ window and the launch script use it too
    PK_TIME = tries[hit].time;
    say("UNLOCKED with try %d\n", hit);
    return 1;
}

// han_stat while the cart is in game mode: unlock the registers briefly.
static void han_stat_in_game(void) {
    u8 buf[16];
    ED_CMODE = CMOD_TEST;
    fifo_flush();
    cmd_tx(0x86);
    fifo_wr(0x24);
    if (fifo_rd_buf(buf, 16, 1000) == 0) {
        dump("han_stat (game)", buf, 16);
        say("handlers brm%d rtc%d sol%d imu%d\n", buf[0], buf[1], buf[2], buf[3]);
    } else {
        say("han_stat: timeout\n");
    }
    ED_CMODE = CMOD_GAME;
}

// ---------------------------------------------------------------- screens

static void wait_key_release(void) {
    do { VBlankIntrWait(); scanKeys(); } while (keysHeld());
}

static void live(int cmd) {
    u32 t0 = ticks(), last_log = 0;
    int logged = 0;
    u16 gmin = 0xFFFF, gmax = 0;
    wait_key_release();
    cls();
    for (;;) {
        u16 tx = BR_TILTX, ty = BR_TILTY, n = BR_COUNT, misc = BR_MISC;
        u16 st = BR_STATUS;
        u16 g = (cmd & BC_FWD) && (st >> 14) == 2 ? gyro_read() : 0;
        u32 t = ms_since(t0);
        if (cmd & BC_FWD) {
            if (g < gmin) gmin = g;
            if (g > gmax) gmax = g;
        }
        at(0, 0);
        iprintf("LIVE  (B back, A han_stat)    \n");
        iprintf("state %-6s err %d @%d      \n", state_names[st >> 14], (st >> 10) & 15, st & 0x1FF);
        iprintf("tilt  X=%03X Y=%03X %s        \n", tx & 0xFFF, ty & 0xFFF, (tx & 0x8000) ? "" : "(none)");
        iprintf("      dX=%+5d dY=%+5d       \n", (int)(tx & 0xFFF) - 0x3A0, (int)(ty & 0xFFF) - 0x3A0);
        iprintf("      samples %u timeouts %u   \n", n, misc & 0xFF);
        if (cmd & BC_FWD) {
            iprintf("gyro  raw %04X (%4d)        \n", g, (int)(g & 0xFFF) - 0x700);
            iprintf("      min %04X max %04X      \n", gmin, gmax);
        } else {
            iprintf("gyro  (not forwarded)         \n\n");
        }
        iprintf("t=%lus                        \n", t / 1000);
        if (logged < 20 && t - last_log >= 500) {
            note("[%lu ms] X=%03X Y=%03X n=%u to=%u gyro=%04X (%04X-%04X) st=%04X\n", t, tx & 0xFFF,
                 ty & 0xFFF, n, misc & 0xFF, g, gmin, gmax, st);
            last_log = t;
            logged++;
        }
        VBlankIntrWait();
        scanKeys();
        if (keysDown() & KEY_B) break;
        if (keysDown() & KEY_A) {
            at(9, 0);
            han_stat_in_game();
        }
    }
    wait_key_release();
}

static void launch(const char *name, int cmd) {
    int s;
    cls();
    say("== bridge launch: %s ==\n", name);
    BR_CMD = BC_STOP;
    VBlankIntrWait();
    BR_CMD = cmd;
    say("running script...\n");
    s = bridge_wait(60000);
    bridge_show();
    if (s == 2) {
        say("launched. opening live view\n");
        live(cmd);
    } else {
        say("\npress any key\n");
        wait_key_release();
        do { VBlankIntrWait(); scanKeys(); } while (!keysDown());
        wait_key_release();
    }
}

// ---------------------------------------------------------------- register explorer
//
// Test 8 (December 2026) found one byte that moves outside the registers
// Yoshi reads: the whole block E009400h-E0094FFh. It also showed that the
// gyro serial line carries a single axis (128 bits read) and that nothing
// moves in the cart area of the EverDrive's internal memory. This explorer
// reads one byte from each 256-byte block of E000000h-E00FFFFh in ~2 ms:
//   1. at rest, then while the user shakes the Pocket: which blocks move?
//   2. up to 8 of those in four still positions and three rotations, with
//      raw traces in the log, so each can be matched to an axis
//   3. do they still move with only tilt or only gyro enabled?
// It only reads; the bridge's Yoshi tilt latch is the only write.

#define NBLOCK 256
#define MAXSEL 8
#define NPOSE  7

static u8  bk_last[NBLOCK], bk_lo[NBLOCK], bk_hi[NBLOCK], bk_span[NBLOCK];
static u16 bk_rest[NBLOCK], bk_move[NBLOCK];
static u8  sel[MAXSEL];
static int nsel;

static const struct { const char *name, *l1, *l2; u8 rotate; } poses[NPOSE] = {
    {"FLAT UP",   "Flat on the table,",       "screen up. Don't touch it.", 0},
    {"FACE DOWN", "Press A, lay it screen DOWN", "on the table, wait for a beep.", 0},
    {"LEFT EDGE", "Stand it on its left",     "edge and hold it still.", 0},
    {"UPRIGHT",   "Stand it on its bottom",   "edge and hold it still.", 0},
    {"SPIN",      "Flat, turn left and right","like a steering wheel.", 1},
    {"ROLL",      "Tip the left side down,",  "then the right, repeat.", 1},
    {"PITCH",     "Tip the top edge down,",   "then the bottom, repeat.", 1},
};

static u8 block_rd(int b) {
    PK_LO = b << 8;
    return (u8)PK_DATA;
}

static void scan(u16 *changes, u32 ms) {
    u32 t0 = ticks();
    int b;
    while (ms_since(t0) < ms) {
        for (b = 0; b < NBLOCK; b++) {
            u8 v = block_rd(b);
            if (v != bk_last[b] && changes[b] != 0xFFFF) changes[b]++;
            if (v < bk_lo[b]) bk_lo[b] = v;
            if (v > bk_hi[b]) bk_hi[b] = v;
            bk_last[b] = v;
        }
    }
}

static int sensors_on(int cmd) {
    int s;
    BR_CMD = BC_STOP;
    VBlankIntrWait();
    BR_CMD = BC_LAUNCH | cmd;
    s = bridge_wait(60000);
    if (s != 2) bridge_show();
    PK_HI = 0x8000;                   // SRAM space
    return s == 2;
}

static void beep(void) {
    REG_SOUNDCNT_X = 0x80;
    REG_SOUNDCNT_L = 0x1177;
    REG_SOUNDCNT_H = 2;
    REG_SOUND1CNT_L = 0;
    REG_SOUND1CNT_H = 0xF380;
    REG_SOUND1CNT_X = 0x8700;
}

static void wait_a(void) {
    at(9, 0);
    iprintf("press A when ready");
    wait_key_release();
    do { VBlankIntrWait(); scanKeys(); } while (!(keysDown() & KEY_A));
    beep();
}

static void countdown(int secs) {
    u32 t0 = ticks();
    int left, last = -1;
    while ((left = secs - (int)(ms_since(t0) / 1000)) > 0) {
        if (left != last) {
            at(9, 0);
            iprintf("starting in %d   ", left);
            last = left;
        }
        VBlankIntrWait();
    }
    at(9, 0);
    iprintf("MEASURING...     ");
}

// block changes while the user keeps moving, for one sensor setting
static void shake_test(const char *name, int cmd, u32 cnt[MAXSEL]) {
    u32 t0;
    int i;
    u8 last[MAXSEL];
    memset(cnt, 0, MAXSEL * sizeof cnt[0]);
    if (!sensors_on(cmd)) return;
    for (i = 0; i < nsel; i++) last[i] = block_rd(sel[i]);
    t0 = ticks();
    while (ms_since(t0) < 2500) {
        for (i = 0; i < nsel; i++) {
            u8 v = block_rd(sel[i]);
            if (v != last[i]) cnt[i]++;
            last[i] = v;
        }
    }
    note("%-10s", name);
    for (i = 0; i < nsel; i++) note(" %02X00:%lu", sel[i], cnt[i]);
    note("\n");
}

static void explore(int ver) {
    static u8 lo[NPOSE][MAXSEL], hi[NPOSE][MAXSEL];
    static u32 sum[NPOSE][MAXSEL];
    u32 only_til[MAXSEL], only_gyr[MAXSEL], no_latch[MAXSEL];
    int b, i, p;

    cls();
    say("== register explorer ==\n");
    if (ver < 0xED05) {
        say("needs bridge ED05\n");
        return;
    }
    if (!sensors_on(BC_TIL | BC_GYR | BC_POLL | BC_FWD)) {
        say("launch failed\n");
        return;
    }

    // 1. which blocks move?
    memset(bk_lo, 0xFF, sizeof bk_lo);
    memset(bk_hi, 0, sizeof bk_hi);
    memset(bk_rest, 0, sizeof bk_rest);
    memset(bk_move, 0, sizeof bk_move);
    cls();
    iprintf("REGISTER EXPLORER\n\nLay the Pocket flat.\nDon't touch it.\n");
    wait_a();
    countdown(3);
    for (b = 0; b < NBLOCK; b++) bk_last[b] = block_rd(b);
    scan(bk_rest, 3000);
    beep();
    for (b = 0; b < NBLOCK; b++) bk_span[b] = bk_hi[b] - bk_lo[b];
    note("blocks at rest, first byte of each (rows of 16 blocks):\n");
    for (b = 0; b < NBLOCK; b++) note("%s%02X%s", (b % 16) ? " " : "  ", bk_last[b], (b % 16 == 15) ? "\n" : "");
    // is a block one register, or 256 different bytes?
    note("bytes +01 +80 +FF of blocks 80-9F:\n");
    for (b = 0x80; b < 0xA0; b++) {
        u8 v[3];
        PK_LO = (b << 8) | 0x01; v[0] = PK_DATA;
        PK_LO = (b << 8) | 0x80; v[1] = PK_DATA;
        PK_LO = (b << 8) | 0xFF; v[2] = PK_DATA;
        PK_HI = 0x8000;                // the last read carried into the next block
        note("  %02X: %02X %02X %02X %02X\n", b, bk_last[b], v[0], v[1], v[2]);
    }
    cls();
    iprintf("REGISTER EXPLORER\n\nPick it up and move it in\nEVERY direction: tilt, turn,\nspin, until this screen\nchanges.\n");
    wait_a();
    countdown(2);
    scan(bk_move, 5000);
    beep();

    // Blocks that leave their resting range first, then those that already
    // swing at rest (a wrapping low byte looks like that). Yoshi's own
    // registers at 82-85 are only logged: the traces have tilt X/Y anyway.
    nsel = 0;
    note("moving blocks (changes at rest 3 s / moving 5 s, range at rest / total):\n");
    for (;;) {
        int best = -1;
        u32 bestkey = 0;
        for (b = 0; b < NBLOCK; b++) {
            int span = bk_hi[b] - bk_lo[b];
            u32 key = bk_move[b];
            if (bk_move[b] <= 20) continue;
            if (span >= bk_span[b] + 8) key += 0x10000;
            if (key > bestkey) { bestkey = key; best = b; }
        }
        if (best < 0) break;
        note("  E00%02X00 %u/%u %02X/%02X (%02X-%02X)", best, bk_rest[best], bk_move[best], bk_span[best],
             bk_hi[best] - bk_lo[best], bk_lo[best], bk_hi[best]);
        if (best >= 0x82 && best <= 0x85) note(" Yoshi tilt\n");
        else if (nsel < MAXSEL) { sel[nsel++] = best; note(" traced\n"); }
        else note(" not traced\n");
        bk_move[best] = 0;
    }

    // 2. poses and rotations
    for (p = 0; p < NPOSE; p++) {
        u32 t0, next = 0, n = 0;
        cls();
        iprintf("STEP %d of %d\n\n%s\n\n%s\n%s\n", p + 1, NPOSE, poses[p].name, poses[p].l1, poses[p].l2);
        wait_a();
        countdown(5);
        note("pose %s: ms tiltX tiltY gyro", poses[p].name);
        for (i = 0; i < nsel; i++) {
            note(" %02X00", sel[i]);
            lo[p][i] = 0xFF;
            hi[p][i] = 0;
            sum[p][i] = 0;
        }
        note("\n");
        t0 = ticks();
        while (ms_since(t0) < (poses[p].rotate ? 5000u : 2000u)) {
            u8 v[MAXSEL];
            u16 g;
            u32 t;
            for (i = 0; i < nsel; i++) v[i] = block_rd(sel[i]);
            t = ms_since(t0);
            for (i = 0; i < nsel; i++) {
                if (v[i] < lo[p][i]) lo[p][i] = v[i];
                if (v[i] > hi[p][i]) hi[p][i] = v[i];
                sum[p][i] += v[i];
            }
            n++;
            if (t >= next && log_pos < LOG_SIZE - 1500) {
                g = gyro_read();
                note("%lu %03X %03X %03X", t, BR_TILTX & 0xFFF, BR_TILTY & 0xFFF, g & 0xFFF);
                for (i = 0; i < nsel; i++) note(" %02X", v[i]);
                note("\n");
                next = t + (poses[p].rotate ? 70 : 250);
            }
        }
        beep();
        for (i = 0; i < nsel; i++) sum[p][i] /= n ? n : 1;
    }

    // 3. which sensor feeds them?
    cls();
    iprintf("LAST STEP\n\nKeep moving it in every\ndirection until the results\nappear (about 10 s).\n");
    wait_a();
    note("changes in 2.5 s of movement:\n");
    shake_test("tilt only", BC_TIL | BC_POLL, only_til);
    shake_test("tilt nolatch", BC_TIL, no_latch);
    shake_test("gyro only", BC_GYR | BC_FWD, only_gyr);
    BR_CMD = BC_STOP;
    PK_HI = 0;
    beep();

    cls();
    iprintf("EXPLORER RESULTS (photo)\n");
    iprintf("still: value  rotating: range\n");
    iprintf("     UP DN LE UR SPN ROL PIT\n");
    note("\n-- explorer results: mean in 4 poses, range in 3 rotations --\n");
    for (i = 0; i < nsel; i++) {
        iprintf("%02X00", sel[i]);
        note("%02X00", sel[i]);
        for (p = 0; p < NPOSE; p++) {
            u32 v = poses[p].rotate ? (u32)(hi[p][i] - lo[p][i]) : sum[p][i];
            iprintf(p < 4 ? " %02lX" : "  %02lX", v);
            note(" %02lX", v);
        }
        iprintf("\n");
        note("\n");
    }
    if (!nsel) iprintf("no moving blocks found\n");
    iprintf("\ntilt/nolatch/gyro only:\n");
    for (i = 0; i < nsel; i++)
        iprintf("%02X:%c%c%c%s", sel[i], only_til[i] > 10 ? 'T' : '-', no_latch[i] > 10 ? 'N' : '-',
                only_gyr[i] > 10 ? 'G' : '-', (i % 4 == 3) ? "\n" : "  ");
    iprintf("\nlog %lu/%d  B: back", log_pos, LOG_SIZE);
    do { VBlankIntrWait(); scanKeys(); } while (!(keysDown() & KEY_B));
    wait_key_release();
    cls();
}

int main(void) {
    int ver;

    irqInit();
    irqEnable(IRQ_VBLANK);
    consoleDemoInit();
    timer_init();

    log_pos = 0;
    log_bytes("EDGBA SENSORTEST LOG v8\n");

    ver = bridge_arm();
    if (ver < 0xED02 || ver > 0xED05) {
        // started from the EverDrive menu, or by a core without the bridge
        iprintf("\n PocketSensor\n\n"
                " This file lets the Analogue\n Pocket GBA and GBC cores use\n this cartridge's motion\n sensors.\n\n"
                " Keep it in the root of the\n EverDrive microSD, named\n pocketsensor.gba.\n\n"
                " There is nothing to start\n here: load a tilt or gyro\n game in the Pocket core.\n");
        note("bridge not found (%04X)\n", ver);
        for (;;) VBlankIntrWait();
    }
    say("PocketSensor diagnostics v8\n");
    say("bridge %04X\n", ver);
    BR_CMD = BC_STOP;
    VBlankIntrWait();
    if (cold_probe(0)) raw_probe();

    for (;;) {
        say("\nSTART register explorer\nA tilt  B gyro  L both\nR raw probe  SELECT stop\n");
        wait_key_release();
        for (;;) {
            u16 k;
            VBlankIntrWait();
            scanKeys();
            k = keysDown();
            if (k & KEY_START) { explore(ver); break; }
            if (k & KEY_A) { launch("tilt", BC_LAUNCH | BC_TIL | BC_POLL); break; }
            if (k & KEY_B) { launch("gyro", BC_LAUNCH | BC_GYR | BC_FWD); break; }
            if (k & KEY_L) { launch("tilt+gyro", BC_LAUNCH | BC_TIL | BC_GYR | BC_POLL | BC_FWD); break; }
            if (k & KEY_R) {
                cls();
                BR_CMD = BC_STOP;
                VBlankIntrWait();
                if (cold_probe(1)) raw_probe();
                break;
            }
            if (k & KEY_SELECT) {
                BR_CMD = BC_STOP;
                VBlankIntrWait();
                ED_CMODE = CMOD_MENU;
                cls();
                say("bridge stopped, cart in menu mode\n");
                bridge_show();
                break;
            }
        }
    }
}
