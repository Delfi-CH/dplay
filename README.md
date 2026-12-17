# dplay

**This app is very early in development. Do not expect full functionality.**

An application for playing playlists of mp3, flac and wav audio files.

## Documentation

### Directories

#### Linux

The dplay binary will be installed to either `~/.local/bin/dplay` or `~/.dplay/bin` if you are on a system without the XDG Base Directory Specification.

User configuration will be in `~/.config/dplay` or `~/.dplay/conf`.

User data will be in `~/.local/share/dplay` or `~/.dplay/data`.

System settings will be in `/etc/dplay` and system data wil be in `/var/dplay`.

## Building

### Quick start

```sh
cc configure.c -o configure
./configure
cc nob.c -o nob
./nob
./nob --install
```

### Dependencies

#### Linux

- gcc/clang
- libc (libc, libm, lpthread)

##### Optional (depending on interface backend)

- magic (libmagic)
- xz (liblzma)
- zlib (libz)
- bzip2 (libbz2)
- zstd (libzstd)
- systemd (sdbus)
- XOrg (libX11, libxcb, libXau, libXdmcp)
- ncurses (libncursesw)
- readline (libreadline)
- gtk (libgtk)

#### FreeBSD

- gcc/clang
- libc (libc, libm, lpthread)

##### Optional (depending on interface backend)

- ncurses (libncursesw)
- readline (libreadline)
- gtk (libgtk)

#### Windows (mingw)

- mingw-gcc
- mingw-winpthread (libssp, libwinpthread)

##### Optional (depending on interface backend)

- ncurses (libncursesw)
- readline (libreadline)
- gtk (libgtk)

#### Windows (msvc)

- TODO

### Configuration options

```Usage: ./configure [OPTIONS] [--] [ARGS]
OPTIONS:
    --help
        Print this message and exit.
    --force
        Forcefully overwrite configuration.
    --enable-raylib
        Build with Raylib support.
        Default: true
    --disable-raylib
        Build without Raylib support.
    --enable-gtk
        Build with GTK support.
        Default: true
    --disable-gtk
        Build without GTK support.
    --enable-tui
        Build with TUI support.
        Default: true
    --disable-tui
        Build without TUI support.
    --enable-tty
        Build with TTY support.
        Default: true
    --disable-tty
        Build without TTY support.
    --enable-magic
        Build with libmagic support.
        Default: true
    --disable-magic
        Build without libmagic support.
    --enable-dbus
        Build with dbus (sdbus) support.
        Default: true
    --disable-dbus
        Build without dbus (sdbus) support.
    --enable-bundle
        Bundle the app.
    --disable-bundle
        Dont bunlde the app.
    --target <str>
        Specify a target platform (available values: linux, freebsd, mingw, msvc).
        Default: linux
    --compiler-family <str>
        Set the compiler family (available values: cc, gcc, clang, mingw-gcc, msvc, cl).
        Default: cc
    --path <str>
        Path to the tool binaries. Leave empty to use $PATH.
        Default: 
    --prefix <str>
        Prefix for the tools (e.g. x86_64-w64-mingw32-).
        Default: 
    --docker <str>
        Build in a docker enviroment (available values: NO_ENV, GCC_DEBIAN_X64, GCC_ARCHLINUX_X64, GCC_FEDORA_X64, GCC_ALPINE_X64, CLANG_DEBIAN_X64, MINGW_FEDORA_X64, MSVC_FEDORA_X64).
        Default: NO_ENV
    --build-dir <str>
        Set the build directory.
        Default: build/
    --thirdparty-dir <str>
        Set the thirdparty directory.
        Default: thirdparty/
    --res-dir <str>
        Set the resources directory.
        Default: res/
```

### Build options

```
Usage: ./nob [OPTIONS] [--] [ARGS]
OPTIONS:
    --help
        Print this message and exit.
    --clean
        Clean the source tree.
    --install
        Install the program.
    --run
        Build & run the program.
    --install-system
        Install the program globally (eg. /usr/bin on linux).
    --cc <str>
        What C Compiler to use.
        Default: cc
    --destdir <str>
        Where to install the program.
        Default: /
    --prefix <str>
        Prefix for the system program directory.
        Default: usr/
    --bindir <str>
        System program directory.
        Default: bin/
    --cflags <str> ... --cflags <str> ...
        Additional Flags passed to the C Compiler
```

## Legal

### Dependencies

- TODO

### Demo Music

**"Sneaky Snitch"**

Kevin MacLeod (incompetech.com)

Licensed under Creative Commons: By Attribution 4.0

[http://creativecommons.org/licenses/by/4.0/](http://creativecommons.org/licenses/by/4.0/)

**"Monkeys Spinning Monkeys"** 

Kevin MacLeod (incompetech.com)

Licensed under Creative Commons: By Attribution 4.0 License

[http://creativecommons.org/licenses/by/4.0/](http://creativecommons.org/licenses/by/4.0/)