# Quake 2 Chosen, web version (CMAKE_PROJECT_INCLUDE for quake2/ and quake2-3zb2/ under emcmake):
# the game and the renderer stay separate libraries, built as WebAssembly side modules (.so) that the
# main module dlopen()s like on the desktop. SDL2 is Emscripten's.
set_property(GLOBAL PROPERTY TARGET_SUPPORTS_SHARED_LIBS TRUE)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_SHARED_LIBRARY_SUFFIX ".so")
set(CMAKE_SHARED_MODULE_SUFFIX ".so")
add_compile_options(-fPIC -sUSE_SDL=2)
set(CMAKE_SHARED_LINKER_FLAGS "${CMAKE_SHARED_LINKER_FLAGS} -sSIDE_MODULE=1")
set(CMAKE_MODULE_LINKER_FLAGS "${CMAKE_MODULE_LINKER_FLAGS} -sSIDE_MODULE=1")
