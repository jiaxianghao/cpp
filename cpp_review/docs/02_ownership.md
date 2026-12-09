# RAII 与所有权

[上一章](01_lifetime.md) · [目录](../README.md) · [下一章](03_copy_move.md) · [配套源码](../examples/02_ownership.cpp)

> **评审问题**　一段读取订单文件的代码有三个出口。加第四个出口时，怎样让维护者不必再检查每一处 `fclose`？

## 从逐条清理到确定唯一的所有者

旧接口 `std::fopen` 成功后交给你一个 `FILE *`，约定要用 `std::fclose` 释放。先标出每条路径的责任。

|到达位置|旧函数必须做什么|交给局部所有者以后|
|---|---|---|
|打开失败|不关闭空指针|空所有者不调用删除器|
|格式错误，提前返回|返回前关闭|离开作用域时关闭|
|解析过程中抛异常|异常向外传播前清理|栈展开时关闭|
|正常完成|关闭一次|作用域结束时关闭一次|

**独立实验 · C++11**　用临时文件代替真实订单文件。先猜 `close` 和 `caught` 谁先打印。

```cpp
#include <cstdio>
#include <memory>
#include <stdexcept>

struct file_closer
{
    void operator()(std::FILE *file) const noexcept
    {
        std::fclose(file);
        std::puts("close");
    }
};

using file_owner = std::unique_ptr<std::FILE, file_closer>;

void read_order()
{
    file_owner input(std::tmpfile());
    if (!input)
    {
        throw std::runtime_error("open failed");
    }
    std::puts("parse");
    throw std::runtime_error("bad order");
}

int main()
{
    try
    {
        read_order();
    }
    catch (const std::runtime_error &error)
    {
        std::printf("caught %s\n", error.what());
    }
}
```

临时文件创建成功时输出如下。

```text
parse
close
caught bad order
```

`file_closer` 是可调用对象。`unique_ptr` 销毁非空资源时调用它，避免对 C 接口的句柄使用 `delete`。示例关注释放路径，忽略了关闭返回值。如果写文件需要报告落盘失败，还要设计可检查结果的显式完成操作。

## 审查接口时，用调用点核对所有权

以下各行独立考虑，假设 `input` 正持有有效文件。

|操作|调用后谁负责关闭|典型用途|
|---|---|---|
|`std::fgetc(input.get())`|仍是 `input`|借给只操作文件的 C API|
|`file_owner other = std::move(input);`|`other`，此时 `input` 为空|把工作交给下一阶段|
|`input.reset();`|已调用关闭操作|提前结束占用|
|`auto raw = input.release();`|调用者必须另行接管 `raw`|对接明确接管所有权的旧 API|

**最容易漏掉的区别**：`get()` 和 `release()` 都返回指针。用前者交给会关闭句柄的函数可能重复关闭，用后者交给只读函数又可能泄漏。

### 共享和观察分开画

```text
父节点 ── shared_ptr ──▶ 子节点
父节点 ◀── weak_ptr ──── 子节点
```

这是一个完整树关系的示意。配套程序只保留下方的弱引用，父子各由一个局部变量拥有。若访问需要持续到一段操作结束，就在操作前调用 `lock()`，让返回的 `shared_ptr` 在操作期间存活。

<details>
<summary>自测：把 parent.lock() 的返回值保存为局部变量，再 reset 外部的 parent，父节点何时销毁？</summary>

若 `lock()` 成功且没有其他拥有者，局部变量成为最后一个强引用。外部 `parent.reset()` 只释放其中一份所有权。局部变量离开作用域或被重置时，父节点才销毁。此后再次 `lock()` 得到空指针。

</details>

---

## 评审时再检查这几条

RAII 把资源获取和释放绑定到对象生命周期。资源可以是内存、文件、锁或连接。正常返回和异常栈展开都走同一条析构路径，所以清理不会依赖每条分支都记得调用 close/delete。

默认选择值对象；需要动态独占所有权时用 `unique_ptr`；确实存在共同所有者时才用 `shared_ptr`。`weak_ptr` 是对共享对象的不拥有引用，通过 `lock()` 获取本次访问期间的临时共享所有权。不能仅凭 `expired()` 为 false 就假定下一次访问一定有效。

接口应表达意图：`T&` 表示必须存在的借用，`T*` 可表达允许为空的借用，按值接收 `unique_ptr<T>` 表示接管资源，按值接收 `shared_ptr<T>` 表示参与共享所有权。只需要观察对象时不必强迫调用者使用某一种智能指针。

两个对象互持 shared_ptr 会形成无法自动打破的拥有环。某一方向不需要拥有时应改成 weak_ptr。shared_ptr 的计数管理不等于其所指对象的业务数据自动线程安全。

## 配套实验 · C++17

### 先预测

1. owner 移动后，资源析构了没有？
2. 抛出异常后 Resource::alive 为什么归零？
3. parent.reset() 后 child 还存在，为什么父对象仍能销毁？

### 实验与解读

运行 `./build/02_ownership`。检查证明所有权转移不销毁对象，异常路径释放资源，弱引用不延长父对象寿命。不要保存 observer 到所有者销毁之后再解引用。

### 动手练习

写 `inspect(const Resource&)` 和 `consume(std::unique_ptr<Resource>)`，比较调用方式。给 Node 添加只在父对象存在时执行的操作，使用 `if (auto p = parent.lock())`。

### 过关标准

能不看笔记解释预测题，并完成练习中的修改。答案见 [答案与评分](11_answers.md)，不要用背输出代替解释。

---

[上一章](01_lifetime.md) · [目录](../README.md) · [下一章](03_copy_move.md)
