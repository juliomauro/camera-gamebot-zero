# Quality gates for every Keychain Camera target, through kcam_strict(): warnings are
# errors, Debug builds run AddressSanitizer and UBSan, and clang-tidy can run while compiling
# with -DKCAM_CLANG_TIDY=ON.

option(KCAM_SANITIZE "Build Keychain Camera code with ASan and UBSan in Debug" ${USE_DESKTOP})
option(KCAM_CLANG_TIDY "Run clang-tidy while compiling Keychain Camera code" OFF)

if(KCAM_CLANG_TIDY)
    find_program(KCAM_CLANG_TIDY_EXE
        NAMES clang-tidy
        HINTS "${CMAKE_CURRENT_SOURCE_DIR}/.venv/bin"
        REQUIRED
    )
endif()

function(kcam_strict target)
    target_compile_options(${target} PRIVATE
        $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror>
    )
    if(KCAM_SANITIZE)
        set(sanitize_flags -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer)
        target_compile_options(${target} PRIVATE $<$<CONFIG:Debug>:${sanitize_flags}>)
        # INTERFACE so every executable that links this target also links the runtimes.
        get_target_property(target_type ${target} TYPE)
        if(target_type STREQUAL "EXECUTABLE")
            target_link_options(${target} PRIVATE $<$<CONFIG:Debug>:${sanitize_flags}>)
        else()
            target_link_options(${target} INTERFACE $<$<CONFIG:Debug>:${sanitize_flags}>)
        endif()
    endif()
    if(KCAM_CLANG_TIDY)
        set_target_properties(${target} PROPERTIES CXX_CLANG_TIDY "${KCAM_CLANG_TIDY_EXE}")
    endif()
endfunction()
