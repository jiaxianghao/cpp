# 容器、算法与 lambda

[上一章](06_templates.md) · [目录](../README.md) · [下一章](08_refactoring.md) · [配套源码](../examples/07_stl.cpp)

> **评审问题**　清理小额订单时，日志显示只剩 3 条，容器的 `size()` 却还是 6。现在可以把整个容器交给下一步吗？

## 看懂算法返回的那条分界线

**独立实验 · C++11**　把小于 4 的订单移出有效区间。过滤条件由函数返回，稍后再执行。

```cpp
#include <algorithm>
#include <functional>
#include <iostream>
#include <vector>

std::function<bool(int)> below(int limit)
{
    return [limit](int value)
    {
        return value < limit;
    };
}

int main()
{
    std::vector<int> amounts{1, 4, 2, 5, 3, 6};
    auto reject = below(4);
    auto end = std::remove_if(amounts.begin(), amounts.end(), reject);
    std::cout << amounts.size() << ' ' << (end - amounts.begin()) << '\n';
    amounts.erase(end, amounts.end());
    for (int amount : amounts)
    {
        std::cout << amount << '\n';
    }
}
```

第一行输出 `6 3`，之后依次输出 `4`、`5`、`6`。中间状态可以这样画：

```text
输入         [ 1  4  2  5  3  6 ]    size = 6
remove_if    [ 4  5  6  ?  ?  ? ]    size = 6
                       ↑
                       end 指向待删除区间的起点
erase        [ 4  5  6 ]             size = 3
```

问号表示该位置的元素仍然存在，值不能当作已删除订单清单使用。`remove_if` 保留未删除元素的相对顺序。`erase` 之后，旧的 `end` 已失效。

## 把 lambda 当作一个随身带数据的小对象

`[limit](int value)` 有两组参数。方括号决定回调创建时保存什么，圆括号决定每次执行时接收什么。可以把实验的闭包想成下面这个手写函数对象，理解其行为即可。

```cpp
struct below_limit
{
    int limit;

    bool operator()(int value) const
    {
        return value < limit;
    }
};
```

`below_limit{4}` 保存了自己的阈值。换成 `[&limit]` 就会借用函数局部参数，`below` 返回后再调用会访问已结束生命周期的对象。`std::function` 能保存闭包，但不会自动把闭包借用的对象一起复制进来。

|捕获|回调里看到什么|使用前要确认|
|---|---|---|
|`[limit]`|创建时的整数值|要快照还是实时值？|
|`[&limit]`|原变量当前值|调用时变量还活着吗？|
|`[this]`|通过当前对象指针访问成员|对象是否先于回调销毁？|
|`[owner]`，其中 owner 为 `shared_ptr`|一份共享所有权|对象会不会又持有这个回调，形成环？|

<details>
<summary>自测：提前调用 reserve 保证不扩容，就能一边范围遍历一边 push_back 吗？</summary>

对 `vector` 仍不可靠。即使没有重新分配，追加也会使旧的尾后迭代器失效，而范围循环会保留它。若需求是只处理最初的元素，可以保存初始大小，按索引访问，每次先取出需要的值再追加。也可以把新增内容先收集到另一个容器。

</details>

---

## 评审时再检查这几条

vector 的连续存储方便遍历，但扩容会使元素的指针、引用和迭代器失效；没有重分配不等于所有操作都稳定，erase 会使删除位置及之后的迭代器和引用失效。reserve 改变容量，resize 改变元素个数。别用 reserve 后直接下标写尚不存在的元素。

remove_if 将保留元素移动到前面，返回新的逻辑末尾，不改变容器 size；尾部内容不再代表要保留的序列，随后用 erase 真正删除。C++17 经典写法是 erase-remove，读算法时要区分逻辑范围和容器拥有的对象个数。

lambda 按值捕获保存当时的值，按引用捕获访问原对象。引用捕获不会延长被捕获对象寿命；返回一个捕获局部变量引用的回调会悬空。捕获 this 也不等于拥有对象。

默认先选择简单的容器与算法，再根据访问方式、失效规则和实测性能调整。不要只凭某个操作的大 O 就断言 list 一定比 vector 快；分配和缓存局部性也会影响真实结果。

## 配套实验 · C++17

### 先预测

1. remove_if 后 size 是多少？逻辑元素有几个？
2. reserve 后旧引用是否能继续访问？
3. 修改 threshold 后，两个 lambda 为什么给出不同结果？

### 实验与解读

运行 `./build/07_stl`。最终保留 1、3、5，总和为 9。示例在扩容后通过索引重新访问；只有元素位置没有因插入删除改变时，原索引才还表达同一个元素。

### 动手练习

将条件改成删除小于 4 的元素并更新期望值。再写返回 lambda 的函数，按值捕获局部 threshold，验证离开函数后仍可安全调用。

### 过关标准

能不看笔记解释预测题，并完成练习中的修改。答案见 [答案与评分](11_answers.md)，不要用背输出代替解释。

---

[上一章](06_templates.md) · [目录](../README.md) · [下一章](08_refactoring.md)
