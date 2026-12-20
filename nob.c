#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define FLAG_IMPLEMENTATION
#include "thirdparty/flag.h"
#define NOB_IMPLEMENTATION
#include "thirdparty/nob.h"

#include "src/config.h"

#ifndef TARGET
    #define TARGET 1
#endif

#define T_LINUX 1
#define T_MINGW 3
#define T_WIN32 2
#define T_FREEBSD 4

enum docker_env {
    NO_ENV,
    GCC_DEBIAN_X64,
    GCC_ARCHLINUX_X64,
    GCC_FEDORA_X64,
    GCC_ALPINE_X64,
    CLANG_DEBIAN_X64,
    MINGW_FEDORA_X64,
    MSVC_FEDORA_X64
};

Procs procs = {0};

void usage(FILE *stream)
{
    fprintf(stream, "Usage: ./nob [OPTIONS] [--] [ARGS]\n");
    fprintf(stream, "OPTIONS:\n");
    flag_print_options(stream);
}

bool build_file(char *infile, char *outfile, char *cc, Flag_List *cflags) {
    Cmd cmd = {0};
    cmd_append(&cmd, cc);
    for (size_t i = 0; i < cflags->count; ++i)
    {
        cmd_append(&cmd, cflags->items[i]);
    }
    cmd_append(&cmd, infile);
    cmd_append(&cmd, "-o", outfile);
    if(!cmd_run(&cmd, .async = &procs)) return false;
    return true;
}

bool link_main(char *cc, char *outfile) {
    Cmd cmd = {0};
    cmd_append(&cmd, cc);
    cmd_append(&cmd, BUILDDIR"dplay.o", BUILDDIR"misc_nomagic.o", BUILDDIR"date.o", BUILDDIR"conf.o", BUILDDIR"dirtraverse.o");
    #if TARGET == T_MINGW || TARGET == T_WIN32
        cmd_append(&cmd, BUILDDIR"win32.o");
    #endif
    #if TARGET == T_FREEBSD
        cmd_append(&cmd, "-L/usr/local/lib");
    #endif
    #ifdef BUILD_ASAN
        cmd_append(&cmd, "-fsanitize=address");
    #endif

    cmd_append(&cmd, "-o", outfile);
     #ifdef BUILD_TTY
        cmd_append(&cmd, "-lreadline");
    #endif

    return cmd_run(&cmd);
}

bool link_raylib(char *cc, char *outfile) {
    Cmd cmd = {0};
    cmd_append(&cmd, cc, "-shared");
    cmd_append(&cmd, BUILDDIR"misc.o", BUILDDIR"play.o", BUILDDIR"miniaudio.o", BUILDDIR"date.o", BUILDDIR"conf.o", BUILDDIR"dirtraverse.o", BUILDDIR"raylib.o", BUILDDIR"tinyfiledialogs.o");
    #if TARGET == T_MINGW || TARGET == T_WIN32
        cmd_append(&cmd, BUILDDIR"win32.o", THIRDPARTYDIR"raylib-6.2_win64_mingw-w64/lib/libraylib.a");
    #else 
        cmd_append(&cmd, THIRDPARTYDIR"raylib-6.2_linux_amd64/lib/libraylib.a");
    #endif
    #if defined(BUILD_DBUS) && TARGET == T_LINUX
        cmd_append(&cmd, BUILDDIR"dbus.o");
    #endif
    #if TARGET == T_FREEBSD
        cmd_append(&cmd, "-L/usr/local/lib");
    #endif
    #ifdef BUILD_ASAN
        cmd_append(&cmd, "-fsanitize=address");
    #endif

    cmd_append(&cmd, "-o", outfile);

    #if TARGET == T_LINUX || TARGET == T_FREEBSD
        cmd_append(&cmd, "-lpthread", "-lm");
        #ifdef BUILD_RAYLIB
            cmd_append(&cmd, "-lX11");
        #endif
        #ifdef BUILD_MAGIC
            cmd_append(&cmd, "-lmagic");
        #endif

        #ifdef BUILD_DBUS
            cmd_append(&cmd, "-lsystemd");
        #endif 
    #elif TARGET == T_MINGW
        cmd_append(&cmd, "-lpthread", "-lwinmm");
        #ifdef BUILD_RAYLIB
            cmd_append(&cmd, "-lopengl32", "-lgdi32", "-lole32", "-lcomdlg32");
        #endif
        #ifdef BUILD_MAGIC
            cmd_append(&cmd, "-lmagic");
        #endif  
    #elif TARGET == T_WIN32
        NOB_TODO("Implement msvc");
    #endif

    return cmd_run(&cmd);
}

bool link_gtk(char *cc, char *outfile) {
    Cmd cmd = {0};
    cmd_append(&cmd, cc, "-shared");
    cmd_append(&cmd, BUILDDIR"misc.o", BUILDDIR"play.o", BUILDDIR"miniaudio.o", BUILDDIR"date.o", BUILDDIR"conf.o", BUILDDIR"dirtraverse.o", BUILDDIR"gtk.o");
    #if defined(BUILD_DBUS) && TARGET == T_LINUX
        cmd_append(&cmd, BUILDDIR"dbus.o");
    #endif
    #if TARGET == T_MINGW || TARGET == T_WIN32
        cmd_append(&cmd, BUILDDIR"win32.o");
    #endif
    #if TARGET == T_FREEBSD
        cmd_append(&cmd, "-L/usr/local/lib");
    #endif
    #ifdef BUILD_ASAN
        cmd_append(&cmd, "-fsanitize=address");
    #endif

    cmd_append(&cmd, "-o", outfile);

    #if TARGET == T_LINUX || TARGET == T_FREEBSD
        cmd_append(&cmd, "-lpthread", "-lm");
        #ifdef BUILD_GTK
            cmd_append(&cmd, "-lgtk-4", "-lpangocairo-1.0", "-lpango-1.0", "-lharfbuzz", "-lgdk_pixbuf-2.0", "-lcairo-gobject", "-lcairo", "-lvulkan", "-lgraphene-1.0", "-lgio-2.0", "-lgobject-2.0", "-lglib-2.0");
        #endif
        #ifdef BUILD_MAGIC
            cmd_append(&cmd, "-lmagic");
        #endif
        #ifdef BUILD_DBUS
            cmd_append(&cmd, "-lsystemd");
        #endif 
    #elif TARGET == T_MINGW
        cmd_append(&cmd, "-lpthread", "-lwinmm");
        #ifdef BUILD_GTK
            FILE *pkgconf = popen("x86_64-w64-mingw32-pkg-config --libs gtk4", "r");
            char *buf = calloc(1024, sizeof(char));
            assert(buf != NULL);
            while (fgets(buf, 1024, pkgconf) != NULL) {
                if (buf[strlen(buf) -1] == '\n') {
                    buf[strlen(buf) -1] = '\0';
                }
                char *token;
                while ((token = strsep(&buf, " "))) {
                    cmd_append(&cmd, token);
                }
            }
            free(buf);
            pclose(pkgconf);
        #endif
    #elif TARGET == T_WIN32
        NOB_TODO("Implement msvc");
    #endif

    return cmd_run(&cmd);
}

bool link_tui(char *cc, char *outfile) {
    Cmd cmd = {0};
    cmd_append(&cmd, cc, "-shared");
    cmd_append(&cmd, BUILDDIR"misc.o", BUILDDIR"play.o", BUILDDIR"miniaudio.o", BUILDDIR"date.o", BUILDDIR"conf.o", BUILDDIR"dirtraverse.o", BUILDDIR"tui.o");
    #if defined(BUILD_DBUS) && TARGET == T_LINUX
        cmd_append(&cmd, BUILDDIR"dbus.o");
    #endif
    #if TARGET == T_MINGW || TARGET == T_WIN32
        cmd_append(&cmd, BUILDDIR"win32.o");
    #endif
    #if TARGET == T_FREEBSD
        cmd_append(&cmd, "-L/usr/local/lib");
    #endif
    #ifdef BUILD_ASAN
        cmd_append(&cmd, "-fsanitize=address");
    #endif

    cmd_append(&cmd, "-o", outfile);

    #if TARGET == T_LINUX || TARGET == T_FREEBSD
        cmd_append(&cmd, "-lpthread", "-lm", "-lreadline");
        #ifdef BUILD_MAGIC
            cmd_append(&cmd, "-lmagic");
        #endif
        #ifdef BUILD_DBUS
            cmd_append(&cmd, "-lsystemd");
        #endif 
    #elif TARGET == T_MINGW
        nob_log(NOB_ERROR, "link_tui: Not yet implemted for mingw!");
        return true;
    #elif TARGET == T_WIN32
        NOB_TODO("Implement msvc");
    #endif

    return cmd_run(&cmd);
}

bool link_tty(char *cc, char *outfile) {
    Cmd cmd = {0};
    cmd_append(&cmd, cc, "-shared");
    cmd_append(&cmd, BUILDDIR"tty.o", BUILDDIR"misc.o", BUILDDIR"play.o", BUILDDIR"miniaudio.o", BUILDDIR"date.o", BUILDDIR"conf.o", BUILDDIR"dirtraverse.o");
    #if TARGET == T_MINGW || TARGET == T_WIN32
        cmd_append(&cmd, BUILDDIR"win32.o");
    #endif
    #if TARGET == T_FREEBSD
        cmd_append(&cmd, "-L/usr/local/lib");
    #endif

    #if defined(BUILD_DBUS) && TARGET == T_LINUX
        cmd_append(&cmd, BUILDDIR"dbus.o");
    #endif
    #ifdef BUILD_ASAN
        cmd_append(&cmd, "-fsanitize=address");
    #endif

    cmd_append(&cmd, "-o", outfile);

    #if TARGET == T_LINUX || TARGET == T_FREEBSD
        cmd_append(&cmd, "-lpthread", "-lm");
        cmd_append(&cmd, "-lreadline");

        #ifdef BUILD_MAGIC
            cmd_append(&cmd, "-lmagic");
        #endif

        #ifdef BUILD_DBUS
            cmd_append(&cmd, "-lsystemd");
        #endif 
    #elif TARGET == T_MINGW
        cmd_append(&cmd, "-lpthread", "-lwinmm");
        cmd_append(&cmd, "-lreadline");

        #ifdef BUILD_MAGIC
            cmd_append(&cmd, "-lmagic");
        #endif

        #ifdef BUILD_DBUS
            cmd_append(&cmd, "-lsystemd");
        #endif 
    #elif TARGET == T_WIN32
        NOB_TODO("Implement msvc");
    #endif

    return cmd_run(&cmd);
}

int main(int argc, char **argv) {
    NOB_GO_REBUILD_URSELF(argc, argv);

    bool *help = flag_bool("-help", false, "Print this message and exit.");
    bool *clean = flag_bool("-clean", false, "Clean the source tree.");
    bool *install = flag_bool("-install", false, "Install the program.");
    bool *run = flag_bool("-run", false, "Build & run the program.");
    bool *install_sys = flag_bool("-install-system", false, "Install the program globally (eg. /usr/bin on linux).");

    char **cc_command = flag_str("-cc", CC, "What C Compiler to use.");

    char **destdir = flag_str("-destdir", "/", "Where to install the program.");
    char **prefix = flag_str("-prefix", "usr/", "Prefix for the system program directory.");
    char **bindir = flag_str("-bindir", "bin/", "System program directory.");
    Flag_List cflags = {0};
    flag_list_append(const char *, &cflags, "-Wall");
    #if TARGET != T_FREEBSD
        flag_list_append(const char *, &cflags, "-Werror");
    #else 
        flag_list_append(const char *, &cflags, "-I/usr/local/include");
    #endif
    #ifdef BUILD_ASAN
        flag_list_append(const char *, &cflags, "-fsanitize=address");
    #endif
    flag_list_append(const char *, &cflags, "-Wextra");
    flag_list_append(const char *, &cflags, "-fPIC");
    flag_list_append(const char *, &cflags, "-c");
    flag_list_var(&cflags, "-cflags", "Additional Flags passed to the C Compiler");

    if (!flag_parse(argc, argv))
    {
        usage(stderr);
        flag_print_error(stderr);
        exit(1);
    }

    if (*help)
    {
        usage(stdout);
        exit(0);
    }

    if (*clean) {
        if (DOCKER_ENV != NO_ENV) {
            Cmd docker_cmd = {0};
            cmd_append(&docker_cmd, "docker", "rm", "--force", "dplay-gcc-debian-x64");
            cmd_run(&docker_cmd);
            cmd_append(&docker_cmd, "docker", "rm", "--force", "dplay-gcc-archlinux-x64");
            cmd_run(&docker_cmd);
            cmd_append(&docker_cmd, "docker", "rm", "--force", "dplay-gcc-fedora-x64");
            cmd_run(&docker_cmd);
            cmd_append(&docker_cmd, "docker", "rm", "--force", "dplay-gcc-alpine-x64");
            cmd_run(&docker_cmd);
            cmd_append(&docker_cmd, "docker", "rm", "--force", "dplay-clang-debian-x64");
            cmd_run(&docker_cmd);
            cmd_append(&docker_cmd, "docker", "rm", "--force", "dplay-mingw-fedora-x64");
            cmd_run(&docker_cmd);
            cmd_append(&docker_cmd, "docker", "rm", "--force", "dplay-msvc-fedora-x64");
            cmd_run(&docker_cmd);
            cmd_append(&docker_cmd, "rm", "-rf", BUILDDIR"docker_out");
            cmd_run(&docker_cmd);
        }
        delete_file(BUILDDIR"dplay.o");
        delete_file(BUILDDIR"miniaudio.o");
        delete_file(BUILDDIR"misc.o");
        delete_file(BUILDDIR"misc_nomagic.o");
        delete_file(BUILDDIR"tty.o");
        delete_file(BUILDDIR"play.o");
        delete_file(BUILDDIR"tinyfiledialogs.o");
        delete_file(BUILDDIR"win32.o");
        delete_file(BUILDDIR"date.o");
        delete_file(BUILDDIR"conf.o");
        delete_file(BUILDDIR"dirtraverse.o");
        delete_file(BUILDDIR"dbus.o");
        delete_file(BUILDDIR"raylib.o");
        delete_file(BUILDDIR"gtk.o");
        delete_file(BUILDDIR"tui.o");
        delete_file(BUILDDIR);
        delete_file("dplay");
        delete_file("dplay.exe");
        delete_file("dplay-tty.so");
        delete_file("dplay-raylib.so");
        delete_file("dplay-gtk.so");
        delete_file("dplay-tui.so");
        delete_file("dplay-tty.dll");
        delete_file("dplay-raylib.dll");
        delete_file("dplay-gtk.dll");
        delete_file("dplay-tui.dll");
        delete_file("libpdcurses.dll");
        delete_file("libreadline8.dll");
        delete_file("libssp-0.dll");
        delete_file("libwinpthread-1.dll");
        return 0;
    }

    if (*install) {
        #if TARGET == T_MINGW || TARGET == T_WIN32
            char *exename = "dplay.exe";
        #else
            char *exename = "dplay";
        #endif
        #if TARGET == T_WIN32
            NOB_TODO("Install not yet supported for msvc");
        #endif
        #if TARGET == T_MINGW
            NOB_TODO("Install not yet supported for mingw");
        #endif
        if (file_exists(exename) != 1) {
            nob_log(NOB_ERROR, "Error: Binary %s doesnt exist!", exename);
            return 1;
        }
        if (!*install_sys) {
            #if TARGET == T_LINUX || TARGET == T_FREEBSD
                char *home = getenv("HOME");
                assert(home != NULL);
                if (file_exists(temp_sprintf("%s/.local/bin", home))) {
                    Cmd cmd = {0};
                    if (!file_exists(temp_sprintf("%s/.config/dplay/dplay.conf", home))) {
                        cmd_append(&cmd, "install", "-Dm", "644", "example/dplay.conf", temp_sprintf("%s/.config/dplay", home));
                        if (!cmd_run(&cmd)) return 1;
                    }
                    cmd_append(&cmd, "mkdir", "-p", temp_sprintf("%s/.local/share/dplay", home));
                    if (!cmd_run(&cmd)) return 1;
                    cmd_append(&cmd, "install", "-Dm755",temp_sprintf("./%s", exename), temp_sprintf("%s/.local/bin", home));
                    if (!cmd_run(&cmd)) return 1;
                    #ifdef BUILD_TTY
                        cmd_append(&cmd, "install", "-Dm644","./dplay-tty.so", temp_sprintf("%s/.local/bin", home));
                        if (!cmd_run(&cmd)) return 1;
                    #endif

                    #ifdef BUILD_RAYLIB
                        cmd_append(&cmd, "install", "-Dm644","./dplay-raylib.so", temp_sprintf("%s/.local/bin", home));
                        if (!cmd_run(&cmd)) return 1;
                    #endif

                    #ifdef BUILD_GTK
                        cmd_append(&cmd,"install", "-Dm644","./dplay-gtk.so", temp_sprintf("%s/.local/bin", home));
                        if (!cmd_run(&cmd)) return 1;
                    #endif

                    #ifdef BUILD_TUI
                        cmd_append(&cmd, "install", "-Dm644","./dplay-tui.so", temp_sprintf("%s/.local/bin", home));
                        if (!cmd_run(&cmd)) return 1;
                    #endif
                } else {
                    Cmd cmd = {0};
                    cmd_append(&cmd, "install", "-Dm644", "example/dplay.conf", temp_sprintf("%s/.dplay/conf", home));
                    if (!cmd_run(&cmd)) return 1;
                    cmd_append(&cmd, "mkdir", "-p", temp_sprintf("%s/.dplay/data", home));
                    if (!cmd_run(&cmd)) return 1;
                    cmd_append(&cmd,"install", "-Dm755",temp_sprintf("./%s", exename), temp_sprintf("%s/.dplay/bin", home));
                    if (!cmd_run(&cmd)) return 1;

                    #ifdef BUILD_TTY
                        cmd_append(&cmd,"install", "-Dm644","./dplay-tty.so", temp_sprintf("%s/.dplay/bin", home));
                        if (!cmd_run(&cmd)) return 1;
                    #endif

                    #ifdef BUILD_RAYLIB
                        cmd_append(&cmd,"install", "-Dm644","./dplay-raylib.so", temp_sprintf("%s/.dplay/bin", home));
                        if (!cmd_run(&cmd)) return 1;
                    #endif

                    #ifdef BUILD_GTK
                        cmd_append(&cmd,"install", "-Dm644","./dplay-gtk.so", temp_sprintf("%s/.dplay/bin", home));
                        if (!cmd_run(&cmd)) return 1;
                    #endif

                    #ifdef BUILD_TUI
                        cmd_append(&cmd,"install", "-Dm644","./dplay-tui.so", temp_sprintf("%s/.dplay/bin", home));
                        if (!cmd_run(&cmd)) return 1;
                    #endif

                    nob_log(NOB_INFO, "To use dplay, add '%s/.dplay/bin' to your path!", home);
                }
            #endif
        } else {
            NOB_TODO("install globally");
        }
        return 0;
    }

    if (!nob_mkdir_if_not_exists(BUILDDIR)) return 1;
    Cmd docker_cmd = {0};
    if (DOCKER_ENV != NO_ENV) {
        if (!nob_mkdir_if_not_exists(BUILDDIR"docker_out")) return 1;
    }
    switch (DOCKER_ENV) {
        case GCC_DEBIAN_X64: {
            cmd_append(&docker_cmd, "docker", "rm", "--force", "dplay-gcc-debian-x64");
            cmd_run(&docker_cmd);
            if (!nob_mkdir_if_not_exists(BUILDDIR"docker_out/gcc-debian-x64")) return 1;
            cmd_append(&docker_cmd, "docker", "build", "-t", "delfi-ch/dplay-gcc-debian-x64:latest", "-f", "./docker/Dockerfile.GCC_DEBIAN_X64", ".");
            if (!cmd_run(&docker_cmd)) return 1;
            cmd_append(&docker_cmd, "docker", "run", "-it", "--name", "dplay-gcc-debian-x64", "delfi-ch/dplay-gcc-debian-x64:latest");
            if (!cmd_run(&docker_cmd)) return 1;
            cmd_append(&docker_cmd, "docker", "cp", "dplay-gcc-debian-x64:/dplay/output.tar.gz", BUILDDIR"docker_out/gcc-debian-x64");
            if (!cmd_run(&docker_cmd)) return 1;
            cmd_append(&docker_cmd, "docker", "rm", "--force", "dplay-gcc-debian-x64");
            if (!cmd_run(&docker_cmd)) return 1;
            return 0;
            break;
        };
        case GCC_ARCHLINUX_X64: {
            cmd_append(&docker_cmd, "docker", "rm", "--force", "dplay-gcc-archlinux-x64");
            cmd_run(&docker_cmd);
            if (!nob_mkdir_if_not_exists(BUILDDIR"docker_out/gcc-archlinux-x64")) return 1;
            cmd_append(&docker_cmd, "docker", "build", "-t", "delfi-ch/dplay-gcc-archlinux-x64:latest", "-f", "./docker/Dockerfile.GCC_ARCHLINUX_X64", ".");
            if (!cmd_run(&docker_cmd)) return 1;
            cmd_append(&docker_cmd, "docker", "run", "-it", "--name", "dplay-gcc-archlinux-x64", "delfi-ch/dplay-gcc-archlinux-x64:latest");
            if (!cmd_run(&docker_cmd)) return 1;
            cmd_append(&docker_cmd, "docker", "cp", "dplay-gcc-archlinux-x64:/dplay/output.tar.gz", BUILDDIR"docker_out/gcc-archlinux-x64");
            if (!cmd_run(&docker_cmd)) return 1;
            cmd_append(&docker_cmd, "docker", "rm", "--force", "dplay-gcc-archlinux-x64");
            if (!cmd_run(&docker_cmd)) return 1;
            return 0;
            break; 
        };
        case GCC_FEDORA_X64: {
            cmd_append(&docker_cmd, "docker", "rm", "--force", "dplay-gcc-fedora-x64");
            cmd_run(&docker_cmd);
            if (!nob_mkdir_if_not_exists(BUILDDIR"docker_out/gcc-fedora-x64")) return 1;
            cmd_append(&docker_cmd, "docker", "build", "-t", "delfi-ch/dplay-gcc-fedora-x64:latest", "-f", "./docker/Dockerfile.GCC_FEDORA_X64", ".");
            if (!cmd_run(&docker_cmd)) return 1; 
            cmd_append(&docker_cmd, "docker", "run", "-it", "--name", "dplay-gcc-fedora-x64", "delfi-ch/dplay-gcc-fedora-x64:latest");
            if (!cmd_run(&docker_cmd)) return 1;
            cmd_append(&docker_cmd, "docker", "cp", "dplay-gcc-fedora-x64:/dplay/output.tar.gz", BUILDDIR"docker_out/gcc-fedora-x64");
            if (!cmd_run(&docker_cmd)) return 1;
            cmd_append(&docker_cmd, "docker", "rm", "--force", "dplay-gcc-fedora-x64");
            cmd_run(&docker_cmd);
            return 0;
            break; 
        };
        case GCC_ALPINE_X64: {
            cmd_append(&docker_cmd, "docker", "rm", "--force", "dplay-gcc-alpine-x64");
            cmd_run(&docker_cmd);
            if (!nob_mkdir_if_not_exists(BUILDDIR"docker_out/gcc-alpine-x64")) return 1;
            cmd_append(&docker_cmd, "docker", "build", "-t", "delfi-ch/dplay-gcc-alpine-x64:latest", "-f", "./docker/Dockerfile.GCC_ALPINE_X64", ".");
            if (!cmd_run(&docker_cmd)) return 1;
            cmd_append(&docker_cmd, "docker", "run", "-it", "--name", "dplay-gcc-alpine-x64", "delfi-ch/dplay-gcc-alpine-x64:latest");
            if (!cmd_run(&docker_cmd)) return 1;
            cmd_append(&docker_cmd, "docker", "cp", "dplay-gcc-alpine-x64:/dplay/output.tar.gz", BUILDDIR"docker_out/gcc-alpine-x64");
            if (!cmd_run(&docker_cmd)) return 1;
            cmd_append(&docker_cmd, "docker", "rm", "--force", "dplay-gcc-alpine-x64");
            if (!cmd_run(&docker_cmd)) return 1;
            return 0;
            break;
        };
        case CLANG_DEBIAN_X64: {
            cmd_append(&docker_cmd, "docker", "rm", "--force", "dplay-clang-debian-x64");
            cmd_run(&docker_cmd);
            if (!nob_mkdir_if_not_exists(BUILDDIR"docker_out/clang-debian-x64")) return 1;
            cmd_append(&docker_cmd, "docker", "build", "-t", "delfi-ch/dplay-clang-debian-x64:latest", "-f", "./docker/Dockerfile.CLANG_DEBIAN_X64", ".");
            if (!cmd_run(&docker_cmd)) return 1;
            cmd_append(&docker_cmd, "docker", "run", "-it", "--name", "dplay-clang-debian-x64", "delfi-ch/dplay-clang-debian-x64:latest");
            if (!cmd_run(&docker_cmd)) return 1;
            cmd_append(&docker_cmd, "docker", "cp", "dplay-clang-debian-x64:/dplay/output.tar.gz", BUILDDIR"docker_out/clang-debian-x64");
            if (!cmd_run(&docker_cmd)) return 1;
            cmd_append(&docker_cmd, "docker", "rm", "--force", "dplay-clang-debian-x64");
            if (!cmd_run(&docker_cmd)) return 1;
            return 0;
            break;
        };
        case MINGW_FEDORA_X64: {
            cmd_append(&docker_cmd, "docker", "rm", "--force", "dplay-mingw-fedora-x64");
            cmd_run(&docker_cmd);
            if (!nob_mkdir_if_not_exists(BUILDDIR"docker_out/mingw-fedora-x64")) return 1;
            cmd_append(&docker_cmd, "docker", "build", "-t", "delfi-ch/dplay-mingw-fedora-x64:latest", "-f", "./docker/Dockerfile.MINGW_FEDORA_X64", ".");
            if (!cmd_run(&docker_cmd)) return 1;  
            cmd_append(&docker_cmd, "docker", "run", "-it", "--name", "dplay-mingw-fedora-x64", "delfi-ch/dplay-mingw-fedora-x64:latest");
            if (!cmd_run(&docker_cmd)) return 1;
            cmd_append(&docker_cmd, "docker", "cp", "dplay-mingw-fedora-x64:/dplay/output.tar.gz", BUILDDIR"docker_out/mingw-fedora-x64");
            if (!cmd_run(&docker_cmd)) return 1;
            cmd_append(&docker_cmd, "docker", "rm", "--force", "dplay-mingw-fedora-x64");
            cmd_run(&docker_cmd);
            return 0;
            break;
        };
        case MSVC_FEDORA_X64: {
            /*
            cmd_append(&docker_cmd, "docker", "build", "-t", "delfi-ch/dplay-msvc-fedora-x64:latest", "-f", "./docker/Dockerfile.MSVC_FEDORA_X64", ".");
            if (!cmd_run(&docker_cmd)) return 1;  
            cmd_append(&docker_cmd, "docker", "run", "-it", "--name", "dplay-msvc-fedora-x64", "delfi-ch/dplay-msvc-fedora-x64:latest");
            if (!cmd_run(&docker_cmd)) return 1;
            return 0;
            */
            break;
        };
        default: {
            break;
        }
    }

    Cmd cmd = {0};
    #if defined BUILD_BUNLDE && TARGET == T_LINUX
       cmd_append(&cmd, "cc", "-o", "bundle", "bundle.c", "-lm","-lX11", "-l:libraylib.a", "-L./thirdparty/raylib-6.2_linux_amd64/lib");
       if(!cmd_run(&cmd)) return 1;
       cmd_append(&cmd, "./bundle");
       if(!cmd_run(&cmd)) return 1;
    #endif
    Flag_List tmp_cflags7 = {0};

    for (int i = 0; i < cflags.count; ++i) {
        flag_list_append(const char*, &tmp_cflags7, cflags.items[i]);
    }
    flag_list_append(const char *, &tmp_cflags7, "-DTEMP_DISABLE_MAGIC");
    if (!build_file(SRCDIR"misc.c", BUILDDIR"misc_nomagic.o", *cc_command, &tmp_cflags7)) return 1;
    if (!build_file(SRCDIR"misc.c", BUILDDIR"misc.o", *cc_command, &cflags)) return 1;
    if (!build_file(SRCDIR"play.c", BUILDDIR"play.o", *cc_command, &cflags)) return 1;
    if (!build_file(SRCDIR"dplay.c", BUILDDIR"dplay.o", *cc_command, &cflags)) return 1;
    if (!build_file(SRCDIR"conf.c", BUILDDIR"conf.o", *cc_command, &cflags)) return 1;
    if (!build_file(SRCDIR"dirtraverse.c", BUILDDIR"dirtraverse.o", *cc_command, &cflags)) return 1;
    #if TARGET == T_MINGW || TARGET == T_WIN32
        if (!build_file(SRCDIR"win32.c", BUILDDIR"win32.o", *cc_command, &cflags)) return 1;
    #endif
    #ifdef BUILD_DBUS   
        Flag_List tmp_cflags4 = {0};

        for (int i = 0; i < cflags.count; ++i) {
            flag_list_append(const char*, &tmp_cflags4, cflags.items[i]);
        }
        flag_list_append(const char *, &tmp_cflags4, "-Wno-unused-parameter");
        if (!build_file(SRCDIR"dbus.c", BUILDDIR"dbus.o", *cc_command, &tmp_cflags4)) return 1;
    #endif
    Flag_List tmp_cflags = {0};

    for (int i = 0; i < cflags.count; ++i) {
        flag_list_append(const char*, &tmp_cflags, cflags.items[i]);
    }
    flag_list_append(const char *, &tmp_cflags, "-x");
    flag_list_append(const char *, &tmp_cflags, "c");
    flag_list_append(const char *, &tmp_cflags, "-DMINIAUDIO_IMPLEMENTATION");
    if (!build_file(THIRDPARTYDIR"miniaudio.h", BUILDDIR"miniaudio.o", *cc_command, &tmp_cflags)) return 1;

    Flag_List tmp_cflags3 = {0};

    for (int i = 0; i < cflags.count; ++i) {
        flag_list_append(const char*, &tmp_cflags3, cflags.items[i]);
    }
    flag_list_append(const char *, &tmp_cflags3, "-x");
    flag_list_append(const char *, &tmp_cflags3, "c");
    flag_list_append(const char *, &tmp_cflags3, "-DDATE_IMPLEMENTATION");
    if (!build_file(THIRDPARTYDIR"date.h", BUILDDIR"date.o", *cc_command, &tmp_cflags3)) return 1;

    #ifdef BUILD_RAYLIB
        if (!build_file(SRCDIR"gui/raylib/main.c", BUILDDIR"raylib.o", *cc_command, &cflags)) return 1;
        #if TARGET == T_MINGW || TARGET == T_WIN32
            Flag_List tmp_cflags2 = {0};

            for (int i = 0; i < cflags.count; ++i) {
                flag_list_append(const char*, &tmp_cflags2, cflags.items[i]);
            }
            flag_list_append(const char *, &tmp_cflags2, "-Wno-cast-function-type");
            if (!build_file(THIRDPARTYDIR"tinyfiledialogs/tinyfiledialogs.c", BUILDDIR"tinyfiledialogs.o", *cc_command, &tmp_cflags2)) return 1;
        #else 
            if (!build_file(THIRDPARTYDIR"tinyfiledialogs/tinyfiledialogs.c", BUILDDIR"tinyfiledialogs.o", *cc_command, &cflags)) return 1;
        #endif
    #endif
    #ifdef BUILD_TTY
        if (!build_file(SRCDIR"tty/main.c", BUILDDIR"tty.o", *cc_command, &cflags)) return 1;
    #endif

    #ifdef BUILD_GTK
        #if TARGET == T_LINUX || TARGET == T_FREEBSD

            Flag_List tmp_cflags5 = {0};
            for (int i = 0; i < cflags.count; ++i) {
                flag_list_append(const char*, &tmp_cflags5, cflags.items[i]);
            }
            flag_list_append(const char *, &tmp_cflags5, "-Wno-unused-parameter");
            Cmd gtk_cmd = {0};
            String_Builder sb = {0};
            sb_append_cstr(&sb, temp_sprintf("%s ", *cc_command));
            for (size_t i = 0; i < tmp_cflags5.count; ++i)
            {
                sb_append_cstr(&sb, temp_sprintf("%s ", tmp_cflags5.items[i]));
            }
            FILE *pkgconf = popen("pkg-config --cflags gtk4", "r");
            char buf[1024] = {0};
            while (fgets(buf, sizeof(buf), pkgconf) != NULL) {
                if (buf[strlen(buf) -1] == '\n') {
                    buf[strlen(buf) -1] = '\0';
                }
                sb_append_cstr(&sb, temp_sprintf("%s ", buf));
            }
            pclose(pkgconf);
            sb_append_cstr(&sb, SRCDIR"gui/gtk/main.c ");
            sb_append_cstr(&sb, "-o "BUILDDIR"gtk.o");
            sb_append_null(&sb);
            cmd_append(&gtk_cmd, "sh", "-c", temp_sprintf("%s", sb.items));
            if(!cmd_run(&gtk_cmd, .async = &procs)) return 1;
        #elif TARGET == T_MINGW
            Flag_List tmp_cflags5 = {0};
            for (int i = 0; i < cflags.count; ++i) {
                flag_list_append(const char*, &tmp_cflags5, cflags.items[i]);
            }
            flag_list_append(const char *, &tmp_cflags5, "-Wno-unused-parameter");
            Cmd gtk_cmd = {0};
            String_Builder sb = {0};
            sb_append_cstr(&sb, temp_sprintf("%s ", *cc_command));
            for (size_t i = 0; i < tmp_cflags5.count; ++i)
            {
                sb_append_cstr(&sb, temp_sprintf("%s ", tmp_cflags5.items[i]));
            }
            FILE *pkgconf = popen("x86_64-w64-mingw32-pkg-config --cflags gtk4", "r");
            char buf[1024] = {0};
            while (fgets(buf, sizeof(buf), pkgconf) != NULL) {
                if (buf[strlen(buf) -1] == '\n') {
                    buf[strlen(buf) -1] = '\0';
                }
                sb_append_cstr(&sb, temp_sprintf("%s ", buf));
            }
            pclose(pkgconf);
            sb_append_cstr(&sb, SRCDIR"gui/gtk/main.c ");
            sb_append_cstr(&sb, "-o "BUILDDIR"gtk.o");
            sb_append_null(&sb);
            cmd_append(&gtk_cmd, "sh", "-c", temp_sprintf("%s", sb.items));
            if(!cmd_run(&gtk_cmd, .async = &procs)) return 1;
        #else
        
        #endif

    #endif

    #ifdef BUILD_TUI
        if (!build_file(SRCDIR"tui/main.c", BUILDDIR"tui.o", *cc_command, &cflags)) return 1;
    #endif

    if (!procs_flush(&procs))
        return 1;

    #if TARGET == T_MINGW || TARGET == T_WIN32
        if (!link_main(*cc_command, "dplay.exe")) return 1;
        #ifdef BUILD_GTK
            if (!link_gtk(*cc_command, "dplay-gtk.dll")) return 1;
        #endif
        #ifdef BUILD_RAYLIB
            if (!link_raylib(*cc_command, "dplay-raylib.dll")) return 1;
        #endif
        #ifdef BUILD_TUI
            if (!link_tui(*cc_command, "dplay-tui.dll")) return 1;
        #endif
        #ifdef BUILD_TTY
            if (!link_tty(*cc_command, "dplay-tty.dll")) return 1;
        #endif
    #else
        if (!link_main(*cc_command, "dplay")) return 1;
        #ifdef BUILD_GTK
            if (!link_gtk(*cc_command, "dplay-gtk.so")) return 1;
        #endif
        #ifdef BUILD_RAYLIB
            if (!link_raylib(*cc_command, "dplay-raylib.so")) return 1;
        #endif
        #ifdef BUILD_TUI
            if (!link_tui(*cc_command, "dplay-tui.so")) return 1;
        #endif
        #ifdef BUILD_TTY
            if (!link_tty(*cc_command, "dplay-tty.so")) return 1;
        #endif
    #endif


    if (*run) {
        #if TARGET == T_MINGW
            if (!copy_file("/usr/x86_64-w64-mingw32/bin/libwinpthread-1.dll", "libwinpthread-1.dll")) return 1;
            if (!copy_file("/usr/x86_64-w64-mingw32/bin/libreadline8.dll", "libreadline8.dll")) return 1;
            if (!copy_file("/usr/x86_64-w64-mingw32/bin/libssp-0.dll", "libssp-0.dll")) return 1;
            if (!copy_file("/usr/x86_64-w64-mingw32/bin/libpdcurses.dll", "libpdcurses.dll")) return 1;
            cmd_append(&cmd, "wine", "dplay.exe", "--config", "./example/test.conf");
        #elif defined _WIN32
            cmd_append(&cmd, "./dplay.exe", "--config", ".\\example\\test.conf");
        #else
            cmd_append(&cmd, "./dplay", "--config", "./example/test.conf");
        #endif
        if (!cmd_run(&cmd)) return 1;
    }
    return 0;
}