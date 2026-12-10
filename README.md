# dplay

audio player application for wav, mp3 and flac.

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
- Xorg (libX11, libxcb, libXau, libXdmcp)
- ncurses (libncursesw)
- file (libmagic)
- xz (liblzma)
- zlib (libz)
- bzip2 (libbz2)
- readline (libreadline)
- systemd (sdbus)

#### Windows (mingw)

- mingw-gcc
- mingw-winpthread (libssp, libwinpthread)
- ncurses (libpdcurses)
- readline (libreadline8)

#### Windows (msvc)

- TODO

### Configuration options

```
Usage: ./configure [OPTIONS] [--] [ARGS]
OPTIONS:
    --help
        Print this message and exit.
    --force
        Forcefully overwrite configuration.
    --enable-gui
        Build with GUI support.
        Default: true
    --disable-gui
        Build without GUI support.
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
    --enable-bundle
        Bundle the app.
    --disable-bundle
        Dont bunlde the app.
    --compiler-family <str>
        Set the compiler family (available values: cc, gcc, clang, mingw-gcc, msvc, cl).
        Default: cc
    --path <str>
        Path to the tool binaries. Leave empty to use $PATH.
        Default: 
    --prefix <str>
        Prefix for the tools (e.g. x86_64-w64-mingw32-).
        Default: 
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