# 06　CMake 与工程化专项审核

审核日期为 2026 年 12 月 13 日。审核对象是学习项目中与编译过程、CMake、工程组织、第三方依赖、模块系统、测试和构建配置有关的全部讲义与构建脚本。本报告只做评审，没有修改项目里任何已有文件。所有构建实验都在 `mktemp -d` 创建的临时目录副本里完成，原项目目录没有产生任何构建文件。

## 一、结论

**现有内容适合「读懂别人写好的清单」，还不足以让学生「独立搭建自己的工程」。** 讲义里写到的命令、输出和受控错误，我在本机逐条执行后全部能复现，没有发现会让学生照做失败的技术错误。问题集中在覆盖面和讲解深度上，下面分四点说明。

1. **已有内容的正确性很好。** 根工程 354 个构建步骤全部成功，177 项测试全部通过。模块、远程调用、测试框架三组可选构建也全部通过。讲义中关于引号、列表、作用域、缓存、`PASS_REGULAR_EXPRESSION` 忽略退出码等细节的说法，与 CMake 4.5.0 自带文档一致。
2. **编译原理部分只走了一半。** 讲义让学生亲手执行了只做预处理的 `-E`、只输出汇编文本的 `-S`、只生成目标文件的 `-c`，并制造了一次未定义引用。但是讲义没有解释「符号」是什么，没有让学生用 `nm` 查看目标文件里有哪些名字，也没有重复定义的实验。单一定义规则（常写作 ODR，指同一个实体在整个程序中只能有一份定义）、应用二进制接口（常写作 ABI，指编译后的代码在二进制层面互相调用时遵守的约定）和名字修饰这三个概念在全部讲义中一次都没有出现。学生在 `-S` 的输出里会看到 `__Z6squarei`，讲义只说「在名字里找到 square 就行」。
3. **CMake 指令的讲解是「阅读型」而不是「掌握型」。** 约 40 个指令里，只有 `option`、`configure_file`、`add_custom_command`、`target_include_directories`、`add_test`、`list`、`set` 这几个达到了「有最小示例、有改参数后的变化、有常见错误」的程度。两个真实工程高频使用的 `get_target_property`、`file(GLOB_RECURSE)`、`include_directories`、`add_compile_options`、`add_link_options`、`CMAKE_CXX_FLAGS`、`install`、`pkg_check_modules`、命名文件集和 `import std` 配置，讲义要么只有一句话，要么完全没有。
4. **第三方依赖是最大的缺口。** 讲义里唯一的 GoogleTest、Google Benchmark 和 spdlog 练习，直接读取另一个工程 Hector 的构建目录 `../Hector/build/release/_deps`。这条路径在本机今天可用，但它不是学生能搬到自己工程里的做法。讲义没有任何一个可以独立运行的 `FetchContent` 示例，也没有讲怎样用 `brew list`、`brew info` 检查本机是否已有某个库。

### 对关键判断 G 的回答

**一个从未创建过 C++ 工程的人，靠现有教程不能独立完成「自己的静态库、链接到可执行程序、带单元测试、引入一个第三方框架」的多模块工程。** 前三步在提示下可以拼出来，第四步会卡住。我按学生的视角走了一遍，卡点如下。

| 步骤 | 学生手里有什么 | 会在哪里卡住 |
| --- | --- | --- |
| 1. 建空目录，写根清单 | `07-build/cmake/README.md` 第 9 到 28 行给了三行清单和完整命令，可以照做。 | 不会卡住。但学生不知道 `cmake_minimum_required(VERSION 4.4)` 为什么是 4.4，换到装着 CMake 4.2 的环境会直接报错。 |
| 2. 加一个静态库 | `07-build/02-library/CMakeLists.txt` 是现成样板。 | 这份清单是子目录清单，没有 `cmake_minimum_required` 和 `project`。学生需要自己想到把它和三行清单合并。讲义没有一份「根清单加 `src`、`app`、`tests` 三个子清单」的完整样板，12 章也把全部目标写在同一份清单里。 |
| 3. 应用链接库 | `target_link_libraries(s07_app PRIVATE s07_math)` 有逐词解释。 | 不会卡住。 |
| 4. 加不依赖框架的测试 | `tests.md` 讲了 `add_test` 和返回值判定。 | 如果学生忘了在根清单写 `enable_testing()`，`ctest` 只会打印 `No tests were found!!!`。我实测复现了这个现象。讲义在 `tests.md` 第 33 行把这句报错归因于 `-R` 写错，没有提到这个更常见的原因。 |
| 5. 引入 GoogleTest | 只有 `add_subdirectory("${LESSON_DEPS}/googletest-src" ...)` 这一种写法。 | **卡住。** 学生的新工程旁边没有 `googletest-src`。讲义对 `FetchContent` 只有 `packages.md` 第 50 行一段文字描述，没有可运行的清单。本机 Homebrew 也没有安装 googletest，讲义没有讲怎样检查和安装。 |
| 6. 让 CTest 看到每个用例 | `tests.md` 第 55 行提到 `gtest_discover_tests`。 | 只有一句介绍，没有示例。学生不知道要先写 `include(GoogleTest)`。 |
| 7. 在 CLion 里运行 | `01-clion/debugging.md` 讲了新增构建配置。 | 讲义自己写明「这里只演示了设置窗口，扩展组合的实际构建用终端验证」。 |

本报告第九节给出了一份我实测通过的从零样板，可以直接补上第 2、5、6 步。

### 优先级统计

本次没有发现 P0 级问题。P1 共 12 项，P2 共 11 项，P3 共 5 项，详见第七节。需要说明的是，第 P1-01 项（第三方框架练习依赖另一个工程的构建目录）一旦 Hector 的 `build/release` 被清理就会升级为 P0，因为届时整节练习无法运行，讲义也没有给出替代做法。

## 二、Hector 与 Infinity 实际使用的 CMake 清单

下面的清单由我直接从两个只读快照中提取，路径相对于 `/tmp/cpp-review-refs/`。Infinity 的 `third_party` 目录不在统计范围内。「讲义状态」一列使用第三节的六档标准。

### 2.1 命令

| 命令 | Hector 证据 | Infinity 证据 | 讲义状态 |
| --- | --- | --- | --- |
| `cmake_minimum_required`（含版本区间） | `hector/CMakeLists.txt:1` | `infinity/CMakeLists.txt:1` | 基本覆盖 |
| `cmake_policy(SET ...)` | 无 | `CMakeLists.txt:3` | 仅有提及 |
| `project` | `CMakeLists.txt:2` | `CMakeLists.txt:33`、`src/parser/CMakeLists.txt:1` | 基本覆盖 |
| `set`（普通、`CACHE ... FORCE`、`PARENT_SCOPE`） | `CMakeLists.txt:4-6`、`cmake/HectorDeps.cmake:27`、`bench/eval_smoke.cmake:7` | `CMakeLists.txt:19,35-38,219` | 基本覆盖 |
| `option` | `CMakeLists.txt:9-12` | `CMakeLists.txt:199,225-227` | 完整覆盖 |
| `message`（`STATUS`、`WARNING`、`FATAL_ERROR`） | `cmake/HectorDeps.cmake:9,22` | `CMakeLists.txt:21,41,185` | 基本覆盖 |
| `include` | `CMakeLists.txt:15-20`、`tests/CMakeLists.txt:1` | `CMakeLists.txt:347`、`cmake/Packaging.cmake:70` | 仅有提及 |
| `list`（`APPEND`、`FILTER`、`FIND`、`JOIN`、`GET`、`POP_FRONT`） | `CMakeLists.txt:7`、`cmake/HectorTooling.cmake:22-26`、`cmake/check_gitignore.cmake:33,40`、`bench/eval_smoke.cmake:93,100` | `CMakeLists.txt:196`、`src/CMakeLists.txt:22` | 部分覆盖（后四个子命令没有讲） |
| `if` / `elseif` / `else`（含 `IN_LIST`、`MATCHES`、`VERSION_GREATER_EQUAL`、`DEFINED ENV{}`、`EXISTS`、`TARGET`） | `cmake/HectorLayering.cmake:19,27,30` | `CMakeLists.txt:7,18,57,78,213` | 部分覆盖（`IN_LIST` 和版本比较没有讲） |
| `foreach`（`IN LISTS`、`IN ITEMS`、直接列值）、`continue()` | `cmake/HectorTooling.cmake:17,35`、`cmake/HectorLayering.cmake:18,24`、`bench/CMakeLists.txt:30` | 无 | 基本覆盖（`continue()` 没有讲） |
| `function` / `endfunction`、`ARGN` | `CMakeLists.txt:24`、`tests/build/CMakeLists.txt:29,34` | 无 | 基本覆盖（`ARGN` 没有讲） |
| `cmake_parse_arguments(PARSE_ARGV ...)` | `CMakeLists.txt:25` | 无 | 部分覆盖 |
| `return()` | 无 | `CMakeLists.txt:344` | 完全缺失 |
| `math(EXPR ...)` | `bench/bench_smoke.cmake:28` | `cmake/Packaging.cmake:7` | 完全缺失 |
| `string`（`REGEX REPLACE`、`REGEX MATCH`、`MAKE_C_IDENTIFIER`、`STRIP`、`REPLACE`、`TIMESTAMP`） | `cmake/HectorTooling.cmake:37`、`cmake/check_gitignore.cmake:28`、`bench/bench_smoke.cmake:16,23` | `CMakeLists.txt:56,158`、`cmake/Packaging.cmake:3,6` | 部分覆盖 |
| `file`（`GLOB`、`GLOB_RECURSE ... CONFIGURE_DEPENDS`、`RELATIVE_PATH`、`STRINGS`、`REMOVE`） | `cmake/HectorTooling.cmake:18,36`、`cmake/check_gitignore.cmake:25`、`bench/eval_smoke.cmake:19` | `CMakeLists.txt:134`、`src/CMakeLists.txt:5-34`（共几十处） | 部分覆盖（只在读 Hector 时讲，没有实验） |
| `get_filename_component` | `cmake/check_gitignore.cmake:7` | 无 | 完全缺失 |
| `execute_process` | `bench/bench_smoke.cmake:3`、`bench/eval_smoke.cmake:2` | `CMakeLists.txt:55,157,166-181,300` | 部分覆盖 |
| `add_subdirectory`（含 `EXCLUDE_FROM_ALL`） | `CMakeLists.txt:40-43`、`src/CMakeLists.txt:1-6` | `CMakeLists.txt:327-338` | 完整覆盖 |
| `add_executable` | `src/server/CMakeLists.txt:9`、`tests/CMakeLists.txt:3` | `src/CMakeLists.txt:315,411` | 完整覆盖 |
| `add_library`（`STATIC`、省略类型） | `src/common/CMakeLists.txt:1` | `src/CMakeLists.txt:238`、`benchmark/common/CMakeLists.txt:10` | 基本覆盖 |
| `target_sources`（`FILE_SET CXX_MODULES`、命名文件集加 `TYPE`、`PRIVATE` 文件集、跨目录追加源文件） | `src/index/CMakeLists.txt:2-14`、`tests/common/CMakeLists.txt:1` | `src/CMakeLists.txt:252-282,414-420` | 部分覆盖 |
| `target_include_directories`（含 `SYSTEM`） | `proto/CMakeLists.txt:27`、`src/server/CMakeLists.txt:3` | `src/CMakeLists.txt:294-313` | 完整覆盖 |
| `target_link_libraries`（同一条命令里混用 `PUBLIC` 和 `PRIVATE`；不写关键字；直接写 `.a` 文件名） | `src/core/CMakeLists.txt:20-21` | `src/CMakeLists.txt:330-375,425-468` | 基本覆盖（后三种写法没有讲） |
| `target_link_directories` | 无 | `src/CMakeLists.txt:376-381,477-482` | 仅有提及 |
| `target_compile_options` | `CMakeLists.txt:30,32`、`cmake/HectorDeps.cmake:57,59` | `src/CMakeLists.txt:470` | 部分覆盖 |
| `target_link_options` | `cmake/HectorSanitizers.cmake:20` | 无 | 部分覆盖 |
| `target_compile_definitions` | `cmake/HectorSanitizers.cmake:28`、`proto/CMakeLists.txt:35`、`tests/server/CMakeLists.txt:9` | 无 | 基本覆盖 |
| `set_target_properties` | `CMakeLists.txt:26-29` | `src/CMakeLists.txt:422` | 基本覆盖 |
| `get_target_property` | `cmake/HectorLayering.cmake:22` | 无 | 完全缺失 |
| `set_property(CACHE ... STRINGS)` | 无 | `CMakeLists.txt:324` | 完全缺失 |
| `include_directories`（目录级） | 无 | `CMakeLists.txt:140,147,152`、`benchmark/CMakeLists.txt:1-4` | 仅有提及 |
| `add_compile_options` / `add_link_options` / `add_definitions`（目录级） | 无 | `CMakeLists.txt:64,68,245,258-281,297,306,310`、`benchmark/CMakeLists.txt:6` | 完全缺失 |
| `find_package`（`CONFIG`、`REQUIRED`、`COMPONENTS`、不带 `REQUIRED` 再查 `_FOUND`） | `cmake/HectorDeps.cmake:7-20` | `CMakeLists.txt:93-131,162` | 基本覆盖 |
| `find_program`（`NAMES`、`PATHS`、`REQUIRED`） | `cmake/HectorTooling.cmake:4,10` | `cmake/Packaging.cmake:46` | 仅有提及 |
| `find_path` | 无 | `CMakeLists.txt:150` | 仅有提及 |
| `pkg_check_modules`（来自 `find_package(PkgConfig)`） | 无 | `CMakeLists.txt:93,206` | 完全缺失 |
| `configure_file` | 无 | `src/CMakeLists.txt:1` | 完整覆盖 |
| `add_custom_command(OUTPUT ...)` | `proto/CMakeLists.txt:13-24` | 无 | 完整覆盖 |
| `add_custom_target` | `cmake/HectorTooling.cmake:29,34,38` | 无 | 基本覆盖 |
| `add_dependencies` | `cmake/HectorTooling.cmake:42`、`tests/server/CMakeLists.txt:8` | `src/CMakeLists.txt:328,423` | 部分覆盖 |
| `enable_testing` / `add_test` / `set_tests_properties` | `CMakeLists.txt:39`、`tests/build/CMakeLists.txt:4-9`、`bench/CMakeLists.txt:6-28` | 无（Infinity 直接运行 `test_main`） | 完整覆盖 |
| `include(GoogleTest)` 加 `gtest_discover_tests` | `tests/CMakeLists.txt:1,21-22` | 无 | 仅有提及 |
| `include(FetchContent)`、`FetchContent_Declare`、`FetchContent_MakeAvailable` | `cmake/HectorDeps.cmake:5,28-54` | 无 | 仅有提及 |
| `install(TARGETS/FILES)`、`include(CPack)` | 无 | `cmake/Packaging.cmake:34-36,70` | 完全缺失 |
| `ExternalProject`、`export`、`unset`、`macro`、`find_library`、`target_compile_features` | 两个工程的自写脚本都没有使用 | 同左 | 不作为缺口统计 |

### 2.2 变量

| 变量 | 证据 | 讲义状态 |
| --- | --- | --- |
| `CMAKE_CXX_STANDARD`、`CMAKE_CXX_STANDARD_REQUIRED`、`CMAKE_CXX_EXTENSIONS` | `hector/CMakeLists.txt:4-6`、`infinity/CMakeLists.txt:35-37`（Infinity 把扩展设为 `ON`） | 完整覆盖 |
| `CMAKE_CXX_MODULE_STD`、`CMAKE_EXPERIMENTAL_CXX_IMPORT_STD`、`CMAKE_CXX_STDLIB_MODULES_JSON` | `infinity/CMakeLists.txt:8,10,38`、`infinity/scripts/ymake.sh:253` | 完全缺失 |
| `CMAKE_MODULE_PATH` | `hector/CMakeLists.txt:7`、`infinity/CMakeLists.txt:196` | 仅有提及 |
| `CMAKE_TOOLCHAIN_FILE`、`VCPKG_ROOT`、`VCPKG_OVERLAY_PORTS`、`VCPKG_TARGET_TRIPLET`、`VCPKG_CHAINLOAD_TOOLCHAIN_FILE` | `infinity/CMakeLists.txt:16-31,133-138`、`infinity/cmake/triplets/arm64-linux.cmake:8`、`infinity/scripts/ymake.sh:249-252` | 仅有提及（只讲了前两个） |
| `CMAKE_BUILD_TYPE`（含「未设置时给默认值」的写法） | `hector/CMakePresets.json:24,34,44`、`infinity/CMakeLists.txt:200,212-221,229-290` | 部分覆盖 |
| `CMAKE_CXX_FLAGS`、`CMAKE_C_FLAGS`、`CMAKE_EXE_LINKER_FLAGS` | `infinity/CMakeLists.txt:12,66,87-91,231-242,292,320` | 完全缺失 |
| `CMAKE_CXX_COMPILER`、`CMAKE_C_COMPILER` | `hector/CMakePresets.json:15`、`infinity/CMakeLists.txt:54-55`、`infinity/cmake/toolchains/arm64-linux.cmake:9-10` | 基本覆盖 |
| `CMAKE_EXPORT_COMPILE_COMMANDS` | `hector/CMakePresets.json:16` | 基本覆盖 |
| `CMAKE_RUNTIME_OUTPUT_DIRECTORY` | `hector/CMakeLists.txt:38` | 完全缺失 |
| `CMAKE_SOURCE_DIR`、`CMAKE_BINARY_DIR`、`CMAKE_CURRENT_SOURCE_DIR`、`CMAKE_CURRENT_BINARY_DIR`、`PROJECT_SOURCE_DIR`、`PROJECT_BINARY_DIR`、`CMAKE_CURRENT_LIST_DIR` | `hector/proto/CMakeLists.txt:4-6`、`hector/CMakeLists.txt:7,38`、`infinity/src/CMakeLists.txt:294-313`、`infinity/cmake/triplets/arm64-linux.cmake:8` | 基本覆盖 |
| `CMAKE_COMMAND`、`CMAKE_GENERATOR`、`CMAKE_MAKE_PROGRAM`、`CMAKE_VERSION` | `hector/proto/CMakeLists.txt:15`、`hector/tests/build/CMakeLists.txt:5,19-20`、`infinity/CMakeLists.txt:7,40` | 部分覆盖（只讲了第一个） |
| `CMAKE_SYSTEM_PROCESSOR`、`CMAKE_SYSTEM_NAME`、`CMAKE_CROSSCOMPILING` | `infinity/CMakeLists.txt:63,78-84`、`infinity/cmake/toolchains/arm64-linux.cmake:4-5` | 部分覆盖（只讲了第一个） |
| `CMAKE_FIND_ROOT_PATH` 及四个 `_MODE_` 变量、`CMAKE_TRY_COMPILE_TARGET_TYPE`、`CMAKE_<LANG>_FLAGS_INIT` | `infinity/cmake/toolchains/arm64-linux.cmake:7-24` | 完全缺失 |
| `CMAKE_FIND_PACKAGE_SORT_ORDER`、`CMAKE_DISABLE_FIND_PACKAGE_<包名>`、`<包名>_FOUND`、`<包名>_DIR`、`<包名>_VERSION` | `infinity/CMakeLists.txt:69-70`、`hector/tests/build/CMakeLists.txt:53`、`hector/cmake/HectorDeps.cmake:8,22-24` | 部分覆盖（讲了 `_FOUND` 和 `_DIR`） |
| `FETCHCONTENT_FULLY_DISCONNECTED`、`FETCHCONTENT_SOURCE_DIR_<名字>`、`<名字>_SOURCE_DIR` | `hector/tests/build/CMakeLists.txt:23-26` | 完全缺失 |
| `CMAKE_INSTALL_PREFIX`、`CPACK_*` | `infinity/cmake/Packaging.cmake:1-68` | 完全缺失 |
| `$ENV{名字}` | `infinity/CMakeLists.txt:18-24`、`infinity/cmake/toolchains/arm64-linux.cmake:12-17` | 仅有提及 |

### 2.3 目标属性、测试属性和生成器表达式

| 名称 | 证据 | 讲义状态 |
| --- | --- | --- |
| 目标属性 `CXX_STANDARD`、`CXX_STANDARD_REQUIRED`、`CXX_EXTENSIONS` | `hector/CMakeLists.txt:26-29` | 基本覆盖 |
| 目标属性 `OUTPUT_NAME` | `infinity/src/CMakeLists.txt:422` | 完整覆盖 |
| 目标属性 `LINK_LIBRARIES`（用 `get_target_property` 读取） | `hector/cmake/HectorLayering.cmake:22` | 完全缺失 |
| 测试属性 `PASS_REGULAR_EXPRESSION`、`TIMEOUT` | `hector/tests/build/CMakeLists.txt:7`、`hector/bench/CMakeLists.txt:21` | 完整覆盖 |
| 测试属性 `FAIL_REGULAR_EXPRESSION`、`LABELS` | `hector/tests/build/CMakeLists.txt:8-9,37-38,75-76` | 完全缺失 |
| `$<TARGET_FILE:目标>` | `hector/proto/CMakeLists.txt:20`、`hector/tests/server/CMakeLists.txt:10`、`hector/bench/CMakeLists.txt:7` | 部分覆盖 |
| `$<IF:...>`、`$<BOOL:...>`、`$<COMPILE_LANGUAGE:...>` | 只出现在 Infinity 的注释行里，例如 `infinity/src/CMakeLists.txt:340` | 不作为缺口统计 |

### 2.4 模块相关配置（两个工程的共同需求）

两个工程都用 C++20 命名模块组织核心代码，Hector 的最新分支同样使用了模块分区和私有文件集，因此这一组是读懂两份清单的共同前提。

| 写法 | Hector 证据 | Infinity 证据 | 讲义状态 |
| --- | --- | --- | --- |
| `PUBLIC FILE_SET CXX_MODULES FILES ...`（默认文件集） | `src/common/CMakeLists.txt:3`、`src/core/CMakeLists.txt:3`、`bench/CMakeLists.txt:53` | 无 | 基本覆盖 |
| `PRIVATE FILE_SET 名字 TYPE CXX_MODULES FILES ...`（命名的私有文件集） | `src/index/CMakeLists.txt:8` | `src/CMakeLists.txt:414-417` | 完全缺失 |
| `PUBLIC FILE_SET 名字 TYPE CXX_MODULES FILES ...`（命名的公有文件集） | 无 | `src/CMakeLists.txt:252-254` | 完全缺失 |
| 模块分区（`export module 名字:分区`、`export import :分区`） | `src/core/core.cppm` 与 `api.cppm` 等 | `src` 下大量 `.cppm` | 基本覆盖 |
| 实现文件以 `_impl.cpp` 命名并写进 `PRIVATE` 源文件 | `src/core/CMakeLists.txt:10-19` | `src/CMakeLists.txt:22-28,270-281`（实现文件被放进了模块文件集，注释写着 `for cmake bug`） | 部分覆盖 |
| `import std` 所需的三个变量 | 无 | `CMakeLists.txt:7-13,38` | 完全缺失 |
| 要求 Ninja 生成器 | `CMakePresets.json:12` | `CMakeLists.txt:40-42` | 仅有提及 |
| 依赖扫描工具 `clang-scan-deps` | 由预设里的 LLVM 编译器隐含 | 由 Clang 20 隐含 | 仅有提及 |

### 2.5 预设、工具链、依赖清单和命令行

| 内容 | 证据 | 讲义状态 |
| --- | --- | --- |
| 预设字段 `version`、`configurePresets`、`inherits`、`generator`、`binaryDir`、`cacheVariables`、`buildPresets.targets`、`testPresets.output` | `hector/CMakePresets.json:2-65,71-73` | 完整覆盖 |
| 预设字段 `cmakeMinimumRequired`、`hidden`、`displayName`、`testPresets.environment`、`testPresets.filter.include.name` | `hector/CMakePresets.json:3-7,11,21,74-77,92-96` | 完全缺失 |
| 工具链文件（交叉编译） | `infinity/cmake/toolchains/*.cmake` 共 5 份 | 仅有提及 |
| vcpkg 清单模式（`vcpkg.json`、`builtin-baseline`、覆盖端口、三元组文件） | `infinity/vcpkg.json:7-47`、`infinity/ports/rocksdb/portfile.cmake`、`infinity/cmake/triplets/*.cmake` | 仅有提及 |
| 命令行 `cmake --preset`、`cmake --build --preset`、`ctest --preset`、`cmake --fresh` | `hector/README.md:24-26,33` | 完整覆盖 |
| 命令行 `ctest --no-tests=error`、`ctest -R` | `hector/README.md:47,57` | 部分覆盖（前者没有讲） |
| 命令行 `cmake -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_VERBOSE_MAKEFILE=ON ..`、`cmake --build . -t 目标` | `infinity/docs/getstarted/build_from_source.mdx:200-201` | 部分覆盖（没有讲不写 `-S`、`-B` 的旧式调用，也没有讲 `-t` 是 `--target` 的缩写） |
| 测试里嵌套调用 `cmake --fresh -S ... -B ...`、`cmake -D变量=值 -P 脚本`、`cmake --build ... --target ...`、`ninja -t commands` | `hector/tests/build/CMakeLists.txt:5,33,62-63,93` | 部分覆盖（`-D` 与 `-P` 组合、`ninja -t` 没有讲） |

## 三、逐项覆盖状态表

六档标准如下。「完整覆盖」指有解释、有可运行示例、有改动后的对照。「基本覆盖」指解释正确并且有示例，但缺少对照或常见错误。「部分覆盖」指只讲了其中一部分用法。「仅有提及」指只出现一两句话，没有示例。「完全缺失」指全部讲义都没有出现。「存在错误」指讲义的说法与实际行为不符。下表路径省略了 `07-build/cmake/` 前缀的文件一律指该目录下的讲义。

### 3.1 A 组：编译原理与工程组织

| 知识点 | 状态 | 讲义位置 | 缺什么 |
| --- | --- | --- | --- |
| 源文件 | 基本覆盖 | `07-build/README.md:15-21` | 没有说明「一个 `.cpp` 编译一次，得到一个 `.o`」这条对应关系的定义句。 |
| 头文件 | 基本覆盖 | `07-build/README.md:17,21`、`12-mini-engine/README.md:22,47` | 没有讲尖括号和引号两种 `#include` 的查找差别。 |
| 翻译单元 | 部分覆盖 | `12-mini-engine/README.md:164` | 概念讲了一句，术语本身没有出现。Hector 自己的注释使用了这个词（`cmake/HectorTooling.cmake:16`）。 |
| 声明与定义 | 完整覆盖 | `07-build/README.md:15-21`、`12-mini-engine/README.md:31-45`、`01-clion/debugging.md:11` | 无。 |
| 预处理 | 基本覆盖 | `07-build/README.md:29,34`、`options.md:46` | `-E` 的输出被 `grep` 过滤掉了，学生没有看到 `iostream` 展开后有几万行。 |
| 编译 | 基本覆盖 | `07-build/README.md:30-34`、`01-clion/README.md:51` | 没有说明编译阶段只检查声明，不检查定义是否存在。 |
| 汇编 | 仅有提及 | `07-build/README.md:34` | 只看了 `.s` 文本，没有「汇编器把 `.s` 变成 `.o`」这一步。 |
| 链接 | 基本覆盖 | `07-build/README.md:39-55`、`12-mini-engine/README.md:166` | 没有讲链接器做了「符号解析」和「地址重定位」两件事。 |
| 目标文件 | 基本覆盖 | `07-build/README.md:42` | 没有打开看里面有什么。 |
| 可执行文件 | 基本覆盖 | `cmake/README.md:37-38` | 无。 |
| 静态库 | 基本覆盖 | `07-build/README.md:65-67`、`targets.md:35` | 没有用 `ar -t` 看归档里有哪些 `.o`。 |
| 动态库 | 仅有提及 | `07-build/README.md:67`、`targets.md:64` | 没有示例，没有讲运行时怎样找到它。 |
| 符号 | 部分覆盖 | `07-build/README.md:45-50` | 报错里出现了 `Undefined symbols`，但没有解释符号是什么。 |
| 符号解析 | 部分覆盖 | `07-build/README.md:50` | 只有「链接器没有找到对应实现」一句。 |
| 重复定义 | 仅有提及 | `07-build/README.md:21` | 只有一句警告，没有受控实验。我实测的最小复现见第八节。 |
| 未定义引用 | 完整覆盖 | `07-build/README.md:23-55` | 无。实测现象与讲义一致。 |
| ODR | 完全缺失 | 无 | Hector 的注释直接写了「ODR 违规」（`cmake/HectorSanitizers.cmake:26`）。 |
| ABI | 完全缺失 | 无 | Hector 混用 Homebrew 库与检查器时的崩溃原因正是这个（`cmake/HectorSanitizers.cmake:23-27`、`proto/CMakeLists.txt:31-33`）。 |
| 名字修饰 | 完全缺失 | 无 | 学生在 `-S` 输出里已经看到 `__Z6squarei`。 |
| 头文件搜索路径 | 完整覆盖 | `targets.md:36,41-60` | 无。 |
| 库搜索路径 | 仅有提及 | `projects.md:86` | 没有讲 `-L` 和 `-l`，Infinity 有几十处 `target_link_directories`。 |
| 依赖关系 | 基本覆盖 | `targets.md:3,39`、`projects.md:51` | 没有画出目标依赖图。 |
| 构建顺序 | 部分覆盖 | `targets.md:39`、`projects.md:49-51` | 没有区分「链接依赖带来的顺序」和 `add_dependencies` 带来的「纯顺序」各自的适用场合。 |
| 增量编译 | 基本覆盖 | `07-build/README.md:90`、`terminal.md:34` | 没有解释 Ninja 依据什么判断「需要重编」。 |
| 多目录工程 | 部分覆盖 | `targets.md:5-22` | 讲了 `add_subdirectory`，但没有一份每个子目录各有清单的自建样板。 |
| 公共接口与内部实现 | 基本覆盖 | `12-mini-engine/README.md:16-29` | 无。 |
| include、src、tests、bench 目录职责 | 部分覆盖 | `07-build/README.md:57-65`、`12-mini-engine/README.md:20-27` | 没有 `bench` 目录的例子，没有一张目录职责表。 |
| 第三方库管理 | 部分覆盖 | `packages.md` 全篇 | 详见第六节。 |
| Debug 与 Release | 部分覆盖 | `terminal.md:19,49`、`07-build/README.md:98`、`01-clion/debugging.md:87` | 没有对照两种配置的实际编译参数，没有讲不设置构建类型时是空值。 |
| 编译器优化 | 仅有提及 | `01-clion/debugging.md:87` | 没有出现 `-O0`、`-O2`、`-O3`、`-g`、`NDEBUG`。Infinity 手写了这些参数（`CMakeLists.txt:229-242`）。 |
| Clang | 仅有提及 | `01-clion/README.md:53` | 没有说明 Apple Clang 和 Homebrew LLVM Clang 是两个不同的发行版。 |
| GCC | 完全缺失 | 无 | Infinity 的工具链文件依赖 GCC 的运行库（`cmake/toolchains/arm64-linux.cmake:12`）。 |
| LLVM | 仅有提及 | `07-build/README.md:102` | 无解释。 |
| Ninja | 基本覆盖 | `01-clion/README.md:51`、`cmake/README.md:36-37` | 无。 |
| Make | 完全缺失 | 无 | `12-mini-engine/README.md:187` 的命令没有写 `-G`，本机实测选中的正是 Unix Makefiles。 |
| LLDB | 基本覆盖 | `01-clion/README.md:51,101-125`、`01-clion/debugging.md` | 通过 CLion 使用，足够。 |
| compile_commands.json | 基本覆盖 | `projects.md:53-64` | 无。实测输出与讲义一致。 |
| 分步观察实验 | 部分覆盖 | `07-build/README.md:27-55` | 有 `-E`、`-S`、`-c`，没有 `nm`、`otool`、`ar`、`file`。 |

### 3.2 B 组：CMake 基础语言

| 知识点 | 状态 | 讲义位置 | 缺什么 |
| --- | --- | --- | --- |
| CMake 是什么 | 基本覆盖 | `01-clion/README.md:51`、`cmake/README.md:3` | 没有一句话点明「CMake 自己不编译代码，它只负责生成规则」。 |
| 与编译器的关系 | 基本覆盖 | `cmake/README.md:36-37` | 无。 |
| 与 Ninja 的关系 | 基本覆盖 | `cmake/README.md:36-37`、`01-clion/README.md:51` | 无。 |
| CMakeLists.txt 的执行过程 | 基本覆盖 | `targets.md:11`、`language.md:17` | 讲了「当场进入子目录」和「顺序有影响」，没有完整的一次自上而下跟踪。 |
| 命令基本语法 | 完整覆盖 | `language.md:3-7` | 无。 |
| 参数分隔 | 完整覆盖 | `language.md:3,19-39` | 无。 |
| 字符串与引号 | 完整覆盖 | `language.md:19-39`、`words.cmake` | 无。实测输出一致。 |
| 普通变量 | 基本覆盖 | `language.md:39`、`options.md:34` | 无。 |
| 缓存变量 | 基本覆盖 | `terminal.md:18`、`options.md:34,62-71`、`packages.md:37` | 没有「普通变量会遮住同名缓存变量」的说明。Infinity 的 `CMakeLists.txt:199-203` 正好依赖这一点。 |
| 环境变量 | 仅有提及 | `projects.md:73` | 没有示例。 |
| 变量展开 | 完整覆盖 | `language.md:31-39` | 无。 |
| 变量作用域 | 基本覆盖 | `language.md:55-64`、`scope.cmake` | `add_subdirectory` 的作用域只有一句，没有实验。 |
| 列表 | 完整覆盖 | `language.md:41-53`、`list.cmake` | 无。 |
| 条件 | 基本覆盖 | `language.md:66-84` | 没有讲 `if(变量名)` 和 `if("${变量名}")` 的差别，没有 `IN_LIST`、`VERSION_GREATER_EQUAL`。 |
| 循环 | 部分覆盖 | `language.md:51-53`、`projects.md:46` | 只有 `foreach`，没有 `continue()`、`break()`、`RANGE`、`while`。 |
| 函数 | 基本覆盖 | `language.md:23,57-64` | 没有带形参的函数示例，没有 `ARGN`。 |
| 宏 | 仅有提及 | `language.md:64` | 只有半句。 |
| 参数解析 | 部分覆盖 | `projects.md:14-25` | 只读 Hector 的一行，没有可运行的小脚本。 |
| 生成器表达式 | 部分覆盖 | `packages.md:69` | 只解释了 `$<TARGET_FILE:...>`，没有观察实验。 |
| Policy | 仅有提及 | `projects.md:81`、`language.md:11` | 没有解释 `cmake_minimum_required` 的版本区间怎样决定策略取值。 |
| 配置、生成、构建三阶段的区别 | 部分覆盖 | `cmake/README.md:34-39`、`options.md:19,73`、`projects.md:82` | 分散在三处，没有一个把三个阶段放在同一份清单里对照的实验。 |

### 3.3 D 组：工程实践

| 知识点 | 状态 | 讲义位置 | 缺什么 |
| --- | --- | --- | --- |
| PRIVATE、PUBLIC、INTERFACE 的含义 | 基本覆盖 | `07-build/README.md:71-77`、`targets.md:41-51`、`12-mini-engine/README.md:168` | 表格和两人比喻都正确，实测现象一致。 |
| 依赖传递 | 部分覆盖 | `targets.md:51` | 只有两层目标。没有三层链条，学生看不到「传给下一位」的实际效果。没有讲链接这一侧的传递。 |
| 普通库 | 基本覆盖 | `targets.md:35,64` | 无。 |
| 接口库 | 仅有提及 | `targets.md:65` | 没有示例。 |
| 对象库 | 仅有提及 | `targets.md:66` | 没有示例。 |
| 导入目标 | 仅有提及 | `packages.md:15` | 用了 `Threads::Threads`，只说它是「目标名」，没有说明它不是本工程编出来的。 |
| 目标属性与使用要求 | 部分覆盖 | `language.md:13,17`、`options.md:50` | 没有讲「`target_*` 命令其实是在写属性」，没有 `get_target_property`。 |
| FILE_SET CXX_MODULES | 部分覆盖 | `07-build/README.md:114`、`targets.md:67` | 只讲了默认的公有文件集。命名文件集、`TYPE` 关键字、私有文件集都没有讲。 |
| 依赖扫描 | 仅有提及 | `07-build/README.md:102` | 只说「第二个工具负责识别谁导入了哪个模块」。 |
| import std | 完全缺失 | 无 | Infinity 的根清单前 13 行都在为它做准备。 |
| BMI | 完全缺失 | 无 | BMI 指编译器为模块接口生成的二进制接口文件，Clang 下扩展名是 `.pcm`。实测构建目录里能找到 `lesson.geometry.pcm`，讲义没有带学生去看。 |
| CMakePresets.json | 完整覆盖 | `terminal.md:54-73`、`04-options/CMakePresets.json` | 无。实测五条命令全部通过。 |
| CMakeUserPresets.json | 完全缺失 | 无 | 无。 |
| Toolchain | 仅有提及 | `projects.md:70-74`、`01-clion/README.md:43-53` | CLion 的工具链设置讲了，CMake 的工具链文件只讲了变量从哪里来。 |
| CMAKE_PREFIX_PATH | 部分覆盖 | `packages.md:26`、`11-frameworks/README.md:88,93` | 讲了用法，但本机实测不传这个参数也能找到三个包，讲义没有说明这一点。 |
| CMAKE_MODULE_PATH | 仅有提及 | `projects.md:44`、`packages.md:22` | 没有示例。 |
| CMAKE_SOURCE_DIR | 基本覆盖 | `targets.md:17` | 只有表格，没有打印实验。 |
| PROJECT_SOURCE_DIR | 基本覆盖 | `targets.md:21` | 同上。 |
| CMAKE_CURRENT_SOURCE_DIR | 基本覆盖 | `targets.md:18` | 同上。 |
| CMAKE_CURRENT_BINARY_DIR | 基本覆盖 | `targets.md:20`、`options.md:41` | 同上。 |
| CMAKE_BUILD_TYPE | 部分覆盖 | `terminal.md:19,49` | 没有讲四种取值，没有讲空值，没有对照编译参数。 |
| CMAKE_CXX_STANDARD | 完整覆盖 | `language.md:13,17`、`01-clion/README.md:69` | 无。 |
| CMAKE_CXX_STANDARD_REQUIRED | 基本覆盖 | `language.md:14` | 无。 |
| CMAKE_CXX_EXTENSIONS | 基本覆盖 | `language.md:15` | 没有指出 Infinity 把它设成了 `ON`。 |
| CMAKE_EXPORT_COMPILE_COMMANDS | 基本覆盖 | `projects.md:55-64` | 无。 |
| Protobuf 与 gRPC 代码生成 | 完整覆盖 | `packages.md:54-71`、`projects.md:29-40`、`11-frameworks/README.md:66-163` | 无。两种写法都讲了，实测通过。 |
| find_package 的 Config 模式与 Module 模式 | 基本覆盖 | `packages.md:17-26` | 没有带学生去看 `/opt/homebrew/lib/cmake/` 下真实的配置文件，没有 `--debug-find`。 |
| vcpkg | 仅有提及 | `projects.md:70-74`、`source-guide/Infinity.md:88` | 没有解释清单模式、三元组和覆盖端口。 |
| Homebrew | 仅有提及 | `07-build/README.md:102`、`11-frameworks/README.md:85` | 没有 `brew list`、`brew info`、`brew --prefix`。 |
| 单元测试接入 | 基本覆盖 | `tests.md`、`11-frameworks/README.md:183-216` | 框架来源依赖 Hector 的构建目录。 |
| 性能测试接入 | 部分覆盖 | `11-frameworks/README.md:218-235` | 复用的是别的工程已经编好的库，学生无法迁移。 |
| ASan、UBSan、TSan | 仅有提及 | `07-build/README.md:98`、`projects.md:27` | 没有任何一个开启检查器的实验。 |
| 不同编译器和构建配置的管理 | 部分覆盖 | `terminal.md:45-52`、`01-clion/debugging.md:83-100` | 讲了「换编译器用新目录」，没有讲模块练习为什么必须换编译器。 |

## 四、「指令 × 14 问」评分表

十四个问题的编号如下。①解决什么问题。②为什么需要。③基本语法。④每个参数的含义。⑤哪些必填。⑥哪些可选。⑦默认行为。⑧在哪个阶段执行。⑨作用范围。⑩最终改变了什么。⑪最小可运行示例。⑫改某个参数后的变化。⑬常见错误。⑭Hector 或 Infinity 的实际用法。

评分只看讲义正文是否真的回答了这个问题。指令只在清单里出现、讲义没有解释的，一律记为「无」。最后一列是我对「学生读完能否自己写出这条指令」的判断。

| 指令 | ① | ② | ③ | ④ | ⑤ | ⑥ | ⑦ | ⑧ | ⑨ | ⑩ | ⑪ | ⑫ | ⑬ | ⑭ | 能否自己写 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| `cmake_minimum_required` | 有 | 部分 | 有 | 部分 | 无 | 无 | 无 | 无 | 无 | 部分 | 有 | 无 | 无 | 有 | 能照抄 |
| `project` | 有 | 部分 | 有 | 部分 | 无 | 部分 | 有 | 部分 | 部分 | 有 | 有 | 有 | 无 | 部分 | 能 |
| `set` | 有 | 部分 | 有 | 部分 | 无 | 部分 | 无 | 无 | 有 | 有 | 有 | 有 | 部分 | 有 | 能 |
| `unset` | 无 | 无 | 无 | 无 | 无 | 无 | 无 | 无 | 无 | 无 | 无 | 无 | 无 | 无 | 不能 |
| `option` | 有 | 有 | 有 | 有 | 有 | 有 | 有 | 部分 | 部分 | 有 | 有 | 有 | 有 | 部分 | 能 |
| `message` | 有 | 部分 | 部分 | 部分 | 无 | 无 | 无 | 无 | 无 | 有 | 有 | 无 | 无 | 部分 | 能 |
| `include` | 部分 | 无 | 部分 | 无 | 无 | 无 | 无 | 无 | 有 | 无 | 无 | 无 | 无 | 有 | 不能 |
| `add_subdirectory` | 有 | 有 | 有 | 有 | 部分 | 有 | 有 | 有 | 有 | 有 | 有 | 无 | 无 | 部分 | 能 |
| `add_executable` | 有 | 有 | 有 | 有 | 无 | 无 | 无 | 有 | 无 | 有 | 有 | 有 | 有 | 部分 | 能 |
| `add_library` | 有 | 有 | 有 | 有 | 部分 | 有 | 有 | 有 | 无 | 有 | 有 | 部分 | 部分 | 有 | 能 |
| `target_sources` | 部分 | 部分 | 有 | 部分 | 无 | 无 | 无 | 无 | 无 | 部分 | 有 | 无 | 无 | 有 | 只能照抄模块写法 |
| `target_include_directories` | 有 | 有 | 有 | 有 | 无 | 部分 | 无 | 部分 | 有 | 有 | 有 | 有 | 有 | 有 | 能 |
| `target_link_libraries` | 有 | 有 | 有 | 有 | 无 | 无 | 无 | 部分 | 部分 | 部分 | 有 | 无 | 部分 | 有 | 能写两层，三层不会 |
| `target_link_directories` | 部分 | 无 | 无 | 无 | 无 | 无 | 无 | 无 | 无 | 部分 | 无 | 无 | 无 | 有 | 不能 |
| `target_compile_features` | 有 | 部分 | 有 | 部分 | 无 | 无 | 无 | 无 | 部分 | 部分 | 有 | 无 | 无 | 无 | 能照抄 |
| `target_compile_definitions` | 有 | 部分 | 部分 | 部分 | 无 | 无 | 无 | 无 | 无 | 有 | 有 | 无 | 无 | 无 | 能照抄 |
| `target_compile_options` | 有 | 部分 | 有 | 部分 | 无 | 无 | 无 | 有 | 无 | 部分 | 无 | 无 | 无 | 有 | 不能 |
| `target_link_options` | 有 | 部分 | 有 | 部分 | 无 | 无 | 无 | 有 | 无 | 部分 | 无 | 无 | 无 | 有 | 不能 |
| `set_target_properties` | 有 | 部分 | 有 | 有 | 无 | 无 | 无 | 无 | 部分 | 有 | 有 | 部分 | 无 | 有 | 能 |
| `get_target_property` | 无 | 无 | 无 | 无 | 无 | 无 | 无 | 无 | 无 | 无 | 无 | 无 | 无 | 无 | 不能 |
| `find_package` | 有 | 有 | 有 | 有 | 部分 | 有 | 有 | 有 | 无 | 部分 | 有 | 无 | 有 | 有 | 能找系统已有的包 |
| `find_library` | 部分 | 无 | 部分 | 无 | 无 | 无 | 无 | 无 | 无 | 无 | 无 | 无 | 无 | 无 | 不能 |
| `find_path` | 部分 | 无 | 部分 | 无 | 无 | 无 | 无 | 无 | 无 | 无 | 无 | 无 | 无 | 无 | 不能 |
| `find_program` | 部分 | 无 | 部分 | 无 | 无 | 无 | 无 | 无 | 无 | 部分 | 无 | 无 | 无 | 部分 | 不能 |
| `configure_file` | 有 | 有 | 有 | 有 | 无 | 部分 | 有 | 有 | 有 | 有 | 有 | 有 | 部分 | 有 | 能 |
| `add_custom_command` | 有 | 有 | 有 | 有 | 部分 | 部分 | 无 | 有 | 有 | 有 | 有 | 部分 | 无 | 有 | 能 |
| `add_custom_target` | 有 | 部分 | 部分 | 部分 | 无 | 部分 | 有 | 有 | 无 | 有 | 有 | 无 | 无 | 有 | 能照抄 |
| `add_dependencies` | 有 | 部分 | 部分 | 部分 | 无 | 无 | 无 | 部分 | 无 | 部分 | 无 | 无 | 部分 | 有 | 不能 |
| `execute_process` | 有 | 部分 | 部分 | 部分 | 无 | 无 | 无 | 有 | 无 | 部分 | 无 | 无 | 无 | 有 | 不能 |
| `file` | 部分 | 无 | 部分 | 部分 | 无 | 无 | 无 | 无 | 无 | 部分 | 无 | 无 | 无 | 有 | 不能 |
| `list` | 有 | 部分 | 有 | 有 | 无 | 无 | 无 | 无 | 无 | 有 | 有 | 有 | 无 | 有 | 能 |
| `string` | 部分 | 无 | 部分 | 部分 | 无 | 无 | 无 | 无 | 无 | 部分 | 无 | 无 | 无 | 有 | 不能 |
| `function` | 有 | 部分 | 有 | 部分 | 无 | 无 | 无 | 有 | 有 | 有 | 有 | 有 | 无 | 有 | 能写无参函数 |
| `macro` | 部分 | 无 | 无 | 无 | 无 | 无 | 无 | 无 | 部分 | 无 | 无 | 无 | 无 | 无 | 不能 |
| `cmake_parse_arguments` | 有 | 部分 | 有 | 有 | 部分 | 无 | 无 | 无 | 无 | 有 | 无 | 无 | 无 | 有 | 不能 |
| `enable_testing` | 有 | 部分 | 有 | 无 | 无 | 无 | 无 | 无 | 有 | 部分 | 有 | 无 | 无 | 部分 | 能照抄 |
| `add_test` | 有 | 有 | 有 | 有 | 无 | 有 | 有 | 部分 | 无 | 有 | 有 | 有 | 有 | 部分 | 能 |
| `set_tests_properties` | 有 | 有 | 有 | 部分 | 无 | 无 | 有 | 无 | 无 | 有 | 有 | 有 | 部分 | 部分 | 能 |
| `FetchContent` 三条命令 | 有 | 部分 | 部分 | 部分 | 无 | 无 | 无 | 有 | 无 | 部分 | 无 | 无 | 无 | 有 | 不能 |
| `gtest_discover_tests` | 有 | 有 | 部分 | 无 | 无 | 无 | 无 | 部分 | 无 | 部分 | 无 | 无 | 无 | 有 | 不能 |
| `protobuf_generate` | 有 | 有 | 有 | 有 | 无 | 无 | 无 | 部分 | 无 | 有 | 有 | 无 | 部分 | 部分 | 能照抄 |
| `include_directories` | 部分 | 无 | 无 | 无 | 无 | 无 | 无 | 无 | 有 | 无 | 无 | 无 | 无 | 有 | 不能 |
| `add_compile_options` 等目录级命令 | 无 | 无 | 无 | 无 | 无 | 无 | 无 | 无 | 无 | 无 | 无 | 无 | 无 | 无 | 不能 |
| `ExternalProject` | 无 | 无 | 无 | 无 | 无 | 无 | 无 | 无 | 无 | 无 | 无 | 无 | 无 | 无 | 不能 |
| `install` | 无 | 无 | 无 | 无 | 无 | 无 | 无 | 无 | 无 | 无 | 无 | 无 | 无 | 无 | 不能 |
| `export` | 无 | 无 | 无 | 无 | 无 | 无 | 无 | 无 | 无 | 无 | 无 | 无 | 无 | 无 | 不能 |

从这张表可以读出三条规律。

1. **⑤必填项、⑥可选项、⑦默认行为三列几乎全是「无」。** 讲义的写法是「给出一种常用形式」，没有告诉学生哪些词可以省、省掉后会怎样。学生遇到真实工程里的变体（例如 Infinity 的 `target_link_libraries(unit_test infinity_core ...)` 不写任何关键字）时没有依据去判断。
2. **⑬常见错误一列只有 5 个指令是「有」。** 学生最需要的恰恰是「报错长什么样、从哪里查起」。
3. **⑭真实用法一列的「有」集中在 `projects.md` 这一篇阅读材料里。** 这些指令大多同时在⑪最小示例一列是「无」，也就是说学生只读过，没有亲手运行过。`target_compile_options`、`target_link_options`、`execute_process`、`file`、`string`、`add_dependencies`、`cmake_parse_arguments`、`FetchContent` 都属于这种情况。

## 五、命令行参数覆盖表

`terminal.md` 已经按「配置、构建、查看缓存、预设」四类组织，并且每一类都有可重复执行的命令，这一点做得好。缺的是一张集中的速查表，以及排查问题用的那一组参数。本机 `cmake --help` 确认下表所有参数在 CMake 4.5.0 中都存在。

| 参数 | 状态 | 讲义位置 | 是否有可重复实验 | 缺什么 |
| --- | --- | --- | --- | --- |
| `-S` | 完整覆盖 | `terminal.md:15` | 有 | 无。 |
| `-B` | 完整覆盖 | `terminal.md:16` | 有 | 无。 |
| `-G` | 基本覆盖 | `terminal.md:17` | 有 | 没有讲省略时的默认值。`12-mini-engine/README.md:187` 省略后本机实测得到 Unix Makefiles。 |
| `-D` | 完整覆盖 | `terminal.md:18-21`、`options.md:48` | 有 | 无。区分了 CMake 缓存的 `-D` 和编译器宏的 `-D`，这一段写得好。 |
| `-P` | 基本覆盖 | `language.md:21` | 有 | 没有讲 `-D变量=值` 必须写在 `-P` 前面，Hector 的测试大量使用这种组合。 |
| `-E` | 仅有提及 | `options.md:95`、`projects.md:37` | 间接 | 只在清单里用过 `-E copy` 和 `-E make_directory`，没有让学生在终端直接执行。 |
| `-N` | 基本覆盖 | `terminal.md:43`、`options.md:68` | 有 | 无。 |
| `-L`、`-LAH` | 基本覆盖 | `terminal.md:39-43` | 有 | 无。 |
| `--build` | 完整覆盖 | `terminal.md:30` | 有 | 无。 |
| `--target` | 完整覆盖 | `terminal.md:30` | 有 | 没有提到缩写 `-t`，Infinity 的文档用的是缩写。 |
| `--parallel`、`-j` | 基本覆盖 | `terminal.md:30` | 有 | 无。 |
| `--verbose` | 基本覆盖 | `terminal.md:30`、`07-build/README.md:83` | 有 | 目标已经是最新时什么都不显示，这一点直到 `projects.md:55` 才解释。 |
| `--config` | 仅有提及 | `terminal.md:49` | 无 | 本机没有多配置生成器可练，可以接受。 |
| `--preset` | 完整覆盖 | `terminal.md:58-73` | 有 | 无。 |
| `--list-presets` | 基本覆盖 | `terminal.md:61` | 有 | 无。 |
| `--fresh` | 基本覆盖 | `terminal.md:52` | 无 | 没有实验。 |
| `--clean-first` | 仅有提及 | `terminal.md:51` | 无 | 无。 |
| `--install` | 完全缺失 | 无 | 无 | Infinity 文档使用 `--target install`（`build_from_source.mdx:125`）。 |
| `--trace`、`--trace-expand` | 完全缺失 | 无 | 无 | 读陌生清单时最有用的排查手段。 |
| `--debug-find`、`--debug-find-pkg` | 完全缺失 | 无 | 无 | 「包明明装了却找不到」时的标准做法。 |
| `--help-command` 等三个帮助参数 | 基本覆盖 | `cmake/README.md:55` | 无 | 无。 |
| `--graphviz` | 完全缺失 | 无 | 无 | 可以直接画出目标依赖图。 |
| `ctest --test-dir` | 完整覆盖 | `tests.md:27` | 有 | 无。 |
| `ctest -N` | 完整覆盖 | `tests.md:28` | 有 | 无。 |
| `ctest -R` | 完整覆盖 | `tests.md:29` | 有 | 无。 |
| `ctest -V` | 完整覆盖 | `tests.md:30` | 有 | 无。 |
| `ctest --output-on-failure` | 完整覆盖 | `tests.md:31` | 有 | 无。 |
| `ctest -j` | 仅有提及 | `tests.md:31` | 无 | 无。 |
| `ctest -C` | 仅有提及 | `terminal.md:49` | 无 | 无。 |
| `ctest --preset` | 基本覆盖 | `terminal.md:64` | 有 | 无。 |
| `ctest -E`、`-L`、`--rerun-failed`、`--no-tests=error` | 完全缺失 | 无 | 无 | Hector 用 `LABELS` 给测试分组，README 用了 `--no-tests=error`。 |

## 六、第三方框架覆盖表

八列问题依次是：它是什么、解决什么问题、为什么需要、如何检查本机是否已有、如何在 CMake 中引入、最小示例、如何在 CLion 中运行、在 Hector 或 Infinity 中的实际用途。两个工程的真实依赖来自 `hector/cmake/HectorDeps.cmake` 和 `infinity/vcpkg.json`、`infinity/CMakeLists.txt:93-131`。

| 框架 | 谁在用 | 是什么 | 解决什么 | 为什么需要 | 检查本机 | CMake 引入 | 最小示例 | CLion 运行 | 真实用途 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| GoogleTest | 两者 | 有 | 有 | 部分 | 部分 | 部分 | 有 | 部分 | 有 |
| GoogleMock | Hector | 无 | 无 | 无 | 无 | 无 | 无 | 无 | 无 |
| Google Benchmark | Hector | 有 | 有 | 有 | 部分 | 部分 | 有 | 无 | 部分 |
| Protobuf | Hector | 有 | 有 | 有 | 无 | 有 | 有 | 无 | 有 |
| gRPC | Hector | 有 | 有 | 部分 | 无 | 有 | 有 | 无 | 有 |
| Abseil | 两者 | 有 | 有 | 部分 | 无 | 有 | 有 | 无 | 部分 |
| spdlog | 两者 | 部分 | 有 | 部分 | 部分 | 部分 | 有 | 无 | 部分 |
| fmt | Infinity | 无 | 无 | 无 | 无 | 无 | 无 | 无 | 无 |
| RocksDB | Infinity | 部分 | 部分 | 无 | 无 | 部分 | 无 | 无 | 部分 |
| Boost（asio 组件） | Infinity | 无 | 无 | 无 | 无 | 部分 | 无 | 无 | 无 |
| Thrift | Infinity | 部分 | 部分 | 无 | 无 | 无 | 无 | 无 | 部分 |
| vcpkg | Infinity | 部分 | 部分 | 无 | 无 | 部分 | 无 | 无 | 部分 |
| Homebrew（作为包来源） | Hector | 无 | 无 | 无 | 无 | 部分 | 无 | 无 | 部分 |
| jemalloc 与 pkg-config | Infinity | 无 | 无 | 无 | 无 | 无 | 无 | 无 | 无 |
| Arrow、Parquet、simdjson、nlohmann_json、CLI11、re2、roaring、oatpp、OpenSSL、ZLIB 等 | Infinity | 无 | 无 | 无 | 无 | 无 | 无 | 无 | 无 |
| clang-format、clang-tidy | Hector | 部分 | 部分 | 无 | 无 | 部分 | 无 | 无 | 有 |

对这张表的说明如下。

- **GoogleTest、Benchmark、spdlog 的「检查本机」和「CMake 引入」只能给「部分」。** 讲义检查的是 Hector 构建目录里有没有这三个子目录（`11-frameworks/README.md:173-174`），引入方式是对别的工程的构建目录执行 `add_subdirectory` 和 `find_package ... PATHS`。这在本机实测可用，但学生学不到可迁移的做法。
- **Protobuf、gRPC、Abseil 的引入和最小示例是全课程第三方部分做得最好的。** `find_package(... CONFIG REQUIRED)` 加导入目标的写法与 Hector 一致，实测通过。缺的是「检查本机」这一列：讲义没有让学生执行 `brew list --versions protobuf grpc abseil`，也没有让学生去看 `/opt/homebrew/lib/cmake/protobuf/` 这个目录。
- **CLion 一列几乎全空。** 只有 `01-clion/debugging.md:94-100` 演示了为 `LESSON_DEPS` 新增构建配置，并且讲义自己注明没有实际构建。`LEARN_RPC` 和 `LEARN_MODULES` 两个开关在 CLion 里怎样打开没有讲，其中模块练习还需要把 CLion 的工具链换成 Homebrew LLVM。
- **Infinity 最后一行的十余个库不需要逐个讲。** 但学生需要一张「包名、`find_package` 的名字、链接时的目标名」三者对照表，因为这三个名字经常不同，例如 vcpkg 里叫 `abseil`，`find_package` 写 `absl`，链接时写 `absl::log`。`source-guide/Infinity.md:88` 只对 RocksDB 做了这件事。

## 七、具体问题清单

优先级含义：P0 指技术错误、无法运行、关键操作无法复现或核心前置缺失；P1 指重要知识缺失、核心原理没讲、明显断层、高频真实写法没教或无法独立完成操作；P2 指缺示例、注释、练习或图示；P3 指可选进阶。本次没有发现 P0。

### P1-01　第三方测试框架的唯一练习依赖另一个工程的构建目录

- **文件路径**：`11-frameworks/README.md`、`11-frameworks/quality/CMakeLists.txt`、`07-build/cmake/packages.md`、`01-clion/debugging.md`
- **章节名**：第 11 章第 3 节「怎样知道改动是对的，又真的更快？」；`packages.md`「已经拿到 GoogleTest 源码和 Benchmark 的构建结果」「只有名字和仓库地址怎么办？」
- **行号**：`11-frameworks/README.md:170-179`、`quality/CMakeLists.txt:2-6`、`packages.md:28-52`、`debugging.md:97`
- **原文**：「下面的例子直接使用本机 Hector 构建目录里已经有的依赖」「`deps="$PWD/../Hector/build/release/_deps"`」「若本机清理过这个目录，就先用上面的标准库练习」
- **问题表现**：GoogleTest、Google Benchmark、spdlog 三个框架的引入方式是读取 `../Hector/build/release/_deps` 下的源码和已编译产物。`debugging.md` 第 97 行还写死了绝对路径 `/Users/zhanghongze/Projects/Hector/build/release/_deps`。
- **为什么是问题**：构建目录是随时可以删除的产物，课程把它当成了依赖来源。更重要的是，这种写法无法迁移到学生自己的工程。`FetchContent` 是 Hector 真正使用的做法，讲义却只有一段文字描述，没有任何可运行的清单。
- **初学者在哪一步困惑**：学生想给自己的新工程加 GoogleTest 时，身边没有 `googletest-src` 目录，不知道第一步该做什么。学生也会误以为「引入第三方库」就是「找到别人下载好的文件夹」。
- **Hector 或 Infinity 对应证据**：`hector/cmake/HectorDeps.cmake:5,27-54` 使用 `FetchContent_Declare` 加 `FetchContent_MakeAvailable`。`infinity/CMakeLists.txt:105` 使用 `find_package(GTest CONFIG REQUIRED)`，库由 vcpkg 提供（`vcpkg.json:17`）。
- **应补充什么**：一份自带 `FetchContent` 的独立小工程；一段说明「配置阶段会联网下载，下载结果放在构建目录的 `_deps` 下」；一段说明怎样用 `-DFETCHCONTENT_SOURCE_DIR_GOOGLETEST=路径` 复用已有源码以避免重复下载；`find_package(GTest CONFIG REQUIRED)` 这种写法与它的前提（先 `brew install googletest`，需征得使用者同意）。
- **建议 Demo**：第九节的实验 E6「从零搭建带 GoogleTest 的多目录工程」，清单已实测通过。
- **放在哪章**：新增 `07-build/05-scratch/`，讲解写进 `packages.md` 的「只有名字和仓库地址怎么办？」一节。
- **优先级**：P1。Hector 的 `build/release` 一旦被清理，本节无法运行并且没有替代做法，届时升级为 P0。
- **修订后如何验证**：把课程目录复制到一台没有 Hector 目录的环境，按讲义命令配置并构建新实验，`ctest` 应列出每个 GoogleTest 用例并全部通过。

### P1-02　没有一份「根清单加多个子目录清单」的从零样板

- **文件路径**：`07-build/README.md`、`07-build/02-library/CMakeLists.txt`、`12-mini-engine/CMakeLists.txt`、`07-build/cmake/README.md`
- **章节名**：第 7 章第 2 节「项目变大以后，文件夹、包和库是什么关系？」；`cmake/README.md`「先看一份只有三行的清单」
- **行号**：`07-build/README.md:57-90`、`02-library/CMakeLists.txt:1-13`、`12-mini-engine/CMakeLists.txt:1-17`、`cmake/README.md:9-28`
- **原文**：「逐行读库的清单。`add_library` 先声明库和它的源文件……」
- **问题表现**：课程里能独立配置的样板只有三行的单文件工程和 `04-options`。带库的两个例子（`02-library` 和 `12-mini-engine`）都是总工程的子目录，自身没有 `cmake_minimum_required`、`project`、语言标准和 `enable_testing()`，并且把库、应用、测试写在同一份清单里。
- **为什么是问题**：学生的目标是独立搭建多模块工程。真实工程的结构是「根清单做全局设置，再用 `add_subdirectory` 进入 `src`、`tests`、`bench`」，课程没有任何一个学生能整体复制走的同构样板。
- **初学者在哪一步困惑**：把 `02-library` 复制到空目录后直接配置，CMake 会警告缺少 `project()` 和 `cmake_minimum_required()`。学生不知道哪些行属于根清单、哪些行属于子清单，也不知道子清单里的 `include` 目录该怎样写才能被别的子目录找到。
- **Hector 或 Infinity 对应证据**：`hector/CMakeLists.txt:39-43` 进入 `proto`、`src`、`tests`、`bench`；`hector/src/CMakeLists.txt:1-6` 再进入六个模块目录；`hector/tests/common/CMakeLists.txt:1` 在子目录里向上级已创建的目标追加源文件。
- **应补充什么**：一份完整的四清单样板，并逐行标注「这一行只能写在根清单」「这一行写在哪个子清单都可以」；说明子清单里用 `"${PROJECT_SOURCE_DIR}/include"` 定位公共头文件；说明 `enable_testing()` 必须在根清单并且在进入 `tests` 之前。
- **建议 Demo**：第九节实验 E6。
- **放在哪章**：新增 `07-build/05-scratch/`，在 `07-build/README.md` 第 3 节后增加一节「自己从空目录搭一遍」。
- **优先级**：P1。
- **修订后如何验证**：请一位没有读过本报告的人只看新增章节，在空目录里敲出全部文件，`cmake`、`cmake --build`、`ctest` 三条命令一次通过。

### P1-03　依赖传递只演示了两层，学生看不到「传给下一位」

- **文件路径**：`07-build/README.md`、`07-build/cmake/targets.md`、`12-mini-engine/README.md`
- **章节名**：`targets.md`「每个 PUBLIC 到底是给谁看的？」
- **行号**：`07-build/README.md:71-77`、`targets.md:41-60`、`12-mini-engine/README.md:168`
- **原文**：「`PRIVATE` 管的是乙还会不会把要求继续交给下一位。静态库内部依赖的其他库仍可能要参加最终链接，这张表只讨论编译时的头文件路径。」
- **问题表现**：说法本身正确，实验也能复现。但是示例里只有库和应用两层，不存在「下一位」。关键字的实验只做在 `target_include_directories` 上，没有做在 `target_link_libraries` 上。
- **为什么是问题**：真实工程里最需要判断的正是 `target_link_libraries(甲 PUBLIC 乙 PRIVATE 丙)` 这种写法。两层示例下，`target_link_libraries(s07_app PRIVATE s07_math)` 写成 `PUBLIC` 结果完全一样，学生无法通过实验建立判断标准。「可能仍要参加最终链接」这句话没有给出可观察的证据。
- **初学者在哪一步困惑**：读到 `hector/src/core/CMakeLists.txt:20-21` 时，不明白为什么 `hector_index` 是 `PUBLIC` 而 `hector_distance` 是 `PRIVATE`，也不明白 `hectord` 只链接了 `hector_server` 为什么还能用到 `hector_core` 的模块。
- **Hector 或 Infinity 对应证据**：`hector/src/core/CMakeLists.txt:20-21`、`hector/src/server/CMakeLists.txt:4-6,10`、`hector/src/storage/CMakeLists.txt:9-10`。反例是 `infinity/src/CMakeLists.txt:425-468`，它不写关键字并且把全部依赖在每个可执行目标上重复列一遍。
- **应补充什么**：三个目标的链条实验，同一份清单只换一个关键字，观察中间库和最终应用各自能否找到底层库的头文件，以及最终链接命令里是否仍有底层库。再补一句判断标准：「我的公共头文件里用到了它，就写 `PUBLIC`；只有我的 `.cpp` 里用到，就写 `PRIVATE`」。
- **建议 Demo**：第九节实验 E3，讲解示例见 9.2。三种关键字的输出我已实测。
- **放在哪章**：新增 `07-build/06-visibility/`，讲解接在 `targets.md` 第 51 行之后。
- **优先级**：P1。
- **修订后如何验证**：按讲义分别用三个关键字配置并运行 `app`，屏幕上两行「找得到」的答案应与讲义表格逐格一致。

### P1-04　符号、名字修饰、重复定义、ODR、ABI 没有讲，也没有 `nm` 实验

- **文件路径**：`07-build/README.md`
- **章节名**：第 7 章第 1 节「我明明写了函数，为什么还会找不到？」及小节「亲手让链接失败一次」
- **行号**：`07-build/README.md:21,34,44-50`
- **原文**：「不要把普通的非内联函数定义整段放进两边都会包含的头文件，否则链接时可能有两份同名定义。」「你只要在名字里找到 square 就行。」
- **问题表现**：重复定义只有一句警告，没有实验。`-S` 的输出里出现了 `__Z6squarei`，讲义让学生忽略它。链接报错里出现 `Undefined symbols`，讲义没有解释「符号」这个词。全部讲义没有出现 ODR、ABI、名字修饰，也没有 `nm`、`otool`、`ar`。
- **为什么是问题**：未定义引用和重复定义是初学者最常遇到的两类链接错误，课程只覆盖了前一种。不理解名字修饰，就无法解释「声明写 `int`、定义写 `long` 时为什么是链接报错而不是编译报错」，`12-mini-engine/README.md:166` 恰好提到了这种情况却没有解释原因。
- **初学者在哪一步困惑**：第一次把函数体写进头文件并被两个源文件包含时，看到 `duplicate symbol` 不知道从哪里查起。读 Hector 的注释「同一个 inline 函数在不同编译单元里布局不同（ODR 违规）」时完全没有背景。
- **Hector 或 Infinity 对应证据**：`hector/cmake/HectorSanitizers.cmake:23-28` 用注释解释了一次真实的 ODR 与 ABI 事故；`hector/proto/CMakeLists.txt:31-35` 是同类问题；`infinity/CMakeLists.txt:91` 的 `-static-libstdc++` 涉及标准库 ABI。
- **应补充什么**：用 `nm -C` 对照 `main.o` 里的 `U square(int)` 和 `square.o` 里的 `T square(int)`；去掉 `-C` 看修饰后的名字并解释参数类型被编码进了名字；重复定义的受控实验和 `inline` 的修复；各用三四句话定义 ODR 和 ABI，并指回 Hector 的那段注释。
- **建议 Demo**：第九节实验 E1 和 E2，讲解示例见 9.4。命令和输出我已实测。
- **放在哪章**：`07-build/README.md` 第 1 节「亲手让链接失败一次」之后，新增 `07-build/01-pair/` 旁的 `07-build/07-symbols/`。
- **优先级**：P1。
- **修订后如何验证**：按讲义命令执行，`nm -C` 应显示一行 `U square(int)` 和一行 `T square(int)`；重复定义实验应报 `duplicate symbol 'twice(int)'`，加上 `inline` 后输出 6。

### P1-05　配置、生成、构建三个阶段没有放在一起对照

- **文件路径**：`07-build/cmake/README.md`、`07-build/cmake/options.md`、`07-build/cmake/packages.md`、`07-build/cmake/projects.md`
- **章节名**：`cmake/README.md`「对着 CLion 认出这四件事」；`options.md`「有的文件为什么要等到构建时才出现？」
- **行号**：`cmake/README.md:34-39`、`options.md:19,73-97`、`packages.md:69`、`projects.md:82`
- **原文**：「配置时 CMake 读清单、找工具并登记目标。生成时它把这些决定写成具体的构建规则。」「直接用 `message` 打印前一种写法，往往只会看到表达式原文。」
- **问题表现**：三个阶段的说法散落在四篇讲义里，每处只讲其中两个阶段的对比。「生成阶段」只在表格的一个单元格里出现过一次。
- **为什么是问题**：学生读真实清单时反复需要回答「这一行什么时候执行」。`execute_process` 在配置时执行，生成器表达式在生成时求值，`add_custom_command` 在构建时执行，三者混在同一份清单里。没有统一的心智模型，学生会把它们都当成「读到就执行」。
- **初学者在哪一步困惑**：在清单里写 `message(STATUS "$<TARGET_FILE:app>")` 想打印程序路径，只看到尖括号原文。在 `add_custom_command` 里写的命令，重新配置后发现没有执行。
- **Hector 或 Infinity 对应证据**：同一个文件里三个阶段并存的例子是 `hector/proto/CMakeLists.txt`：第 4 到 11 行的 `set` 在配置时执行，第 20 行的 `$<TARGET_FILE:...>` 在生成时求值，第 13 到 24 行的命令在构建时执行。`infinity/CMakeLists.txt:55,166-181` 的 `execute_process` 在配置时执行。
- **应补充什么**：一份十几行的清单，四条语句分别带「配置」「生成」「构建」「运行」标签，学生执行三条命令并对照每条标签出现的时刻。
- **建议 Demo**：第九节实验 E4，讲解示例见 9.3。输出我已实测。
- **放在哪章**：`07-build/cmake/README.md` 第 39 行表格之后，实验目录 `07-build/08-phases/`。
- **优先级**：P1。
- **修订后如何验证**：配置后 `where.txt` 存在而 `hello` 不存在；构建时才出现「构建」标签；第二次构建显示 `ninja: no work to do.`。

### P1-06　模块构建机制只讲了最简单的一种写法

- **文件路径**：`07-build/README.md`、`07-build/cmake/targets.md`、`07-build/03-module/CMakeLists.txt`
- **章节名**：第 7 章第 4 节「直接导入一个 C++20 模块」；`targets.md`「还会看到哪些库和源文件？」
- **行号**：`07-build/README.md:100-116`、`targets.md:67`、`03-module/CMakeLists.txt:1-6`
- **原文**：「构建清单用 `FILE_SET CXX_MODULES` 列出接口文件，构建工具才能安排好先编译谁。」「没有这套工具时，先读源码就能继续下一章。」
- **问题表现**：讲义只覆盖 `PUBLIC FILE_SET CXX_MODULES FILES ...` 这一种形式。命名文件集、`TYPE` 关键字、私有文件集、模块接口的二进制产物（BMI）、依赖扫描的过程、`import std` 的三个变量都没有出现。讲义也没有说明为什么这一节必须换成 Homebrew LLVM。
- **为什么是问题**：两个工程都以命名模块为主体，这是读懂两份清单的共同前提。Hector 最新分支的 `src/index/CMakeLists.txt:8` 已经在用私有的命名文件集，Infinity 则全部使用命名文件集。学生拿着讲义的唯一形式去对照，第一眼就对不上。
- **初学者在哪一步困惑**：看到 `PRIVATE FILE_SET index_private TYPE CXX_MODULES FILES top_k.cppm` 时，不知道 `index_private` 是关键字还是自己起的名字，也不知道这里的 `PRIVATE` 意味着别的库不能导入它。用 Apple Clang 打开模块开关时得到一段很长的报错，讲义没有预告。
- **Hector 或 Infinity 对应证据**：`hector/src/index/CMakeLists.txt:3-8`（公有默认文件集加私有命名文件集）；`infinity/src/CMakeLists.txt:252-254,414-417`；`infinity/CMakeLists.txt:7-13,38`（`CMAKE_EXPERIMENTAL_CXX_IMPORT_STD`、`CMAKE_CXX_MODULE_STD`）；`infinity/CMakeLists.txt:40-42`（强制要求 Ninja）；`infinity/scripts/ymake.sh:253`（`CMAKE_CXX_STDLIB_MODULES_JSON`）。
- **应补充什么**：五件事。第一，文件集的完整语法 `<范围> FILE_SET <名字> [TYPE CXX_MODULES] FILES ...`，并说明名字恰好等于类型名时可以省略 `TYPE`。第二，私有文件集里的模块只能被本目标的源文件导入。第三，带学生看构建输出里的 `Scanning ... for CXX dependencies` 和构建目录里的 `.pcm`、`.ddi`、`.modmap` 三种文件，说明先扫描、再按导入关系排序、再编译接口。第四，展示 Apple Clang 下的真实报错并解释原因是缺少依赖扫描工具。第五，用一段只读说明解释 Infinity 的 `import std` 配置，标注这是实验性功能。
- **建议 Demo**：第九节实验 E7，在现有 `03-module` 基础上增加一个私有分区。
- **放在哪章**：`07-build/README.md` 第 4 节，`targets.md` 第 67 行扩写。
- **优先级**：P1。
- **修订后如何验证**：用 Homebrew LLVM 构建后，`find build/modules -name '*.pcm'` 应列出每个模块接口对应的文件；让应用尝试导入私有分区，应在编译时报错。

### P1-07　目录级命令和全局编译参数变量完全没有讲

- **文件路径**：`07-build/cmake/projects.md`、`07-build/cmake/targets.md`
- **章节名**：`projects.md` 第 4 节「Infinity 的 unit_test 为什么在磁盘上叫 test_main？」
- **行号**：`projects.md:86`（唯一一次提到 `include_directories`）
- **原文**：「`include_directories` 的影响范围更广，可以影响当前目录里的多个目标和后续子目录。」
- **问题表现**：`add_compile_options`、`add_link_options`、`add_definitions`、`CMAKE_CXX_FLAGS`、`CMAKE_C_FLAGS`、`CMAKE_EXE_LINKER_FLAGS` 在全部讲义中没有出现。`include_directories` 只有上面一句。
- **为什么是问题**：Infinity 的根清单从第 12 行到第 320 行，主体就是这些写法。课程只教了以目标为中心的 `target_*` 命令，学生读 Infinity 时会发现大半行都没见过。
- **初学者在哪一步困惑**：不知道 `set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O3 -DNDEBUG")` 为什么要把自己再写一遍，不知道 `add_compile_options` 写在 `add_subdirectory` 之前还是之后有区别。
- **Hector 或 Infinity 对应证据**：`infinity/CMakeLists.txt:12,64,66,68,87-91,140,147,152,231-242,245-246,258-281,292,297,306,310,320`；`infinity/benchmark/CMakeLists.txt:1-6`。Hector 全部使用 `target_*` 命令，正好构成对照（`hector/CMakeLists.txt:30-32`）。
- **应补充什么**：一张「目标级命令与目录级命令」对照表，说明目录级命令影响「这一行之后、本目录及其子目录里创建的目标」；`CMAKE_CXX_FLAGS` 是一个普通字符串变量，追加时必须带上原值；用 `--verbose` 观察同一个参数通过两种途径加入后在编译命令里的位置。
- **建议 Demo**：第九节实验 E8。
- **放在哪章**：`targets.md` 末尾新增一节「老写法：对整个目录生效的命令」，`projects.md` 第 4 节引用它。
- **优先级**：P1。
- **修订后如何验证**：实验中两个目标一个在 `add_compile_options` 之前创建、一个在之后创建，`--verbose` 输出里只有后者带有 `add_compile_options` 新增的参数。我实测还发现一个值得写进讲义的差别：同样写在两个目标之间的 `set(CMAKE_CXX_FLAGS ...)` 对两个目标都生效，因为这个变量是在本目录处理结束时才被读取的。

### P1-08　`file(GLOB_RECURSE ... CONFIGURE_DEPENDS)` 没有实验

- **文件路径**：`07-build/cmake/projects.md`
- **章节名**：第 3 节「为什么可以一次检查多个文件？」
- **行号**：`projects.md:46`
- **原文**：「每一轮 `file(GLOB_RECURSE sources CONFIGURE_DEPENDS 模式...)` 都会递归寻找匹配的文件，把这一轮的结果放进 `sources`。`CONFIGURE_DEPENDS` 要求构建时复查匹配结果，名单变化可能触发重新配置。」
- **问题表现**：这是全部讲义对文件通配的唯一说明，放在阅读 Hector 的静态检查脚本的上下文里，没有可运行的例子，也没有讲它与「逐个列出源文件」的取舍。
- **为什么是问题**：Infinity 的 `src/CMakeLists.txt` 前 236 行几乎全是这条命令，源文件名单完全靠通配得到。课程自己的清单全部手写文件名，学生没有见过「新增一个文件不用改清单」的工程是怎样工作的。
- **初学者在哪一步困惑**：在 Infinity 里新增一个 `.cpp` 后不知道要不要改清单。看到 `list(FILTER infinity_cpp EXCLUDE REGEX .*_impl.cpp)` 时，不明白为什么同一批文件要通配两次再相减。
- **Hector 或 Infinity 对应证据**：`infinity/src/CMakeLists.txt:5-34`（模式重复十余组）、`infinity/src/parser/CMakeLists.txt:17-23`、`hector/cmake/HectorTooling.cmake:18-26`。
- **应补充什么**：一个小工程用通配收集源文件；新增一个文件后直接构建，观察 Ninja 先自动重新配置；去掉 `CONFIGURE_DEPENDS` 再做一次，观察新文件没有被编译；说明官方文档对通配收集源文件的保留态度。
- **建议 Demo**：第九节实验 E9。
- **放在哪章**：`language.md` 实验二之后新增实验四，`projects.md:46` 引用它。
- **优先级**：P1。
- **修订后如何验证**：带 `CONFIGURE_DEPENDS` 时新增文件后的第一次构建输出里应出现重新运行 CMake 的提示；不带时不出现。

### P1-09　目标属性模型和 `get_target_property` 没有讲

- **文件路径**：`07-build/cmake/language.md`、`07-build/cmake/options.md`、`07-build/cmake/targets.md`
- **章节名**：`language.md`「先把根目录前五条读完」；`options.md`「C++ 怎么读到它？」
- **行号**：`language.md:13,17`、`options.md:50`
- **原文**：「随后创建 C++ 目标时，用它初始化目标的 `CXX_STANDARD` 属性。」「第三行的常用形式是 `set_target_properties(目标... PROPERTIES 属性名 值 属性名 值 ...)`。」
- **问题表现**：讲义提到了「属性」这个词，但没有说明 `target_include_directories`、`target_link_libraries` 等命令的实质就是往目标的属性里写值，也没有任何读取属性的手段。
- **为什么是问题**：「使用要求」是 CMake 目标模型的核心，`PUBLIC` 等于同时写入 `X` 和 `INTERFACE_X` 两个属性。讲清这一点后，三个关键字的规则不需要死记。Hector 的分层检查直接读取 `LINK_LIBRARIES` 属性，`source-guide/Hector.md:59` 把它列为阅读入口，学生却没有任何前置知识。
- **初学者在哪一步困惑**：读 `hector/cmake/HectorLayering.cmake:22` 时不知道 `LINK_LIBRARIES` 这个名字从哪里来，也不知道为什么读出来的列表里只有直接依赖。
- **Hector 或 Infinity 对应证据**：`hector/cmake/HectorLayering.cmake:17-35`、`hector/CMakeLists.txt:26-29,45-50`、`hector/tests/build/CMakeLists.txt:55-58`。
- **应补充什么**：`get_target_property(变量 目标 属性名)` 的语法；在三目标实验里打印 `INCLUDE_DIRECTORIES`、`INTERFACE_INCLUDE_DIRECTORIES`、`LINK_LIBRARIES`、`INTERFACE_LINK_LIBRARIES` 四个属性，对照三个关键字各写进了哪一个。
- **建议 Demo**：第九节实验 E3 的第二步。
- **放在哪章**：`targets.md`「每个 PUBLIC 到底是给谁看的？」之后。
- **优先级**：P1。
- **修订后如何验证**：`PRIVATE` 时底层库只出现在中间库的 `LINK_LIBRARIES` 里，并且在 `INTERFACE_LINK_LIBRARIES` 里以 `$<LINK_ONLY:...>` 的形式出现；`PUBLIC` 时两个属性里都是原名。

### P1-10　构建类型、优化参数和检查器没有任何可观察的对照

- **文件路径**：`07-build/cmake/terminal.md`、`07-build/README.md`、`12-mini-engine/README.md`
- **章节名**：`terminal.md`「第一次准备工程」「工具记住了什么？」；第 7 章第 3 节
- **行号**：`terminal.md:19,49`、`07-build/README.md:98`、`targets.md:56`、`12-mini-engine/README.md:187`
- **原文**：「Debug 方便查看局部变量，Release 常用于测性能。地址检查器 ASan 可以帮助定位越界访问……学这章不要求先打开它们。」
- **问题表现**：讲义没有展示两种构建类型在编译命令上的差别，没有出现 `-O0`、`-O2`、`-O3`、`-g`、`NDEBUG`、`RelWithDebInfo`。`targets.md:56` 和 `12-mini-engine/README.md:187` 的命令没有指定构建类型，本机实测此时 `CMAKE_BUILD_TYPE` 为空，编译命令里既没有 `-g` 也没有 `-O`，讲义没有说明这种状态。三种检查器只有名字。
- **为什么是问题**：两个工程都把构建类型和检查器绑定成固定组合，Hector 的三个预设就是这样命名的。Infinity 还针对空构建类型写了专门的兜底逻辑。学生需要知道这些组合各自换来了什么。
- **初学者在哪一步困惑**：用 `build/paths` 或 `build/mini` 调试时断点处看不到变量，因为那两个目录没有调试信息。读 Hector 预设时不知道为什么 TSan 搭配的是 `RelWithDebInfo`。
- **Hector 或 Infinity 对应证据**：`hector/CMakePresets.json:19-48`、`hector/cmake/HectorSanitizers.cmake:4-21`、`infinity/CMakeLists.txt:212-221,229-290`。
- **应补充什么**：一张四种构建类型与默认参数的对照表，并用 `grep` 从 `compile_commands.json` 里取证；说明不传构建类型时是空值；一个故意越界的十行程序，先正常运行，再加 `-fsanitize=address` 运行，对照报告。
- **建议 Demo**：第九节实验 E5 和 E10。
- **放在哪章**：`terminal.md` 第 49 行表格之后，或单独的 `07-build/cmake/configs.md`。
- **优先级**：P1。
- **修订后如何验证**：Debug 目录的编译命令含 `-g`，Release 目录含 `-O3 -DNDEBUG`；越界程序在检查器下应输出 `AddressSanitizer: heap-buffer-overflow` 并以非零码退出。

### P1-11　没有讲怎样检查本机已有哪些库，也没有讲找包失败时的排查手段

- **文件路径**：`07-build/cmake/packages.md`、`11-frameworks/README.md`
- **章节名**：`packages.md`「系统已经提供了线程功能」；第 11 章第 2 节第二步「让本机找到三个现成的包」
- **行号**：`packages.md:26`、`11-frameworks/README.md:85-93`
- **原文**：「包明明存在却提示 `Could not find a package configuration file`，先核对提示里的文件名。`-DCMAKE_PREFIX_PATH=/opt/homebrew` 给出一个搜索起点。」「没有相应依赖时，可以先做第 12 章。」
- **问题表现**：讲义没有出现 `brew list`、`brew info`、`brew --prefix`，没有带学生看一眼 `/opt/homebrew/lib/cmake/` 下真实的配置文件，没有 `cmake --debug-find-pkg`。配置成功后也没有教学生怎样确认「到底找到了哪一份」。
- **为什么是问题**：学生明确表示不知道怎样引入第三方依赖。「先确认有没有、在哪里、叫什么」是引入之前的第一步，课程把它跳过了。
- **初学者在哪一步困惑**：`find_package(Protobuf CONFIG REQUIRED)` 失败时，不知道是没装、装了但 CMake 没找到，还是名字大小写写错了。
- **Hector 或 Infinity 对应证据**：`hector/cmake/HectorDeps.cmake:7-24` 在找不到时提示 `brew install`，找到后用 `message` 打印 `gRPC_VERSION` 和 `gRPC_DIR`；`hector/README.md:10` 列出了安装命令；`hector/tests/build/CMakeLists.txt:50-53` 用 `CMAKE_DISABLE_FIND_PACKAGE_gRPC` 测试找不到时的报错。
- **应补充什么**：三步检查流程。第一步 `brew list --versions 包名`。第二步 `ls "$(brew --prefix)/lib/cmake/"` 找到配置文件所在目录，并说明目录名就是 `find_package` 的包名来源。第三步配置后执行 `grep _DIR build/目录/CMakeCache.txt` 确认选中的路径。另外演示 `cmake --debug-find-pkg=Protobuf` 的输出，它会逐条列出 CMake 尝试过的每一个路径。想人为制造一次失败时，在副本里把包名故意拼错即可。我实测发现 `-DCMAKE_DISABLE_FIND_PACKAGE_Protobuf=ON` 不适合用在课程清单上，因为清单写了 `REQUIRED`，CMake 会报「A REQUIRED package cannot be disabled」；Hector 能用这个开关做测试，是因为它的 `find_package` 没有写 `REQUIRED`，这个差别本身值得讲一句。
- **建议 Demo**：第九节实验 E11。
- **放在哪章**：`packages.md` 第 26 行扩写成独立小节「先确认手里有没有」。
- **优先级**：P1。
- **修订后如何验证**：本机 `grep -E 'absl_DIR|Protobuf_DIR|gRPC_DIR' build/rpc/CMakeCache.txt` 应输出三行以 `/opt/homebrew/lib/cmake/` 开头的路径。我实测结果正是如此。

### P1-12　vcpkg 与工具链文件的工作方式没有讲

- **文件路径**：`07-build/cmake/projects.md`、`source-guide/Infinity.md`
- **章节名**：`projects.md` 第 4 节
- **行号**：`projects.md:70-74`、`source-guide/Infinity.md:88`
- **原文**：「Infinity 用 vcpkg 管理外部库，需要让 CMake 在配置工程时读到一份工具链脚本。脚本的路径从哪里来？」
- **问题表现**：讲义解释了 `CMAKE_TOOLCHAIN_FILE` 这个变量的三种来源，但没有解释工具链文件是什么、在哪个时刻被读取、vcpkg 借它做了什么。`vcpkg.json`、三元组、覆盖端口、`VCPKG_CHAINLOAD_TOOLCHAIN_FILE` 都没有出现。
- **为什么是问题**：Infinity 的全部第三方库都来自这条链路。学生读完讲义后仍然无法回答「Infinity 的 `find_package(RocksDB CONFIG REQUIRED)` 为什么能找到一个系统里没有安装的库」。
- **初学者在哪一步困惑**：看到根清单第 16 到 31 行写在 `project()` 之前，不知道为什么顺序不能调换。看到 `cmake/toolchains/` 和 `cmake/triplets/` 两个目录不知道各自给谁读。
- **Hector 或 Infinity 对应证据**：`infinity/CMakeLists.txt:16-33,133-140`、`infinity/vcpkg.json:7-47`、`infinity/cmake/toolchains/arm64-linux.cmake:1-24`、`infinity/cmake/triplets/arm64-linux.cmake:1-13`、`infinity/scripts/ymake.sh:246-256`、`infinity/scripts/Dockerfile_infinity_builder_ubuntu22:88-99`。
- **应补充什么**：一段只读讲解，按时间顺序说明四件事。工具链文件在第一次 `project()` 时被读取，所以相关变量必须在此之前设置。vcpkg 的工具链脚本读取 `vcpkg.json`，把库安装到构建目录下的 `vcpkg_installed/三元组名/`，再把这个目录加入查找路径。三元组文件描述目标平台和静态或动态链接方式。真正描述交叉编译器的文件通过 `VCPKG_CHAINLOAD_TOOLCHAIN_FILE` 被串联进来。本机不要求安装 vcpkg，可以用一份只设置一个变量并打印一行消息的自制工具链文件做实验。
- **建议 Demo**：第九节实验 E12。
- **放在哪章**：`projects.md` 第 4 节开头，或 `packages.md` 新增一节「Infinity 的库从哪里来」。
- **优先级**：P1。
- **修订后如何验证**：自制工具链实验里，工具链文件里的消息应先于 `The CXX compiler identification` 这一行打印。

### P2 级问题（缺示例、注释、练习或图示）

为了控制篇幅，P2 和 P3 用紧凑格式书写，十三个要素都保留。

#### P2-01　漏写 `enable_testing()` 时的现象没有讲

- **文件路径、章节名、行号**：`07-build/cmake/tests.md`「从列名单到亲手验证」，第 11 行和第 33 行。
- **原文**：「看到 `No tests were found` 先把 `-R` 和表达式一起去掉，用 `-N` 看全名单。」
- **问题表现与原因**：讲义把这句报错只归因于筛选表达式写错。我在从零样板里注释掉 `enable_testing()` 后实测，`add_test` 不报任何错，`ctest` 打印 `No tests were found!!!`。这是自建工程时最常见的原因。
- **初学者在哪一步困惑**：学生自己搭工程时清单配置通过、程序能编译，唯独没有测试，不知道从哪里查。
- **Hector 或 Infinity 对应证据**：`hector/CMakeLists.txt:39` 把 `enable_testing()` 放在所有 `add_subdirectory` 之前。
- **应补充什么与建议 Demo**：在 `tests.md` 第 33 行补一句原因和检查方法；Demo 使用第九节实验 E6，在其中临时注释该行。
- **放在哪章**：`tests.md`。**优先级**：P2。
- **修订后如何验证**：注释后 `ctest --test-dir build` 输出 `No tests were found!!!`，恢复后列出用例。

#### P2-02　`--verbose` 没有输出的原因解释得太晚

- **文件路径、章节名、行号**：`07-build/README.md`「在终端只构建这一节」第 83、88 行；`terminal.md:32`；解释位于 `projects.md:55`。
- **原文**：「`--verbose` 让你看到具体命令。」
- **问题表现与原因**：学生如果已经按根目录 `README.md:53-54` 构建过 `build/study`，这里只会看到 `ninja: no work to do.`。我实测复现了这一点。解释在三篇讲义之后才出现。
- **初学者在哪一步困惑**：照着命令做却看不到讲义说的 `-I` 和 `.a`，怀疑自己做错了。
- **Hector 或 Infinity 对应证据**：`infinity/docs/getstarted/build_from_source.mdx:200` 用 `-DCMAKE_VERBOSE_MAKEFILE=ON` 达到同样目的，同样受此限制。
- **应补充什么与建议 Demo**：在首次出现处加一句「如果只看到 no work to do，先执行 `touch 07-build/02-library/app/main.cpp` 再构建」。不需要新 Demo。
- **放在哪章**：`07-build/README.md` 与 `terminal.md`。**优先级**：P2。
- **修订后如何验证**：在已完整构建的目录里按新说明操作，应出现一条编译命令和一条链接命令。

#### P2-03　第 12 章的终端命令没有指定生成器

- **文件路径、章节名、行号**：`12-mini-engine/README.md`「测试没有打印结果，怎样判断对错？」第 187 行。
- **原文**：「`cmake -S . -B build/mini`」
- **问题表现与原因**：其余章节都写 `-G Ninja`。本机实测这条命令得到 `CMAKE_GENERATOR:INTERNAL=Unix Makefiles`，构建输出的样子与前面各章完全不同，讲义全文没有介绍过 Make。构建类型也是空值，没有调试信息。
- **初学者在哪一步困惑**：看到带百分比的陌生输出格式；之后若在这个目录里追加 `-DLEARN_MODULES=ON`，模块在 Makefile 生成器下无法构建。
- **Hector 或 Infinity 对应证据**：`infinity/CMakeLists.txt:40-42` 遇到非 Ninja 生成器直接报错；`hector/CMakePresets.json:12` 固定为 Ninja。
- **应补充什么与建议 Demo**：命令改为 `cmake -S . -B build/mini -G Ninja -DCMAKE_BUILD_TYPE=Debug`，并在 `terminal.md:17` 补一句「省略 `-G` 时使用平台默认生成器，本机是 Unix Makefiles」。
- **放在哪章**：`12-mini-engine/README.md`、`terminal.md`。**优先级**：P2。
- **修订后如何验证**：`grep CMAKE_GENERATOR: build/mini/CMakeCache.txt` 应显示 Ninja。

#### P2-04　`CMAKE_PREFIX_PATH=/opt/homebrew` 在本机是多余的，讲义没有说明

- **文件路径、章节名、行号**：`11-frameworks/README.md` 第 2 节第二步，第 88、93 行；`packages.md:26`。
- **原文**：「第一行的 `CMAKE_PREFIX_PATH` 告诉 CMake 到哪里寻找包。」
- **问题表现与原因**：我去掉这个参数重新配置，三个包照样被找到，缓存里的三个 `_DIR` 都指向 `/opt/homebrew/lib/cmake/`。原因是 CMake 在 Apple 芯片的 macOS 上已经把 `/opt/homebrew` 放进默认搜索前缀。讲义的写法会让学生以为不传就找不到。
- **初学者在哪一步困惑**：读 Hector 时发现预设里没有这个变量，却也能找到同样的包，无法解释。
- **Hector 或 Infinity 对应证据**：`hector/CMakePresets.json:14-17` 没有设置它；`hector/cmake/HectorDeps.cmake:7-20` 直接 `find_package`。
- **应补充什么与建议 Demo**：补一句说明并保留参数作为「包装在非默认位置时」的示范；配合 P1-11 的三步检查。
- **放在哪章**：`11-frameworks/README.md`。**优先级**：P2。
- **修订后如何验证**：不带该参数配置 `build/rpc2`，三个 `_DIR` 缓存项与带参数时相同。

#### P2-05　最低版本要求 4.4 偏高并且没有解释

- **文件路径、章节名、行号**：根 `CMakeLists.txt:1`、`01-clion/first_run/CMakeLists.txt:1`、`07-build/04-options/CMakeLists.txt:1`、三份 `.cmake` 脚本第 1 行；讲解在 `cmake/README.md:15`、`language.md:11`。
- **原文**：「第一行说读取清单的 CMake 至少需要 4.4。这里沿用课程的版本要求。」
- **问题表现与原因**：4.4 来自 CLion 新建工程的模板，课程用到的最新功能（模块文件集）只需要 3.28。我把副本里所有清单改成 3.28 后，用 Homebrew LLVM 同时打开模块和远程调用两个开关，742 个构建步骤和 181 项测试全部通过。讲义也没有讲版本区间写法。
- **初学者在哪一步困惑**：把课程清单当模板带到别的环境（例如 Infinity 的构建容器装的是 CMake 4.2.5）会直接被拒绝，学生不知道这个数字可以怎样选。
- **Hector 或 Infinity 对应证据**：`hector/CMakeLists.txt:1` 写 `3.28...3.31`；`infinity/CMakeLists.txt:1` 写 `4.0.3...4.3.4`；`infinity/scripts/Dockerfile_infinity_builder_ubuntu22:28` 安装 4.2.5。
- **应补充什么与建议 Demo**：在 `language.md:11` 说明「写你实际用到的功能所需的最低版本」，并把 `projects.md:80` 的版本区间解释提前到这里。是否下调课程自身的数字由作者决定。
- **放在哪章**：`language.md`。**优先级**：P2。
- **修订后如何验证**：若下调，重跑根目录三条命令，结果应与现在一致。

#### P2-06　`gtest_discover_tests`、`FAIL_REGULAR_EXPRESSION`、`LABELS` 没有示例

- **文件路径、章节名、行号**：`tests.md`「为什么 Hector 还能列出很多更细的测试名？」第 53-55 行；「三种常见的检查标准」第 35-51 行。
- **原文**：「这个助手会让测试程序列出内部用例，再分别登记。」
- **问题表现与原因**：只有文字介绍。Hector 的工程级测试主要靠「输出里出现某段文字就判失败」和标签分组，这两个属性讲义没有出现。
- **初学者在哪一步困惑**：读 `hector/tests/build/CMakeLists.txt` 时看不懂 `FAIL_REGULAR_EXPRESSION "Configuring done"` 为什么能证明「配置确实失败了」。
- **Hector 或 Infinity 对应证据**：`hector/tests/CMakeLists.txt:1,21-22`、`hector/tests/build/CMakeLists.txt:6-9,35-38,74-76,94-96`、`hector/CMakePresets.json:92-96`。
- **应补充什么与建议 Demo**：在实验 E6 里使用 `gtest_discover_tests`；在 `tests.md` 增加第四种检查标准和 `ctest -L 标签` 的用法。
- **放在哪章**：`tests.md`。**优先级**：P2。
- **修订后如何验证**：实验 E6 的 `ctest -N` 应列出 `Area.Rectangle` 和 `Area.ZeroWidth` 两项。我实测如此。

#### P2-07　带参数的函数、`ARGN` 和 `cmake_parse_arguments` 没有可运行脚本

- **文件路径、章节名、行号**：`language.md` 实验一、实验三，第 23、57-64 行；`projects.md` 第 1 节，第 14-25 行。
- **原文**：「`PARSE_ARGV 1` 表示跳过编号 0 的目标名，从编号 1 开始读。」
- **问题表现与原因**：课程自带的三个脚本里，函数都没有形参。带形参、带可变参数、带关键字解析的函数只在阅读 Hector 时出现。课程自己的清单把「`add_executable` 加 `add_test` 加 `set_tests_properties`」三行重复了约 170 次，本来是演示函数的现成素材。
- **初学者在哪一步困惑**：读 `hector_add_configure_test(name expected_regex)` 时，不知道调用处多出来的参数去了哪里。
- **Hector 或 Infinity 对应证据**：`hector/CMakeLists.txt:24-35`、`hector/tests/build/CMakeLists.txt:29-39`（`${ARGN}`）、`hector/bench/eval_smoke.cmake:1-8`。
- **应补充什么与建议 Demo**：一份 `args.cmake` 脚本，函数签名为 `add_lesson(name)`，内部用 `cmake_parse_arguments(PARSE_ARGV 1 arg "QUIET" "EXPECT" "SOURCES")` 并打印四个变量。对应第九节实验 E13。
- **放在哪章**：`language.md` 实验三之后。**优先级**：P2。
- **修订后如何验证**：`cmake -P` 执行脚本，打印值与讲义表格一致，并登记成 CTest 项。

#### P2-08　六个路径变量只有表格，没有打印实验

- **文件路径、章节名、行号**：`targets.md`「目录只决定去哪里读清单」第 15-22 行。
- **原文**：「假设从总目录配置到 `build/study`，它指向哪里？」
- **问题表现与原因**：表格内容正确，但学生没有亲眼看到值。`CMAKE_SOURCE_DIR` 与 `PROJECT_SOURCE_DIR` 的差别要靠嵌套 `project()` 才能体现，课程里 `04-options` 和 `first_run` 正好是现成的例子，却没有被用来做对照。
- **初学者在哪一步困惑**：读 Infinity 的 `"${CMAKE_SOURCE_DIR}/third_party/..."` 和 Hector 的 `"${PROJECT_SOURCE_DIR}/cmake"` 时，分不清两者是否可以互换。
- **Hector 或 Infinity 对应证据**：`hector/CMakeLists.txt:7,38`、`hector/proto/CMakeLists.txt:4-6`、`infinity/src/CMakeLists.txt:294-313`、`infinity/src/parser/CMakeLists.txt:1,40-41`（子目录里再次调用 `project`）。
- **应补充什么与建议 Demo**：让学生在 `04-options/CMakeLists.txt` 临时加六行 `message`，分别从总工程和单独配置各看一次。对应第九节实验 E14。
- **放在哪章**：`targets.md`。**优先级**：P2。
- **修订后如何验证**：两次配置中 `CMAKE_SOURCE_DIR` 不同而 `PROJECT_SOURCE_DIR` 相同。

#### P2-09　可选练习在 CLion 里怎样打开没有讲全，并且写死了绝对路径

- **文件路径、章节名、行号**：`01-clion/debugging.md` 第 4 节，第 94-100 行；`07-build/README.md:100-110`；`11-frameworks/README.md:85-91`。
- **原文**：「`-DLESSON_DEPS=/Users/zhanghongze/Projects/Hector/build/release/_deps`」「这里只演示了设置窗口，扩展组合的实际构建用终端验证。」
- **问题表现与原因**：只演示了一个开关，并且承认没有实际构建。模块练习还需要在 CLion 里另建一套指向 Homebrew LLVM 的工具链，讲义没有提。路径写死为本机用户目录。
- **初学者在哪一步困惑**：在 CLion 里打开 `03-module/main.cpp` 只看到「此文件不属于任何项目目标」，不知道除了加 `-DLEARN_MODULES=ON` 还要换编译器。
- **Hector 或 Infinity 对应证据**：`hector/README.md:33` 写明「CLion 选择对应预设，重新加载 CMake 项目」，Hector 是靠预设解决这个问题的。
- **应补充什么与建议 Demo**：给根目录增加一份 `CMakePresets.json`，包含 `study`、`modules`、`rpc`、`quality` 四个预设，CLion 会自动把它们列为构建配置。这样终端和 CLion 用的是同一份定义。
- **放在哪章**：`01-clion/debugging.md` 第 4 节与 `terminal.md` 预设一节。**优先级**：P2。
- **修订后如何验证**：`cmake --list-presets` 在根目录列出四项；CLion 的构建配置列表出现同名条目。CLion 界面部分我无法在本次审核中验证。

#### P2-10　预设文件的几个真实字段和用户预设没有讲

- **文件路径、章节名、行号**：`terminal.md`「为什么 Hector 有一个预设文件？」第 54-73 行。
- **原文**：「预设就是给一组参数起个名字。」
- **问题表现与原因**：课程自己的预设实验做得好，五条命令我全部实测通过。但标题说的是 Hector，正文没有回到 Hector 的文件。Hector 使用的 `hidden`、`displayName`、`cmakeMinimumRequired`、`testPresets.environment`、`testPresets.filter` 都没有解释。`CMakeUserPresets.json` 没有出现。
- **初学者在哪一步困惑**：`cmake --list-presets` 在 Hector 里不显示 `base`，学生不知道原因。`ctest --preset tsan` 只跑名字含 Concurrent 的测试，学生找不到是哪里筛掉了其余测试。
- **Hector 或 Infinity 对应证据**：`hector/CMakePresets.json:3-7,11,21,74-77,92-96`。
- **应补充什么与建议 Demo**：在课程预设里加一个 `hidden` 的 `base` 和一个带 `environment` 的测试预设；用两三句话说明用户预设文件用于个人机器上的路径、不提交到仓库。
- **放在哪章**：`terminal.md`。**优先级**：P2。
- **修订后如何验证**：`cmake --list-presets` 不显示 `base`，其余预设行为不变。

#### P2-11　导入目标、接口库、对象库只有名字

- **文件路径、章节名、行号**：`packages.md:15`；`targets.md`「还会看到哪些库和源文件？」第 62-67 行。
- **原文**：「`Threads::Threads` 是一个目标名，两个冒号便于看出它来自哪个包。」
- **问题表现与原因**：没有说明这类目标不由本工程编译，它只是一组指向外部文件的属性。接口库和对象库各只有一句。讲义也没有提带双冒号的名字拼错时 CMake 会在生成阶段直接报错，而不带双冒号的名字会被当成库文件名交给链接器，这正是推荐使用双冒号名字的原因。
- **初学者在哪一步困惑**：Infinity 的链接列表里 `RocksDB::rocksdb`、`miniocpp.a`、`dl`、`${JEMALLOC_STATIC_LIB}` 四种写法混在一起，学生分不清哪些是目标、哪些是文件名、哪些是系统库。
- **Hector 或 Infinity 对应证据**：`infinity/src/CMakeLists.txt:330-375`；`hector/proto/CMakeLists.txt:16,20,28`（`protobuf::protoc` 是可执行文件形式的导入目标）。
- **应补充什么与建议 Demo**：一张「`target_link_libraries` 里可以写的四种东西」对照表；用 `get_target_property(值 Threads::Threads IMPORTED)` 打印 `TRUE` 作为证据。
- **放在哪章**：`packages.md` 第 15 行之后。**优先级**：P2。
- **修订后如何验证**：把 `absl::statusor` 故意拼成 `absl::statusorr`，配置应在生成阶段报「target was not found」。

### P3 级问题（可选进阶）

- **P3-01　重复样板没有借机演示函数。** 位置是 `02-syntax/CMakeLists.txt:1-107` 等九份清单，每个练习重复三行。逐条手写对初学者更直观，不必修改，但可以在 `language.md` 末尾给一个「用函数把三行收成一行」的对照片段。证据是 `hector/CMakeLists.txt:24-35` 用函数统一目标设置。验证方式是改写一章后测试数量不变。
- **P3-02　根清单没有写 `LANGUAGES CXX`。** 位置是根 `CMakeLists.txt:2`。配置输出里多出一组 C 编译器检测，`language.md:12` 已经说明了默认行为，只是没有采用自己推荐的写法。证据是 `hector/CMakeLists.txt:2`。验证方式是修改后配置输出不再出现 `Detecting C compiler`。
- **P3-03　`04-options` 单独配置时没有设置语言标准。** 位置是 `07-build/04-options/CMakeLists.txt:1-16`。我实测它单独配置时编译命令里没有 `-std` 参数，使用的是编译器默认标准。程序本身不受影响，但它被称为「可以单独当成最外层工程」，却不符合根清单示范的做法。验证方式是在 `project` 之后补三行 `set`，再看 `compile_commands.json`。
- **P3-04　`install`、CPack、`ExternalProject`、`export` 没有涉及。** 只有 Infinity 的打包脚本使用前两者（`infinity/cmake/Packaging.cmake:33-36,62,70`），后两者两个工程都没有用。建议在 `projects.md` 用一段话说明 `install` 的作用和 `cmake --install` 命令即可，不需要实验。
- **P3-05　排查类参数没有涉及。** `cmake --trace-expand`、`--graphviz`、`ninja -t commands` 对阅读大型清单很有帮助。Hector 的测试直接使用了 `ninja -t commands`（`hector/tests/build/CMakeLists.txt:5`）。建议在 `terminal.md` 末尾增加「看不懂一份清单时的三个工具」。

## 八、实际验证记录

**环境**：macOS 26（Darwin 27.2.0），Apple 芯片；Homebrew 的 CMake 4.5.0、Ninja 1.13.2；`/usr/bin/clang++` 是 Apple clang 21.0.0；`/opt/homebrew/opt/llvm/bin/clang++` 是 Homebrew clang 23.1.5；Homebrew 已安装 abseil 20260817.0、protobuf 36.2、grpc 1.85.2，没有安装 googletest。

**做法**：用 `mktemp -d` 创建临时目录，用 `rsync` 复制课程目录并排除 `cmake-build-*`、`.idea`、`review`、`build`。全部命令在副本里执行。对副本里清单的临时修改都在实验后恢复。审核结束后临时目录已删除。Hector 的 `build/release/_deps` 只被读取，实验前后我用 `find -newer` 确认其中没有文件被改动。本次没有安装任何软件，没有下载任何依赖。

### 8.1 讲义命令的复现结果

| 编号 | 讲义位置 | 执行的命令 | 结果 | 与讲义是否一致 |
| --- | --- | --- | --- | --- |
| V01 | 根 `README.md:53-55` | `cmake -S . -B build/study -G Ninja -DCMAKE_BUILD_TYPE=Debug`，再 `--build --parallel 4`，再 `ctest --output-on-failure` | 配置 0.6 秒，354 步构建约 28 秒，177 项测试全部通过。 | 一致。 |
| V02 | `07-build/README.md:28-31` | `clang++ -std=c++20 -E ... \| grep 'int square('`，`-S` 后 `head -20` | 打印 `int square(int x);`；汇编里出现 `__Z6squarei`。 | 一致。讲义没有解释修饰后的名字。 |
| V03 | `07-build/README.md:37-39` | 分别 `-c` 两个文件，只链接 `main.o` | 报 `Undefined symbols for architecture arm64: "square(int)", referenced from: _main in main.o`，退出码 1。 | 一致，三行文字逐字相同。 |
| V04 | `07-build/README.md:53-54` | 链接两个 `.o` 并运行 | 输出 25。 | 一致。 |
| V05 | `07-build/README.md:82-85` | 构建 `s07_app s07_check --verbose`，运行，`ctest -R` | 输出 25，两项测试通过。因为 V01 已经构建过，`--verbose` 只显示 `ninja: no work to do.`。 | 结果一致。「看到具体命令」在这种顺序下不成立，见 P2-02。 |
| V06 | `07-build/README.md:90` | 只改 `app/main.cpp` 后重建；再 `touch` 公共头文件后重建 | 前者只重编 `main.cpp` 并重新链接，共 2 步；后者 6 步，库和两个程序都重编。 | 一致。 |
| V07 | `cmake/README.md:22-27` | 临时目录里的三行清单工程 | 输出 3。 | 一致。 |
| V08 | `language.md` 三个实验 | `cmake -P words.cmake`、`list.cmake`、`scope.cmake` | 依次打印「收到 1 个参数」「收到 2 个参数」「还剩 2 个文件」「总共 4 行，选出 2 行」。 | 一致。 |
| V09 | `terminal.md:26-27,39-40` | `--target s07_pair --parallel 4 --verbose`；`cmake -N -LAH`；`--target help` | 输出 25；缓存里能找到 `LEARN_MODULES:BOOL=OFF`；`help` 列出目标。 | 一致。 |
| V10 | `targets.md:56-60` | 新目录配置，构建 `s07_app --verbose`，把 `PUBLIC` 改成 `PRIVATE` 再构建 | 改动前编译命令含 `-I.../02-library/include`；改动后 Ninja 自动重新配置，报 `fatal error: 'lesson/distance.h' file not found`。 | 一致，报错文字逐字相同。 |
| V11 | `targets.md:49` | 再改成 `INTERFACE` | 库自己的 `distance.cpp` 报同样的找不到头文件。 | 一致。 |
| V12 | `options.md:12-16` | 第一遍，`LESSON_VERBOSE=OFF` | `settings.h` 两行内容相同；编译命令含 `-DFACTOR=2`；`score` 输出 6；测试通过。 | 一致。 |
| V13 | `options.md:55-59,67-68` | 第二遍改为 `ON`；第三次不带开关后 `cmake -N -L` | 输出 `3 x 2 = 6`；测试通过；缓存显示 `LESSON_VERBOSE:BOOL=ON`。 | 一致。 |
| V14 | `options.md:78-80` | 两次构建 `s07_copy` | 第一次 `Generating copy.txt`，内容保留 `@POINTS@`；第二次 `ninja: no work to do.`。 | 一致。 |
| V15 | `terminal.md:59-66` | 在 `04-options` 里执行五条预设命令 | 列出 `plain` 和 `detail`；构建、测试通过；输出 `3 x 2 = 6`。构建产物写在 `07-build/04-options/build/detail`。 | 一致。 |
| V16 | `tests.md:18-22` | `ctest -N -R '^s01_'` 等 | 列出 `s01_args` 和 `s01_words` 两项；`-V` 显示命令行参数为 `"red" "blue sky"`。 | 一致。 |
| V17 | `projects.md:60-61` | 加 `-DCMAKE_EXPORT_COMPILE_COMMANDS=ON` 后 `grep -F` | 找到含 `-g -std=c++20`、`-o ...square.cpp.o`、`-c ...square.cpp` 的一行。 | 一致。 |
| V18 | `12-mini-engine/README.md:187-189` | `cmake -S . -B build/mini` | 配置成功，但生成器是 Unix Makefiles，构建类型为空。 | 命令可用，与其余章节的说法不统一，见 P2-03。 |
| V19 | `07-build/README.md:105-109` | Homebrew LLVM 加 `-DLEARN_MODULES=ON`，构建并运行 `s07_import` | 12 步，其中 4 步是 `Scanning ... for CXX dependencies`，2 步是 `Generating CXX dyndep file`；输出 25。 | 一致。 |
| V20 | 讲义未写 | 同样的开关改用 Apple Clang | 生成阶段报「the compiler does not provide a way to discover the import graph dependencies」，没有写出 `build.ninja`。 | 讲义只说这一节用 Homebrew LLVM，没有展示这个报错，见 P1-06。 |
| V21 | `11-frameworks/README.md:88-90,106-107` | `-DCMAKE_PREFIX_PATH=/opt/homebrew -DLEARN_RPC=ON`，构建三个目标，`ctest -V`，列出生成文件 | 输出 `7 NOT_FOUND`、`decoded=1 id=7 count=3`、`dimensions=2`；四个生成文件都在；`grep` 找到三处 `Status Count(`。 | 一致。 |
| V22 | 讲义未写 | 去掉 `CMAKE_PREFIX_PATH` 重做 V21 的配置 | 同样成功，三个 `_DIR` 指向 `/opt/homebrew/lib/cmake/`。 | 见 P2-04。 |
| V23 | `11-frameworks/README.md:173-178,192-193` | `LESSON_DEPS` 指向 Hector 的 `_deps`（副本里用绝对路径代替 `$PWD/../Hector`），Release，Homebrew LLVM | 三个目标构建成功，三项测试通过；`--gtest_filter` 只跑 1 个用例。编译 GoogleTest 源码时有 1 条 `-Wcharacter-conversion` 警告。 | 一致。警告来自第三方源码，讲义没有提。 |
| V24 | 讲义未写 | V23 改用 Apple Clang | 同样成功。 | 讲义指定 LLVM 不是必须条件。 |
| V25 | 讲义未写 | `-DLESSON_DEPS=/nonexistent` | `add_subdirectory given source "/nonexistent/googletest-src" which is not an existing directory`，随后 `find_package` 报找不到 `benchmark`。 | 讲义没有预告路径写错时的现象。 |

### 8.2 没有按讲义逐条执行的部分

| 范围 | 原因 |
| --- | --- |
| 第 11 章「主动制造一次错误」（把 25 改成 24）和「临时注释掉 `add_coordinates(4)`」 | 这两处是 C++ 层面的受控错误，构建链路与 V21、V23 相同。我没有逐条执行，状态记为未验证。 |
| CLion 界面里的全部操作（构建配置、运行配置、测试窗口） | 本次只在终端验证。CLion 相关内容由另一份专项报告负责。 |
| Hector 与 Infinity 本身的构建 | 任务范围是只读。Infinity 还需要 Linux 容器和 vcpkg，本机没有，记为因缺少依赖未验证。 |
| `FetchContent` 真实联网下载 | 不允许下载依赖。第九节样板用 `-DFETCHCONTENT_SOURCE_DIR_GOOGLETEST=<本机已有源码>` 验证了清单本身；联网路径记为未验证。 |
| `find_package(GTest CONFIG REQUIRED)` 写法 | 本机 Homebrew 没有安装 googletest，记为因缺少依赖未验证。 |
| CMake 官方在线文档 | 没有联网查阅。涉及的论断改用本机 `cmake --help-command`、`--help-property` 自带文档核对，例如 `PASS_REGULAR_EXPRESSION` 的文档原文写着「The process exit code is ignored」，与 `tests.md:49` 一致。 |

### 8.3 为本报告的建议额外做的实验

下面这些实验讲义里没有，是我为了确认第七节和第九节的每一句现象描述而做的。

| 编号 | 实验 | 实测结果 |
| --- | --- | --- |
| X01 | 把函数体写进被两个源文件包含的头文件 | 链接报 `duplicate symbol 'twice(int)' in: a.o main.o`；`nm -C` 在两个 `.o` 里都显示 `T twice(int)`；加 `inline` 后链接成功并输出 6。 |
| X02 | `nm` 与 `nm -C` 查看 `main.o`、`square.o` | `main.o` 里是 `U __Z6squarei`，`square.o` 里是 `T __Z6squarei`；加 `-C` 后显示为 `square(int)`。 |
| X03 | `ar -t`、`nm -C` 查看 `libs07_math.a`，`otool -L` 查看 `s07_app` | 归档里只有 `distance.cpp.o`；符号是 `T lesson::squared_distance(int, int)`；应用只动态依赖 `libc++.1.dylib` 和 `libSystem.B.dylib`，说明静态库已经被合进程序。 |
| X04 | 三目标链条，`VIS` 分别取三个关键字 | 输出见 9.2 的表格。三种情况下最终链接命令都含 `libunit.a`。 |
| X05 | 在 X04 里打印中间库的四个属性 | `PRIVATE` 时 `INTERFACE_LINK_LIBRARIES` 是 `$<LINK_ONLY:unit>`；`PUBLIC` 时是 `unit`；`INTERFACE` 时 `LINK_LIBRARIES` 为 `value-NOTFOUND`。 |
| X06 | 三阶段观察清单 | 输出见 9.3。 |
| X07 | 从零四清单工程加 GoogleTest（本地源码） | 14 步构建成功；应用输出 12；`ctest` 列出并通过 `Area.Rectangle`、`Area.ZeroWidth`。 |
| X08 | 在 X07 里注释掉 `enable_testing()` | `ctest` 输出 `No tests were found!!!`。 |
| X09 | 四种构建类型加空值的编译参数 | Debug 是 `-g`；Release 是 `-O3 -DNDEBUG`；RelWithDebInfo 是 `-O2 -g -DNDEBUG`；MinSizeRel 是 `-Os -DNDEBUG`；空值时两类参数都没有。 |
| X10 | 越界读取的十行程序 | 普通构建安静地输出一个数并返回 0；加 `-fsanitize=address` 后报 `AddressSanitizer: heap-buffer-overflow`，并指出 `over.cpp:5`。 |
| X11 | 私有的命名模块文件集 | 库内部导入成功，输出 14；应用导入时 CMake 报「Unable to use module 'lesson.detail' as it is 'PRIVATE' and therefore not accessible outside of its owning target」。 |
| X12 | `add_compile_options` 与 `CMAKE_CXX_FLAGS` 写在两个目标之间 | 前者只影响后创建的目标；后者对两个目标都生效。 |
| X13 | `file(GLOB_RECURSE ... CONFIGURE_DEPENDS)` 后新增文件 | 带该关键字时构建先打印 `Re-checking globbed directories...` 和 `Re-running CMake...`，源文件数从 2 变为 3；不带时显示 `ninja: no work to do.`，新文件被忽略。 |
| X14 | `--debug-find-pkg=Protobuf` | 逐条列出查找过的路径，可以直接看到搜索顺序。 |
| X15 | 自制工具链文件 | 工具链文件里的消息出现在 `project()` 之前的清单消息之后、编译器识别之前，并且被读取了不止一次；其中设置的变量在 `project()` 之后才可见。 |
| X16 | 把 `absl::statusor` 拼错一个字母 | 在 `Configuring done` 之后报「Target "s11_status" links to: absl::statusorr but the target was not found」。 |
| X17 | `cmake_parse_arguments` 脚本 | 三次调用分别正确解析开关、单值和多值；拼错的关键字进入 `arg_UNPARSED_ARGUMENTS`。 |
| X18 | 在 `04-options` 里打印六个路径变量 | 从总工程配置时 `CMAKE_SOURCE_DIR` 是课程根目录，`PROJECT_SOURCE_DIR` 是 `07-build/04-options`；单独配置时两者相同。 |
| X19 | 把副本里所有 `cmake_minimum_required` 改成 3.28，用 Homebrew LLVM 打开模块与远程调用 | 742 步构建成功，181 项测试全部通过。 |

## 九、建议新增的 CMake 小实验与讲解示例

### 9.1 实验目录一览

每个实验都是一个可以单独用 `cmake -S 目录 -B 构建目录 -G Ninja` 配置的极小工程，或者一份用 `cmake -P` 执行的脚本。它们都应当像现有的 `04-options` 一样，用 `if(PROJECT_IS_TOP_LEVEL)` 兼容「单独配置」和「被总工程包含」两种用法。下表的「已实测」指清单内容和现象我已在临时目录里跑通。

| 编号 | 建议位置 | 文件 | 学生观察什么 | 已实测 |
| --- | --- | --- | --- | --- |
| E1 | `07-build/01-pair/`（只加讲义命令，不加文件） | 沿用现有三个文件 | `nm` 输出里的 `U` 和 `T`；去掉 `-C` 后名字里多出来的 `i` 代表参数类型 `int`；`ar -t` 看静态库里装了什么。 | 是（X02、X03） |
| E2 | `07-build/07-symbols/` | `twice.h`、`a.cpp`、`main.cpp`、`CMakeLists.txt` | 函数体写进头文件后的 `duplicate symbol`；加 `inline` 后恢复。 | 是（X01，手工编译命令） |
| E3 | `07-build/06-visibility/` | `CMakeLists.txt`、`unit/`、`geometry/`、`app/` | 同一份清单只换 `-DVIS=` 的值，程序自己报告谁找得到底层头文件；再打印四个属性。 | 是（X04、X05） |
| E4 | `07-build/08-phases/` | `CMakeLists.txt`、`hello.cpp` | 四条带阶段标签的消息分别在哪条命令执行时出现。 | 是（X06） |
| E5 | `07-build/cmake/` 讲义内命令 | 沿用 `04-options` | 四种构建类型的编译参数对照。 | 是（X09） |
| E6 | `07-build/05-scratch/` | 根清单加 `src/`、`app/`、`tests/` 三份子清单，共 4 个 C++ 文件 | 从空目录搭出「静态库、应用、GoogleTest 测试」；`ctest` 列出每个用例。 | 是（X07、X08，未联网） |
| E7 | `07-build/03-module/` 扩充 | 增加 `detail.cppm` 和一个命名的私有文件集 | 库内部能导入、应用不能导入；构建目录里的 `.pcm` 文件；Apple Clang 下的报错。 | 是（X11、V20） |
| E8 | `07-build/09-directory/` | `CMakeLists.txt`、`a.cpp`、`b.cpp` | 目录级命令只影响之后创建的目标；`CMAKE_CXX_FLAGS` 影响整个目录。 | 是（X12） |
| E9 | `07-build/10-glob/` | `CMakeLists.txt`、`src/main.cpp`、`src/one.cpp` | 新增文件后构建是否自动重新配置。 | 是（X13） |
| E10 | `07-build/11-sanitizer/` | `CMakeLists.txt`、`over.cpp` | 同一个越界程序在普通构建和开启地址检查器时的不同表现。 | 是（X10，手工编译命令） |
| E11 | `packages.md` 讲义内命令 | 无新文件 | `brew list --versions`、`ls "$(brew --prefix)/lib/cmake/"`、缓存里的 `_DIR`、`--debug-find-pkg`。 | 是（X14、V22） |
| E12 | `07-build/12-toolchain/` | `CMakeLists.txt`、`my-toolchain.cmake`、`a.cpp` | 工具链文件在 `project()` 时被读取，早于编译器识别。 | 是（X15） |
| E13 | `07-build/cmake/args.cmake` | 一份脚本 | 开关、单值关键字、多值关键字和拼错的关键字各自落进哪个变量。 | 是（X17） |
| E14 | `targets.md` 讲义内操作 | 临时在 `04-options` 清单末尾加一个 `foreach` | 六个路径变量在两种配置方式下的取值。 | 是（X18） |

E2 和 E10 我是用手工编译命令验证的，包成 CMake 工程后还需要再跑一次。E10 包成工程时建议仿照 Hector，用一个 `option` 加 `target_compile_options` 和 `target_link_options` 两条命令同时加上检查器参数。

### 9.2 讲解示例：三个目标排成一条链，看 PRIVATE、PUBLIC、INTERFACE 把什么传给了下一位

下面是可以直接放进讲义的写法。清单和全部输出都经过实测。

> **这个实验要回答一个问题。** 应用只链接了「几何库」，几何库又用到了「单位库」。应用能不能直接包含单位库的头文件？答案取决于几何库链接单位库时写的那一个词。
>
> 三个目标的关系是：`app` 使用 `geometry`，`geometry` 使用 `unit`。整份清单只有 13 行。
>
> ```cmake
> cmake_minimum_required(VERSION 3.28)
> project(VisibilityLab LANGUAGES CXX)
>
> # 配置时用 -DVIS=PRIVATE、-DVIS=PUBLIC 或 -DVIS=INTERFACE 切换，只改这一个词。
> set(VIS PRIVATE CACHE STRING "geometry 用哪个关键字链接 unit")
>
> add_library(unit STATIC unit/scale.cpp)
> target_include_directories(unit PUBLIC unit/include)
>
> add_library(geometry STATIC geometry/area.cpp)
> target_include_directories(geometry PUBLIC geometry/include)
> target_link_libraries(geometry ${VIS} unit)
>
> add_executable(app app/main.cpp)
> target_link_libraries(app PRIVATE geometry)
> ```
>
> 单位库只有一个函数 `int scale()`，返回 10。几何库的 `area.cpp` 和应用的 `main.cpp` 都用了预处理指令 `__has_include("unit/scale.h")`。它在预处理时回答「这条 `#include` 现在找得到文件吗」，所以程序自己就能把结果打印出来，不需要我们去读报错。
>
> ```cpp
> // geometry/area.cpp
> #include "geometry/area.h"
> #if __has_include("unit/scale.h")
> #include "unit/scale.h"
> int area(int w, int h) { return w * h * scale(); }
> bool geometry_sees_unit() { return true; }
> #else
> int area(int w, int h) { return w * h; }
> bool geometry_sees_unit() { return false; }
> #endif
> ```
>
> 每个关键字用一个新的构建目录，依次执行下面三组命令。
>
> ```bash
> cmake -S . -B out-private   -G Ninja -DVIS=PRIVATE   && cmake --build out-private   && ./out-private/app
> cmake -S . -B out-public    -G Ninja -DVIS=PUBLIC    && cmake --build out-public    && ./out-public/app
> cmake -S . -B out-interface -G Ninja -DVIS=INTERFACE && cmake --build out-interface && ./out-interface/app
> ```
>
> | `geometry` 链接 `unit` 时写的词 | 编译 `geometry` 时找得到 `unit/scale.h` 吗？ | 编译 `app` 时找得到 `unit/scale.h` 吗？ | `area(2, 3)` 的结果 | 链接 `app` 的命令里有 `libunit.a` 吗？ |
> | --- | --- | --- | --- | --- |
> | `PRIVATE` | 是 | 否 | 60 | 有 |
> | `PUBLIC` | 是 | 是 | 60 | 有 |
> | `INTERFACE` | 否 | 是 | 6 | 有 |
>
> **先看前两列。** `PRIVATE` 的意思是「我自己编译时要用，但不转交给使用我的人」。`PUBLIC` 的意思是「我自己要用，使用我的人也要用」。`INTERFACE` 的意思是「我自己不用，只转交给使用我的人」。第三行里几何库自己找不到头文件，只好走了不乘 10 的那条分支，所以结果变成 6。
>
> **再看最后一列。** 三种写法下最终的链接命令都带着 `libunit.a`。静态库只是一包目标文件，它自己不做链接，所以它用到的函数实现必须跟着它一起交给最终的程序。也就是说，关键字决定的是「头文件路径和编译选项传不传」，静态库的实现文件无论如何都会被带到最后一步。
>
> **怎样为自己的库选词？** 问一个问题：我的公共头文件里有没有 `#include` 对方的头文件？如果有，使用我的人编译时也必须找得到它，写 `PUBLIC`。如果只有我的 `.cpp` 文件用到对方，写 `PRIVATE`。如果我自己完全不编译任何源文件，只是替别人捎带要求，写 `INTERFACE`。
>
> **到 Hector 里验证这条规则。** 打开 `src/core/CMakeLists.txt` 第 20 到 21 行。`hector_index` 写在 `PUBLIC` 后面，因为核心库的模块接口文件 `table.cppm` 第 20 行就写着 `import hector.index;`，使用核心库的人也必须能找到索引模块。`hector_distance` 和 `spdlog::spdlog` 写在 `PRIVATE` 后面，因为只有 `engine_impl.cpp`、`table_impl.cpp` 这些实现文件用到它们，接口文件里没有出现。再看 `src/server/CMakeLists.txt` 第 10 行，`hectord` 只链接了 `hector_server`，它仍然能使用核心库的类型，原因正是第 5 行把 `hector_core` 写成了 `PUBLIC`。
>
> **想亲眼看到 CMake 记下了什么**，在清单末尾加四行再配置一次。
>
> ```cmake
> foreach(prop INCLUDE_DIRECTORIES INTERFACE_INCLUDE_DIRECTORIES LINK_LIBRARIES INTERFACE_LINK_LIBRARIES)
>     get_target_property(value geometry ${prop})
>     message(STATUS "geometry 的 ${prop} = ${value}")
> endforeach()
> ```
>
> 不带 `INTERFACE_` 前缀的属性是「我自己用的」，带前缀的是「交给使用者的」。`PUBLIC` 时两个链接属性里都是 `unit`。`PRIVATE` 时带前缀的那个变成 `$<LINK_ONLY:unit>`，意思是「只在最后链接时带上它，头文件路径不要传」。`INTERFACE` 时不带前缀的那个是 `value-NOTFOUND`，表示这个属性没有被设置过。

### 9.3 讲解示例：一份清单里的四个时刻

> **CMake 清单里的命令并不都在同一时刻生效。** 从敲下 `cmake` 到程序跑起来，中间有四个时刻。
>
> | 时刻 | 谁在工作 | 由哪条终端命令触发 |
> | --- | --- | --- |
> | 配置 | CMake 从上到下逐行读清单，执行每条命令，记下目标和它们的属性。 | `cmake -S . -B out` |
> | 生成 | CMake 读完清单后，把记下的内容写成 `build.ninja`。带尖括号的生成器表达式在这时才被算出来。 | 同一条命令，紧接在配置之后 |
> | 构建 | Ninja 照着 `build.ninja` 调用编译器和链接器。 | `cmake --build out` |
> | 运行 | 操作系统启动编好的程序。 | `./out/hello` |
>
> 下面这份清单给每个时刻安排了一句带标签的话。
>
> ```cmake
> cmake_minimum_required(VERSION 3.28)
> project(PhasesLab LANGUAGES CXX)
>
> message(STATUS "[配置] CMake 正在逐行读这份清单")
> execute_process(COMMAND "${CMAKE_COMMAND}" -E echo "[配置] execute_process 在读到这一行时立刻运行")
>
> add_executable(hello hello.cpp)
>
> # 配置阶段还不知道最终文件在哪，所以下面这行只会原样打印尖括号。
> message(STATUS "[配置] 此刻打印生成器表达式: $<TARGET_FILE:hello>")
>
> # 生成阶段才把尖括号换成真实路径，并写进 where.txt。
> file(GENERATE OUTPUT "${CMAKE_BINARY_DIR}/where.txt" CONTENT "$<TARGET_FILE:hello>\n")
>
> # 构建阶段由 Ninja 执行：链接出 hello 之后才打印。
> add_custom_command(TARGET hello POST_BUILD
>     COMMAND "${CMAKE_COMMAND}" -E echo "[构建] 刚刚链接出 $<TARGET_FILE_NAME:hello>"
>     VERBATIM)
> ```
>
> `hello.cpp` 只有一行输出 `[运行] hello`。先猜每句话会在哪条命令之后出现，再依次执行。
>
> ```bash
> cmake -S . -B out -G Ninja     # 第一步
> ls out; cat out/where.txt      # 第二步
> cmake --build out              # 第三步
> cmake --build out              # 第四步
> ./out/hello                    # 第五步
> ```
>
> | 步骤 | 屏幕上出现什么 | 说明了什么 |
> | --- | --- | --- |
> | 第一步 | 三句「配置」标签的话，其中一句原样显示 `$<TARGET_FILE:hello>`；随后是 `Configuring done` 和 `Generating done`。 | `message` 和 `execute_process` 在配置时执行。配置时生成器表达式还只是一段普通文字。 |
> | 第二步 | 目录里有 `CMakeCache.txt`、`build.ninja`、`where.txt`，没有 `hello`。`where.txt` 里是一条以 `/out/hello` 结尾的完整路径。 | 生成阶段已经把尖括号算成了真实路径。此时一行 C++ 都还没有编译。 |
> | 第三步 | 两行编译与链接进度，然后是 `[构建] 刚刚链接出 hello`。 | `add_custom_command` 里的命令只是被写进了规则，到构建时才由 Ninja 执行。 |
> | 第四步 | `ninja: no work to do.` | 没有输入变化，构建阶段的命令不会重复执行。 |
> | 第五步 | `[运行] hello` | 这句话写在 C++ 里，前三个阶段都不会打印它。 |
>
> **读真实清单时用这张表对号入座。** Infinity 根清单第 55 行的 `execute_process` 在配置时启动编译器读版本号，所以它的结果马上就能用在下一行的 `if` 里。Hector 的 `proto/CMakeLists.txt` 第 20 行写着 `$<TARGET_FILE:gRPC::grpc_cpp_plugin>`，它在生成时才变成插件的真实路径。同一个文件第 13 行的 `add_custom_command` 到构建时才调用协议编译器，所以只做配置不构建时，构建目录里找不到 `hector.pb.h`。

### 9.4 讲解示例：打开目标文件，看链接器到底在找什么

这一段接在 `07-build/README.md` 现有的「亲手让链接失败一次」之后，继续使用同一个终端里的 `$out` 目录。命令和输出都经过实测。

> **目标文件里记着两类名字。** 一类是「我这里有」，另一类是「我需要，但我这里没有」。这些名字叫作符号。工具 `nm` 可以把它们列出来，参数 `-C` 让它把名字还原成我们写代码时的样子。
>
> ```bash
> nm -C "$out/square.o" | grep square
> nm -C "$out/main.o"   | grep square
> ```
>
> ```text
> 0000000000000000 T square(int)
>                  U square(int)
> ```
>
> 第一行来自 `square.o`。字母 `T` 表示这份文件里有这个函数的机器指令，左边的数字是它在文件里的位置。第二行来自 `main.o`。字母 `U` 是 undefined 的缩写，表示这里只发出了调用，实现要到别处找，所以左边没有位置。
>
> **链接器做的事情就是给每个 `U` 找到一个同名的 `T`。** 刚才只把 `main.o` 交给它，`square(int)` 这个 `U` 找不到对应的 `T`，于是报了 `Undefined symbols`。报错里写的名字和 `nm` 里看到的是同一个。
>
> **去掉 `-C` 再看一次。**
>
> ```bash
> nm "$out/square.o" | grep square
> ```
>
> ```text
> 0000000000000000 T __Z6squarei
> ```
>
> 这才是目标文件里真实存放的名字。`6` 是 `square` 的字母数，末尾的 `i` 代表参数类型 `int`。编译器把参数类型编进名字里，这种做法叫名字修饰。C++ 允许两个函数同名而参数不同，靠的就是修饰后的名字不同。这也解释了一种常见事故：头文件里声明 `int square(int)`，源文件里却不小心定义成 `int square(long)`。两边各自都能通过编译，但一个在找 `__Z6squarei`，另一个提供的是 `__Z6squarel`，链接时照样是 `Undefined symbols`。
>
> **反过来，同一个名字出现两个 `T` 会怎样？** 新建一个临时目录，写三个小文件。
>
> ```cpp
> // twice.h —— 故意把函数体写在头文件里
> #pragma once
> int twice(int x) { return x * 2; }
> ```
>
> ```cpp
> // a.cpp
> #include "twice.h"
> int helper() { return twice(1); }
> ```
>
> ```cpp
> // main.cpp
> #include "twice.h"
> #include <iostream>
> int helper();
> int main() { std::cout << twice(2) + helper() << "\n"; }
> ```
>
> ```bash
> clang++ -std=c++20 -c a.cpp -o a.o
> clang++ -std=c++20 -c main.cpp -o main.o
> clang++ a.o main.o -o dup
> ```
>
> 前两条命令都成功，第三条报错。
>
> ```text
> duplicate symbol 'twice(int)' in:
>     .../a.o
>     .../main.o
> ld: 1 duplicate symbols
> ```
>
> `#include` 只是把头文件的文字贴进来。两个源文件各贴了一份函数体，各自编出一个 `T twice(int)`，链接器不知道该用哪个。`#pragma once` 帮不上忙，它只保证同一个源文件里不重复贴，管不了两个源文件。
>
> C++ 有一条规则：一个普通函数在整个程序里只能有一份定义。这条规则的英文缩写是 ODR。修法有两种。第一种是头文件里只留声明 `int twice(int x);`，把函数体搬进某一个 `.cpp`，这正是 `square.h` 和 `square.cpp` 的分工。第二种是在头文件的函数前加上 `inline`，它告诉链接器「各处的这份定义是同一个东西，留一份就行」。改成 `inline int twice(int x) { return x * 2; }` 后重新执行三条命令，程序输出 6。
>
> **再认识一个词，ABI。** 两个目标文件能链接在一起并正确运行，需要它们对很多细节有一致的约定：名字怎样修饰、参数怎样传递、一个类型在内存里占多少字节、每个成员排在哪里。这套约定叫应用二进制接口，缩写是 ABI。同一个头文件如果被两个源文件用不同的编译选项编译，就可能得到两种内存布局，链接器不会报错，程序却会在运行时崩溃。Hector 的 `cmake/HectorSanitizers.cmake` 第 23 到 28 行的注释记录的就是这样一次事故：Abseil 的头文件在开启地址检查器时改变了哈希表的布局，而 Homebrew 提供的 Abseil 库是按普通布局编译的。读到那段注释时，回来对照这一段。
>
> **最后看一眼静态库。** 回到课程根目录。
>
> ```bash
> ar -t build/study/07-build/02-library/libs07_math.a
> nm -C build/study/07-build/02-library/libs07_math.a | grep squared
> otool -L build/study/07-build/02-library/s07_app
> ```
>
> 第一条列出归档里装着的文件，只有一个 `distance.cpp.o`。第二条显示它提供 `T lesson::squared_distance(int, int)`。第三条列出程序运行时还要去找的动态库，里面只有系统自带的 `libc++` 和 `libSystem`，没有 `libs07_math`。这说明静态库里的函数已经在链接时被复制进了程序，运行时不再需要那个 `.a` 文件。

### 9.5 讲解示例：从空目录搭一个带 GoogleTest 的多目录工程

这份样板共四份清单。我实测时用 `-DFETCHCONTENT_SOURCE_DIR_GOOGLETEST=<本机已有的 googletest 源码目录>` 代替联网下载，14 步构建成功，`ctest` 列出并通过两个用例。**不带这个参数时配置阶段会从 GitHub 下载 GoogleTest，这条联网路径我没有验证，也需要使用者事先同意。**

目录结构如下。

```text
scratch/
├── CMakeLists.txt          根清单：全局设置，决定进入哪些子目录
├── include/shape/area.h    公共头文件：给使用这个库的人看
├── src/
│   ├── CMakeLists.txt      定义静态库
│   └── area.cpp            库的实现
├── app/
│   ├── CMakeLists.txt      定义可执行程序
│   └── main.cpp
└── tests/
    ├── CMakeLists.txt      取得 GoogleTest，定义测试程序
    └── area_test.cpp
```

```cmake
# CMakeLists.txt（根清单）
cmake_minimum_required(VERSION 3.28)          # 只能写在根清单的第一行
project(Scratch VERSION 0.1.0 LANGUAGES CXX)  # 只写在根清单

set(CMAKE_CXX_STANDARD 20)                    # 这三行要在创建任何目标之前
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

enable_testing()                              # 必须在根清单，并且在进入 tests 之前
add_subdirectory(src)
add_subdirectory(app)
add_subdirectory(tests)
```

```cmake
# src/CMakeLists.txt
add_library(shape STATIC area.cpp)
# 头文件不在 src 里，用工程根目录来定位。PUBLIC 让使用 shape 的目标也得到这条路径。
target_include_directories(shape PUBLIC "${PROJECT_SOURCE_DIR}/include")
```

```cmake
# app/CMakeLists.txt
add_executable(shape_app main.cpp)
target_link_libraries(shape_app PRIVATE shape)
```

```cmake
# tests/CMakeLists.txt
include(FetchContent)                 # 读入 CMake 自带的下载助手
set(INSTALL_GTEST OFF)                # 我们只是使用它，不需要它的安装规则
FetchContent_Declare(googletest       # 第一步：登记名字、来源和固定版本
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG v1.17.0
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(googletest)  # 第二步：配置阶段取得源码，并把它当作子工程读入

add_executable(shape_tests area_test.cpp)
target_link_libraries(shape_tests PRIVATE shape GTest::gtest_main)

include(GoogleTest)                   # 读入 gtest_discover_tests 这条命令
gtest_discover_tests(shape_tests)     # 构建后让测试程序报出每个用例，逐个登记给 CTest
```

四个 C++ 文件分别是：`include/shape/area.h` 在名字空间 `shape` 里声明 `int area(int width, int height);`；`src/area.cpp` 定义它并返回乘积；`app/main.cpp` 打印 `shape::area(3, 4)`；`tests/area_test.cpp` 包含 `<gtest/gtest.h>`，写两个 `TEST`，分别检查 `area(3, 4)` 等于 12 和 `area(0, 4)` 等于 0。

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
./build/app/shape_app                 # 输出 12
ctest --test-dir build                # 列出 Area.Rectangle 和 Area.ZeroWidth，全部通过
```

讲义配套这份样板时，至少要讲清四件事。第一，下载发生在第一条命令也就是配置阶段，下载结果放在 `build/_deps/googletest-src`，删除构建目录后会重新下载。第二，`GIT_TAG` 固定版本是为了让每个人得到同一份源码，这与 Hector 的 `cmake/HectorDeps.cmake` 第 28 到 32 行写法相同。第三，`GTest::gtest_main` 已经提供了 `main` 函数，所以测试文件里不写 `main`。第四，把根清单里的 `enable_testing()` 注释掉再做一遍，`ctest` 会说 `No tests were found!!!`，以后看到这句话先检查这一行。

## 十、统计与修订顺序建议

### 10.1 覆盖状态各档数量

第三节三张表共 92 个知识点（A 组 38 个，B 组 21 个，D 组 33 个），第五节共 31 个命令行参数。

| 状态 | A、B、D 三组知识点 | 命令行参数 |
| --- | --- | --- |
| 完整覆盖 | 11 | 11 |
| 基本覆盖 | 34 | 10 |
| 部分覆盖 | 20 | 0 |
| 仅有提及 | 19 | 5 |
| 完全缺失 | 8 | 5 |
| 存在错误 | 0 | 0 |

三组知识点里，达到「完整覆盖」或「基本覆盖」的有 45 个，约占一半。「仅有提及」和「完全缺失」合计 27 个，其中直接影响阅读两个真实工程的有：符号与名字修饰、ODR、ABI、导入目标、命名与私有的模块文件集、`import std`、BMI、工具链文件、vcpkg、三种检查器。

### 10.2 建议的修订顺序

1. **先补 E6（从零样板）和 E3（三目标链条）。** 这两项直接决定学生能否独立搭工程，对应 P1-01、P1-02、P1-03，同时顺带解决 P2-01 和 P2-06。
2. **再补 E1、E2（符号与重复定义）和 E4（三个阶段）。** 这两项是理解后续所有报错和所有清单的基础，对应 P1-04、P1-05。
3. **然后补模块和 Infinity 写法。** 包括 E7、E8、E9、E12，对应 P1-06、P1-07、P1-08、P1-12。这一组做完后，学生拿着讲义对照两份真实清单时不会再出现「整段没见过」的情况。
4. **最后处理构建类型、检查器、找包排查和其余 P2、P3。** 对应 E5、E10、E11、E13、E14。

### 10.3 值得保留的做法

- `language.md` 的三个 `cmake -P` 脚本实验，把引号、列表、作用域这三个最容易出错的语法点做成了可以改一个词就看到变化的小脚本，并且登记成了 CTest 项。
- `options.md` 用同一个 `main.cpp` 演示「改开关不改代码」，并且明确区分了给 CMake 的 `-D` 和给编译器的 `-D`。
- `targets.md` 的「甲和乙」比喻，以及把 `PUBLIC` 改成 `PRIVATE` 后给出本机真实报错文字的做法。
- `tests.md` 指出设置 `PASS_REGULAR_EXPRESSION` 后退出码被忽略，这是很多有经验的人也会忽略的细节。
- `projects.md` 把课程小实验和 Hector 的真实规则逐项并排对照的写法。
- 讲义里所有「本机报告如下」的输出，我逐条核对后都与实际一致。
