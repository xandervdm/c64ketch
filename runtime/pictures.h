// pictures.h - PICTURE: how a value is shown, and what may be typed. Part of ketch.cpp.
//
// A picture is "@functions template", either of them alone too: "@!", "999,999.99", "@R (99) 999".

enum { P_UP = 1, P_ALPHA = 2, P_K = 4, P_R = 8, P_ZERO = 16, P_LEFT = 32, P_PAREN = 64, P_CREDIT = 128 };
#pragma bss(low)
__zeropage byte pic_flags;                         // the functions, P_...
byte pic_scroll;                        // @S: how many characters are shown, or 0
bool pic_whole;                         // don't cut it at pic_scroll: for a GET
byte pic_n;                             // length of the template
const char* pic_t;                      // the template
#pragma bss(bss)

// Take the picture in cell y apart. (pic_t is good until the next new_text().)
#pragma code(ram_code)
__noinline static void parse_picture_(byte y) {
    const char* s = text_of(y);
    byte n = vD[y];
    if (n && s[0] == '@') {
        s++; n--;
        while (n && *s != ' ') {
            char c = *s & 0x7f;
            if (c >= 'a' && c <= 'z') c -= 32;
            switch (c) {
                case '!': pic_flags |= P_UP; break;
                case 'A': pic_flags |= P_ALPHA; break;
                case 'K': pic_flags |= P_K; break;
                case 'R': pic_flags |= P_R; break;
                case 'Z': pic_flags |= P_ZERO; break;
                case 'B': pic_flags |= P_LEFT; break;
                case '(': pic_flags |= P_PAREN; break;
                case 'X': pic_flags |= P_CREDIT; break;
            }
            if (c >= '0' && c <= '9') pic_scroll = pic_scroll * 10 + (c - '0');    // @S20
            s++; n--;
        }
        if (n) { s++; n--; }
    }
    pic_t = s;
    pic_n = n > 80 ? 80 : n;
}
#pragma code(code)
static void parse_picture(byte y) {
    pic_flags = pic_scroll = 0;
    if (vT[y] != 'C') { error(ERR_TYPE); return; }
    IN_RAM(parse_picture_(y));
}

static char capital(char c) { return c >= 'a' && c <= 'z' ? c - 32 : c; }

// Is this character of a template a place for one of the value? (Else it stands for itself.)
static bool is_place(char t) {
    t = capital(t);
    return t == 'X' || t == '9' || t == '!' || t == 'A' || t == 'N' || t == '#' || t == 'L' || t == 'Y';
}
static bool is_letter(char c) { return ((c & 0xdf) >= 'A' && (c & 0xdf) <= 'Z' && !(c & 0x80)) || (byte)c >= 128; }
static bool is_digit(char c)  { return c >= '0' && c <= '9'; }

// How many decimals the template has
static byte pic_decimals() {
    byte i = 0;
    while (i < pic_n && pic_t[i] != '.') i++;
    return i < pic_n ? pic_n - i - 1 : 0;
}

// A number: num[] (m characters) into the template, from the right, in line[]
static void fill_template(byte m) {
    byte i = pic_n, places = 0;
    for (byte k = 0; k < pic_n; k++) if (pic_t[k] != ',') places++;
    bool full = m > places;                             // too big: stars, as in Clipper
    while (i) {
        char t = pic_t[--i], c = t;
        if (t == '9' || t == '#' || t == '$' || t == '*') {
            if (full) c = '*';
            else if (m) c = num[--m];
            else if (t == '9' || t == '#') c = ' ';
        } else if (t == ',') {
            // only between digits
            if (!m || (m == 1 && num[0] == '-')) {
                char before = i ? pic_t[i - 1] : ' ';
                c = m ? num[--m] : before == '*' || before == '$' ? before : ' ';
            }
        } else if (t == '.' && m && !full) {
            m--;
        }
        line[i] = c;
    }
}

// Show cell x with the picture in cell y: x becomes a text (TRANSFORM(), SAY ... PICTURE)
static void transform(byte x, byte y) {
    parse_picture(y);
    if (stopped) return;
    byte n = pic_n, t = vT[x];
    if (t == 'C') {
        const char* s = text_of(x);
        byte len = vD[x], j = 0;
        if (!n) n = len > 80 ? 80 : len;
        for (byte i = 0; i < n; i++) {
            char p = pic_n ? pic_t[i] : 'X', c;
            if (is_place(p)) {
                c = j < len ? s[j] : ' ';
                j++;
                if (p == '!' || (pic_flags & P_UP)) c = capital(c);
            } else {
                c = p;
                if (!(pic_flags & P_R)) j++;            // without @R it takes the place of one
            }
            line[i] = c;
        }
        if (pic_scroll && pic_scroll < n && !pic_whole) n = pic_scroll;
    } else if (t == 'N') {
        bool minus = (v3[x] & 0x80) != 0, zero = !(v0[x] | v1[x] | v2[x] | v3[x]);
        if (minus && (pic_flags & (P_PAREN | P_CREDIT))) set(x, -get(x));
        byte m = format(x, pic_n ? pic_decimals() : show_of(x));
        if (!n) {
            n = width_of(show_of(x));
            for (byte i = 0; i < n; i++) line[i] = i + m < n ? ' ' : num[i + m - n];
        } else {
            fill_template(m);
        }
        if ((pic_flags & P_ZERO) && zero) for (byte i = 0; i < n; i++) line[i] = ' ';
        // (up to 80 characters; line[] has two more)
        if ((pic_flags & P_PAREN) && minus && n) {
            byte k = 0;
            while (k + 1 < n && line[k + 1] == ' ') k++;
            if (line[k] != ' ') for (k = 0; k < n; k++) line[k] = '*';     // no room for it
            else line[k] = '(';
            line[n++] = ')';
        }
        if (pic_flags & P_LEFT) {
            byte k = 0;
            while (k < n && line[k] == ' ') k++;
            for (byte i = 0; i < n; i++) line[i] = i + k < n ? line[i + k] : ' ';
        }
        if (pic_flags & P_CREDIT && minus && n < 78) { line[n++] = ' '; line[n++] = 'D'; line[n++] = 'B'; }
    } else if (t == 'L') {
        line[0] = n && capital(pic_t[0]) == 'Y' ? (v0[x] ? 'Y' : 'N') : (v0[x] ? 'T' : 'F');
        n = 1;
    } else if (t == 'D') {
        char ymd[9];
        ymd_text(x, ymd);
        Dbf::format_date(ymd, line);
        n = 10;
    } else {
        error(ERR_TYPE);
        return;
    }
    result_text(x, line, n);
}

// May k be typed at a place t of the template? Returns the character to put there, or 0
static char accept(char k, char t) {
    if (t == '!' || (pic_flags & P_UP)) k = capital(k);
    if ((pic_flags & P_ALPHA) && !is_letter(k) && k != ' ') return 0;
    switch (capital(t)) {
        case 'A': return is_letter(k) ? k : 0;
        case 'N': return is_letter(k) || is_digit(k) ? k : 0;
        case '9': return is_digit(k) || k == '-' ? k : 0;
        case '#': return is_digit(k) || k == ' ' || k == '-' || k == '+' || k == '.' ? k : 0;
        case 'Y': k = capital(k); return k == 'Y' || k == 'N' ? k : 0;
        case 'L': k = capital(k); return k == 'Y' || k == 'N' || k == 'T' || k == 'F' ? k : 0;
    }
    return k;
}
