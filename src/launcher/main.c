#include <fightable/init.h>
#include <stdio.h>
#include <fraylib.h>

int main(int argc, char **argv) {
    static const char *creators[] = {
        "SergeyMC9730", "InviseDivine", "Kolyah35"
    };

    static const char *fightable_renderer = "raylib";

    printf("! Fightable\n");
    printf("! Made by ");

    unsigned int crlen = sizeof (creators) / sizeof(const char *);

    for (unsigned int i = 0; i < crlen; i++) {
        printf("%s", creators[i]);
        if ((i + 1) != crlen) {
            printf(", ");
        }
    }
    printf("\n");

    printf("! Powered by %s\n", fightable_renderer);

    printf("Loading game's renderer\n");
#ifdef TARGET_ANDROID
    // Let raylib use the native Android surface size without letterboxing.
    InitWindow(0, 0, "Fightable");
#else
    InitWindow(640, 480, "Fightable");
#endif

    struct fightable_init_data application = {};

    _fInit(argc, argv, &application);
    if (!application.draw || !application.close) {
        RlCloseWindow();
        return 1;
    }

    while (!WindowShouldClose()) {
        BeginDrawing();
        unsigned char res = application.draw();
        EndDrawing();
        if (!res) break;
    }

    application.close();

    return 0;
}
