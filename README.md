This project is a "firmware in your browser" simulator -- a way to run
'native_sim' Zephyr builds in a browser, compiled to WASM using the emscripten
toolchain.

This includes (will include) the zephyr-specific app project code / 
structure -- for an app that will create a simple cfb-based terminal (usable
in native_sim's framebuffer and emulated in the browser, adapted to the html5
canvas -- ain't emscripten great?)

It ALSO includes the emscripten makefile(s) to build our
native_sim-zephyr-binary for wasm deployment instead of native host platform.
