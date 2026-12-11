enable_testing()

# bux_add_exe(<name> [LIBS <lib>...] [NON_MSVC_LIBS <lib>...])
#   Build <name>.cpp into executable <name> linked with bux and the given libraries
function(bux_add_exe name)
    cmake_parse_arguments(PARSE_ARGV 1 arg "" "" "LIBS;NON_MSVC_LIBS")
    add_executable(${name} ${name}.cpp)
    target_link_libraries(${name} PRIVATE bux ${arg_LIBS})
    if(NOT CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
        target_link_libraries(${name} PRIVATE stdc++ ${arg_NON_MSVC_LIBS})
    endif()
endfunction()

foreach(name IN ITEMS hrtn smoke_coutlog smoke_cerrlog smoke_ezargs smoke_filelog smoke_timelog smoke_filtlog smoke_timestamp)
    bux_add_exe(${name})
endforeach()
bux_add_exe(smoke_paralog NON_MSVC_LIBS pthread curses)

# bux::expand_env() needs either Windows or a callable wordexp(), which neither Android nor iOS has
include(CheckCXXSymbolExists)
check_cxx_symbol_exists(wordexp wordexp.h BUX_HAVE_WORDEXP)
if(WIN32 OR BUX_HAVE_WORDEXP)
    bux_add_exe(test_expand_env)
    add_test(NAME test_home COMMAND test_expand_env home)
    set_tests_properties(test_home PROPERTIES PASS_REGULAR_EXPRESSION "$ENV{HOME}")

    add_test(NAME test_pass_str COMMAND test_expand_env in test_in.txt WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
    set_tests_properties(test_pass_str PROPERTIES PASS_REGULAR_EXPRESSION "XYZ-$ENV{USER}")

    add_test(NAME test_pass_env COMMAND test_expand_env env "USER")
    set_tests_properties(test_pass_env PROPERTIES PASS_REGULAR_EXPRESSION "$ENV{USER}")

    if(BUX_HAVE_WORDEXP)
        # Whatever wordexp() refuses must be thrown, and a command substitution is refused instead of executed
        add_test(NAME test_fail_cmd COMMAND test_expand_env fail "$(echo executed)")
        add_test(NAME test_fail_badchar COMMAND test_expand_env fail "a|b")
    endif()
endif()

find_package(Catch2 REQUIRED)
include(Catch)

# bux_add_catch2(<name> [LIBS <lib>...] [NON_MSVC_LIBS <lib>...])
#   bux_add_exe() with Catch2 main, registered as test <name>_All
function(bux_add_catch2 name)
    cmake_parse_arguments(PARSE_ARGV 1 arg "" "" "LIBS;NON_MSVC_LIBS")
    bux_add_exe(${name} LIBS ${arg_LIBS} Catch2::Catch2WithMain NON_MSVC_LIBS m ${arg_NON_MSVC_LIBS})
    add_test(NAME ${name}_All COMMAND ${name})
endfunction()

foreach(name IN ITEMS test_PO test_atomix test_ezargs test_unicodecvt test_lexbase test_strutil test_safearith test_memout test_fa test_intervals test_xtack)
    bux_add_catch2(${name})
endforeach()
bux_add_catch2(test_ezscape LIBS curl)
bux_add_catch2(test_logger NON_MSVC_LIBS pthread)
bux_add_catch2(test_paralog NON_MSVC_LIBS pthread)
catch_discover_tests(test_PO)
