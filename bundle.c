#include "thirdparty/raylib-6.2_linux_amd64/include/raylib.h"
#include <string.h>
#define NOB_IMPLEMENTATION
#include "thirdparty/nob.h"
#include "src/config.h"

int main(int argc, char **argv) {
    InitWindow(0, 0, "Bundler");
    Font f = LoadFont("res/fonts/Alegreya-Regular.ttf");
    if (!ExportFontAsCode(f, BUILDDIR"Alegreya_Regular.c")) return 1;
    CloseWindow();
    nob_delete_file(SRCDIR"bundle.h");
    String_Builder sb = {0};
    nob_sb_append_cstr(&sb, ""
    "#ifndef DPLAY_BUNDLE_H_\n"
    "#define DPLAY_BUNDLE_H_\n"
    "\n"
    );
    nob_read_entire_file(BUILDDIR"Alegreya_Regular.c", &sb);
    nob_sb_append_cstr(&sb, "#endif\n");
    nob_sb_append_null(&sb);
    nob_write_entire_file(SRCDIR"bundle.h", sb.items, strlen(sb.items));
    return 0;
}
