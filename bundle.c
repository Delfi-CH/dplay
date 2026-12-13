#include "thirdparty/raylib-6.2_linux_amd64/include/raylib.h"
#define NOB_IMPLEMENTATION
#include "thirdparty/nob.h"
#include "src/config.h"

int main(int argc, char **argv) {
    InitWindow(0, 0, "Bundler");
    Font f = LoadFont("res/fonts/Alegreya-Regular.ttf");
    if (!ExportFontAsCode(f, BUILDDIR"Alegreya_Regular.c")) return 1;
    CloseWindow();
    return 0;
}
