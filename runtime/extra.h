// extra.h - KETCH.EXTRA: what programs for Clipper use and others seldom: the screen as text, ALIAS(), INDEXKEY(), NEXTKEY(). Part of ketch.cpp.
// The compiler only puts it on the disk of a program that needs it.
#pragma code(p10code)
#pragma data(p10data)

// The text at to has only n characters. It is the last one that was made, so its room goes back (if not, it stays longer than it is used)
__noinline static void text_ready(byte x, char* to, byte n) {
    vD[x] = n;
    if (to + (byte)to[-2] == text_top) {
        to[-2] = n;
        text_top = to + n;
    }
}

// ---- The screen as text ---------------------------------------------------------------
// For SAVE SCREEN and the like (compiler/library/_screen.prg). A line of a window becomes a text: its characters, 1 where they begin or end to be
// turned round, 0 after the last one that isn't blank; then the colours, up to where they stay the same. What is no character, such as a line of LINE(),
// becomes a blank.
#define PICTURE ((const char*)0xe000)
// The character whose 8 rows are at $78 (4 points each, twice in a byte), or 0
__noinline static byte find_glyph() {
    return (byte)__asm volatile {
        ldy #127
    f1: lda SOFT80_FONT_ADDR + 512, y    // two characters share a byte. Most of them are ruled out by one row
        eor $7c
        cmp #16
        bcc f2
        and #15
        bne f6
    f2: lda SOFT80_FONT_ADDR + 512, y    // and most others by the next one
        eor $7c
        sta $80
        lda SOFT80_FONT_ADDR + 640, y
        eor $7d
        ora $80
        cmp #16
        bcc f0
        and #15
        bne f6
    f0: sty $76                 // look at all rows: $80 gets the points that differ
        sty $81
        lda #>SOFT80_FONT_ADDR
        sta $77
        ldy #0
        ldx #0
        sty $80
    f3: lda ($76), y
        eor $78, x
        ora $80
        sta $80
        cmp #16
        bcc f8
        and #15
        bne f9                  // both differ: no need to look at the other rows
    f8: lda $76
        eor #128
        sta $76
        bmi f4
        inc $77
    f4: inx
        cpx #8
        bne f3
        ldy $81
        lda $80
        cmp #16
        bcs f5
        tya                     // the left half: 0-127
        bcc f7
    f5: and #15
        bne f6
        tya
        ora #128
        bne f7
    f9: ldy $81
    f6: dey
        bpl f1
        lda #0
    f7: sta accu
    };
}
// The 8 bytes at p: the left or the right half goes to $78, in both halves. Gives what is in one of them: 0 is a blank
__noinline static byte glyph_at(const char* p, byte right) {
    return (byte)__asm volatile {
        lda p
        sta $76
        lda p + 1
        sta $77
        ldy #0
        sty $80
        ldy #7
    g1: lda ($76), y
        ldx right
        bne g2
        lsr
        lsr
        lsr
        lsr
    g2: and #15
        sta $78, y
        asl
        asl
        asl
        asl
        ora $78, y
        sta $78, y
        ora $80
        sta $80
        dey
        bpl g1
        lda $80
        sta accu
    };
}
static void screen_to_text(byte x) {
    byte row = place(x + 1, 25), col = place(x + 2, 80), w = int_of(x + 3);
    if (stopped) return;
    char* to = text_of(x);
    char* s = to;
    char* end = to;
    volatile byte* glyph = (volatile byte*)0x78;
    bool turned = false;
    byte c1 = col >> 1, c2 = (byte)(col + w - 1) >> 1;
    const char* p = PICTURE + (word)row * 320 + (word)c1 * 8;
    char old = mmap_set(MMAP_RAM);
    for (; w; w--) {
        byte all = glyph_at(p, col & 1);
        byte c = ' ';
        if (all) {
            c = find_glyph();
            bool t = false;
            if (!c) {
                for (byte i = 0; i < 8; i++) glyph[i] ^= 255;
                c = find_glyph();
                t = c != 0;
                if (!c) c = ' ';
            }
            if (t != turned) { *s++ = 1; turned = t; }
        }
        *s++ = c;
        if (all) end = s;
        if (col & 1) p += 8;
        col++;
    }
    mmap_set(old);
    s = end;
    *s++ = 0;
    const char* a = (const char*)0xcc00 + (word)row * 40 + c1;
    end = s;
    for (byte last = 0; c1 <= c2; c1++) {
        byte b = *a++;
        *s++ = b;
        if (b != last || end == to) end = s;
        last = b;
    }
    text_ready(x, to, (byte)(end - to));
}
static void text_to_screen(byte x) {
    byte row = place(x + 1, 25), col = place(x + 2, 80), w = int_of(x + 3);
    if (stopped) return;
    const char* s = text_of(x);
    const char* e = s + vD[x];
    char* a = (char*)0xcc00 + (word)row * 40 + (col >> 1);
    byte n = ((byte)(col + w - 1) >> 1) - (col >> 1) + 1;
    bool turned = false, ends = false;
    for (; w; w--) {
        char c = ' ';
        if (!ends) {
            c = *s++;
            if (c == 1) { turned = !turned; c = *s++; }
            if (!c) { ends = true; c = ' '; }
        }
        Console::put_at(col, row, c);
        if (turned && c != ' ') Console::invert_at(col, row);
        col++;
    }
    if (!ends) s++;
    for (char b = 0; n; n--) {
        if (s < e) b = *s++;
        *a++ = b;
    }
}

// ALIAS(): the name of a table. INDEXKEY(): as INDEX ON has it
static void name_text(byte what, byte x) {
    char* to = text_of(x);
    byte n = 0;
    int k = int_of(x + 1);
    if (stopped) return;
    if (what == F_ALIAS) {
        byte a = k ? (byte)k - 1 : area;
        a = a < MAX_AREAS ? a_alias[a] : NO_ALIAS;
        word p = names_at;
        if (a < far(p)) {
            p++;
            while (a--) p += far(p) + 1;
            byte len = far(p);
            while (n < len) to[n++] = far(++p);
        }
    } else if (idx_open && (k == 1 || (!k && idx_on))) {
        const Dbf::FieldDesc* d = Dbf::fields + index.field();
        if (d->type == 'C') { const char* u = "UPPER("; while (*u) to[n++] = *u++; }
        const char* f = d->name;
        while (*f) to[n++] = *f++;
        if (d->type == 'C') to[n++] = ')';
    }
    text_ready(x, to, n);
}

// The key that INKEY() will give: it is taken, and put back
static byte peek_key() {
    byte at = kb_at, n = *(volatile byte*)0xc6;
    char first = *(volatile char*)0x0277;
    byte k = next_key();
    if (at != kb_at) kb_at = at;
    else if (n) {
        __asm { sei }
        n = *(volatile byte*)0xc6;
        for (byte i = n; i; i--) ((volatile char*)0x0277)[i] = ((volatile char*)0x0276)[i];
        *(volatile char*)0x0277 = first;
        *(volatile byte*)0xc6 = n + 1;
        __asm { cli }
    }
    return k;
}

// The function that ip stands behind: its number, and how many values it has. The first value of those that give a text is one of 204 blanks, that the compiler
// asks for: new_text() is not for the slot. They write in it, and make it shorter. Nobody else has that text
__noinline static void extra() {
    byte f = ip[-2], x = sp - ip[-1];
    switch (f) {
    case F_GETLINE: screen_to_text(x); break;
    case F_PUTLINE: text_to_screen(x); break;
    case F_NEXTKEY: set_int(x, peek_key()); break;
    default: name_text(f, x);
    }
    sp = x + 1;
}
#pragma code(code)
#pragma data(data)
