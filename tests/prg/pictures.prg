* TRANSFORM() is what SAY ... PICTURE uses
? "[" + TRANSFORM(1234.5, "999,999.99") + "]", "[" + TRANSFORM(12.5, "999,999.99") + "]", "[" + TRANSFORM(-1234.5, "999,999.99") + "]"
? "[" + TRANSFORM(123456, "999,999") + "]", "[" + TRANSFORM(1234567, "999,999") + "]", "[" + TRANSFORM(-123, "999,999") + "]"
? "[" + TRANSFORM(1234.5, "9999") + "]", "[" + TRANSFORM(0.5, "99.99") + "]", "[" + TRANSFORM(0, "9999") + "]"
? "[" + TRANSFORM(12.5, "$$$,$$9.99") + "]", "[" + TRANSFORM(12.5, "***,**9.99") + "]"
? "[" + TRANSFORM(0, "@Z 999.99") + "]", "[" + TRANSFORM(5, "@Z 999.99") + "]"
? "[" + TRANSFORM(-12, "@( 9999") + "]", "[" + TRANSFORM(12, "@( 9999") + "]", "[" + TRANSFORM(-12, "@X 9999") + "]", "[" + TRANSFORM(-1234, "@( 9999") + "]"
? "[" + TRANSFORM(12, "@B 99999") + "]", "[" + TRANSFORM(12.5, "@B") + "]", "[" + TRANSFORM(7, "@Z") + "]"
? "[" + TRANSFORM("smith", "@!") + "]", "[" + TRANSFORM("smith", "!xxxx") + "]", "[" + TRANSFORM("smith", "!XXXXXXX") + "]"
? "[" + TRANSFORM("0123456789", "@R (999) 999-9999") + "]", "[" + TRANSFORM("012 345", "999-999") + "]"
? "[" + TRANSFORM("a long text", "@S6") + "]", "[" + TRANSFORM("abc", "@!S2") + "]", "[" + TRANSFORM(.T., "Y") + "]", "[" + TRANSFORM(.F., "L") + "]"
? "[" + TRANSFORM(CTOD("5/3/2026"), "@D") + "]"
p = "@! " + "XXX"
? TRANSFORM("abcdef", p)
? TRANSFORM(1, 2)
