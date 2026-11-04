# CMake 库路径与查找顺序实验

本例针对当前 Linux / GCC / glibc 环境。提供静态库 `libpath_demo.a`
和动态库 `libpath_demo.so`，每种库都有 `a`、`b` 两份实现。
程序输出可以证明实际用了哪个库。

## 1. 先生成两个同名库

在本目录执行：

```bash
cmake -S libraries -B build-libraries
cmake --build build-libraries
```

生成 `prebuilt/a/lib/libpath_demo.a` 和 `prebuilt/b/lib/libpath_demo.a`。
同时生成 `prebuilt/shared/a/lib/libpath_demo.so` 和
`prebuilt/shared/b/lib/libpath_demo.so`，供第 5 节的动态库实验使用。
库与应用分开配置，以便模拟已有的第三方库。

## 2. 指定库路径的三种方式

下面的代码片段都假定已经有 `add_executable(app main.cpp)`。

### 方式一：指定具体库文件

```cmake
target_link_libraries(app PRIVATE "/absolute/path/libfoo.a")
```

直接选定文件。对本例运行：

```bash
cmake -S . -B build-absolute -DLINK_MODE=ABSOLUTE
cmake --build build-absolute --verbose
./build-absolute/app
# Library selected: b
```

### 方式二：find_library 找到文件，再链接（通常推荐）

```cmake
find_library(FOO_LIBRARY NAMES foo
    PATHS "/opt/my_sdk/lib"
    NO_DEFAULT_PATH REQUIRED)
target_link_libraries(app PRIVATE "${FOO_LIBRARY}")
```

`FOO_LIBRARY` 是找到的完整路径。`NO_DEFAULT_PATH` 表示仅搜索指定路径；
去掉它会同时参与默认搜索，`PATHS` 的优先级位于默认搜索的末尾。
本项目用 `HINTS`，方便观察它与 `CMAKE_LIBRARY_PATH` 的优先级。

```bash
cmake -S . -B build-find -DLINK_MODE=FIND
cmake --build build-find --verbose
./build-find/app
# Library selected: a
```

可以在命令行指定目录，CMake 列表用分号分隔，需加引号：

```bash
cmake -S . -B build-find-ba -DLINK_MODE=FIND \
  "-DSEARCH_DIRS=$PWD/prebuilt/b/lib;$PWD/prebuilt/a/lib"
cmake --build build-find-ba --verbose
./build-find-ba/app
# Library selected: b
```

### 方式三：指定链接器的搜索目录，再给库名

```cmake
target_link_directories(app PRIVATE "/opt/my_sdk/lib")
target_link_libraries(app PRIVATE foo)
```

在本环境中相当于链接命令中的 `-L/opt/my_sdk/lib -lfoo`。
`-L` 指定目录，`-lfoo` 搜索 `libfoo.so` / `libfoo.a`。

```bash
cmake -S . -B build-direct -DLINK_MODE=DIRECT \
  "-DSEARCH_DIRS=$PWD/prebuilt/b/lib;$PWD/prebuilt/a/lib"
cmake --build build-direct --verbose
./build-direct/app
# Library selected: b
```

旧写法 `link_directories(...)` 影响当前目录中随后创建的目标。
优先使用 `target_link_directories` 明确指定目标；如果能找到完整路径，
CMake 官方建议优先使用完整路径。

## 3. 查找顺序：先区分阶段

| 阶段 | 谁寻找 | 主要控制方式 |
| --- | --- | --- |
| 配置：`cmake -S ... -B ...` | CMake 的 `find_library` | `CMAKE_PREFIX_PATH`、`CMAKE_LIBRARY_PATH`、`HINTS`、`PATHS` |
| 编译 `.cpp` | 编译器寻找头文件 | `target_include_directories`，对应 `-I` |
| 链接可执行文件 | 链接器寻找库文件 | 具体库文件，或 `-L目录 -l库名` |
| 运行程序 | 动态加载器寻找 `.so` | RPATH/RUNPATH、`LD_LIBRARY_PATH`、系统配置 |

前面三个实验用静态库，链接时需要的库代码已合入 `app`，运行时不再寻找这个 `.a`。
第 5 节用动态库，演示运行时再次寻找 `.so` 的过程。
`CMAKE_LIBRARY_PATH` 不会自动变成 `-L`；`target_link_directories` 也不会
自动成为 `find_library` 的搜索路径。

### find_library 的顺序

先检查结果变量：如果已经有有效值（包括缓存值），**直接复用，不重新查找**。
没有可复用结果时，普通本机构建的主要搜索类别按以下顺序排列：

1. 在 `find_package` 加载的查找脚本里：对应的 `<PackageName>_ROOT` 等包前缀。
2. CMake 变量：`CMAKE_PREFIX_PATH`，再到 `CMAKE_LIBRARY_PATH` 等。
3. 同名的 CMake 环境变量。
4. `HINTS` 给出的目录。
5. 系统环境变量 `LIB`、`PATH` 中的目录。
6. 系统前缀和系统库路径，例如由平台配置提供的 `/usr/local`、`/usr` 下的库目录。
7. `PATHS` 给出的目录。

这是类别顺序，同一列表内部按给出的目录顺序搜索。
`CMAKE_PREFIX_PATH` 填安装前缀（如 `/opt/sdk`），CMake 会尝试其 `lib`、
适用的架构子目录等；`CMAKE_LIBRARY_PATH` 直接填库目录（如 `/opt/sdk/lib`）。
框架路径、交叉编译 sysroot、忽略路径及相关开关还会影响实际候选路径。
本例只给一个 `NAMES`；多个名字时默认先遍历第一个名字的所有目录，
`NAMES_PER_DIR` 则改为每个目录内依次尝试所有名字。

验证 CMake 变量比本例的 `HINTS` 优先：

```bash
cmake -S . -B build-variable -DLINK_MODE=FIND \
  -DCMAKE_LIBRARY_PATH="$PWD/prebuilt/b/lib"
cmake --build build-variable
./build-variable/app
# Library selected: b，尽管默认 SEARCH_DIRS 是 a 在前
```

修改搜索路径后，旧结果可能仍留在 `CMakeCache.txt`。
例如，对已有的 `build-find` 改成 b 在前，结果仍然是 a。
用下面的命令清除本例的结果变量再配置，才会重新找到 b：

```bash
cmake -S . -B build-find -UDEMO_LIBRARY \
  "-DSEARCH_DIRS=$PWD/prebuilt/b/lib;$PWD/prebuilt/a/lib"
cmake --build build-find
./build-find/app
# Library selected: b
```

### GNU 链接器的顺序

对于 `-lfoo`，先按命令行里 `-L` 的先后顺序查找，再查找默认库目录。
GCC 驱动还可能根据工具链配置、`LIBRARY_PATH` 等补充搜索目录，
因此具体顺序应以实际链接命令及工具链输出为准。
Linux ELF 默认动态链接模式下，在同一候选目录内通常先尝试 `libfoo.so`，
再尝试 `libfoo.a`。目录顺序优先：前面目录找到 `.a` 后，
不会为了后面目录的 `.so` 而跳过它。`-static` / `-Bstatic` 会改变库类型选择。

库目录顺序与库之间的依赖顺序是两个问题：GNU ld 通常在命令行出现的位置
处理静态库，若 A 依赖 B，常见写法是 `target_link_libraries(app PRIVATE A B)`。

## 4. 查看实际搜索与链接行为

```bash
# 清掉结果缓存，打印本次 find_library 的搜索过程
cmake -S . -B build-find -UDEMO_LIBRARY --debug-find

# 打印实际编译、链接命令；没有待构建内容时不会再次打印链接命令
cmake --build build-direct --clean-first --verbose

# 查看 GCC 搜索目录
c++ -print-search-dirs

# 查看 GNU ld 默认链接脚本中的搜索目录
ld --verbose | rg SEARCH_DIR
```

仅对同一 CMake 工程里的源码库，通常直接
`add_library(foo ...)` 再 `target_link_libraries(app PRIVATE foo)`，
CMake 会处理其产物路径和构建依赖，无需手动指定库目录。

## 5. 动态库：链接时找到，还要在运行时找到

静态库：链接时将需要的代码合入可执行文件，运行时不需要那个 `.a`。
动态库：链接时检查库中的符号并记录依赖，运行时还需要加载 `.so`。
因此，链接成功也可能在运行时遇到 `cannot open shared object file`。
这里说的是本例库；静态库实验中的 `app` 仍可能动态依赖 libc、libstdc++ 等。

### 5.1 链接动态库

构建动态库使用 `add_library(... SHARED ...)`，见 `libraries/CMakeLists.txt`。
使用动态库时，`find_library` / `target_link_libraries` 的基本写法不变。
本例把搜索目录改为只放 `.so` 的目录，无需修改主 CMake 文件：

```bash
cmake -S libraries -B build-libraries
cmake --build build-libraries

cmake -S . -B build-shared -DLINK_MODE=FIND \
  "-DSEARCH_DIRS=$PWD/prebuilt/shared/a/lib;$PWD/prebuilt/shared/b/lib"
cmake --build build-shared --verbose
./build-shared/app
# Library selected: a

readelf -d build-shared/app | rg 'NEEDED|RPATH|RUNPATH'
ldd build-shared/app | rg path_demo
```

本机生成的链接命令包含 a 目录下 `.so` 的完整路径，并通过 `-Wl,-rpath,...`
将其目录写入 `app` 的 `DT_RUNPATH`。这是 CMake 默认为构建目录中的程序
设置运行路径的行为。上面 `readelf` 显示依赖名和写入的路径，
`ldd` 显示在当前环境下实际会加载哪个文件。

本例 `.so` 自带 `SONAME=libpath_demo.so`，因此 `app` 的 `DT_NEEDED`
记录的是 `libpath_demo.so`，而非链接时的完整路径。
**链接时指定完整路径，并不意味着运行时一定加载同一文件。**

### 5.2 不重新编译，改为运行时加载 b

```bash
LD_LIBRARY_PATH="$PWD/prebuilt/shared/b/lib" ./build-shared/app
# Library selected: b

LD_LIBRARY_PATH="$PWD/prebuilt/shared/b/lib" ldd build-shared/app | rg path_demo
```

程序没有重新编译或链接，只改变了运行时的环境变量。
普通执行环境下，`LD_LIBRARY_PATH` 的优先级高于本例的 `DT_RUNPATH`，
因此会加载 b 目录下同名且接口兼容的 `.so`。
这个命令前缀只对本次命令设置环境变量。Linux 下多个路径通常用冒号分隔。

对本例这种没有斜杠的直接依赖名，glibc 的常规搜索顺序为：

1. `DT_RPATH`，仅在没有 `DT_RUNPATH` 时使用。
2. 环境变量 `LD_LIBRARY_PATH`（安全执行模式下会被忽略）。
3. `DT_RUNPATH`（用于该对象的直接依赖）。
4. `/etc/ld.so.cache` 中的候选项。
5. 系统默认库目录，例如 `/lib`、`/usr/lib` 及架构对应目录。

所以旧式 `DT_RPATH` 与 `DT_RUNPATH` 不能混为一谈。如果依赖名本身包含斜杠，
则按其中的路径加载，不走上述按名称搜索流程。

### 5.3 链接成功，但运行失败

禁用 CMake 自动写入的运行路径，单独建立一个构建目录：

```bash
cmake -S . -B build-shared-no-rpath -DLINK_MODE=FIND \
  -DCMAKE_SKIP_RPATH=ON \
  "-DSEARCH_DIRS=$PWD/prebuilt/shared/a/lib;$PWD/prebuilt/shared/b/lib"
cmake --build build-shared-no-rpath --verbose

env -u LD_LIBRARY_PATH ./build-shared-no-rpath/app
# 预期失败：libpath_demo.so: cannot open shared object file ...

LD_LIBRARY_PATH="$PWD/prebuilt/shared/a/lib" ./build-shared-no-rpath/app
# Library selected: a
```

这证明 `find_library` 找到库、链接器成功链接，都不等于加载器知道去哪里找。
`CMAKE_LIBRARY_PATH` / `HINTS` 服务于配置阶段；`-L` 服务于链接阶段；
`LD_LIBRARY_PATH` 和 ELF 中的 RPATH/RUNPATH 服务于运行阶段。
CMake 可以根据链接信息自动写入运行路径，但它们仍是不同阶段的设置。

需要手动补充构建目录中的运行路径时，可在 `add_executable` 后设置：

```cmake
set_target_properties(app PROPERTIES BUILD_RPATH "/opt/sdk/lib")
```

本例默认已经自动添加，所以不需要再加。安装后的运行路径由 `INSTALL_RPATH`
单独控制，构建目录的路径不会自动作为安装后的运行路径保留。

参考：[find_library](https://cmake.org/cmake/help/latest/command/find_library.html)、
[target_link_directories](https://cmake.org/cmake/help/latest/command/target_link_directories.html)、
[target_link_libraries](https://cmake.org/cmake/help/latest/command/target_link_libraries.html)、
[GNU ld 选项](https://sourceware.org/binutils/docs/ld/Options.html)、
[BUILD_RPATH](https://cmake.org/cmake/help/latest/prop_tgt/BUILD_RPATH.html)、
[glibc 动态加载器](https://man7.org/linux/man-pages/man8/ld.so.8.html)。
