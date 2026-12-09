# 异常安全与事务式更新

[上一章](04_object_model.md) · [目录](../README.md) · [下一章](06_templates.md) · [配套源码](../examples/05_exceptions.cpp)

> **评审问题**　追加一条收据，校验失败后返回了错误。调用者马上重试，会不会多出一条记录？

## 对着状态变化读异常保证

原列表为 `[10]`，准备追加 `20`。两条路径都抛出同样的异常，调用者看到的收据却可能不同。

|步骤|直接修改原列表|先在副本上修改|
|---|---|---|
|开始|原件 `[10]`|原件 `[10]`，副本 `[10]`|
|追加后|原件 `[10, 20]`|原件 `[10]`，副本 `[10, 20]`|
|校验失败|异常向外传播|异常向外传播，副本销毁|
|调用者捕获异常|看到 `[10, 20]`|看到 `[10]`|
|再成功追加一次 20|`[10, 20, 20]`|`[10, 20]`|

直接修改只有在“失败后允许留下这条记录，且所有不变量仍成立”时才满足基本保证。若业务承诺失败绝不记账，第一列已经违反接口约定。

## 把一次失败变成可重复的测试

**独立实验 · C++11**　先尝试提交一份总额超限的列表，再提交一份恰好达到上限的列表。金额为非负小整数，假设求和不会溢出。

```cpp
#include <iostream>
#include <numeric>
#include <stdexcept>
#include <vector>

class ledger
{
public:
    void append(int amount)
    {
        auto next = entries_;
        next.push_back(amount);
        if (std::accumulate(next.begin(), next.end(), 0) > 25)
        {
            throw std::runtime_error("over limit");
        }
        entries_.swap(next);
    }

    const std::vector<int> &entries() const
    {
        return entries_;
    }

private:
    std::vector<int> entries_{10};
};

int main()
{
    ledger book;
    const auto before = book.entries();
    bool caught = false;
    try
    {
        book.append(20);
    }
    catch (const std::runtime_error &)
    {
        caught = true;
    }
    std::cout << std::boolalpha << caught << ' '
              << (book.entries() == before) << '\n';
    book.append(15);
    std::cout << book.entries().size() << ' ' << book.entries().back() << '\n';
}
```

输出第一行 `true true`，分别证明**进入了预期异常分支**、**原状态未改变**。第二行 `2 15` 证明失败后仍可继续提交。

### 每次都复制整个列表，值得吗？

这个版本多分配了一份列表。若规则只依赖总额，可先读取原列表算出预计总额，校验通过后再对 `vector<int>` 做一次 `push_back`。这样保留了失败时原状态不变的性质，也省下了副本。若校验必须在排序、去重、合并多次修改之后进行，副本方案可能更容易证明正确。

<details>
<summary>自测：把发送通知放在 swap 之后，发送失败再抛异常，还能承诺失败时收据不变吗？</summary>

不能。调用者捕获异常时，列表已经提交。简单地把通知移到提交前也需要分析外部副作用。应先定义“已记账但通知失败”能否单独报告，再决定重试哪一步。仅调整 try/catch 的范围无法定义这个业务约定。

</details>

---

## 评审时再检查这几条

异常安全不是“每个函数都 try/catch”。首先保证资源由对象拥有，再定义操作失败后允许留下什么状态。

|保证|失败后的要求|示例|
|---|---|---|
|基本保证|没有资源泄漏，类不变量仍成立；状态可改变|向合法列表加项后校验失败|
|强保证|操作失败对约定的状态无可观察修改|先更新副本，成功后 swap|
|不抛出保证|操作不让异常逃逸|适当的析构和提交步骤|

构造函数抛出时，完整对象没有构造成功，不调用该对象自身的析构函数；已完成构造的基类和成员会清理。普通裸指针成员不会替你释放其指向的资源，这正是 RAII 成员的重要性。

强保证常用“准备—提交”：所有可能失败的工作先在临时状态上完成，最后用不抛出的操作提交。它有复制成本，不能不加分析地扩展为外部支付、日志、网络等副作用全部可回滚。必须说明保证覆盖的状态范围。

按 const 引用捕获异常避免复制和切片；重新抛出原异常用 `throw;`，`throw e;` 可能复制并丢失动态类型。析构一般不应抛出；异常传播导致栈展开时，析构再抛异常会 terminate。noexcept 是边界承诺，异常逃出该函数时 terminate，而不是编译器禁止函数里出现 throw。

## 配套实验 · C++17

### 先预测

1. Incomplete 的析构是否调用？Part 是否清理？
2. append_basic 失败后 entries 是否回到原值？
3. append_strong 的提交步骤为什么可以放在末尾？

### 实验与解读

运行 `./build/05_exceptions`。实验刻意在修改之后注入异常，对比基本保证与强保证。append_strong 的副本构造或扩容也可能失败，但这些操作没有修改原 entries。这里使用默认 allocator，swap 可作为不抛出提交。

### 动手练习

给强保证版本增加“准备前、准备后”的两处可控失败点，逐一检查原状态不变。写下如果校验函数顺便发送了一条网络消息，为什么内存状态不变不等于所有外部效果不变。

### 过关标准

能不看笔记解释预测题，并完成练习中的修改。答案见 [答案与评分](11_answers.md)，不要用背输出代替解释。

---

[上一章](04_object_model.md) · [目录](../README.md) · [下一章](06_templates.md)
