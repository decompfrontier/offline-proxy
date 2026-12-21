# Import library for the game's libEGL.dll (ANGLE). egl-registry only ships the
# headers, so the import library is built from libEGL.def, which mirrors the
# shipped DLL's export table. Linking the libEGL target lets code reference the
# EGL functions (e.g. eglSwapBuffers) directly and makes libEGL.dll a load-time
# dependency of the final module.

set(LIBEGL_DEF ${CMAKE_CURRENT_LIST_DIR}/libEGL.def)

if (MSVC)
    set(LIBEGL_IMPLIB ${CMAKE_CURRENT_BINARY_DIR}/libEGL.lib)
    # On x86, lib.exe imports name@N entries by their undecorated name.
    add_custom_command(OUTPUT ${LIBEGL_IMPLIB}
        COMMAND ${CMAKE_AR} /nologo /machine:x86 /def:${LIBEGL_DEF} /out:${LIBEGL_IMPLIB}
        DEPENDS ${LIBEGL_DEF}
        COMMENT "Generating libEGL import library (libEGL.lib)"
        VERBATIM
    )
else()
    set(LIBEGL_IMPLIB ${CMAKE_CURRENT_BINARY_DIR}/libEGL.a)
    # --kill-at: import by the undecorated name, keep _name@N as the link symbol.
    add_custom_command(OUTPUT ${LIBEGL_IMPLIB}
        COMMAND ${CMAKE_DLLTOOL} -d ${LIBEGL_DEF} -l ${LIBEGL_IMPLIB} -D libEGL.dll -k
        DEPENDS ${LIBEGL_DEF}
        COMMENT "Generating libEGL import library (libEGL.a)"
        VERBATIM
    )
endif()

add_custom_target(libegl_implib DEPENDS ${LIBEGL_IMPLIB})

# GLOBAL: imported targets are directory-scoped otherwise, and EngineWp8
# (the parent directory) links it.
add_library(libEGL SHARED IMPORTED GLOBAL)
set_target_properties(libEGL PROPERTIES
    IMPORTED_IMPLIB ${LIBEGL_IMPLIB}
    INTERFACE_INCLUDE_DIRECTORIES ${EGL_REGISTRY_INCLUDE_DIRS}
)
add_dependencies(libEGL libegl_implib)
