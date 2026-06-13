find_package(PkgConfig QUIET)
if(PkgConfig_FOUND)
    pkg_check_modules(JSONC json-c)
endif()

add_executable(ddc_test
    test_globals.c
    test_main.c
    test_basic.c
    test_serialize.c
    test_subroutines.c
)

target_link_libraries(ddc_test ddc ${JSONC_LIBRARIES})
target_include_directories(ddc_test PRIVATE ${PROJECT_SOURCE_DIR}/include ${PROJECT_SOURCE_DIR}/src ${JSONC_INCLUDE_DIRS})

add_test(NAME ddc_basic COMMAND ddc_test)
