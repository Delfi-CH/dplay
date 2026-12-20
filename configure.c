#include <stdbool.h>
#include <string.h>
#define FLAG_IMPLEMENTATION
#include "thirdparty/flag.h"
#define NOB_IMPLEMENTATION
#include "thirdparty/nob.h"

#define print(...) nob_log(NOB_INFO, __VA_ARGS__)

void usage(FILE *stream)
{
    fprintf(stream, "Usage: ./configure [OPTIONS] [--] [ARGS]\n");
    fprintf(stream, "OPTIONS:\n");
    flag_print_options(stream);
}

enum compilers {
    GCC,
    CC,
    CLANG,
    MINGW_GCC,
    MSVC,
    OTHER
};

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

enum docker_env strtodockerenv(const char *str) {
    if (strcasecmp("GCC_DEBIAN_X64", str) == 0) {
        return GCC_DEBIAN_X64;
    } else if (strcasecmp("GCC_ARCHLINUX_X64", str) == 0) {
        return GCC_ARCHLINUX_X64;
    } else if (strcasecmp("GCC_FEDORA_X64", str) == 0) {
        return GCC_FEDORA_X64;
    } else if (strcasecmp("GCC_ALPINE_X64", str) == 0) {
        return GCC_ALPINE_X64;
    } else if (strcasecmp("CLANG_DEBIAN_X64", str) == 0) {
        return CLANG_DEBIAN_X64;
    } else if (strcasecmp("MINGW_FEDORA_X64", str) == 0) {
        return MINGW_FEDORA_X64;
    } else if (strcasecmp("MSVC_FEDORA_X64", str) == 0) {
        return MSVC_FEDORA_X64;
    }
    return NO_ENV;
}

char *dockerenvtostr(enum docker_env e) {
    switch (e)
    {
    case GCC_DEBIAN_X64: return "GCC_DEBIAN_X64";
    case GCC_ARCHLINUX_X64: return "GCC_ARCHLINUX_X64";
    case GCC_FEDORA_X64: return "GCC_FEDORA_X64";
    case GCC_ALPINE_X64: return "GCC_ALPINE_X64";
    case CLANG_DEBIAN_X64: return "CLANG_DEBIAN_X64";
    case MINGW_FEDORA_X64: return "MINGW_FEDORA_X64";
    case MSVC_FEDORA_X64: return "MSVC_FEDORA_X64";
    default:
        return "No enviroment";
    }
}

enum compilers strtocompiler(const char *str) {
    if (strcasecmp("gcc", str) == 0) {
        return GCC;
    } else if (strcasecmp("clang", str) == 0) {
        return CLANG;
    } else if (strcasecmp("mingw", str) == 0) {
        return MINGW_GCC;
    } else if (strcasecmp("mingw-gcc", str) == 0) {
        return MINGW_GCC;
    } else if (strcasecmp("msvc", str) == 0) {
        return MSVC;
    } else if (strcasecmp("cl", str) == 0) {
        return MSVC;
    } else if (strcasecmp("cc", str) == 0) {
        return CC;
    }
    return OTHER;
}

char *compilertostr(enum compilers c) {
    switch (c)
    {
    case CC:
        return "cc";
    case MINGW_GCC:
    case GCC:
        return "gcc";
    case CLANG:
        return "clang";
    case MSVC:
        return "cl";
    default:
        return "unknown";
    }
}

struct build_config {
    bool enable_raylib;
    bool enable_gtk;
    bool enable_tty;
    bool enable_tui;
    bool bundle;
    bool enable_magic;
    bool enable_dbus;
    bool enable_asan;

    char *cc_command;
    char *prefix;
    char *bin_path;
    
    bool host_is_win32;
    bool host_is_posix;
    bool target_is_win32;
    bool target_is_freebsd;
    bool target_is_linux;
    bool target_is_mingw;
    enum compilers compiler;
    enum docker_env env;

    char *build_dir;
    char *source_dir;
    char *thirdparty_dir;
    char *res_dir;
};

void print_config(struct build_config *conf) {
    print("Host enviroment: %s", conf->host_is_win32 ? "Windows NT  (win32)" : conf->host_is_posix ? "Unix-Like (Linux/BSD)": "unknown");
    print("Tool prefix: %s", conf->prefix);
    switch (conf->compiler)
    {
    case CC:
        print("Target system: Unix-Like (Linux/BSD/OSX)");
        print("Target compiler: %s%scc", conf->bin_path, conf->prefix);
        break;
    case GCC:
        print("Target system: Unix-Like (Linux/BSD/OSX)");
        print("Target compiler: %s%sgcc", conf->bin_path, conf->prefix);
        break;
    case CLANG:
        print("Target system:  Unix-Like (Linux/BSD/OSX)");
        print("Target compiler: %sclang", conf->bin_path);
        break;
    case MSVC: 
        print("Target system: Windows NT (win32)");
        print("Target compiler: cl (MSVC)");
        break;
    case MINGW_GCC:
        print("Target system: Windows NT (win32)");
        print("Target compiler: %sgcc (mingw gcc)", conf->bin_path);
        break;
    default:
        print("Target system: unknown");
        print("Target compiler: unknown");
        break;
    }
    print("Building raylib gui: %s", conf->enable_raylib ? "\033[32mYes\033[0m": "\033[31mNo\033[0m");
    print("Building gtk gui: %s", conf->enable_gtk ? "\033[32mYes\033[0m": "\033[31mNo\033[0m");
    print("Building TTY terminal interface: %s", conf->enable_tty ? "\033[32mYes\033[0m": "\033[31mNo\033[0m");
    print("Building TUI terminal interface: %s", conf->enable_tui ? "\033[32mYes\033[0m": "\033[31mNo\033[0m");
    print("Building with libmagic support: %s", conf->enable_magic ? "\033[32mYes\033[0m": "\033[31mNo\033[0m");
    print("Building with sdbus support: %s", conf->enable_dbus ? "\033[32mYes\033[0m": "\033[31mNo\033[0m");
    print("Bundling app: %s", conf->bundle ? "\033[32mYes\033[0m": "\033[31mNo\033[0m");
    print("Building inside docker enviroment: %s", conf->env == NO_ENV ? "\033[31mNo\033[0m" : temp_sprintf("\033[32m%s\033[0m", dockerenvtostr(conf->env)));
    print("Source directory: %s", conf->source_dir);
    print("Build directory: %s", conf->build_dir);
    print("Thirdparty directory: %s", conf->thirdparty_dir);
    print("Resources directory: %s", conf->res_dir);
}

bool write_config(struct build_config *conf, bool force) {
    if (force) {
        delete_file(temp_sprintf("%sconfig.h", conf->source_dir));
    }
    if (file_exists(temp_sprintf("%sconfig.h", conf->source_dir)) == 1) {
        print("Config already exists at %sconfig.h!", conf->source_dir);
        print("======================================================================");
        print("Edit %sconfig.h to configure the build, then recompile and run nob to build the project", conf->source_dir);
        print("'cc nob.c -o nob && ./nob'");
        print("======================================================================");
        return true;
    }
    String_Builder sb = {0};
    sb_append_cstr(&sb, "#ifndef DPLAY_CONFIG_H_\n");
    sb_append_cstr(&sb, "#define DPLAY_CONFIG_H_\n");
    sb_append_cstr(&sb, "\n");
    if (conf->enable_raylib) {
        sb_append_cstr(&sb, "#define BUILD_RAYLIB\n");
    }
    if (conf->enable_tty) {
        sb_append_cstr(&sb, "#define BUILD_TTY\n");
    }
    if (conf->enable_tui) {
        sb_append_cstr(&sb, "#define BUILD_TUI\n");
    }
    if (conf->enable_gtk) {
        sb_append_cstr(&sb, "#define BUILD_GTK\n");
    }
    if (conf->bundle) {
        sb_append_cstr(&sb, "#define BUILD_BUNLDE\n");
    }

    if (conf->target_is_mingw || conf->target_is_win32) {
        sb_append_cstr(&sb, "#define DISABLE_SYS_CONF_DIR\n");
    }

    if (conf->enable_magic) {
        sb_append_cstr(&sb, "#define BUILD_MAGIC\n");
    }

    if (conf->enable_dbus) {
        sb_append_cstr(&sb, "#define BUILD_DBUS\n");
    }
    if (conf->enable_asan) {
        sb_append_cstr(&sb, "#define BUILD_ASAN\n");
    }

    sb_append_cstr(&sb, "#define PREFIX ");
    sb_append_cstr(&sb, temp_sprintf("\"%s\"", conf->prefix));
    sb_append_cstr(&sb, "\n");

    sb_append_cstr(&sb, "#define TOOL_PATH ");
    sb_append_cstr(&sb, temp_sprintf("\"%s\"", conf->bin_path));
    sb_append_cstr(&sb, "\n");

    sb_append_cstr(&sb, "#define CC ");
    char *cc = compilertostr(conf->compiler);
    sb_append_cstr(&sb, temp_sprintf("\"%s%s%s\"", conf->bin_path, conf->prefix, cc));
    sb_append_cstr(&sb, "\n");

    sb_append_cstr(&sb, "#define TARGET ");
    if (conf->target_is_linux) {
        sb_append_cstr(&sb, "1");
    } else if (conf->target_is_freebsd) {
        sb_append_cstr(&sb, "4");
    } else if (conf->target_is_mingw) {
        sb_append_cstr(&sb, "3");
    } else if (conf->target_is_win32) {
        sb_append_cstr(&sb, "2");
    } else {
        sb_append_cstr(&sb, "1");
    }
    sb_append_cstr(&sb, "\n");

    sb_append_cstr(&sb, "#define DOCKER_ENV ");
    sb_append_cstr(&sb, temp_sprintf("%d", conf->env));
    sb_append_cstr(&sb, "\n");

    sb_append_cstr(&sb, "#define SRCDIR ");
    sb_append_cstr(&sb, temp_sprintf("\"%s\"", conf->source_dir));
    sb_append_cstr(&sb, "\n");

    sb_append_cstr(&sb, "#define THIRDPARTYDIR ");
    sb_append_cstr(&sb, temp_sprintf("\"%s\"", conf->thirdparty_dir));
    sb_append_cstr(&sb, "\n");

    sb_append_cstr(&sb, "#define BUILDDIR ");
    sb_append_cstr(&sb, temp_sprintf("\"%s\"", conf->build_dir));
    sb_append_cstr(&sb, "\n");

    sb_append_cstr(&sb, "#define RESDIR ");
    sb_append_cstr(&sb, temp_sprintf("\"%s\"", conf->res_dir));
    sb_append_cstr(&sb, "\n");
    sb_append_cstr(&sb, "#endif\n");
    if (!nob_write_entire_file(temp_sprintf("%sconfig.h", conf->source_dir), sb.items, sb.count)) return false;
    print("Wrote configuration to %sconfig.h", conf->source_dir);
    print("======================================================================");
    print("Edit %sconfig.h to configure the build, then recompile and run nob to build the project", conf->source_dir);
    print("'cc nob.c -o nob && ./nob'");
    print("======================================================================");
    return true;
}

int main(int argc, char **argv) {
    NOB_GO_REBUILD_URSELF(argc, argv);
    struct build_config conf = {0};
    conf.source_dir = "src/";
    
    bool *help = flag_bool("-help", false, "Print this message and exit.");
    bool *force = flag_bool("-force", false, "Forcefully overwrite configuration.");

    bool *enable_gui = flag_bool("-enable-raylib", true, "Build with Raylib support.");
    bool *disable_gui = flag_bool("-disable-raylib", false, "Build without Raylib support.");
    bool *enable_gtk = flag_bool("-enable-gtk", true, "Build with GTK support.");
    bool *disable_gtk = flag_bool("-disable-gtk", false, "Build without GTK support.");
    bool *enable_tui = flag_bool("-enable-tui", true, "Build with TUI support.");
    bool *disable_tui = flag_bool("-disable-tui", false, "Build without TUI support.");
    bool *enable_tty = flag_bool("-enable-tty", true, "Build with TTY support.");
    bool *disable_tty = flag_bool("-disable-tty", false, "Build without TTY support.");
    bool *enable_magic = flag_bool("-enable-magic", true, "Build with libmagic support.");
    bool *disable_magic = flag_bool("-disable-magic", false, "Build without libmagic support.");
    bool *enable_dbus = flag_bool("-enable-dbus", true, "Build with dbus (sdbus) support.");
    bool *disable_dbus = flag_bool("-disable-dbus", false, "Build without dbus (sdbus) support.");
    bool *enable_bundle = flag_bool("-enable-bundle", false, "Bundle the app.");
    bool *disable_bundle = flag_bool("-disable-bundle", false, "Dont bunlde the app.");
    bool *enable_asan = flag_bool("-enable-asan", false, "Build with asan.");
    bool *disable_asan = flag_bool("-disable-asan", false, "Dont build with asan.");
    char **target = flag_str("-target", "linux", "Specify a target platform (available values: linux, freebsd, mingw, msvc).");

    char **compiler = flag_str("-compiler-family", "cc", "Set the compiler family (available values: cc, gcc, clang, mingw-gcc, msvc, cl).");
    flag_str_var(&conf.bin_path, "-path", "", "Path to the tool binaries. Leave empty to use $PATH.");
    flag_str_var(&conf.prefix, "-prefix", "", "Prefix for the tools (e.g. x86_64-w64-mingw32-).");

    char **docker_env = flag_str("-docker", "NO_ENV", "Build in a docker enviroment (available values: NO_ENV, GCC_DEBIAN_X64, GCC_ARCHLINUX_X64, GCC_FEDORA_X64, GCC_ALPINE_X64, CLANG_DEBIAN_X64, MINGW_FEDORA_X64, MSVC_FEDORA_X64).");

    flag_str_var(&conf.build_dir, "-build-dir", "build/", "Set the build directory.");
    flag_str_var(&conf.thirdparty_dir, "-thirdparty-dir", "thirdparty/", "Set the thirdparty directory.");
    flag_str_var(&conf.res_dir, "-res-dir", "res/", "Set the resources directory.");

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

    if (*disable_gui) {
        conf.enable_raylib = false;
    } else if (*enable_gui) {
        conf.enable_raylib = true;
    }
    if (*disable_tty) {
        conf.enable_tty = false;
    } else if (*enable_tty) {
        conf.enable_tty = true;
    }
    if (*disable_bundle) {
        conf.bundle = false;
    } else if (*enable_bundle) {
        conf.bundle = true;
    }
    if (*disable_gtk) {
        conf.enable_gtk = false;
    } else if (*enable_gtk) {
        conf.enable_gtk = true;
    }
    if (*disable_tui) {
        conf.enable_tui = false;
    } else if (*enable_tui) {
        conf.enable_tui = true;
    }

    if (*disable_magic) {
        conf.enable_magic = false;
    } else if (*enable_magic) {
        conf.enable_magic = true;
    }
    if (*disable_dbus) {
        conf.enable_dbus = false;
    } else if (*enable_dbus) {
        conf.enable_dbus = true;
    }
    if (*disable_asan) {
        conf.enable_asan = false;
    } else if (*enable_asan) {
        conf.enable_asan = true;
    }

    conf.compiler = strtocompiler(*compiler);
    conf.env = strtodockerenv(*docker_env);

    #ifdef _WIN32
        conf.host_is_win32 = true;
        conf.host_is_posix = false;
    #else
        conf.host_is_win32 = false;
        conf.host_is_posix = true;
    #endif

    switch (conf.compiler) {
        case CC:
        case GCC:
        case CLANG:
            conf.target_is_win32 = false;
            conf.target_is_linux = true;
            break;
        case MSVC:
            conf.target_is_win32 = true;
            conf.target_is_linux = false;
            break;
        case MINGW_GCC:
            conf.target_is_win32 = true;
            conf.target_is_linux = false;
            conf.target_is_freebsd = false;
            conf.target_is_mingw = true;
            conf.prefix = "x86_64-w64-mingw32-";
            break;
        default:
            conf.target_is_win32 = false;
            conf.target_is_linux = true;
            break;
    }

    if (strcmp("freebsd", *target) == 0) {
        conf.target_is_freebsd = true;
        conf.target_is_linux = false;
        conf.target_is_win32 = false;
        conf.target_is_mingw = false;

        conf.enable_dbus = false;
        conf.enable_raylib = false;
        conf.enable_magic = false;
    }

    if (conf.target_is_mingw || conf.target_is_win32) {
        conf.enable_magic = false;
        conf.enable_dbus = false;
        conf.enable_tui = false;
    }

    print_config(&conf);
    if (!write_config(&conf, *force)) return 1;
    return 0;
}