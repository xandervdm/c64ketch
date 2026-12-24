# Work by others in C64 Ketch

## Font: cc65 soft80 charset (zlib license)

The letters, digits and punctuation in `lib/soft80/soft80_font.h` come from the "soft80" character set of
[cc65](https://github.com/cc65/cc65), by Groepaz/Hitmen. They were converted to another layout, and the other
glyphs were added: this is an altered version. It is part of every program made with Ketch.

> This software is provided 'as-is', without any express or implied warranty.
> In no event will the authors be held liable for any damages arising from
> the use of this software.
>
> Permission is granted to anyone to use this software for any purpose,
> including commercial applications, and to alter it and redistribute it
> freely, subject to the following restrictions:
>
> 1. The origin of this software must not be misrepresented; you must not
>    claim that you wrote the original software. If you use this software in
>    a product, an acknowledgment in the product documentation would be
>    appreciated but is not required.
> 2. Altered source versions must be plainly marked as such, and must not
>    be misrepresented as being the original software.
> 3. This notice may not be removed or altered from any source distribution.

## Runtime: Oscar64

The runtime is built with [Oscar64](https://github.com/drmortalwombat/oscar64) (GNU GPL version 3), which copies parts of
its runtime library into it. Its author allows distributing programs made with Oscar64, including these
libraries, without any requirements: https://github.com/drmortalwombat/oscar64/issues/399

`lib/dbf` and `lib/soft80` are copies from C64 BASE, by the author of Ketch.
