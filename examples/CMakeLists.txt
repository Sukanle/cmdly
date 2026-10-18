# Helper macro adding example
macro(add_example EXAMPLE_SOURCE)
    get_filename_component(FILE_NAME ${EXAMPLE_SOURCE} NAME_WE)
    set(EXAMPLE_NAME "${FILE_NAME}")
    add_executable(${EXAMPLE_NAME} ${EXAMPLE_SOURCE})
    target_link_libraries(${EXAMPLE_NAME} cmdly)
    target_compile_options(
        ${EXAMPLE_NAME}
        PUBLIC $<$<CXX_COMPILER_ID:MSVC>:/W4 /permissive->
        PUBLIC $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-Wall -Wextra -pedantic>)
    if(WIN32)
        # The example links the shared library; keep the DLL next to the
        # executable so it can be run straight from the build tree.
        add_custom_command(
            TARGET ${EXAMPLE_NAME}
            POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different "$<TARGET_FILE:cmdly>"
                    "$<TARGET_FILE_DIR:${EXAMPLE_NAME}>")
    endif()
    install(
        TARGETS ${EXAMPLE_NAME}
        DESTINATION bin
        COMPONENT runtime)
endmacro()
# Collect examples
file(GLOB_RECURSE EXAMPLE_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")
foreach(example_file ${EXAMPLE_SOURCES})
    add_example(${example_file})
endforeach()
