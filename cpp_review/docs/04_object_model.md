# 对象模型与多态

[上一章](03_copy_move.md) · [目录](../README.md) · [下一章](05_exceptions.md) · [配套源码](../examples/04_object_model.cpp)

> **评审问题**　明明传入了会员计价对象，加入容器后却按原价收费。`virtual` 失效了吗？

## 沿着对象身份查一次“折扣消失”

**独立实验 · C++11**　比较最后三次调用。三处的实参都是 100。

```cpp
#include <iostream>
#include <memory>
#include <vector>

struct price_rule
{
    virtual ~price_rule() = default;

    virtual int apply(int price) const
    {
        return price;
    }
};

struct member_rule : price_rule
{
    int apply(int price) const override
    {
        return price * 9 / 10;
    }
};

int main()
{
    member_rule member;
    const price_rule &view = member;
    std::vector<price_rule> copies;
    copies.push_back(member);

    std::unique_ptr<price_rule> owner(new member_rule);
    std::cout << view.apply(100) << ' '
              << copies.front().apply(100) << ' '
              << owner->apply(100) << '\n';
}
```

输出 `90 100 90`。先确定调用发生在哪个对象上，再推导调用哪个实现。

|表达式|调用时实际存在的对象|结果|
|---|---|---:|
|`view.apply(100)`|原来的 `member_rule`|90|
|`copies.front().apply(100)`|新构造的 `price_rule`，只复制了基类部分|100|
|`owner->apply(100)`|另一个完整的 `member_rule`|90|

```text
原来的 member_rule
├── price_rule 基类子对象 ──复制──▶ 容器中的 price_rule
└── 会员实现仍属于原对象
        ▲
        └── view 通过基类引用访问原对象
```

这张图表示对象关系，不能用来推算字节布局。即使派生类一个数据成员都没有，切片也会改变虚调用结果。

## 接口怎么改，取决于谁保管对象

- **只在本次调用读取**：用 `const price_rule &`。调用者保证对象在调用期间有效。
- **容器接管多种规则**：用 `std::vector<std::unique_ptr<price_rule>>`。插入时转移所有权，通过虚析构安全销毁。
- **要求复制后各自独立**：考虑提供返回 `std::unique_ptr<price_rule>` 的虚拟 `clone() const`。直接换成 `shared_ptr` 会引入共享语义。

<details>
<summary>自测：在 member_rule::apply 上去掉 const，保留 override，会发生什么？</summary>

编译失败。基类成员函数带 `const`，新的签名无法覆盖它。连 `override` 也去掉，派生类会隐藏同名函数，通过基类引用仍会调用基类版本。迁移旧代码时，先补 `override` 有助于发现这类历史错误。

</details>

---

## 评审时再检查这几条

类的语义由语言规定，内存布局的很多细节由 ABI 和实现决定。成员可能有对齐填充；有虚函数的对象通常借助虚表指针实现动态派发，但标准没有要求某一张虚表、固定位置的 vptr 或具体字节大小。不要用强制转换读取所谓虚表来证明标准结论。

按值传入 Base 只构造 Base 对象，派生部分被切掉；通过指向原派生对象的 Base 引用或指针调用虚函数可以保留派生对象身份。非虚成员按静态类型选择，虚函数按动态类型派发。编译器在能确定类型时可能去虚拟化，动态语义不意味着每次都必须间接调用。

构造和析构期间虚调用受当前构造/析构层级限制。Base 构造函数中调用 kind() 会调用 Base 的实现，此时 Derived 尚未构造完成。不要在构造函数中期待调用派生类定制逻辑。

通过基类指针 delete 派生对象时，常规多态所有权接口需要虚析构；另一种设计是禁止通过基类删除，例如受保护的非虚析构。`override` 让编译器检查是否真的覆盖了基类虚函数。默认参数按静态类型选择，避免给虚函数设置不一致的默认参数。

public 继承应表达“能替代基类”的契约；只是想复用几行实现时，优先组合。多重继承可能涉及基类子对象地址调整；本轮只理解原因，不假定偏移。

## 配套实验 · C++17

### 先预测

1. Base 构造时 kind() 返回什么？
2. by_value 和 by_reference 输出为什么不同？
3. sizeof(Base) 是否一定等于成员大小之和加一个指针？

### 实验与解读

运行 `./build/04_object_model`。构造期、切片和引用调用分别对应 Base、Base、Derived。记录大小和对齐，但不要写固定大小断言。将 Base 析构改为非虚是一个错误设计讨论题，不要通过运行未定义行为来“验证”安全性。

### 动手练习

增加第二个派生类，通过 vector<unique_ptr<Base>> 遍历调用 kind()。再写一段文字解释为何 vector<Base> 无法保存这些对象的动态身份。

### 过关标准

能不看笔记解释预测题，并完成练习中的修改。答案见 [答案与评分](11_answers.md)，不要用背输出代替解释。

---

[上一章](03_copy_move.md) · [目录](../README.md) · [下一章](05_exceptions.md)
