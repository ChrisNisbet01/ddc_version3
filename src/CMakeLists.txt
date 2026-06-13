set(SRC_LIB
    allocator.c
    registry.c
    context.c
    processor.c
    builder.c
    builtin_blocks.c
    builtin_io_types.c

    io_types/constant.c
    io_types/branch.c
    io_types/logical_ai.c
    io_types/logical_di.c
    io_types/logical_do.c
    io_types/logical_ao.c

    blocks/end.c
    blocks/two_input_and.c
    blocks/two_input_or.c
    blocks/four_input_and.c
    blocks/four_input_or.c
    blocks/xor.c
    blocks/not.c
    blocks/add.c
    blocks/subtract.c
    blocks/multiply.c
    blocks/divide.c
    blocks/abs.c
    blocks/negate.c
    blocks/equals.c
    blocks/comparator.c
    blocks/counter.c
    blocks/flipflop.c
    blocks/dom.c
    blocks/dob.c
    blocks/oneshot.c
    blocks/limit.c
    blocks/scale.c
    blocks/switch.c
    blocks/transfer.c
    blocks/bit.c
    blocks/shift.c
    blocks/step.c
    blocks/sine.c
    blocks/square_root.c
    blocks/atan2.c
    blocks/two_input_min.c
    blocks/two_input_max.c
    blocks/four_input_min.c
    blocks/four_input_max.c
    blocks/tracker.c
    blocks/transform.c
    blocks/string_object.c
    blocks/itoa.c
    blocks/rate_limit.c
    blocks/exit_object.c
    blocks/call.c
    blocks/return.c
    blocks/subroutine.c
    io_types/param.c
)

if(DDC_SERIALIZER_RAW)
    list(APPEND SRC_LIB serialize/serialize_raw.c)
endif()

add_library(ddc STATIC ${SRC_LIB})

target_include_directories(ddc
    PUBLIC  ${PROJECT_SOURCE_DIR}/include
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}
)

if(DDC_SERIALIZER_PROTOBUF)
    find_package(Protobuf REQUIRED)
    target_sources(ddc PRIVATE serialize/serialize_proto.c)
    target_link_libraries(ddc PUBLIC ${Protobuf_LIBRARIES})
    target_include_directories(ddc PRIVATE ${Protobuf_INCLUDE_DIRS})
    target_compile_definitions(ddc PRIVATE DDC_HAVE_PROTOBUF=1)
endif()

if(DDC_SERIALIZER_JSON)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(JSONC REQUIRED json-c)
    target_sources(ddc PRIVATE serialize/serialize_json.c)
    target_link_libraries(ddc PUBLIC ${JSONC_LIBRARIES})
    target_include_directories(ddc PRIVATE ${JSONC_INCLUDE_DIRS})
    target_compile_definitions(ddc PRIVATE DDC_HAVE_JSON=1)
endif()

target_compile_definitions(ddc
    PRIVATE
    $<$<CONFIG:Debug>:DDC_ASSERT=1>
)

if(DDC_BUILD_EDITOR)
    add_executable(fbpedit fbpedit.c)
    target_link_libraries(fbpedit ddc)
    find_package(Curses REQUIRED)
    target_link_libraries(fbpedit PUBLIC ${CURSES_LIBRARIES})
    target_include_directories(fbpedit PRIVATE ${CURSES_INCLUDE_DIR})
endif()

add_executable(ddc_runtime main.c)
target_link_libraries(ddc_runtime ddc)
