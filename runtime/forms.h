// forms.h - the screen: ?, @ SAY, @ GET and READ, menus. Part of ketch.cpp.

static const byte MAX_GETS = 24, MAX_PROMPTS = 16;
static const byte GET_FG = BLACK, GET_BG = LIGHT_GREY;
#pragma bss(low)
byte g_pic[MAX_GETS];                   // the cell with the PICTURE, or 0
byte g_base[MAX_GETS];                  // the LOCALs of its procedure
byte g_cell[MAX_GETS];                  // the cell of a LOCAL, or 0: a name
byte g_width[MAX_GETS];                 // characters shown: less than g_len with @S
byte g_name[MAX_GETS], g_row[MAX_GETS], g_col[MAX_GETS], g_type[MAX_GETS], g_len[MAX_GETS], g_dec[MAX_GETS];
#pragma bss(bss)
word g_valid[MAX_GETS];                 // offset of the VALID expression, or 0
byte get_depth;                         // the number of calls while the LOCALs of the GETs are there
byte get_n;
byte get_now;                           // the GET whose RANGE and VALID are being calculated
byte p_row[MAX_PROMPTS], p_col[MAX_PROMPTS], p_len[MAX_PROMPTS];
char p_first[MAX_PROMPTS];
byte prompts;
byte last_key;

// Keys as INKEY() and LASTKEY() give them in Clipper
static byte clipper_key(byte k) {
    switch (k) {
    case KEY_STOP:  return 27;          // RUN/STOP is Esc
    case KEY_UP:    return 5;
    case KEY_DOWN:  return 24;
    case KEY_LEFT:  return 19;
    case KEY_RIGHT: return 4;
    case KEY_HOME:  return 1;
    case KEY_CLR:   return 6;           // CLR: End
    case KEY_INSERT: return 22;
    case KEY_SHIFT_ENTER: return 23;    // Ctrl-W
    case KEY_F1:    return 28;
    }
    if (k > KEY_F1 && k <= KEY_F8) return k - KEY_F1;       // F2 is -1 in Clipper: here 255
    return k;
}

// n characters at the cursor, which moves on
static void out_text(const char* s, byte n) {
#ifdef TEXT_ONLY
    for (byte i = 0; i < n; i++) put_out(s[i]);
#else
    if (route != TO_SCREEN) { for (byte i = 0; i < n; i++) put_out(s[i]); return; }
    byte x = Console::wherex(), y = Console::wherey();
    if (x + n < 80) {
        for (byte i = 0; i < n; i++) line[i] = s[i];
        line[n] = 0;
        Console::print_at(x, y, line);
        Console::gotoxy(x + n, y);
    } else {
        for (byte i = 0; i < n; i++) Console::putc(s[i]);
    }
#endif
}

// ? and SAY: show the value in cell x
static void show(byte x) {
    byte t = vT[x];
    if (t == 'C') {
        out_text(text_of(x), vD[x]);
    } else if (t == 'N') {
        byte dec = show_of(x);
        byte n = format(x, dec), w = width_of(dec);
        while (w > n) { put_out(' '); w--; }
        out_text(num, n);
    } else if (t == 'L') {
        out_text(v0[x] ? ".T." : ".F.", 3);
    } else if (t == 'D') {
        char ymd[9], out[11];
        ymd_text(x, ymd);
        Dbf::format_date(ymd, out);
        byte n = 0;
        while (out[n]) n++;
        out_text(out, n);
        while (n++ < 10) put_out(' ');
    } else {
        error(ERR_TYPE);
    }
}

// A screen position from cell x: 0 to max - 1
static byte place(byte x, byte max) {
    int v = int_of(x);
    if (v < 0 || v >= max) { error(ERR_PLACE); return 0; }
    return v;
}

// The value of variable or field s, on the stack
static void push_value(byte s) {
    byte f = field_of(s);
    if (f != 255) {
        field_value(f, sp);
    } else {
        byte c = bind[s];
        if (!c) { error(ERR_NOVAR); return; }
        copy_cell(sp, c);
    }
    sp++;
}

// The value of the variable or field of GET i, on the stack
static void push_get(byte i) {
    byte c = g_cell[i];
    if (!c) { push_value(g_name[i]); return; }
    copy_cell(sp, c);
    sp++;
}

// The value of a GET as text in line[], filled with blanks to its length. typing: as it is typed, so a
// number without its picture and from the left
static void get_line(byte i, bool typing) {
    push_get(i);
    if (stopped) return;
    byte x = sp - 1, n = 0, len = g_len[i];
    if (vT[x] != g_type[i]) { error(ERR_TYPE); return; }
    if (g_pic[i] && (vT[x] == 'C' || !typing)) {
        copy_cell(sp, g_pic[i]);
        sp++;
        pic_whole = true;
        transform(x, x + 1);
        pic_whole = false;
        sp--;
        if (stopped) return;
    }
    switch (vT[x]) {
    case 'C': {
        const char* s = text_of(x);
        n = vD[x];
        if (n > len) n = len;
        for (byte k = 0; k < n; k++) line[k] = s[k];
        break;
    }
    case 'N': {
        n = format(x, g_dec[i]);
        if (n > len) n = len;
        byte at = typing ? 0 : len - n;                 // shown: to the right
        for (byte k = 0; k < at; k++) line[k] = ' ';
        for (byte k = 0; k < n; k++) line[at + k] = num[k];
        n += at;
        break;
    }
    case 'D': {
        char ymd[9];
        ymd_text(x, ymd);
        Dbf::format_date(ymd, line);
        n = line[0] == ' ' ? 0 : 10;
        break;
    }
    case 'L':
        line[0] = v0[x] ? 'Y' : 'N';
        n = 1;
        break;
    }
    while (n < len) line[n++] = ' ';
    line[len] = 0;
    sp--;
}

static void draw_get(byte i) {
    get_line(i, false);
    if (!stopped) Console::print_field(g_col[i], g_row[i], line, g_width[i]);
}

// @ ... GET: at the cursor. how: 1: there is a picture on the stack, 2: s is a LOCAL, 4: VALID uses LOCALs
static void add_get(byte s, word valid, byte how) {
    bool pic = (how & 1) != 0;
    if (get_n == MAX_GETS) { error(ERR_GETS); return; }
    byte i = get_n;
    pic_scroll = pic_n = g_pic[i] = 0;
    if (pic) {
        sp--;
        if (vtop == ptop) { error(ERR_CELLS); return; }
        ptop--;                                         // it must stay until READ ends
        copy_cell(ptop, sp);
        g_pic[i] = ptop;
    }
    g_name[i] = s;
    g_cell[i] = how & 2 ? local(s) : how & 8 ? v0[--sp] : 0;
    g_base[i] = fbase;
    push_get(i);
    if (stopped) return;
    if (pic) parse_picture(ptop);
    byte x = --sp, len = 1, dec = 0, t = vT[x];
    byte f = g_cell[i] ? 255 : field_of(s);
    if (t == 'C') len = vD[x];
    else if (t == 'D') len = 10;
    else if (t == 'N') { dec = show_of(x); len = width_of(dec); }
    else if (t != 'L') { error(ERR_TYPE); return; }
    if (t == 'N' && f != 255) { len = Dbf::fields[f].length; dec = Dbf::fields[f].decimals; }
    if (pic_n && (t == 'C' || t == 'N')) {
        len = pic_n;
        dec = pic_decimals();
    }
    byte width = pic_scroll && pic_scroll < len ? pic_scroll : len;
    g_col[i] = Console::wherex();
    g_row[i] = Console::wherey();
    if (!len || len > 80 || g_col[i] + width > 80) { error(ERR_PLACE); return; }
    g_type[i] = t;
    g_len[i] = len;
    g_width[i] = width;
    g_dec[i] = dec;
    g_valid[i] = valid;
    get_n++;
    if (how > 1 && calls > get_depth) get_depth = calls;
    Console::set_attr(g_col[i], g_row[i], width, GET_FG, GET_BG);
    draw_get(i);
}

// No GETs any more: the cells of their pictures are free again
static void end_gets() {
    while (get_n) {
        byte c = g_pic[--get_n];
        if (!c) continue;
        if (c == ptop) ptop++; else vT[c] = 'U';        // (a PUBLIC was made after it)
    }
    get_depth = 0;
}

// ---- The line editor ------------------------------------------------------------------
// It works on line[], as in Summer '87: typing overwrites, from the start of the field. The fixed
// characters of a template are jumped over.

static byte e_len;
static bool e_template;
static bool e_place(byte pos) { return !e_template || is_place(pic_t[pos]); }

static void e_blank() {
    for (byte k = 0; k < e_len; k++) if (e_place(k)) line[k] = ' ';
}
// The next place to the right (or left) of pos; pos itself if there is none
static byte e_step(byte pos, bool right) {
    byte p = pos;
    for (;;) {
        if (right) { if (++p >= e_len) return pos; } else { if (!p) return pos; p--; }
        if (e_place(p)) return p;
    }
}

static byte edit(byte i) {
    byte t = g_type[i], width = g_width[i];
    e_len = g_len[i];
    e_template = t == 'C' && pic_n;
    byte first = e_place(0) ? 0 : e_step(0, true), pos = first, off = 0;
    // fresh: the first character typed replaces everything. past: the last place was just typed
    bool fresh = t == 'N' || t == 'D' || (pic_flags & P_K), past = false;
    for (;;) {
        if (pos < off) off = pos;
        if (pos >= off + width) off = pos - width + 1;
        Console::print_field(g_col[i], g_row[i], line + off, width);
        Console::invert_at(g_col[i] + (pos - off), g_row[i]);
        byte k = Console::get_key();
        if (k == KEY_ENTER || k == KEY_STOP || k == KEY_SHIFT_ENTER || k == KEY_UP || k == KEY_DOWN || (k >= KEY_F1 && k <= KEY_F8))
            return k;
        bool was_past = past;
        past = false;
        if (k == KEY_LEFT) pos = e_step(pos, false);
        else if (k == KEY_RIGHT) pos = e_step(pos, true);
        else if (k == KEY_HOME) pos = first;
        else if (k == KEY_CLR) { e_blank(); pos = first; }
        else if (k == KEY_BACKSPACE) {
            byte p = was_past ? pos : e_step(pos, false);
            if (p != pos || was_past) {
                if (e_template) line[p] = ' ';
                else {
                    for (byte j = p; j + 1 < e_len; j++) line[j] = line[j + 1];
                    line[e_len - 1] = ' ';
                }
                pos = p;
            }
        } else if (k == KEY_INSERT) {
            if (!e_template) {
                for (byte j = e_len - 1; j > pos; j--) line[j] = line[j - 1];
                line[pos] = ' ';
            }
        } else if (k >= 0x20 && k != 0x7f && !(k >= 0x80 && k < 0x98) && !was_past) {
            if (fresh) pos = first;
            char c = accept(k, e_template ? pic_t[pos] : t == 'N' ? '#' : t == 'L' ? 'L' : 'X');
            if (c) {
                if (fresh) e_blank();
                line[pos] = c;
                byte p = e_step(pos, true);
                past = p == pos;
                pos = p;
            }
        } else past = was_past;
        fresh = false;
    }
}

// Cell x is the new value of GET i
static void store_get(byte i, byte x) {
    byte c = g_cell[i], s = g_name[i];
    byte f = c ? 255 : field_of(s);
    if (f != 255) { replace(f, x); return; }
    copy_cell(c ? c : bind[s], x);
}

// What was typed, in line[], becomes the value of the GET. False: not a good value
static bool take_line(byte i) {
    byte n = g_len[i], x = sp;
    while (n && line[n - 1] == ' ') n--;
    switch (g_type[i]) {
    case 'C': {
        // As long as it was; what the template doesn't show stays as it is
        push_get(i);
        if (stopped) return true;
        byte len = vD[x], j = 0;
        char* to = new_text(len);
        if (stopped) return true;
        if (g_pic[i]) parse_picture(g_pic[i]);          // (its text can have moved)
        const char* old = text_of(x);
        for (byte k = 0; k < len; k++) {
            // with @R the fixed characters are only on the screen
            if (pic_flags & P_R) while (j < pic_n && !is_place(pic_t[j])) j++;
            if (j < g_len[i]) to[k] = line[j]; else to[k] = old[k];
            j++;
        }
        set_text(x, to);
        sp--;
        break;
    }
    case 'N': {
        if (!parse_number(line, n, x)) return false;
        byte dec = g_dec[i], have = dec_of(x);
        long v = get(x);
        if (have > dec) v = drop_digits(v, have - dec);
        while (have < dec) { if (v > BIG10 || v < -BIG10) return false; v = (v << 3) + (v << 1); have++; }
        set(x, v);
        vD[x] = (dec << 4) | dec;
        if (format(x, dec) > g_len[i]) return false;
        break;
    }
    case 'D': {
        char ymd[9];
        if (!n) { vT[x] = 'D'; set(x, 0); break; }
        if (!Dbf::parse_date(line, n, ymd)) return false;
        parse_ymd(ymd, x);
        break;
    }
    case 'L': {
        char c = line[0] & 0xdf;
        if (c != 'Y' && c != 'T' && c != 'N' && c != 'F') return false;
        set_logical(x, c == 'Y' || c == 'T');
        break;
    }
    }
    sp++;
    store_get(i, x);
    sp--;
    return true;
}

void vm_call_at(word offset);

// The user must see the message on line 0: wait for a key, and clear it
static void answer() {
    Console::get_key();
    Console::clear_rect(40, 0, 40, 1);
}

// RANGE: is cell x in lo ... hi (the two cells after it)? .T. instead of one: no limit on that side
static void range(byte x) {
    bool good = true;
    for (byte i = 0; i < 2; i++) {
        byte limit = x + 1 + i;
        if (vT[limit] == 'L') continue;
        copy_cell(sp, x);
        copy_cell(sp + 1, limit);
        rx = sp; ry = sp + 1;
        compare(i ? OP_LE : OP_GE);
        if (stopped) return;
        if (!v0[sp]) good = false;
    }
    if (!good) {
        route = TO_SCREEN;
        Console::gotoxy(40, 0);
        print("Range:");
        for (byte i = 1; i < 3; i++) {
            if (i == 2) print(" to");
            put(' ');
            if (vT[x + i] == 'N') { byte n = format(x + i, show_of(x + i)); out_text(num, n); }
            else if (vT[x + i] != 'L') show(x + i);
        }
        answer();
    }
    set_logical(x, good);
}

// READ. RETURN and down: next field; up: the one before; SHIFT RETURN: done; RUN/STOP: leave
// without the change in this field. After the last field READ ends.
static void read_gets() {
    byte i = 0;
    while (i < get_n && !stopped) {
        get_line(i, true);
        if (stopped) break;
        pic_flags = pic_n = 0;
        if (g_pic[i]) parse_picture(g_pic[i]);
        byte k = edit(i);
        last_key = clipper_key(k);
        if (k == KEY_STOP) { draw_get(i); break; }
        if (!take_line(i)) {
            Console::gotoxy(60, 0);
            print("Not a valid value");
            answer();
            continue;
        }
        if (stopped) break;
        draw_get(i);
        if (g_valid[i]) {
            byte own = fbase;
            fbase = g_base[i];
            get_now = i;
            vm_call_at(g_valid[i]);
            fbase = own;
            if (stopped) break;
            byte x = --sp;
            if (vT[x] != 'L') { error(ERR_TYPE); break; }
            bool good = v0[x] != 0;
            draw_get(i);                                // (VALID may have changed it)
            if (!good) continue;
        }
        if (k == KEY_SHIFT_ENTER) break;
        if (k == KEY_UP) { if (i) i--; } else i++;
    }
    end_gets();
}

// @ ... PROMPT: at the cursor
static void add_prompt(byte x) {
    if (vT[x] != 'C') { error(ERR_TYPE); return; }
    if (prompts == MAX_PROMPTS) { error(ERR_GETS); return; }
    byte i = prompts++;
    p_col[i] = Console::wherex();
    p_row[i] = Console::wherey();
    p_len[i] = vD[x];
    p_first[i] = vD[x] ? text_of(x)[0] & 0xdf : 0;
    out_text(text_of(x), vD[x]);
}

// MENU TO: 1 for the first choice, 0 for RUN/STOP, on the stack instead of the number to begin at
static void menu() {
    byte i = 0, c = sp - 1;
    if (vT[c] == 'N' && !vD[c] && v0[c] && v0[c] <= prompts) i = v0[c] - 1;
    byte result = 0;
    if (prompts) for (;;) {
        Console::invert_at(p_col[i], p_row[i], p_len[i]);
        byte k = Console::get_key();
        Console::invert_at(p_col[i], p_row[i], p_len[i]);
        last_key = clipper_key(k);
        if (k == KEY_ENTER) { result = i + 1; break; }
        if (k == KEY_STOP) break;
        if (k == KEY_DOWN || k == KEY_RIGHT) { if (++i == prompts) i = 0; }
        else if (k == KEY_UP || k == KEY_LEFT) { if (i) i--; else i = prompts - 1; }
        else if (k >= 'a' && k <= 'z') {                // a first letter chooses at once
            for (byte j = 0; j < prompts; j++)
                if (p_first[j] == k - 32) { result = j + 1; break; }
            if (result) break;
        }
    }
    prompts = 0;
    set_int(c, result);
}

// INKEY(): the next key, or 0. wait: jiffies to wait for one, 0: for ever
static byte inkey(bool waits, word jiffies) {
    byte t = *(volatile byte*)0xa2;
    for (;;) {
        byte k = Console::poll_key();
        if (k != KEY_NONE) { last_key = clipper_key(k); return last_key; }
        if (!waits) return 0;
        if (jiffies && *(volatile byte*)0xa2 != t) {
            t = *(volatile byte*)0xa2;
            if (!--jiffies) return 0;
        }
    }
}

// Two corners from the stack for @ ... TO and @ ... CLEAR TO: line[0-3] = r1, c1, r2, c2
static bool corners() {
    sp -= 4;
    byte x = sp;
    line[0] = place(x, 25);
    line[1] = place(x + 1, 80);
    line[2] = place(x + 2, 25);
    line[3] = place(x + 3, 80);
    if (!stopped && (line[2] < line[0] || line[3] < line[1])) error(ERR_PLACE);
    return !stopped;
}
