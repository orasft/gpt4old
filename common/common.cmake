function(gpt4all_add_warning_options target)
    if (MSVC)
        return()
    endif()
    target_compile_options("${target}" PRIVATE
        -Wall -Wextra -Wcast-align -Wextra-semi -Wformat=2
        -Wmissing-include-dirs -Wsuggest-override -Wvla
        -Werror=format-security -Werror=init-self -Werror=pointer-arith -Werror=undef
        -Wno-sign-compare -Wno-unused-parameter
    )
endfunction()
