// nob.c
#define NOB_IMPLEMENTATION
#include "nob.h"

int main(int argc, char **argv) {
    bool run = true;
    NOB_GO_REBUILD_URSELF(argc, argv);
    Nob_Cmd cmd = {0};
    nob_cmd_append(&cmd, "clang");
    nob_cmd_append(&cmd, "-std=c23", "-Wall", "-Wextra");
    nob_cmd_append(&cmd, "-I/opt/homebrew/include", "-I./include");
    nob_cmd_append(&cmd, "src/main.c", "src/core.c");
    nob_cmd_append(&cmd, "-L/opt/homebrew/lib");
    nob_cmd_append(&cmd, "-lSDL3");
    nob_cmd_append(&cmd, "-o", "main");
    if (!nob_cmd_run(&cmd)) return 1;
    if (run) {
        nob_cmd_append(&cmd, "./main");
        if (!nob_cmd_run(&cmd)) return 1;
    }
    return 0;
}

