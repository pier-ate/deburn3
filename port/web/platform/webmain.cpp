// deburn3 web build: the program's entry. The game's main (src/assets/assets_001.cpp) is compiled with -fapple-kext
// (tools/webbuild.py: no devirtualised calls), which treats the code as freestanding, so `int main()` is an ordinary
// C++ function there (_Z4mainv); the entry point Emscripten calls (main(argc, argv), named __main_argc_argv in a
// hosted build) forwards to it.
int GameMain() __asm__("_Z4mainv");

extern "C" __attribute__((visibility("default"), used)) int __main_argc_argv(int, char **)
{
    return GameMain();
}
