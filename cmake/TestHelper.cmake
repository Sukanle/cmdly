find_package(GTest REQUIRED)
find_package(GMock REQUIRED)

macro(just_add_test TEST_PREFIX TEST_FILE TEST_LIBRARY)
    get_filename_component(TEST_NAME ${TEST_FILE} NAME_WE)
    set(TEST_NAME "${TEST_PREFIX}_${TEST_NAME}")
    add_executable(${TEST_NAME} ${TEST_FILE})
    target_compile_options(
        ${TEST_NAME}
        PUBLIC $<$<CXX_COMPILER_ID:MSVC>:/W4 /permissive->
        PUBLIC $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-Wall -Wextra -pedantic -Werror>)
    target_link_libraries(${TEST_NAME} ${TEST_LIBRARY} ${GTEST_BOTH_LIBRARIES} ${GMOCK_BOTH_LIBRARIES})
    add_test(
        NAME ${TEST_NAME}
        COMMAND ${TEST_NAME}
        WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
    if(WIN32)
        # Keep the shared library next to the test executable so the DLL is
        # found both by ctest and when the test is run manually.
        add_custom_command(
            TARGET ${TEST_NAME}
            POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different "$<TARGET_FILE:${TEST_LIBRARY}>"
                    "$<TARGET_FILE_DIR:${TEST_NAME}>")
    endif()
endmacro()
