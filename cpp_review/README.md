# C++ 恢复性复习：经典知识、重构与设计模式

这套材料写给有约 4 年开发经验、平时主要维护传统 C++ 代码、很少用 C++11 的工程师。默认你会写类、用指针和容器、看懂继承关系。读完后，试着在评审里回答三个问题：这行代码复制了什么？谁负责释放资源？失败之后还剩下什么状态？

**第一次读先看 [从旧项目进入 C++11](docs/00_cpp11.md)**。正文中的独立小实验按 C++11 编写，附有结果和推演。仓库原有的 10 个程序统一用 C++17 构建，两种读法可以分开进行。

|在旧项目里遇到的疑问|建议阅读顺序|
|---|---|
|遍历代码改短了，为什么修改没生效？|[类型与遍历](docs/00_cpp11.md) → [推导](docs/06_templates.md) → [算法与捕获](docs/07_stl.md)|
|工厂返回裸指针，异常路径到底谁释放？|[构造顺序](docs/01_lifetime.md) → [所有权](docs/02_ownership.md) → [异常保证](docs/05_exceptions.md)|
|类加了析构函数，放进容器突然编译失败？|[移动语义](docs/03_copy_move.md) → [多态对象](docs/04_object_model.md)|
|准备改一段已上线的计价逻辑，从哪里开始？|[重构](docs/08_refactoring.md) → [模式选择](docs/09_patterns.md) → [订单实战](docs/10_project.md)|

默认节奏：**6 周，每周 5 个学习日 + 1 个复盘日 + 1 个休息日，每天 45～60 分钟**。每章先做 C++11 独立实验，再读 C++17 配套程序。无第三方依赖。

## 两种实验怎么跑

- **只读 Markdown**　复制标有“独立实验”的完整代码块到 `demo.cpp`，运行 `g++ -std=c++11 -Wall -Wextra -Wpedantic demo.cpp -o demo && ./demo`。正文中给出了预期结果。
- **运行仓库程序**　使用下方的 CMake 命令。章节后半部分的预测题对应仓库源码，类名和数据可能与独立实验不同。

### 仓库构建步骤

1. 阅读 [六周计划](docs/00_plan.md)，完成第一天的闭卷诊断。
2. 构建并运行第一个实验。终端从本 README 所在的 `cpp_review` 目录开始：

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j2
./build/01_lifetime
ctest --test-dir build --output-on-failure
```

> 如果项目刚移动过，旧 `build` 缓存可能仍指向原目录。遇到 CMake 路径不一致时，把构建命令和示例运行路径里的目录名 `build` 统一换成一个新目录，例如 `build-review`。保留选项名 `--build` 不变。

需要 CMake 3.16+ 和支持 C++17 的编译器。本次验证环境见 [验证记录](docs/12_validation.md)。程序输出英文短句，解释与练习均为中文。每个程序内置检查，成功退出码为 0，检查失败抛出异常并以非零状态结束；Release 构建不会关闭检查。`ctest -V` 可以查看所有实验输出。

## 阅读与实验索引

|顺序|文档|源码 / 可执行程序|
|---|---|---|
|1|[生命周期与 const](docs/01_lifetime.md)|[01_lifetime.cpp](examples/01_lifetime.cpp) / `build/01_lifetime`|
|2|[RAII 与所有权](docs/02_ownership.md)|[02_ownership.cpp](examples/02_ownership.cpp) / `build/02_ownership`|
|3|[复制、移动与值语义](docs/03_copy_move.md)|[03_copy_move.cpp](examples/03_copy_move.cpp) / `build/03_copy_move`|
|4|[对象模型与多态](docs/04_object_model.md)|[04_object_model.cpp](examples/04_object_model.cpp) / `build/04_object_model`|
|5|[异常安全](docs/05_exceptions.md)|[05_exceptions.cpp](examples/05_exceptions.cpp) / `build/05_exceptions`|
|6|[模板与类型推导](docs/06_templates.md)|[06_templates.cpp](examples/06_templates.cpp) / `build/06_templates`|
|7|[STL 与 lambda](docs/07_stl.md)|[07_stl.cpp](examples/07_stl.cpp) / `build/07_stl`|
|8|[重构方法](docs/08_refactoring.md)|[08_refactoring.cpp](examples/08_refactoring.cpp) / `build/08_refactoring`|
|9|[设计模式与取舍](docs/09_patterns.md)|[09_patterns.cpp](examples/09_patterns.cpp) / `build/09_patterns`|
|10|[订单综合项目](docs/10_project.md)|[checkout.cpp](project/checkout.cpp) / `build/10_checkout`|

先预测结果，再读源码和运行，最后看 [答案与评分](docs/11_answers.md)。文档里的“动手练习”留给你修改；仓库内的基线程序已经可以直接运行，不需要先补 TODO。

## 学习边界

重点覆盖资源管理、对象生命周期、接口设计、异常保证、模板推导、容器、行为保持的重构与常用模式。并发、协程、模板元编程深水区、完整 STL 实现和全部 23 个 GoF 模式不作为本轮主线。设计模式文档给出完整分类地图，其余模式可在后续遇到实际需求时展开。

`sizeof`、容器重定位计数等是当前实现的观察值，不是跨平台固定答案。实验避免实际运行悬空访问、非虚析构删除派生对象等未定义行为。订单程序是练习模型，限定非负金额/数量且整数运算不溢出，不承担生产支付职责。

可选的内存与未定义行为检查（GCC/Clang）：

```bash
cmake -S . -B build-sanitize -DCMAKE_BUILD_TYPE=Debug -DREVIEW_SANITIZERS=ON
cmake --build build-sanitize -j2
ctest --test-dir build-sanitize --output-on-failure
```
