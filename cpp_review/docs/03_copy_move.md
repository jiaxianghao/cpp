# 复制、移动与值语义

[上一章](02_ownership.md) · [目录](../README.md) · [下一章](04_object_model.md) · [配套源码](../examples/03_copy_move.cpp)

> **评审问题**　类里只有一个 `unique_ptr`，原来可以放入 `vector`。加了一个空析构函数，为什么报错却提到了“复制被删除”？

## 先拆开三个动作

|代码|发生了什么|源对象是否已经交出资源|
|---|---|---|
|`auto &&ref = std::move(source);`|绑定引用，没有构造新对象|没有|
|`auto next = std::move(ref);`|用右值表达式初始化新对象|由构造函数决定，`unique_ptr` 会交出资源|
|`next = std::move(other);`|对已有对象执行赋值|由赋值运算符决定，原有资源也要妥善处理|

第二行如果写成 `auto next = ref;`，具名的 `ref` 表达式是左值。对 `unique_ptr` 而言，这将尝试复制并编译失败。

## 让编译器说明哪个类可以接收右值

**独立实验 · C++11**　两个类型只差一行。先看类型的定义，再预测输出。

```cpp
#include <iostream>
#include <memory>
#include <type_traits>
#include <utility>
#include <vector>

struct packet
{
    std::unique_ptr<int> data;
};

struct logged_packet
{
    std::unique_ptr<int> data;
    ~logged_packet() = default;
};

int main()
{
    std::cout << std::boolalpha
              << std::is_move_constructible<packet>::value << ' '
              << std::is_move_constructible<logged_packet>::value << '\n';

    packet source{std::unique_ptr<int>(new int(42))};
    std::vector<packet> queue;
    queue.push_back(std::move(source));
    std::cout << (source.data == nullptr) << ' '
              << *queue.front().data << '\n';
}
```

```text
true false
true 42
```

### 沿着报错向前找原因

1. `logged_packet` 声明了析构函数，即使写成 `= default`，编译器也不会为它隐式声明移动构造函数。
2. 右值仍能绑定到复制构造函数的 `const logged_packet &` 参数。
3. 成员 `unique_ptr` 禁止复制，外层类型的隐式复制构造函数也被删除。于是报错落在“复制”上。

如果没有清理工作，去掉多余的析构声明即可。若确实要在析构时记录日志，可在类内显式声明下面这些成员。此时若要从整数创建对象，应另写合适的构造函数，或先默认构造再初始化 `data`。

```cpp
logged_packet() = default;
logged_packet(const logged_packet &) = delete;
logged_packet &operator=(const logged_packet &) = delete;
logged_packet(logged_packet &&) = default;
logged_packet &operator=(logged_packet &&) = default;
```

**读类型检查时注意**：`is_move_constructible<T>` 检查能否从 `T&&` 构造 `T`。如果类只有可用的 `T(const T &)`，检查也可能为真。要确认究竟调用了谁，可对照配套程序的复制、移动计数。

### 容器扩容为什么关心 noexcept

想象把三份数据从旧缓冲区搬到新缓冲区。第一份已经交出资源，第二份移动到一半抛异常，此时旧缓冲区第一项已经改变。若复制可用，保留原件、在新空间复制通常更容易满足强保证。

|元素能力|重分配时可考虑的做法|
|---|---|
|移动保证不抛出|可以逐个移动|
|移动可能抛出，可以复制|实现常选择复制以保留旧值|
|移动可能抛出，禁止复制|只能依赖移动，若移动抛出，不能一概承诺原内容不变|

<details>
<summary>自测：将实验中的 source 声明为 const，再写 std::move(source)，会回退到复制吗？</summary>

转换结果是 `const packet &&`，无法绑定普通移动构造的 `packet &&`。这个类型又不能复制，因此编译失败。配套源码里的 `Value` 可以复制，才会出现“移动 const 对象却记录了一次复制”的结果。

</details>

---

## 评审时再检查这几条

复制按类型的契约构造新对象。复制 vector<int> 得到独立的元素，复制 shared_ptr 则共享所指对象。移动允许接收方复用源对象资源。`std::move` 本质上是转换表达式的值类别，它本身不转移资源。真正的动作取决于随后选择的构造函数或赋值运算符。

Rule of Zero：成员已经正确管理资源时，优先不声明特殊成员函数。手写资源所有者才需要整体考虑析构、复制构造、复制赋值、移动构造、移动赋值（Rule of Five）。这不是要求每个类都手写五个函数。用户声明析构函数会影响隐式移动成员的生成。

移动后状态应查类型契约。标准库对象通常处于有效但未指定状态（有具体规定的类型除外）；不要假定所有移动后的 string/vector 都为空。示例中 number=-1 是我们自己的明确约定。移动 const 对象常退化为复制，因为典型移动构造需要可修改源对象的 `T&&`。

`noexcept` 移动有助于容器在重分配时维持异常保证。若移动可能抛出且可以复制，vector 的实现常选择复制。不要为获取性能把实际可能抛出的操作错误标注为 noexcept。

C++17 对某些纯右值场景保证复制消除，例如 `return T{};`；具名局部变量的 NRVO 仍是可选优化。`return std::move(local);` 可能阻碍 NRVO，通常直接 return local。

## 配套实验 · C++17

### 先预测

1. `auto&& reference = std::move(source)` 是否调用移动构造？
2. `std::move(immutable)` 为什么调用复制构造？
3. vector 重分配为什么会关注 noexcept？

### 实验与解读

运行 `./build/03_copy_move`。显式复制/移动的语义由 CHECK 固定；最后输出容器重定位的观察计数。GCC/libstdc++ 通常显示 copies=0、moves=1，不将该计数当成所有实现必须遵守的固定输出。

### 动手练习

去掉移动构造的 noexcept，重新观察重分配计数。随后恢复。再创建一个只含 vector<int> 的值类，不写五个特殊函数，验证复制后修改一方不会改变另一方。

### 过关标准

能不看笔记解释预测题，并完成练习中的修改。答案见 [答案与评分](11_answers.md)，不要用背输出代替解释。

---

[上一章](02_ownership.md) · [目录](../README.md) · [下一章](04_object_model.md)
