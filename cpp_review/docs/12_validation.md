# 验证记录

## 2026-12-14 · Markdown 与配套程序

|对象|验证方式|结果|
|---|---|---|
|[过渡课](00_cpp11.md)的 3 个实验和第 1～10 章各 1 个独立实验|从 Markdown 提取含 `main` 的完整代码块，分别用 GCC 9.4.0 编译运行，逐项对照预期输出|13/13 通过|
|C++17 配套程序|使用新的临时目录进行 Debug 构建并运行 CTest|10/10 通过|

独立实验的编译选项为 `-std=c++11 -Wall -Wextra -Wpedantic -Werror`。局部片段需要在文中给出的上下文里使用，不计入 13 个独立程序。第 10 章故意演示错误的写入顺序，预期结果是快照能检测到变化，别名会漏报。

## 2026-10-16 · 初次构建记录

环境：Linux，GCC 9.4.0，CMake 4.2.1，C++17，Debug 构建。

从 cpp_review 目录执行：

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j2
ctest --test-dir build --output-on-failure
```

结果：10 个目标编译成功，10/10 个 CTest 检查通过。启用了 -Wall -Wextra -Wpedantic，构建未报告警告。

检查覆盖：构造析构顺序、RAII 异常清理、复制/移动选择、切片与虚调用、构造失败清理、基本/强异常保证、模板推导、erase-remove 与捕获、重构前后行为、五种设计模式、综合项目策略异常后收据不变。

边界：未执行其他编译器/平台、Release 或 Sanitizer 构建；未模拟内存分配失败或真实支付/网络故障。sizeof 和容器移动计数属于实现观察，不固定为跨平台期望。

教材练习是后续学习任务；当前交付的基线程序均已完成，可以直接运行。
