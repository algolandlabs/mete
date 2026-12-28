# C headers for Windows

The C headers a program for Windows is compiled with (the C compiler,
`@cImport`): the C library's and the common part of the Windows
API. Nothing has to be installed.

They are MinGW-w64's, version 12.0.0, as Debian packages them
(`mingw-w64-common` 12.0.0-5), **unmodified**. Only declarations: no
library, object or start-up code of MinGW-w64's is shipped or linked.

- Chosen: the C library's headers, `windows.h`, `winsock2.h`, OpenGL,
  Direct3D 11 / DXGI, sound, input, shell and dialogs, cryptography, and
  every header these include. Left out: C++ parts, driver development, and
  `stdarg.h` (GCC's; `std.c` has its own).
- The C library is `ucrtbase.dll`: `_UCRT` is always defined. The functions
  the headers declare and the DLL lacks are in `../c`.
- Licences: `COPYING.MinGW-w64.txt` (mostly public domain and the Zope
  Public License, each file says its own), and the LGPL 2.1
  (`COPYING.LGPL-2.1.txt`) of the headers that come from Wine and say so
  (`devpkey.h`, `dinput.h`, `xinput.h`, and some made from Wine's `.idl`).

To update: take the same names from a newer `mingw-w64-common`, add what
they newly include, and see that programs with C still build for Windows
(`METE_UI_TARGET=x86_64-windows-gnu`).
