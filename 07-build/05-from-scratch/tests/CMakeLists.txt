# 第一种测试：不依赖任何框架，靠 main 的返回值判断成败。
add_executable(shape_check area_check.cpp)
target_link_libraries(shape_check PRIVATE shape)
add_test(NAME shape_check COMMAND shape_check)

# 第二种测试：用 GoogleTest 写。只有打开开关才会走进这一段。
if(SHAPE_WITH_GTEST)
    include(FetchContent)                  # 读入 CMake 自带的「取得外部源码」助手。
    set(INSTALL_GTEST OFF)                 # 我们只是使用它，不需要它的安装规则。
    FetchContent_Declare(googletest        # 第一步：登记名字、来源和固定的版本。
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG v1.17.0
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(googletest) # 第二步：配置时取得源码，并把它当作子工程读入。

    add_executable(shape_gtest area_gtest.cpp)
    target_link_libraries(shape_gtest PRIVATE shape GTest::gtest_main)

    include(GoogleTest)                    # 读入 gtest_discover_tests 这条命令。
    gtest_discover_tests(shape_gtest)      # 构建后让测试程序报出每个用例，逐个登记给 CTest。
endif()
