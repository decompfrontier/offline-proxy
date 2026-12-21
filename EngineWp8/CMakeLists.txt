# EngineWp8: binary-compatible views of the Brave Frontier cocos2d-x engine
# (libcocos2d_v2.2.5_Windows_8.1.dll, Windows Phone 8 / WinRT port) and the
# CCHook that resolves its exports.

add_subdirectory(libegl)

add_library(EngineWp8 STATIC
    CCDirector.h
    CCEGLView.h
    CCHook.h
    CCHook.cpp
)

target_compile_definitions(EngineWp8 PRIVATE -D_UNICODE -D_WIN32_WINNT=0x602) # Windows 8.0+
# Consumers include the headers as <EngineWp8/...>, like <detours/detours.h>.
target_include_directories(EngineWp8 PUBLIC ${CMAKE_CURRENT_LIST_DIR}/..)
target_link_libraries(EngineWp8 PUBLIC libEGL)
