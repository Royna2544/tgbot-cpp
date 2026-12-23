set(TEST_SRC_LIST
    main.cpp
    tgbot/ApiTest.cpp
    tgbot/RichTextTest.cpp
    tgbot/InlineQueryResultTest.cpp
    tgbot/InputMediaTest.cpp
    tgbot/net/HttplibClient.cpp
    tgbot/net/TgLongPoll.cpp
    tgbot/net/Url.cpp
    tgbot/tools/StringTools.cpp
)

include_directories("${PROJECT_SOURCE_DIR}/test")
add_executable(${PROJECT_NAME}_test ${TEST_SRC_LIST})
# HttplibClient.cpp starts a local server with the vendored cpp-httplib.
target_include_directories(${PROJECT_NAME}_test PRIVATE
    "${PROJECT_SOURCE_DIR}/src"
    "${PROJECT_SOURCE_DIR}/third_party")
target_link_libraries(${PROJECT_NAME}_test ${PROJECT_NAME} Boost::unit_test_framework)
add_test(${PROJECT_NAME}_test ${PROJECT_NAME}_test)

set_target_properties(${PROJECT_NAME}_test PROPERTIES CXX_STANDARD 17)
set_target_properties(${PROJECT_NAME}_test PROPERTIES CXX_STANDARD_REQUIRED 17)
set_target_properties(${PROJECT_NAME}_test PROPERTIES CXX_EXTENSIONS OFF)
