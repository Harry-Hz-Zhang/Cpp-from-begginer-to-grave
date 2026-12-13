# 这份清单演示取得第三方库的三种方式，然后用它们各写一个小程序。
include(FetchContent)   # 读入 CMake 自带的「取得外部源码」助手。

# 离线捷径：LESSON_DEPS 目录里已有的源码，直接顶替对应的下载。
# FETCHCONTENT_SOURCE_DIR_<大写名字> 是 FetchContent 自己认识的变量，
# 它有值时，FetchContent 就读这个目录，不再联网。
foreach(name googletest benchmark spdlog)
    string(TOUPPER "${name}" upper)
    if(LESSON_DEPS AND NOT FETCHCONTENT_SOURCE_DIR_${upper} AND EXISTS "${LESSON_DEPS}/${name}-src")
        set(FETCHCONTENT_SOURCE_DIR_${upper} "${LESSON_DEPS}/${name}-src")
    endif()
endforeach()

# ---------- GoogleTest：三种取得方式任选一种 ----------
set(S11_GTEST_FROM FETCH CACHE STRING "How to obtain GoogleTest: FETCH, PACKAGE or SUBDIR")
set(S11_GTEST_DIR "" CACHE PATH "GoogleTest source directory, used when S11_GTEST_FROM is SUBDIR")
set(INSTALL_GTEST OFF)  # 我们只是使用它，不需要它的安装规则。

if(S11_GTEST_FROM STREQUAL "PACKAGE")
    # 方式一：库已经装在本机（例如 brew install googletest），让 CMake 去找它带来的包配置。
    find_package(GTest CONFIG REQUIRED)
elseif(S11_GTEST_FROM STREQUAL "SUBDIR")
    # 方式三：源码已经放在本地某个目录，直接把它当作子工程读入。
    # 源码在本工程目录之外时，必须用第二个参数指定它的构建子目录。
    add_subdirectory("${S11_GTEST_DIR}" gtest EXCLUDE_FROM_ALL)
else()
    # 方式二：登记仓库地址和固定版本，配置阶段由 FetchContent 取得源码并读入。
    # EXCLUDE_FROM_ALL 表示第三方工程里的目标不进入默认构建，只编译我们真正链接到的那几个。
    FetchContent_Declare(googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG v1.17.0
        GIT_SHALLOW TRUE
    EXCLUDE_FROM_ALL)
    FetchContent_MakeAvailable(googletest)
endif()

# ---------- Google Benchmark 和 spdlog：都用方式二 ----------
# 这几个开关属于 Benchmark 自己的清单，要在读入它之前设置：不编它自带的测试，不生成安装规则。
set(BENCHMARK_ENABLE_TESTING OFF)
set(BENCHMARK_ENABLE_GTEST_TESTS OFF)
set(BENCHMARK_ENABLE_INSTALL OFF)
set(BENCHMARK_ENABLE_WERROR OFF)
FetchContent_Declare(benchmark
    GIT_REPOSITORY https://github.com/google/benchmark.git
    GIT_TAG v1.9.4
    GIT_SHALLOW TRUE
    EXCLUDE_FROM_ALL)
FetchContent_Declare(spdlog
    GIT_REPOSITORY https://github.com/gabime/spdlog.git
    GIT_TAG v1.15.3
    GIT_SHALLOW TRUE
    EXCLUDE_FROM_ALL)
FetchContent_MakeAvailable(benchmark spdlog)

# Benchmark 1.9.4 编译自己的源码时把不合标准的写法当成错误，
# 而 Homebrew 的新版 Clang 恰好把它头文件里的 __COUNTER__ 判成了扩展写法。
# 这里只对 Benchmark 自己的两个目标关掉这一条诊断，不影响我们写的代码。
if(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    target_compile_options(benchmark PRIVATE -Wno-c2y-extensions)
    target_compile_options(benchmark_main PRIVATE -Wno-c2y-extensions)
endif()

# ---------- 三个练习程序 ----------
# 不管 GoogleTest 用哪种方式取得，链接时写的都是同一个目标名。
add_executable(s11_unit unit.cpp)
target_link_libraries(s11_unit PRIVATE s07_math GTest::gtest_main)
add_test(NAME s11_unit COMMAND s11_unit)

add_executable(s11_bench bench.cpp)
target_link_libraries(s11_bench PRIVATE s07_math benchmark::benchmark_main)
add_test(NAME s11_bench COMMAND s11_bench --benchmark_min_time=0.01s)

add_executable(s11_log log.cpp)
target_link_libraries(s11_log PRIVATE spdlog::spdlog_header_only)
add_test(NAME s11_log COMMAND s11_log)
set_tests_properties(s11_log PROPERTIES PASS_REGULAR_EXPRESSION "^\\[[0-9:. -]+\\] \\[info\\] row=7 distance=25 *\n$")
