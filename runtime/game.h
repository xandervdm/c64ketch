// game.h - KETCH.GAME: sprites, joystick, sound, points and lines, GLIDE(). Part of ketch.cpp.
//
// It is only on the disk of a program that uses one of these functions, and is loaded at the first one. So nothing of it
// takes memory from other programs. do_FUNC() calls game() without function(), which saves 1 ms each time.
//
// SPRITES. The VIC sees $C000-$FFFF, and only $FF40 and $FF80 are free there: the line of the printer. So there are two
// pictures. While sprites are on they take time from the processor, and then the KERNAL can misread the bus: serial_read(),
// serial_write() and read_file() switch them off.
#pragma code(p9code)
#pragma data(p9data)

#define VIC_REG ((volatile byte*)0xd000)
#define SID_REG ((volatile byte*)0xd400)
#define SHAPES ((volatile byte*)0xcff8)         // which picture a sprite has: $FF40 is 253, $FF80 is 254
#define PICTURES ((volatile byte*)0xff00)       // (the place of a picture in this page is its number * 64: 253 too)
static const byte BIT[8] = {1, 2, 4, 8, 16, 32, 64, 128};

#pragma optimize(push)
#pragma optimize(size, outline)
// Switch bit on or off in a register of the VIC
__noinline static void vic_bit(byte r, byte bit, bool on) {
    byte v = VIC_REG[r] & ~bit;
    if (on) v |= bit;
    VIC_REG[r] = v;
}

// The first letter of the text in cell x, as a capital
__noinline static byte letter(byte x) {
    if (vT[x] != 'C') { error(ERR_TYPE); return 0; }
    return vD[x] ? text_of(x)[0] & 0x5f : 0;
}

// Which of 8 sprites cell x means, 0 to 7
__noinline static byte sprite_no(byte x) {
    int k = int_of(x) - 1;
    if (k < 0 || k > 7) { error(ERR_ARGS); return 0; }
    return (byte)k;
}

// SPRITE(n, x, y [, colour [, picture [, size]]]); SPRITE(n) switches it off, SPRITE(0) all.
// One that is outside of the screen goes to line 0, behind the border: hit() knows that
__noinline static void sprite(byte x, byte n) {
    if (n == 2) { error(ERR_ARGS); return; }
    if (n == 1 && !int_of(x)) { if (!stopped) VIC_REG[0x15] = 0; return; }
    byte s = sprite_no(x);
    if (stopped) return;
    byte bit = BIT[s];
    if (n == 1) { vic_bit(0x15, bit, false); return; }
    int px = int_of(x + 1), py = int_of(x + 2);
    byte colour = n > 3 ? int_of(x + 3) : 0;
    int shape = n > 4 ? int_of(x + 4) : 1, size = n > 5 ? int_of(x + 5) : 1;
    if (stopped) return;
    if (shape < 1 || shape > 2 || size < 1 || size > 2) { error(ERR_ARGS); return; }
    if (n > 3) VIC_REG[0x27 + s] = colour;
    if (n > 4 || (byte)(SHAPES[s] - 253) > 1) SHAPES[s] = 252 + (byte)shape;
    bool on = (VIC_REG[0x15] & bit) != 0;
    if (n > 5 || !on) {
        vic_bit(0x17, bit, size == 2);
        vic_bit(0x1d, bit, size == 2);
    }
    if ((word)(px + 47) >= 367 || (word)(py + 41) >= 241) py = -50;
    px += 24;
    if (px < 0) px += 504;                              // (a line of the VIC has 504 points)
    byte r = s * 2;
    VIC_REG[r + 1] = (byte)py + 50;
    VIC_REG[r] = (byte)px;
    vic_bit(0x10, bit, (px >> 8) != 0);
    if (!on) vic_bit(0x15, bit, true);
}

// SHAPE(picture, line, text): a character that isn't a blank or a . is a point, 24 on a line. A longer text goes on
// in the next lines. SHAPE(picture) makes it empty
__noinline static void shape(byte x, byte n) {
    int k = int_of(x);
    if (stopped) return;
    if (k < 1 || k > 2 || n == 2) { error(ERR_ARGS); return; }
    byte at = (byte)k << 6, end = at + 63;              // (writing goes to the RAM below the KERNAL)
    if (n == 1) { do PICTURES[at++] = 0; while (at != end); return; }
    k = int_of(x + 1);
    if (stopped) return;
    if (vT[x + 2] != 'C') { error(ERR_TYPE); return; }
    const char* s = text_of(x + 2);
    byte len = vD[x + 2], i = 0;
    if (k < 1 || k > 21) { error(ERR_ARGS); return; }
    while (--k) at += 3;
    do {
        if (at == end) { error(ERR_ARGS); return; }
        for (byte part = 0; part < 3; part++) {
            byte b = 0;
            for (byte j = 0; j < 8; j++) {
                b <<= 1;
                if (i < len) { if (s[i] != ' ' && s[i] != '.') b |= 1; i++; }
            }
            PICTURES[at++] = b;
        }
    } while (i < len);
}

// Where sprite s is, from the VIC. False: it can't be seen
static int hit_x[2] = {0, 0};
static byte hit_y[2] = {0, 0}, hit_big[2] = {0, 0}, hit_at[2] = {0, 0};
__noinline static bool hit_get(byte i, byte s) {
    byte bit = BIT[s];
    int px = VIC_REG[s * 2];
    if (VIC_REG[0x10] & bit) px += 256;
    if (px >= 400) px -= 504;
    hit_x[i] = px;
    byte y = VIC_REG[s * 2 + 1];
    hit_y[i] = y;
    hit_big[i] = VIC_REG[0x1d] & bit ? 2 : 1;
    hit_at[i] = SHAPES[s] << 6;
    return (VIC_REG[0x15] & bit) && y;
}
// HIT(a, b): do two sprites have a point in the same place? If one of them is big: do their rectangles touch
__noinline static bool hit(byte a, byte b) {
    if (!hit_get(0, a) || !hit_get(1, b)) return false;
    byte l = hit_x[0] > hit_x[1], r = l ^ 1;            // l is the left one
    word far_off = hit_x[r] - hit_x[l];
    if (far_off >= 48) return false;
    byte dx = far_off;
    if (dx >= 24 && hit_big[l] == 1) return false;
    byte t = hit_y[0] > hit_y[1], u = t ^ 1;            // t is the top one
    byte dy = hit_y[u] - hit_y[t];
    if (dy >= 42 || (dy >= 21 && hit_big[t] == 1)) return false;
    if (hit_big[0] + hit_big[1] > 2) return true;
    hit_at[t] += dy * 3;
    byte pl = hit_at[l], pr = hit_at[r], skip = dx >> 3;
    dx &= 7;
    bool yes = false;
    char old = mmap_set(MMAP_RAM);                      // the pictures are under the KERNAL
    for (byte line = 21 - dy; line && !yes; line--) {
        for (byte i = skip; i < 3; i++) {
            word w = PICTURES[(byte)(pl + i)] << 8;
            if (i < 2) w |= PICTURES[(byte)(pl + i + 1)];
            w <<= dx;
            if ((byte)(w >> 8) & PICTURES[(byte)(pr + i - skip)]) yes = true;
        }
        pl += 3;
        pr += 3;
    }
    mmap_set(old);
    return yes;
}

// One line of the keyboard: a bit is 0 if its key is down. row 255: none, then only the joystick in port 1 is seen
__noinline static byte keys_of(byte row) {
    __asm { sei }                                       // (the KERNAL looks at the keyboard 60 times a second)
    *(volatile byte*)0xdc00 = row;
    byte b = *(volatile byte*)0xdc01;
    *(volatile byte*)0xdc00 = 0x7f;                     // as the KERNAL leaves it
    __asm { cli }
    return b;
}
// JOY(port, what): port 1 or 2, or 0: the keys W A S D, the cursor keys and the space bar. "X": -1 left, 1 right;
// "Y": -1 up, 1 down; "F": the button
__noinline static void joy(byte x) {
    int port = int_of(x);
    if (stopped) return;
    byte what = letter(x + 1), j;     // up 1, down 2, left 4, right 8, button 16
    if (port == 2) j = ~*(volatile byte*)0xdc00;
    else if (port == 1) j = ~keys_of(255);
    else if (!port) {
        // the line of the keyboard, its key, and which way that is
        static const byte KEYS[8 * 3] = {0xfd, 2, 1, 0xfd, 32, 2, 0xfd, 4, 4, 0xfb, 4, 8, 0x7f, 16, 16, 0xfe, 128, 2, 0xfe, 4, 8, 0, 0, 0};
        byte idle = keys_of(255), i = 0;                // (what a joystick in port 1 does is not a key)
        bool shift = (byte)(~keys_of(0xbd) & idle) & 0x90;
        j = 0;
        for (; KEYS[i]; i += 3) {
            if (!(~keys_of(KEYS[i]) & idle & KEYS[i + 1])) continue;
            j |= i >= 15 && shift ? KEYS[i + 2] >> 1 : KEYS[i + 2];
        }
    } else { error(ERR_ARGS); return; }
    if (what == 'F') { set_logical(x, (j & 16) != 0); return; }
    if (what == 'X') j >>= 2; else if (what != 'Y') { error(ERR_ARGS); return; }
    j &= 3;
    set_int(x, j == 1 ? -1 : j == 2 ? 1 : 0);
}

// SOUND(frequency, ticks [, wave [, voice]]): the SID lets it fade out by itself, so the program goes on. Frequency 0: silence.
// The SID knows 16 times; for each the longest number of ticks (1/18 second) for which it is used
static const char WAVES[] = {'T', 'S', 'P', 'N'};
static const byte FADE[15] = {0, 0, 0, 1, 2, 3, 3, 4, 6, 18, 34, 48, 90, 200, 255};
__noinline static void sound(byte x, byte n) {
    int f = int_of(x), t = int_of(x + 1), voice = n > 3 ? int_of(x + 3) : 1;
    if (stopped) return;
    byte wave = 'T', i = 4;
    if (n > 2) {
        wave = letter(x + 2);
    }
    while (i && WAVES[i - 1] != wave) i--;
    if (!i || voice < 1 || voice > 3 || f < 0 || (word)t > 255) { error(ERR_ARGS); return; }
    if (f > 3800) f = 3800;
    byte fade = 3;
    while (FADE[fade] < (byte)t) fade++;
    volatile byte* v = SID_REG + (voice == 1 ? 0 : voice == 2 ? 7 : 14);
    word w = (word)f * 17 + ((word)f >> 5);             // (17.03: what the SID counts in a second on a PAL C64)
    SID_REG[24] = 15;
    wave = BIT[i + 3];
    v[4] = wave;
    v[0] = (byte)w;
    v[1] = w >> 8;
    v[3] = 8;                                           // for "P"
    v[5] = fade;
    v[6] = 0;
    if (f) v[4] = wave + 1;
}

// PLOT(x, y [, how]) and LINE(x1, y1, x2, y2 [, how]): the screen has 320 x 200 points. how: 1 draws, 0 takes away,
// 2 turns round. What is outside of the screen isn't drawn
__noinline static int spot(byte x) {
    int v = int_of(x);
    if ((byte)((v >> 8) + 16) >= 32) error(ERR_PLACE);  // (-4096 to 4095)
    return v;
}
__noinline static void draw(byte x, byte n, bool line) {
    int x1 = spot(x), y1 = spot(x + 1), x2 = x1, y2 = y1;
    if (line) { x2 = spot(x + 2); y2 = spot(x + 3); }
    byte k = line ? 4 : 2, how = n > k ? int_of(x + k) : 1;
    if (stopped) return;
    if (how > 2) { error(ERR_ARGS); return; }
    if (y2 < y1) { int t = y1; y1 = y2; y2 = t; t = x1; x1 = x2; x2 = t; }      // always down
    int dx = x2 - x1, dy = y2 - y1;
    bool left = dx < 0;
    if (left) dx = -dx;
    // p: the byte of the point. It is also right for a point outside of the screen: it counts on
    byte* p = (byte*)(SOFT80_BITMAP + (word)(y1 & ~7) * 40 + (x1 & ~7) + (y1 & 7));
    byte mask = BIT[~x1 & 7];
    bool flat = dx >= dy;
    int most = flat ? dx : dy, least = flat ? dy : dx, sum = most >> 1;
    word left_over = most + 1;
    bool coloured = use_colours;
    byte cell = colours;
    char old = mmap_set(MMAP_RAM);
    for (;;) {
        if ((word)x1 < 320 && (word)y1 < 200) {
            byte b = *p;
            if (how == 1) b |= mask; else if (how) b ^= mask; else b &= ~mask;
            *p = b;
            if (coloured) ((byte*)SOFT80_SCREEN)[(word)((word)p - SOFT80_BITMAP) >> 3] = cell;
        }
        if (!--left_over) break;
        bool both = false;
        sum -= least;
        if (sum < 0) { sum += most; both = true; }
        if (flat || both) {
            if (left) { x1--; mask <<= 1; if (!mask) { mask = 1; p -= 8; } }
            else { x1++; mask >>= 1; if (!mask) { mask = 128; p += 8; } }
        }
        if (!flat || both) {
            p++;
            if (!(++y1 & 7)) p += 312;
        }
    }
    mmap_set(old);
}

#pragma optimize(pop)
// GLIDE(letters, columns, lines, step, bottom): every letter whose line isn't 0 goes down by step points. A letter is a
// tile of one cell, two characters wide: its first half full, its second half the letter in reverse. The colours are those
// that the cells have. One that would come below bottom is taken away, and its line becomes 0.
// For speed: the numbers are read from the cells as they are, so they must be whole ones from 0 to 200.
__noinline static void glide(byte x) {
    byte step = place(x + 3, 9), bottom = place(x + 4, 201);
    if (stopped) return;
    if (vT[x] != 'A' || vT[x + 1] != 'A' || vT[x + 2] != 'A' || vD[x + 1] < vD[x] || vD[x + 2] < vD[x]) { error(ERR_TYPE); return; }
    for (byte i = 0; i < vD[x]; i++) {
        byte c = v0[x + 2] + i, y = v0[c], t = v0[x] + i;
        if (vT[c] != 'N' || !y || vT[t] != 'C') continue;
        // g: what is written, first the blank lines above the tile
        byte g[18];
        byte ny = y + step, n = step + 8, ch = text_of(t)[0] & 0x7f;
        for (byte r = 0; r < step; r++) g[r] = 0;
        char old = mmap_set(MMAP_RAM);                  // the font is under the I/O chips
        const byte* f = (const byte*)SOFT80_FONT_ADDR;
        for (byte r = step; r != n; r++) { g[r] = ~(f[ch] >> 4); f += 128; }
        mmap_set(old);
        if (ny + 8 > bottom) { ny = 0; for (byte r = 0; r < n; r++) g[r] = 0; }
        v0[c] = ny;
        // p: the cell, b: the line in it. (Writing goes to the RAM below the KERNAL)
        byte* p = (byte*)(SOFT80_BITMAP + ((word)(y & 0xf8) << 5) + ((word)(y & 0xf8) << 3) + ((word)(v0[v0[x + 1] + i] & 0xfe) << 2));
        byte b = y & 7;
        for (byte r = 0; r < n; r++) {
            p[b] = g[r];
            if (++b == 8) { b = 0; p += 320; }
        }
    }
}

// The function that ip stands behind: its number, and how many values it has
__noinline static void game() {
    byte f = ip[-2], n = ip[-1], x = sp - n;
    bool gives = false;
    switch (f) {
    case F_GLIDE: glide(x); break;
    case F_SPRITE: sprite(x, n); break;
    case F_SHAPE: shape(x, n); break;
    case F_HIT: {
        byte a = sprite_no(x), b = sprite_no(x + 1);
        if (!stopped) set_logical(x, hit(a, b));
        gives = true;
        break;
    }
    case F_JOY: joy(x); gives = true; break;
    case F_SOUND: sound(x, n); break;
    default: draw(x, n, f == F_LINE);
    }
    if (stopped) return;
    if (!gives) set_int(x, 0);
    sp = x + 1;
}
#pragma code(code)
#pragma data(data)
