# 综合项目：订单计价、重构与异常保证

[上一章](09_patterns.md) · [目录](../README.md) · [下一章](11_answers.md) · [配套源码](../project/checkout.cpp)

> **评审问题**　有个测试用来验证“提交失败时收据列表不变”。把 `const auto before` 改成 `const auto &before` 可以省一次复制。怎样证明这会漏报错误？

## 先把业务和测试放在一张图里

```text
购物车 [(2500, 2), (5000, 1)]
           │
           ▼
     subtotal = 10000
           │
           ├── 普通策略 ──▶ 10000 ──▶ 运费   0 ──▶ 写入 10000
           ├── 会员策略 ──▶  9000 ──▶ 运费 800 ──▶ 写入  9800
           └── 策略抛异常 ──────────────────────▶ 不写入
```

先看配套项目的关键顺序。下面是 `Checkout::submit` 的函数体片段。

```cpp
const int amount = quote(items, discount);
receipts_.push_back(amount);
```

执行第一行时策略可能抛出异常，第二行就不会执行。现在反过来做一次实验，故意让程序先写入占位金额，再抛出异常，看看测试能否抓住它。

## 让一个有问题的测试暴露自己

**独立实验 · C++11**　这是故意写错的简化版。仓库的 `Checkout` 没有这一步占位写入。

```cpp
#include <iostream>
#include <stdexcept>
#include <vector>

class checkout
{
public:
    void submit()
    {
        receipts_.push_back(0);
        throw std::runtime_error("discount unavailable");
    }

    const std::vector<int> &receipts() const
    {
        return receipts_;
    }

private:
    std::vector<int> receipts_{10000, 9800};
};

int main()
{
    checkout order;
    const auto snapshot = order.receipts();
    const auto &alias = order.receipts();
    try
    {
        order.submit();
    }
    catch (const std::runtime_error &)
    {
        std::cout << std::boolalpha
                  << "snapshot unchanged: " << (snapshot == order.receipts()) << '\n'
                  << "alias unchanged: " << (alias == order.receipts()) << '\n';
    }
}
```

```text
snapshot unchanged: false
alias unchanged: true
```

|观察点|`snapshot` 快照|`alias` 别名|当前列表|
|---|---|---|---|
|调用前|`[10000, 9800]`|`[10000, 9800]`|`[10000, 9800]`|
|抛异常后|`[10000, 9800]`|`[10000, 9800, 0]`|`[10000, 9800, 0]`|

`alias` 引用的是容器对象本身。即使追加时发生扩容，容器对象仍然是原来那个，变化的是它管理的元素存储。`const` 仅限制通过该引用进行修改。

**评审结论**：保留快照，并像仓库测试那样额外检查确实捕获了预期异常。只比较内容相等，也可能让什么都没做的实现通过。

<details>
<summary>进一步思考：如果收据变成 vector&lt;shared_ptr&lt;receipt&gt;&gt;，按值保存快照还够吗？</summary>

只检查指针序列时够用。如果要判断金额是否被原地修改，两份容器指向同一批收据，比较指针会漏报。可以在调用前按值提取每张收据的编号和金额，调用后再比较这些业务字段。

</details>

---

## 配套项目 · C++17

回到[仓库的订单项目](../project/checkout.cpp)。下面先列出已经实现的规则，后面的四个阶段留给你动手完成。

### 已实现的规则

- 金额以整数“分”表示，输入非负，所有中间运算均不溢出 int。
- 小计等于各商品单价乘数量之和。
- 普通客户无折扣；会员打九折，整数截断。
- 折后不足 10000 分收 800 分运费，否则免费。
- 提交成功后保存应收金额；策略失败时原收据列表不变。
- 空订单沿用练习旧行为，收 800 分运费；需要改变时作为单独需求处理。

这里没有接入支付、数据库或网络。强保证只针对 Checkout 内部收据列表，不声称对任意策略的外部副作用回滚。

### 结构与理由

legacy_quote 留作迁移比较；subtotal 提炼稳定计算；quote 接收 Discount 策略；Checkout 负责记录结果。vector 管理资源，遵循 Rule of Zero。折扣只有一个操作，lambda 加 std::function 已足够，没有为它建立虚基类。

submit 先计算金额，再向 vector<int> 插入；计算抛出时状态尚未改变，插入分配失败时 vector<int> 保持原状。测试注入策略异常并检查前后状态；并未强制模拟分配器耗尽，后者的论证依赖容器保证。

```bash
cmake --build build --target 10_checkout
./build/10_checkout
ctest --test-dir build --output-on-failure
```

基线输出：`regular=10000, member=9800; failed checkout leaves receipts unchanged`。

## 第一阶段：解释现有代码

手算普通和会员订单；指出折扣发生在运费计算之前；解释金额为什么使用整数；列出哪些输入假设使 int 足够用于这个练习。说明旧实现与新实现一致，不等于现实业务规则一定合理。

## 第二阶段：先测试，再增加规则

新增需求：折前满 20000 分减 2000 分，不与会员折扣叠加，然后仍按折后金额判断运费。先补以下独立期望，再新增策略，quote 不应修改。

|折前金额|折后金额|最终金额|
|---|---|---|
|19999|19999|19999|
|20000|18000|18000|
|22000|20000|20000|
|9999|9999|10799|

不要为了这些输入增加通用优惠券规则引擎。完成后再讨论什么时候规则组合真的需要新结构。

## 第三阶段：增强异常验证

测试第一次提交失败时列表为空；已有两条收据时失败，列表内容和顺序保持；失败之后再次成功提交可正常追加。每个测试都要证明异常实际发生，而不只比较空列表。

## 第四阶段：行为保持的整理

把运费提炼成具名函数。保留所有业务期望和前后对比检查。每次只改一个结构，然后运行测试。不要在这次重构里改变空订单规则。

## 验收交付

提交一段简短学习记录：改了什么、为什么、哪些行为保持、哪些需求新增、测试覆盖了什么。能解释资源拥有者、策略失败后的状态、为什么不需要 Observer/Factory/Singleton，才算把三个主题串起来。

---

[上一章](09_patterns.md) · [目录](../README.md) · [下一章](11_answers.md)
