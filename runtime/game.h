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

// Sprite x goes to the point in $76 and $78. One that is outside of the screen goes to line 0, behind the border: hit() knows that
__asm put_sprite {
        clc
        lda $78                     // -41 < y < 200?
        adc #41
        tay
        lda $79
        adc #0
        bne w1
        cpy #241
        bcs w1
        clc
        lda $76                     // -47 <= x < 320?
        adc #47
        tay
        lda $77
        adc #0
        beq w2
        cmp #1
        bne w1
        cpy #111
        bcc w2
    w1: lda #206                    // -50
        sta $78
    w2: clc
        lda $76
        adc #24
        sta $76
        lda $77
        adc #0
        bpl w3
        lda $76                     // (a line of the VIC has 504 points)
        clc
        adc #$f8
        sta $76
        lda #1
    w3: sta $77
        txa
        asl
        tay
        clc
        lda $78
        adc #50
        sta $d001, y
        lda $76
        sta $d000, y
        lsr $77
        lda BIT, x
        bcs w4
        eor #$ff
        and $d010
        bcc w5
    w4: ora $d010
    w5: sta $d010
        rts
}
// SPRITE(n, x, y [, colour [, picture [, size]]]); SPRITE(n) switches it off, SPRITE(0) all.
// One that is outside of the screen goes to line 0, behind the border: hit() knows that
__noinline static byte one_or_two(byte x) {
    int k = int_of(x);
    if (k < 1 || k > 2) error(ERR_ARGS);
    return (byte)k;
}
__noinline static void sprite(byte x, byte n) {
    if (n == 2) { error(ERR_ARGS); return; }
    if (n == 1 && !int_of(x)) { if (!stopped) VIC_REG[0x15] = 0; return; }
    byte s = sprite_no(x);
    if (stopped) return;
    byte bit = BIT[s];
    if (n == 1) { vic_bit(0x15, bit, false); return; }
    int px = int_of(x + 1), py = int_of(x + 2);
    byte shape = n > 4 ? one_or_two(x + 4) : 1, size = n > 5 ? one_or_two(x + 5) : 1;
    if (stopped) return;
    if (n > 3) VIC_REG[0x27 + s] = int_of(x + 3);
    if (n > 4 || (byte)(SHAPES[s] - 253) > 1) SHAPES[s] = 252 + shape;
    bool on = (VIC_REG[0x15] & bit) != 0;
    if (n > 5 || !on) {
        vic_bit(0x17, bit, size == 2);
        vic_bit(0x1d, bit, size == 2);
    }
    // (not in C: Oscar64 f7bd3d5 makes a loop of these four copies, with a jump to one byte before it)
    __asm volatile {
        lda px
        sta $76
        lda px + 1
        sta $77
        lda py
        sta $78
        lda py + 1
        sta $79
        ldx s
        jsr put_sprite
    }
    if (!on) vic_bit(0x15, bit, true);
}

// Cell x = cell x + cell y, both whole numbers. The sum is also in $76, and what was there goes to $78. Carry: they are something else
__asm step_on {
        lda vT, x
        cmp #78                     // 'N'
        bne w9
        cmp vT, y
        bne w9
        lda vD, x
        ora vD, y
        bne w9
        lda $76
        sta $78
        lda $77
        sta $79
        clc
        lda v0, x
        adc v0, y
        sta v0, x
        sta $76
        lda v1, x
        adc v1, y
        sta v1, x
        sta $77
        ldy #0
        asl
        bcc w1
        dey
    w1: tya
        sta v2, x
        sta v3, x
        clc
        rts
    w9: sec
        rts
}
// The arrays in cells x to x + 3; $7E the first sprite, $7F how many elements. Carry: something is wrong
__asm move_them {
        ldy #0
    w1: lda vT, x
        cmp #65                     // 'A'
        bne w9
        lda vD, x
        cmp $7F
        bne w9
        lda v0, x
        sta $7A, y
        inx
        iny
        cpy #4
        bne w1
        clc
        lda $7E
        adc $7F
        cmp #9
        bcs w3
    w2: ldx $7B
        ldy $7D
        jsr step_on
        bcs w3
        ldx $7A
        ldy $7C
        jsr step_on
        bcs w3
        ldx $7E
        jsr put_sprite
        inc $7A
        inc $7B
        inc $7C
        inc $7D
        inc $7E
        dec $7F
        bne w2
        clc
        rts
    w9: sec
    w3: rts
}
// MOVESPRITE(x, y, dx, dy [, first]): four arrays of the same length. Adds the steps dx and dy to the places x and y, and shows the
// sprites there: number first and the ones behind it. Whole numbers only
__noinline static void move_all(byte x, byte n) {
    byte s = n > 4 ? sprite_no(x + 4) : 0;
    if (stopped) return;
    if ((byte)__asm volatile {
        lda s
        sta $7E
        ldx x
        lda vD, x
        sta $7F
        jsr move_them
        lda #0
        rol
        sta accu
    }) error(ERR_ARGS);
}


// SHAPE(picture, line, text): a character that isn't a blank or a . is a point, 24 on a line. A longer text goes on
// in the next lines. SHAPE(picture) makes it empty
__noinline static void shape(byte x, byte n) {
    byte at = one_or_two(x);
    if (n == 2) error(ERR_ARGS);
    if (stopped) return;
    at <<= 6;
    byte end = at + 63;              // (writing goes to the RAM below the KERNAL)
    if (n == 1) { do PICTURES[at++] = 0; while (at != end); return; }
    int k = int_of(x + 1);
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
    hit_big[i] = VIC_REG[0x1d] & bit;
    hit_at[i] = SHAPES[s] << 6;
    return (VIC_REG[0x15] & bit) && y;
}
// Have the two pictures a full point in the same place? $7A how many points, $7B and whole bytes, the left one is further to the
// left; $7C and $7D their first lines in the page of the pictures; $7E how many lines. A: 1 is yes
__asm hit_rows {
    w1: ldy #0                      // a line of the left one to $76, moved to the place of the right one
        sty $77
        sty $78
        clc
        lda $7C
        adc $7B
        tay
        ldx $7B
        stx $88
        ldx #0
    w2: lda $ff00, y
        sta $76, x
        iny
        inx
        inc $88
        lda $88
        cmp #3
        bcc w2
        ldx $7A
        beq w4
    w3: asl $78
        rol $77
        rol $76
        dex
        bne w3
    w4: ldy $7D
        lda $ff00, y
        and $76
        bne w5
        lda $ff01, y
        and $77
        bne w5
        lda $ff02, y
        and $78
        bne w5
        clc
        lda $7C
        adc #3
        sta $7C
        lda $7D
        adc #3
        sta $7D
        dec $7E
        bne w1
        lda #0
        rts
    w5: lda #1
        rts
}
// HIT(a, b): do two sprites have a point in the same place? If one of them is big: do their rectangles touch
__noinline static bool hit(byte a, byte b) {
    int far_off;
    for (;;) {                                          // a must be the left one
        if (!hit_get(0, a) || !hit_get(1, b)) return false;
        far_off = hit_x[1] - hit_x[0];
        if (far_off >= 0) break;
        byte t = a; a = b; b = t;
    }
    if (far_off >= 48) return false;
    byte dx = far_off;
    if (dx >= 24 && !hit_big[0]) return false;
    byte t = hit_y[0] > hit_y[1];                       // the top one
    byte dy = hit_y[t ^ 1] - hit_y[t];
    if (dy >= 42 || (dy >= 21 && !hit_big[t])) return false;
    if (hit_big[0] | hit_big[1]) return true;
    hit_at[t] += dy * 3;
    byte pl = hit_at[0], pr = hit_at[1], skip = dx >> 3, bits = dx & 7, high = 21 - dy, yes;
    char old = mmap_set(MMAP_RAM);                      // the pictures are under the KERNAL
    yes = (byte)__asm volatile {
        lda bits
        sta $7A
        lda skip
        sta $7B
        lda pl
        sta $7C
        lda pr
        sta $7D
        lda high
        sta $7E
        jsr hit_rows
        sta accu
    };
    mmap_set(old);
    return yes != 0;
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
// 2 turns round. What is outside of the screen isn't drawn.
// In assembler, on the places for calculating: $76 x, $78 y, $7A the longest way (across or down) and $7C the other, $7E the byte
// of the point, $80 its bit, $81 how, $82 the sum, $84 how many points still, $86 to the left, $87 across is the longest,
// $88 for a moment, $8E both ways in this step. $7E is also right for a point outside of the screen: it counts on
__asm draw_points {                 // from the point in cells x, x + 1 to that in y, y + 1. A: how
        sta $81
        lda v0 + 1, y               // always down: else begin at the other end
        cmp v0 + 1, x
        lda v1 + 1, y
        sbc v1 + 1, x
        bpl w1
        stx $88
        tya
        tax
        ldy $88
    w1: lda v0, x
        sta $76
        lda v1, x
        sta $77
        lda v0 + 1, x
        sta $78
        lda v1 + 1, x
        sta $79
        sec
        lda v0, y
        sbc $76
        sta $7A
        lda v1, y
        sbc $77
        sta $7B
        sta $86
        bpl w2
        sty $88
        ldx #$7a
        jsr num_neg                 // (it does four bytes: $7C comes after it)
        ldy $88
    w2: sec
        lda v0 + 1, y
        sbc $78
        sta $7C
        lda v1 + 1, y
        sbc $79
        sta $7D
        lda $7A
        cmp $7C
        lda $7B
        sbc $7D
        ror $87
        bmi w4
        ldx #1
    w3: lda $7A, x
        ldy $7C, x
        sta $7C, x
        sty $7A, x
        dex
        bpl w3
    w4: lda $7A
        sta $84
        lda $7B
        sta $85
        lsr
        sta $83
        lda $7A
        ror
        sta $82
        lda $79                     // $7E = $E000 + y / 8 * 320 + x / 8 * 8 + y % 8
        sta $89
        lda $78
        and #$f8
        sta $88
        asl
        rol $89
        asl
        rol $89
        clc
        adc $88
        sta $7E
        lda $89
        adc $79
        ldx #3
    w5: asl $7E
        rol
        dex
        bne w5
        sta $7F
        lda $76
        and #$f8
        clc
        adc $7E
        sta $7E
        lda $77
        adc $7F
        clc
        adc #$e0
        sta $7F
        lda $78
        and #7
        ora $7E
        sta $7E
        lda $76
        and #7
        tax
        lda #0
        sec
    w6: ror
        dex
        bpl w6
        sta $80

    n1: ldx $77                     // is it on the screen?
        beq n2
        dex
        bne n6
        lda $76
        cmp #64
        bcs n6
    n2: lda $79
        bne n6
        lda $78
        cmp #200
        bcs n6
        ldy #0
        lda ($7E), y
        ldx $81
        cpx #2
        beq n3
        ora $80
        dex
        beq n4
    n3: eor $80
    n4: sta ($7E), y
        lda settings + 7            // use_colours
        beq n6
        lda $7F
        sta $89
        lda $7E
        ldx #3
    n5: lsr $89
        ror
        dex
        bne n5
        sta $88
        clc
        lda $89
        adc #$b0
        sta $89
        lda settings + 5            // colours
        sta ($88), y
    n6: lda $84
        bne n7
        lda $85
        bne n8
        rts
    n8: dec $85
    n7: dec $84
        ldx #0
        sec
        lda $82
        sbc $7C
        sta $82
        lda $83
        sbc $7D
        sta $83
        bpl n9
        ldx #$80
        clc
        lda $82
        adc $7A
        sta $82
        lda $83
        adc $7B
        sta $83
    n9: stx $8E
        txa
        ora $87
        bpl s4
        bit $86
        bmi s2
        inc $76                     // to the right
        bne s1
        inc $77
    s1: lsr $80
        bcc s4
        ror $80
        lda $7E
        adc #8
        sta $7E
        bcc s4
        inc $7F
        bne s4
    s2: lda $76                     // to the left
        bne s3
        dec $77
    s3: dec $76
        asl $80
        bcc s4
        rol $80
        lda $7E
        sbc #7
        sta $7E
        bcs s4
        dec $7F
    s4: lda $87
        eor #$80
        ora $8E
        bpl s7
        inc $78                     // down
        bne s5
        inc $79
    s5: inc $7E
        bne s6
        inc $7F
    s6: lda $78
        and #7
        bne s7
        lda $7E
        clc
        adc #$38
        sta $7E
        lda $7F
        adc #1
        sta $7F
    s7: jmp n1
}
__noinline static void draw(byte x, byte n, bool line) {
    byte k = line ? 4 : 2, how = 1;
    for (byte i = 0; i < n; i++) {
        int v = int_of(x + i);
        if (i == k) { how = v; if ((word)v > 2) error(ERR_ARGS); }
        if ((byte)((v >> 8) + 16) >= 32) error(ERR_PLACE);      // (-4096 to 4095)
        v0[x + i] = (byte)v;
        v1[x + i] = v >> 8;
    }
    if (stopped) return;
    byte end = line ? x + 2 : x;
    char old = mmap_set(MMAP_RAM);
    __asm volatile {
        ldx x
        ldy end
        lda how
        jsr draw_points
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
    case F_MOVESPRITE: move_all(x, n); break;
    default: draw(x, n, f == F_LINE);
    }
    if (stopped) return;
    if (!gives) set_int(x, 0);
    sp = x + 1;
}
#pragma code(code)
#pragma data(data)
