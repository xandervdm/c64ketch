// forms.h - the screen: ?, @ SAY, @ GET and READ, menus. Part of ketch.cpp.

static const byte MAX_GETS = 24, MAX_PROMPTS = 16;
static const byte GET_FG = BLACK, GET_BG = LIGHT_GREY;
byte g_name[MAX_GETS], g_row[MAX_GETS], g_col[MAX_GETS], g_type[MAX_GETS], g_len[MAX_GETS], g_dec[MAX_GETS];
word g_valid[MAX_GETS];                 // offset of the VALID expression, or 0
byte get_n;
byte p_row[MAX_PROMPTS], p_col[MAX_PROMPTS], p_len[MAX_PROMPTS];
char p_first[MAX_PROMPTS];
byte prompts;
byte last_key;
#pragma bss(low)
char line[82];                          // what is printed or edited
#pragma bss(bss)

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
    for (byte i = 0; i < n; i++) put(s[i]);
#else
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
        while (w > n) { put(' '); w--; }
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
        while (n++ < 10) put(' ');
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

// The value of a GET as text in line[], without blanks around it
static void get_line(byte i) {
    push_value(g_name[i]);
    if (stopped) return;
    byte x = --sp, n = 0;
    line[0] = 0;
    if (vT[x] != g_type[i]) { error(ERR_TYPE); return; }
    switch (vT[x]) {
    case 'C': {
        const char* s = text_of(x);
        n = vD[x];
        if (n > g_len[i]) n = g_len[i];
        while (n && s[n - 1] == ' ') n--;
        for (byte k = 0; k < n; k++) line[k] = s[k];
        line[n] = 0;
        break;
    }
    case 'N': {
        n = format(x, g_dec[i]);
        for (byte k = 0; k <= n; k++) line[k] = num[k];
        break;
    }
    case 'D': {
        char ymd[9];
        ymd_text(x, ymd);
        Dbf::format_date(ymd, line);
        if (line[0] == ' ') line[0] = 0;
        break;
    }
    case 'L':
        line[0] = v0[x] ? 'Y' : 'N';
        line[1] = 0;
        break;
    }
}

static void draw_get(byte i) {
    get_line(i);
    if (stopped) return;
    byte n = 0;
    if (g_type[i] == 'N') {                             // to the right
        while (line[n]) n++;
        byte w = g_len[i];
        if (n < w) {
            line[w] = 0;
            while (n) { line[--w] = line[--n]; }
            while (w) line[--w] = ' ';
        }
    }
    Console::print_field(g_col[i], g_row[i], line, g_len[i]);
}

// @ ... GET: at the cursor
static void add_get(byte s, word valid) {
    if (get_n == MAX_GETS) { error(ERR_GETS); return; }
    push_value(s);
    if (stopped) return;
    byte x = --sp, i = get_n, len = 1, dec = 0, t = vT[x];
    byte f = field_of(s);
    if (t == 'C') len = vD[x];
    else if (t == 'D') len = 10;
    else if (t == 'N') { dec = show_of(x); len = width_of(dec); }
    else if (t != 'L') { error(ERR_TYPE); return; }
    if (t == 'N' && f != 255) { len = tab.fields[f].length; dec = tab.fields[f].decimals; }
    g_col[i] = Console::wherex();
    g_row[i] = Console::wherey();
    if (!len || g_col[i] + len > 80) { error(ERR_PLACE); return; }
    g_name[i] = s;
    g_type[i] = t;
    g_len[i] = len;
    g_dec[i] = dec;
    g_valid[i] = valid;
    get_n++;
    Console::set_attr(g_col[i], g_row[i], len, GET_FG, GET_BG);
    draw_get(i);
}

// Put cell x into variable or field s
static void store_value(byte s, byte x) {
    byte f = field_of(s);
    if (f != 255) replace(f, x); else copy_cell(bind[s], x);
}

// What was typed, in line[], becomes the value of the GET. False: not a good value
static bool take_line(byte i) {
    byte n = 0, x = sp;
    while (line[n]) n++;
    switch (g_type[i]) {
    case 'C': {
        byte len = g_len[i];
        char* to = new_text(len);
        if (stopped) return true;
        for (byte k = 0; k < len; k++) to[k] = k < n ? line[k] : ' ';
        vT[x] = 'C';
        vD[x] = len;
        set_text(x, to);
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
    store_value(g_name[i], x);
    sp--;
    return true;
}

void vm_call_at(word offset);

// READ. RETURN and down: next field; up: the one before; SHIFT RETURN: done; RUN/STOP: leave
// without the change in this field. After the last field READ ends.
static void read_gets() {
    byte i = 0;
    while (i < get_n && !stopped) {
        get_line(i);
        if (stopped) break;
        byte k = Console::input(g_col[i], g_row[i], g_len[i], line, g_len[i],
                                g_type[i] != 'C');      // (typing replaces a number or a date)
        last_key = clipper_key(k);
        if (k == KEY_STOP) { draw_get(i); break; }
        if (!take_line(i)) {
            Console::print_at(60, 0, "Not a valid value");
            Console::get_key();
            Console::clear_rect(60, 0, 17, 1);
            continue;
        }
        if (stopped) break;
        draw_get(i);
        if (g_valid[i]) {
            vm_call_at(g_valid[i]);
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
    get_n = 0;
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

// MENU TO s: 1 for the first choice, 0 for RUN/STOP. It begins at the number s has already.
static void menu(byte s) {
    byte i = 0;
    byte c = *bind_of(s);
    if (c && vT[c] == 'N' && !vD[c] && v0[c] && v0[c] <= prompts) i = v0[c] - 1;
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
    set_int(sp, result);
    if (!c) { c = make_private(s); if (stopped) return; }
    copy_cell(c, sp);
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
