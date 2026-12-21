#include "cli.h"
#include "gui.h"

int main(int argc, char* argv[]) {
    return argc > 1 ? runCommandLine(argc, argv) : runGui();
}
