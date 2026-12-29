// c64.cpp - a C64 just real enough to test Ketch programs. No ROMs, no VICE.
//
//     c64 PROGRAM.prg DISK.d64|- KEYS OUT [-1541|-sd|-folder] [-again] [-noprinter] [-max SECONDS]
//
// Runs the program from its SYS line. Simulated: a 6502 with its cycles and the
// interrupt 60 times a second, the memory switched by
// address 1, the KERNAL's calls for the keyboard, the screen and files, and drive 8 with a .d64 in
// it, including the block commands lib/dbf saves with. Of the VIC only the line that it draws ($D012).
// Not simulated: its stolen cycles (some 6%), sprites that touch, sound, and the time a drive needs, unless -1541 is given: then every byte
// costs what it does on a stock 1541, roughly. -again: RUN a second time when it ends.
// -sd: a drive like an SD2IEC: no block commands, so tables are saved as new files; P works.
// -folder: like a folder of the PC in VICE: that neither.
//
// Device 4 is a printer; OUT.prn is what it got (not with -noprinter).
//
// KEYS: text, with {RET} {UP} {DOWN} {LEFT} {RIGHT} {DEL} {STOP} {F1} ... and {SNAP}, which writes
// the memory to OUT.1, OUT.2 ... At the end: OUT.mem, OUT.d64 (the disk as it is then), and on
// the standard output what CHROUT printed, and "END reason cycles".
// Memory starts filled with rubbish, as in a real one: forgotten clearing shows.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>
#include <map>
using std::string; using std::vector;
typedef uint8_t u8; typedef uint16_t u16;

static u8 ram[65536], io[4096];
static u16 pc; static u8 A, X, Y, S = 0xff, P = 0x30;
static uint64_t cycles, next_jiffy = 16421, max_cycles = 985248ull * 600;
static bool slow_drive, again, sd_drive, folder, no_printer;
static string printed;                              // what the printer got
static string out_name;
static int snaps;

// ---- Memory ----
static bool io_in()     { return (ram[1] & 4) && (ram[1] & 3); }
static bool kernal_in() { return ram[1] & 2; }
static int stick = 0x7f, stick1 = 0xff, held = 64, held2 = 64;     // joystick 2 ($DC00) and 1 ($DC01), and the keys that are down (the first is in $CB): 64 is none
static u8 rd(u16 a) {
    if (a == 0xdc00 && io_in()) return stick;
    if (a == 0xdc01 && io_in()) {                   // the lines of the keyboard that are 0 in $DC00, and the joystick
        u8 v = stick1;
        for (int k : { held, held2 }) if (k < 64 && !(io[0xc00] >> (k >> 3) & 1)) v &= ~(1 << (k & 7));
        return v;
    }
    if (a == 0xcb) return held;
    if ((a == 0xd011 || a == 0xd012) && io_in()) {  // the line of the screen that is drawn now: 312 of 63 cycles
        int line = cycles / 63 % 312;
        return a == 0xd012 ? line : (io[0x11] & 0x7f) | (line > 255 ? 0x80 : 0);
    }
    if (a >= 0xd000 && a < 0xe000 && io_in()) return io[a - 0xd000];
    if (a >= 0xfffa && kernal_in()) { static const u8 v[6] = { 0x43, 0xfe, 0xe2, 0xfc, 0x48, 0xff }; return v[a - 0xfffa]; }
    if (a >= 0xe000 && kernal_in()) return 0xea;    // the ROM: nobody may read the picture now
    if (a >= 0xa000 && a < 0xc000 && (ram[1] & 3) == 3) return 0xea;
    return ram[a];
}
static void wr(u16 a, u8 v) {
    if (a >= 0xd000 && a < 0xe000 && io_in()) io[a - 0xd000] = v; else ram[a] = v;
}

static void dump(const string& name) {
    FILE* f = fopen(name.c_str(), "wb");
    fwrite(ram, 1, 65536, f); fwrite(io, 1, 4096, f); fclose(f);
}
static void finish(const char* why);

// ---- The disk ----
static vector<u8> disk;
static int sectors(int t) { return t < 18 ? 21 : t < 25 ? 19 : t < 31 ? 18 : 17; }
static u8* block(int t, int s) {
    if (t < 1 || t > 35 || s < 0 || s >= sectors(t) || disk.empty()) return nullptr;
    int n = 0;
    for (int i = 1; i < t; i++) n += sectors(i);
    return &disk[(n + s) * 256];
}
static bool is_free(int t, int s) { return block(18, 0)[t * 4 + 1 + s / 8] >> (s & 7) & 1; }
static void mark(int t, int s, bool f) {
    u8* b = block(18, 0) + t * 4;
    if (is_free(t, s) == f) return;
    b[1 + s / 8] ^= 1 << (s & 7);
    b[0] += f ? 1 : -1;
}
static bool new_block(int& t, int& s) {
    for (int d = 1; d < 35; d++)
        for (int k = 0; k < 2; k++) {
            int x = k ? 18 + d : 18 - d;
            if (x < 1 || x > 35) continue;
            for (int i = 0; i < sectors(x); i++)
                if (is_free(x, i)) { t = x; s = i; mark(x, i, false); return true; }
        }
    return false;
}
static u8* find(const string& name) {
    for (int t = 18, s = 1; t;) {
        u8* b = block(t, s);
        for (int e = 0; e < 256; e += 32) {
            if (!(b[e + 2] & 0x80)) continue;
            string n;
            for (int i = 0; i < 16 && b[e + 5 + i] != 0xa0; i++) n += (char)b[e + 5 + i];
            if (n == name || (!name.empty() && name.back() == '*' && n.compare(0, name.size() - 1, name, 0, name.size() - 1) == 0)) return b + e;
        }
        t = b[0]; s = b[1];
    }
    return nullptr;
}
static string load(u8* e) {
    string r;
    for (int t = e[3], s = e[4]; t;) {
        u8* b = block(t, s);
        r.append((char*)b + 2, b[0] ? 254 : b[1] - 1);
        t = b[0]; s = b[1];
    }
    return r;
}
static void scratch(u8* e) {
    for (int t = e[3], s = e[4]; t;) { u8* b = block(t, s); mark(t, s, true); t = b[0]; s = b[1]; }
    e[2] = 0;
}
static bool store(const string& name, const string& data, u8 type) {
    u8* e = find(name);
    if (e) scratch(e);
    u8* d = block(18, 1);
    for (e = nullptr; !e;) {
        for (int i = 0; i < 256 && !e; i += 32) if (!d[i + 2]) e = d + i;
        if (!e) {
            if (!d[0]) {                            // another block of the directory
                int s = 1;
                while (s < 19 && !is_free(18, s)) s++;
                if (s == 19) return false;
                mark(18, s, false);
                d[0] = 18; d[1] = s;
                d = block(18, s); memset(d, 0, 256); d[1] = 255;
            } else d = block(d[0], d[1]);
        }
    }
    int t, s, n = 0;
    if (!new_block(t, s)) return false;
    e[2] = 0x80 | type; e[3] = t; e[4] = s;
    memset(e + 5, 0xa0, 16); memcpy(e + 5, name.data(), name.size() < 16 ? name.size() : 16);
    for (size_t at = 0;;) {
        u8* b = block(t, s);
        size_t k = data.size() - at; if (k > 254) k = 254;
        memset(b, 0, 256); memcpy(b + 2, data.data() + at, k);
        at += k; n++;
        if (at == data.size()) { b[0] = 0; b[1] = k + 1; break; }
        if (!new_block(t, s)) return false;
        b[0] = t; b[1] = s;
    }
    e[30] = n; e[31] = n >> 8;
    return true;
}

// Add to a file: its blocks stay where they are, as on a real drive
static bool extend(const string& name, const string& data) {
    u8* e = find(name);
    if (!e) return false;
    int t = e[3], s = e[4], n = e[30] | e[31] << 8;
    u8* b = block(t, s);
    while (b[0]) b = block(b[0], b[1]);
    int used = b[1] + 1;                            // the next free byte in the last block
    for (char c : data) {
        if (used == 256) {
            if (!new_block(t, s)) return false;
            b[0] = t; b[1] = s;
            b = block(t, s); memset(b, 0, 256);
            used = 2; n++;
        }
        b[used++] = c;
        b[1] = used - 1;
    }
    e[30] = n; e[31] = n >> 8;
    return true;
}

// LOAD"$": lines as in a BASIC program
static string directory() {
    string r("\1\4", 2), title;
    auto line = [&](int n, const string& t) { r += "\1\1"; r += (char)n; r += (char)(n >> 8); r += t; r += '\0'; };
    u8* b = block(18, 0);
    for (int i = 0; i < 16; i++) title += (char)b[0x90 + i];
    line(0, "\x12\"" + title + "\" 01 2A");
    int left = 0;
    for (int t = 1; t < 36; t++) if (t != 18) left += b[t * 4];
    for (int t = 18, s = 1; t;) {
        b = block(t, s);
        for (int e = 0; e < 256; e += 32) {
            if (!(b[e + 2] & 0x80)) continue;
            string n;
            for (int i = 0; i < 16 && b[e + 5 + i] != 0xa0; i++) n += (char)b[e + 5 + i];
            line(b[e + 30] | b[e + 31] << 8, "   \"" + n + "\"" + string(17 - n.size(), ' ') + ((b[e + 2] & 7) == 2 ? "PRG" : "SEQ") + "  ");
        }
        t = b[0]; s = b[1];
    }
    line(left, "BLOCKS FREE.             ");
    return r + string(2, '\0');
}

// ---- The drive's channels ----
struct Channel { char kind = 0; bool append = false; string data, name; size_t at = 0; u8 type = 2; };   // R W #
static Channel ch[16];
static string status = "73,CBM DOS V2.6 1541,00,00\r", command;
static size_t status_at;
static void say(const char* s) { status = string(s) + "\r"; status_at = 0; }

static void do_command(string c) {
    if (c.empty() || c[0] != 'P') while (!c.empty() && c.back() == 13) c.pop_back();
    say("00, OK,00,00");
    if (c.empty()) return;
    if (c[0] == 'C') {                              // C0:new=old
        string rest = c.substr(c.find(':') + 1);
        size_t q = rest.find('=');
        u8* e = q == string::npos ? nullptr : find(rest.substr(q + 1));
        if (!e || find(rest.substr(0, q))) { say(e ? "63,FILE EXISTS,00,00" : "62,FILE NOT FOUND,00,00"); return; }
        if (!store(rest.substr(0, q), load(e), 2)) say("72,DISK FULL,00,00");
        return;
    }
    if (c[0] == 'S' || c[0] == 'R') {
        string rest = c.substr(c.find(':') + 1);
        if (c[0] == 'S') { int k = 0; while (u8* e = find(rest)) { scratch(e); k++; } char t[40]; snprintf(t, sizeof t, "01, FILES SCRATCHED,%02d,00", k); say(t); return; }
        size_t q = rest.find('=');
        u8* e = find(rest.substr(q + 1));
        if (!e || find(rest.substr(0, q))) { say(e ? "63,FILE EXISTS,00,00" : "62,FILE NOT FOUND,00,00"); return; }
        memset(e + 5, 0xa0, 16); memcpy(e + 5, rest.data(), q);
        return;
    }
    if (sd_drive) {                                 // SD2IEC: no blocks, but P (position) in any file
        if (c[0] == 'P' && c.size() >= 6 && !folder) {
            Channel& f = ch[c[1] & 15];
            f.at = (u8)c[2] | (u8)c[3] << 8 | (u8)c[4] << 16;
            if (f.kind != 'R' || f.at > f.data.size()) say("30,SYNTAX ERROR,00,00");
            return;
        }
        if (c[0] == 'U' || c[0] == 'B') { say("30,SYNTAX ERROR,00,00"); return; }
    }
    if (c.compare(0, 2, "U1") == 0 || c.compare(0, 2, "U2") == 0) {
        int sa, dr, t, s;
        if (sscanf(c.c_str() + 3, "%d %d %d %d", &sa, &dr, &t, &s) != 4 || ch[sa].kind != '#') { say("30,SYNTAX ERROR,00,00"); return; }
        u8* b = block(t, s);
        if (!b) { say("66,ILLEGAL TRACK OR SECTOR,40,00"); return; }
        if (slow_drive) cycles += 150000;
        if (c[1] == '1') { ch[sa].data.assign((char*)b, 256); ch[sa].at = 0; } else memcpy(b, ch[sa].data.data(), 256);
        return;
    }
    if (c.compare(0, 3, "B-P") == 0) {
        int sa, p;
        if (sscanf(c.c_str() + 4, "%d %d", &sa, &p) != 2) { say("30,SYNTAX ERROR,00,00"); return; }
        ch[sa].at = p;
        return;
    }
    say("31,SYNTAX ERROR,00,00");                   // (P too, like a 1541)
}

static void open_channel(int sa, string n) {
    if (sa == 15) { if (!n.empty()) do_command(n); return; }
    Channel& c = ch[sa];
    c = Channel();
    int open = 0;
    for (auto& x : ch) open += x.kind != 0;
    if (open >= (sd_drive ? 5 : 3)) { say("70,NO CHANNEL,00,00"); return; }     // a 1541 has only three
    say("00, OK,00,00");
    if (n == "#" && sd_drive) { say("70,NO CHANNEL,00,00"); return; }
    if (n == "#") { c.kind = '#'; c.data.assign(256, 0); return; }
    if (n == "$") { c.kind = 'R'; c.data = directory(); return; }
    if (n.compare(0, 2, "0:") == 0) n = n.substr(2);
    char mode = sa == 1 ? 'W' : 'R';
    size_t q;
    while ((q = n.rfind(',')) != string::npos) {
        char x = n[q + 1];
        if (x == 'S') c.type = 1; else if (x == 'P') c.type = 2; else if (x == 'U') c.type = 3; else mode = x;
        n = n.substr(0, q);
    }
    if (slow_drive) cycles += 500000;
    u8* e = find(n);
    c.name = n;
    if (mode == 'W') { if (e) { say("63,FILE EXISTS,00,00"); return; } c.kind = 'W'; return; }
    if (!e) { say("62,FILE NOT FOUND,00,00"); return; }
    if (mode == 'A') { c.kind = 'W'; c.append = true; return; }
    c.data = load(e);
    c.kind = 'R';
}
static void close_channel(int sa) {
    if (sa != 15 && ch[sa].kind == 'W') say((ch[sa].append ? extend(ch[sa].name, ch[sa].data) : store(ch[sa].name, ch[sa].data, ch[sa].type)) ? "00, OK,00,00" : "72,DISK FULL,00,00");
    if (sa != 15) ch[sa].kind = 0;
}

// ---- KERNAL ----
struct File { int dev, sa; };
static std::map<int, File> files;
static string fname; static int f_lfn, f_dev, f_sa, in_lfn = -1, out_lfn = -1;

static u8 drive_read(int sa) {
    if (slow_drive) cycles += 2400;
    ram[0x90] = 0;
    if (sa == 15) {
        u8 c = status_at < status.size() ? status[status_at++] : 13;
        if (status_at >= status.size()) { ram[0x90] = 0x40; status = "00, OK,00,00\r"; status_at = 0; }
        return c;
    }
    Channel& c = ch[sa];
    if (!c.kind) { ram[0x90] = 0x42; return 13; }       // (never opened, as when a file isn't there: the drive says nothing)
    if (!c.kind || c.kind == 'W' || c.at >= c.data.size()) {
        if (c.kind != '#') finish("read after the end of a file: a real 1541 can hang here");
        ram[0x90] = 0x42; return 13;
    }
    u8 v = c.data[c.at++];
    if (c.kind == '#') c.at &= 255;
    else if (c.at == c.data.size()) ram[0x90] = 0x40;
    return v;
}
static void print_byte(u8 v) {
    // The drive answers for a printer that isn't there, until a character is sent
    if (no_printer) ram[0x90] |= 0x80; else printed += (char)v;
}
static void drive_write(int sa, u8 v) {
    if (slow_drive) cycles += 2400;
    if (sa == 15) { command += (char)v; return; }
    Channel& c = ch[sa];
    if (c.kind == '#') { c.data[c.at] = v; c.at = (c.at + 1) & 255; } else if (c.kind == 'W') c.data += (char)v;
}
static void clear_channels() {
    if (!command.empty()) { string c = command; command = ""; do_command(c); }
    in_lfn = out_lfn = -1;
}

static vector<int> keys; static size_t key_at; static int idle;
static bool buffered;                           // -buffer: the keys come in the KERNAL's buffer ($0277, $C6 of them), one each jiffy, and not when somebody asks
static void type_key() {
    if (buffered && ram[0xc6] < 10 && key_at < keys.size() && keys[key_at] >= 0) ram[0x277 + ram[0xc6]++] = keys[key_at++];
}
static u8 getin() {
    if (ram[0xc6]) {
        u8 k = ram[0x277];
        ram[0xc6]--;
        memmove(&ram[0x277], &ram[0x278], 9);
        idle = 0;
        return k;
    }
    while (key_at < keys.size() && keys[key_at] < 0) { dump(out_name + "." + std::to_string(++snaps)); key_at++; }
    if (key_at < keys.size() && !buffered) { idle = 0; return keys[key_at++]; }
    if (++idle > 3000) finish("waits for a key");
    cycles += 100;
    return 0;
}

static u8 pull() { return ram[0x100 + ++S]; }

static bool kernal() {                              // false: not one we know
    if (pc == 0xff48) {                             // the interrupt, 60 times a second: clock, keyboard
        if (!++ram[0xa2] && !++ram[0xa1]) ram[0xa0]++;
        cycles += 250;
        P = pull(); pc = pull(); pc |= pull() << 8;
        return true;
    }
    P &= ~1;
    switch (pc) {
    case 0xffba: f_lfn = A; f_dev = X; f_sa = Y; break;
    case 0xffbd: fname.assign((char*)ram + X + 256 * Y, A); break;
    case 0xffc0:
        if (files.count(f_lfn) || files.size() >= 10) { P |= 1; A = 2; break; }
        ram[0x90] = 0;
        files[f_lfn] = File{ f_dev, f_sa & 15 };
        if (f_dev == 4 || f_dev == 5) break;        // (without a name OPEN sends nothing, so it always works)
        if (f_dev != 8 || disk.empty()) { ram[0x90] = 0x80; A = 5; P |= 1; files.erase(f_lfn); break; }
        open_channel(f_sa & 15, fname);
        break;
    case 0xffc3: if (files.count(A)) { if (files[A].dev == 8) close_channel(files[A].sa); files.erase(A); } break;
    case 0xffc6: if (files.count(X)) in_lfn = X; else { P |= 1; A = 3; } break;
    case 0xffc9: if (files.count(X)) out_lfn = X; else { P |= 1; A = 3; } break;
    case 0xffcc: clear_channels(); break;
    case 0xffcf: case 0xffa5: A = in_lfn < 0 ? 13 : drive_read(files[in_lfn].sa); break;
    case 0xffa8: case 0xffd2:
        if (out_lfn >= 0 && files[out_lfn].dev != 8) print_byte(A);
        else if (out_lfn >= 0) drive_write(files[out_lfn].sa, A); else if (pc == 0xffd2) putchar(A);
        break;
    case 0xffb7: A = ram[0x90]; break;
    case 0xffe4: A = getin(); P = (P & ~2) | (A ? 0 : 2); break;
    case 0xffe1: P &= ~2; break;
    case 0xe453: case 0xe3bf: case 0xa644: case 0xa659: break;
    case 0xe386:
        if (!again) finish("back to BASIC");
        again = false;                              // RUN once more
        S = 0xf6; ram[0x1f7] = 12; ram[0x1f8] = 8; files.clear(); cycles += 40;
        break;
    default: return false;
    }
    pc = (ram[0x100 + (u8)(S + 1)] | ram[0x100 + (u8)(S + 2)] << 8) + 1;
    S += 2;
    cycles += 40;
    return true;
}

static void finish(const char* why) {
    if (!out_name.empty()) {
        dump(out_name + ".mem");
        FILE* p = fopen((out_name + ".prn").c_str(), "wb"); fwrite(printed.data(), 1, printed.size(), p); fclose(p);
        if (!disk.empty()) { FILE* f = fopen((out_name + ".d64").c_str(), "wb"); fwrite(&disk[0], 1, disk.size(), f); fclose(f); }
    }
    printf("\nEND %s; %llu cycles, pc %04x\n", why, (unsigned long long)cycles, pc);
    fflush(stdout);
    exit(0);
}

// ---- The 6502 ----
static void nz(u8 v) { P = (P & 0x7d) | (v & 0x80) | (v ? 0 : 2); }
static void push(u8 v) { ram[0x100 + S--] = v; }
static void adc(u8 v) {
    unsigned c = P & 1, r = A + v + c;
    if (P & 8) finish("decimal mode");
    P = (P & 0xbe) | (r > 255) | ((~(A ^ v) & (A ^ r) & 0x80) >> 1);
    nz(A = r);
}
static void cmp(u8 a, u8 v) { P = (P & 0xfe) | (a >= v); nz(a - v); }

static void step() {
    u8 op = rd(pc++);
    static const u8 cyc[256] = {
        7,6,0,0,0,3,5,0,3,2,2,0,0,4,6,0, 2,5,0,0,0,4,6,0,2,4,0,0,0,4,7,0, 6,6,0,0,3,3,5,0,4,2,2,0,4,4,6,0, 2,5,0,0,0,4,6,0,2,4,0,0,0,4,7,0,
        6,6,0,0,0,3,5,0,3,2,2,0,3,4,6,0, 2,5,0,0,0,4,6,0,2,4,0,0,0,4,7,0, 6,6,0,0,0,3,5,0,4,2,2,0,5,4,6,0, 2,5,0,0,0,4,6,0,2,4,0,0,0,4,7,0,
        0,6,0,0,3,3,3,0,2,0,2,0,4,4,4,0, 2,6,0,0,4,4,4,0,2,5,2,0,0,5,0,0, 2,6,2,0,3,3,3,0,2,2,2,0,4,4,4,0, 2,5,0,0,4,4,4,0,2,4,2,0,4,4,4,0,
        2,6,0,0,3,3,5,0,2,2,2,0,4,4,6,0, 2,5,0,0,0,4,6,0,2,4,0,0,0,4,7,0, 2,6,0,0,3,3,5,0,2,2,2,0,4,4,6,0, 2,5,0,0,0,4,6,0,2,4,0,0,0,4,7,0 };
    if (!cyc[op]) { pc--; static char m[60]; snprintf(m, sizeof m, "crash: code %02x at %04x", op, pc); finish(m); }
    cycles += cyc[op];
    u16 a = 0; bool acc = false;
    auto zp = [&](u8 i) { a = (u8)(rd(pc++) + i); };
    auto ab = [&](u8 i, bool w) { u16 b = rd(pc) | rd(pc + 1) << 8; pc += 2; a = b + i; if (!w && (a ^ b) >> 8) cycles++; };
    auto iy = [&](bool w) { u8 z = rd(pc++); u16 b = ram[z] | ram[(u8)(z + 1)] << 8; a = b + Y; if (!w && (a ^ b) >> 8) cycles++; };
    int g = op & 3, m = op >> 2 & 7, o = op >> 5;
    if (g == 1) {
        bool w = o == 4;
        switch (m) {
        case 0: { u8 z = rd(pc++) + X; a = ram[z] | ram[(u8)(z + 1)] << 8; break; }
        case 1: zp(0); break; case 2: a = pc++; break; case 3: ab(0, w); break; case 4: iy(w); break;
        case 5: zp(X); break; case 6: ab(Y, w); break; case 7: ab(X, w); break;
        }
        if (w) { wr(a, A); return; }
        u8 v = rd(a);
        switch (o) {
        case 0: nz(A |= v); break; case 1: nz(A &= v); break; case 2: nz(A ^= v); break; case 3: adc(v); break;
        case 5: nz(A = v); break; case 6: cmp(A, v); break; case 7: adc(~v); break;
        }
        return;
    }
    if (g == 2 && m != 6 && (o < 4 || m != 2) && op != 0xa2) {
        u8 i = (o == 4 || o == 5) ? Y : X;
        switch (m) {
        case 1: zp(0); break; case 2: acc = true; break; case 3: ab(0, true); break; case 5: zp(i); break; case 7: ab(i, o != 5); break;
        }
        u8 v = acc ? A : o == 4 ? 0 : rd(a), c = P & 1;
        switch (o) {
        case 0: P = (P & 0xfe) | v >> 7; v <<= 1; break;
        case 1: P = (P & 0xfe) | v >> 7; v = v << 1 | c; break;
        case 2: P = (P & 0xfe) | (v & 1); v >>= 1; break;
        case 3: P = (P & 0xfe) | (v & 1); v = v >> 1 | c << 7; break;
        case 4: wr(a, X); return;
        case 5: nz(X = v); return;
        case 6: v--; break; case 7: v++; break;
        }
        nz(v);
        if (acc) A = v; else wr(a, v);
        return;
    }
    if ((op & 0x1f) == 0x10) {
        static const u8 flag[4] = { 0x80, 0x40, 1, 2 };
        int8_t d = rd(pc++);
        if (!(P & flag[op >> 6]) == !(op & 0x20)) { u16 t = pc + d; cycles += 1 + ((t ^ pc) >> 8 ? 1 : 0); pc = t; }
        return;
    }
    switch (op) {
    case 0x00: finish("crash: BRK"); break;
    case 0x20: { u16 t = rd(pc) | rd(pc + 1) << 8; pc++; push(pc >> 8); push(pc); pc = t; break; }
    case 0x60: pc = pull(); pc |= pull() << 8; pc++; break;
    case 0x40: P = pull(); pc = pull(); pc |= pull() << 8; break;
    case 0x4c: pc = rd(pc) | rd(pc + 1) << 8; break;
    case 0x6c: a = rd(pc) | rd(pc + 1) << 8; pc = rd(a) | rd((a & 0xff00) | (u8)(a + 1)) << 8; break;
    case 0x08: push(P | 0x30); break; case 0x28: P = pull(); break; case 0x48: push(A); break; case 0x68: nz(A = pull()); break;
    case 0x18: P &= ~1; break; case 0x38: P |= 1; break; case 0x58: P &= ~4; break; case 0x78: P |= 4; break;
    case 0xb8: P &= ~0x40; break; case 0xd8: P &= ~8; break; case 0xf8: P |= 8; break;
    case 0x88: nz(--Y); break; case 0xc8: nz(++Y); break; case 0xca: nz(--X); break; case 0xe8: nz(++X); break;
    case 0xa8: nz(Y = A); break; case 0x98: nz(A = Y); break; case 0xaa: nz(X = A); break; case 0x8a: nz(A = X); break;
    case 0xba: nz(X = S); break; case 0x9a: S = X; break; case 0xea: break;
    case 0xa0: nz(Y = rd(pc++)); break; case 0xa2: nz(X = rd(pc++)); break;
    case 0xc0: cmp(Y, rd(pc++)); break; case 0xe0: cmp(X, rd(pc++)); break;
    case 0xa4: zp(0); nz(Y = rd(a)); break; case 0xb4: zp(X); nz(Y = rd(a)); break;
    case 0xac: ab(0, false); nz(Y = rd(a)); break; case 0xbc: ab(X, false); nz(Y = rd(a)); break;
    case 0x84: zp(0); wr(a, Y); break; case 0x94: zp(X); wr(a, Y); break; case 0x8c: ab(0, true); wr(a, Y); break;
    case 0xc4: zp(0); cmp(Y, rd(a)); break; case 0xcc: ab(0, false); cmp(Y, rd(a)); break;
    case 0xe4: zp(0); cmp(X, rd(a)); break; case 0xec: ab(0, false); cmp(X, rd(a)); break;
    case 0x24: case 0x2c: { if (op == 0x24) zp(0); else ab(0, false); u8 v = rd(a); P = (P & 0x3d) | (v & 0xc0) | (A & v ? 0 : 2); break; }
    default: finish("crash: unknown code");
    }
}

static void read_keys(const char* s) {
    static const struct { const char* n; int k; } names[] = { {"RET", 13}, {"UP", 0x91}, {"DOWN", 0x11}, {"LEFT", 0x9d}, {"RIGHT", 0x1d},
        {"DEL", 0x14}, {"INS", 0x94}, {"HOME", 0x13}, {"CLR", 0x93}, {"STOP", 3}, {"SRET", 0x8d}, {"F1", 0x85}, {"F3", 0x86}, {"F5", 0x87}, {"F7", 0x88}, {"SNAP", -1} };
    for (; *s; s++) {
        if (*s == '{') {
            const char* e = strchr(s, '}');
            string n(s + 1, e - s - 1);
            bool ok = false;
            for (auto& x : names) if (n == x.n) { keys.push_back(x.k); ok = true; }
            if (!ok) { fprintf(stderr, "unknown key %s\n", n.c_str()); exit(2); }
            s = e;
        } else if (*s >= 'a' && *s <= 'z') keys.push_back(*s - 32);
        else if (*s >= 'A' && *s <= 'Z') keys.push_back(*s + 128);
        else keys.push_back(*s);
    }
}

int main(int n, char** v) {
    if (n < 5) { fprintf(stderr, "c64 PROGRAM.prg DISK.d64|- KEYS OUT [-1541|-sd|-folder] [-again] [-max SECONDS]\n"); return 2; }
    srand(64);
    for (auto& b : ram) b = rand() >> 7;
    ram[0] = 0x2f; ram[1] = 0x37; ram[0xba] = 8; ram[0xa0] = ram[0xa1] = ram[0xa2] = 0; ram[0xc6] = 0;
    FILE* f = fopen(v[1], "rb");
    if (!f) { perror(v[1]); return 2; }
    int at = fgetc(f); at |= fgetc(f) << 8;
    size_t size = fread(ram + at, 1, 65536 - at, f); fclose(f);
    if (strcmp(v[2], "-")) {
        f = fopen(v[2], "rb");
        if (!f) { perror(v[2]); return 2; }
        disk.resize(174848);
        if (fread(&disk[0], 1, disk.size(), f) != disk.size()) return 2;
        fclose(f);
    }
    read_keys(v[3]);
    out_name = v[4];
    for (int i = 5; i < n; i++) { if (!strcmp(v[i], "-1541")) slow_drive = true; if (!strcmp(v[i], "-buffer")) buffered = true; if (!strcmp(v[i], "-again")) again = true; if (!strcmp(v[i], "-noprinter")) no_printer = true; if (!strcmp(v[i], "-sd")) sd_drive = true; if (!strcmp(v[i], "-folder")) sd_drive = folder = true; if (!strcmp(v[i], "-stick")) stick = atoi(v[++i]); if (!strcmp(v[i], "-held")) held = atoi(v[++i]); if (!strcmp(v[i], "-stick1")) stick1 = atoi(v[++i]); if (!strcmp(v[i], "-held2")) held2 = atoi(v[++i]); if (!strcmp(v[i], "-max")) max_cycles = 985248ull * atoi(v[++i]); }
    if (slow_drive) printf("LOAD about %d seconds\n", (int)(size / 400));
    pc = 2061; push(0xe3); push(0x85);              // (RTS goes back to BASIC)
    for (;;) {
        if (cycles >= next_jiffy && !(P & 4)) {      // the CIA's interrupt. ROM out: the vector in RAM
            next_jiffy += 16421;
            type_key();
            if (next_jiffy < cycles) {              // (the clock doesn't stand still while the drive works)
                if (!++ram[0xa2] && !++ram[0xa1]) ram[0xa0]++;
                continue;
            }
            push(pc >> 8); push(pc); push(P & 0xef);
            P |= 4;
            pc = rd(0xfffe) | rd(0xffff) << 8;
            cycles += 7;
        }
        if (cycles > max_cycles) finish("too long");
        if (pc >= 0xa000 && ((pc >= 0xe000 && kernal_in()) || (pc < 0xc000 && (ram[1] & 3) == 3))) {
            if (!kernal()) finish("crash: a ROM routine that isn't simulated");
            continue;
        }
        step();
    }
}
