# 第 4 章第 3 篇　继承和多态

[回到本章目录](README.md)

## 没有多态时，代码会变成什么样？

假设查询引擎支持两种操作：全表扫描和过滤。执行查询的代码需要依次调用每个操作。如果不用这一篇要讲的办法，只能给每个操作一个「种类」编号，然后到处写判断。

```cpp
enum class Kind { kScan, kFilter };

void execute(Kind kind) {
    if (kind == Kind::kScan) {
        std::cout << "scan\n";
    } else if (kind == Kind::kFilter) {
        std::cout << "filter\n";
    }
}
```

现在只有两种操作，看起来还行。真实的查询引擎有几十种操作，每种操作不只有「执行」一个动作，还有「初始化」「估算代价」「打印计划」等等。每个动作里都要写一遍这样的判断链，每增加一种操作，就要找到所有的判断链各加一个分支，漏掉一处编译器也不会提醒。

我们想要的是：调用方只写一句 `op.execute()`，至于执行的是扫描还是过滤，由 `op` 这个对象自己决定。这种「同一句调用，根据对象的实际类型执行不同的函数」的能力叫**多态**。它建立在继承之上，所以先讲继承。

## 继承：在已有的类上扩展

打开 [protected_access.cpp](polymorphism/protected_access.cpp)。

```cpp
class Operation {
protected:
    int rows_{3};  // 派生类可以在自己的成员函数中访问这个成员。
};

class Scan : public Operation {
public:
    int after_reading(int added) const {
        return rows_ + added;
    }
};
```

`class Scan : public Operation` 读作「`Scan` 公开继承 `Operation`」。冒号后面的 `Operation` 叫**基类**，`Scan` 叫**派生类**。继承的意思是：一个 `Scan` 对象里面完整地包含了一个 `Operation` 的全部成员，再加上 `Scan` 自己新增的成员。所以 `Scan` 的成员函数里可以直接使用 `rows_`，尽管它是在基类里声明的。

```text
一个 Scan 对象在内存里的样子

  ┌──────────────────────────┐
  │ Operation 的部分          │
  │   rows_ = 3              │
  ├──────────────────────────┤
  │ Scan 自己新增的部分        │
  │  （这个例子里没有新成员）   │
  └──────────────────────────┘
```

派生类对象的前半段就是一个基类对象。因为这一点，凡是需要 `Operation` 的地方都可以交给它一个 `Scan`。`public` 继承正是这个意思：对外宣布「一个 `Scan` 就是一种 `Operation`」。

这里出现了第三种访问权限 `protected`，它介于公开和私有之间。

| 成员声明在哪里？ | 本类的成员函数 | 派生类的成员函数 | 类外面的代码 |
| --- | --- | --- | --- |
| `public` | 可以访问。 | 可以访问。 | 可以访问。 |
| `protected` | 可以访问。 | 可以访问。 | 不能访问。 |
| `private` | 可以访问。 | 不能访问。 | 不能访问。 |

`rows_` 初值为 3，派生类的 `after_reading(2)` 直接使用它，打印 5。

**改一处：** 把基类的 `protected` 改成 `private`，`rows_ + added` 那一行将无法编译，因为私有成员连派生类也不能碰。

### 派生类怎样把参数交给基类的构造函数？

上面的基类没有构造函数。如果基类的构造函数需要参数，派生类就必须负责把参数交给它。打开 [base_init.cpp](polymorphism/base_init.cpp)。

```cpp
class Operation {
public:
    explicit Operation(const char* name) : name_(name) { std::cout << "base:" << name_ << ' '; }
    ~Operation() { std::cout << "~base\n"; }

private:
    const char* name_;
};

class Scan : public Operation {
public:
    // 初始化列表的第一项写基类名，表示调用基类的构造函数。后面才是自己的成员。
    explicit Scan(int rows) : Operation("scan"), rows_(rows) { std::cout << "scan:" << rows_ << ' '; }
    ~Scan() { std::cout << "~scan "; }

private:
    int rows_;
};

int main() {
    Scan scan{3};
}   // 销毁的顺序与构造相反：先执行派生类的析构函数，再执行基类的析构函数。
```

关键在 `Scan` 构造函数的初始化列表 `: Operation("scan"), rows_(rows)`。第 1 篇讲过，初始化列表里写成员名表示初始化这个成员。这里的第一项写的是**基类的名字**，意思是「调用基类的构造函数，把 `"scan"` 交给它」。分辨的办法是看名字：是类名就是在构造基类部分，是成员名就是在初始化成员。

输出是 `base:scan scan:3 ~scan ~base`。构造的顺序是先基类、后派生类，因为 `Scan` 的构造函数体可能要用到基类的成员，它执行时基类部分必须已经准备好。析构的顺序正好相反。

**改一处：** 把初始化列表里的 `Operation("scan"), ` 删掉。本机编译器报错 `error: constructor for 'Scan' must explicitly initialize the base class 'Operation' which does not have a default constructor`。基类没有无参构造函数，编译器不知道该怎样构造基类部分，必须由派生类明确写出来。

> 📝 **工程经验**：读真实工程的构造函数时，冒号后面第一项经常就是基类。Infinity 的 `src/parser/expr/constant_expr.cpp` 里有一行 `ConstantExpr::ConstantExpr(ConstantExpr &&constant_expr) noexcept : ParsedExpr(ParsedExprType::kConstant) {`。现在这一行的每一段都能读懂了：`ConstantExpr::` 说明这是类外定义的成员函数，参数 `ConstantExpr &&` 说明它是移动构造函数，`noexcept` 是不抛异常的承诺，冒号后面的 `ParsedExpr(...)` 是在调用基类 `ParsedExpr` 的构造函数，告诉基类「我是常量表达式」。

## 虚函数：让同一句调用执行不同的函数

继承解决了「把 `Scan` 当作 `Operation` 来传递」。但只有继承还不够，还需要让基类类型的引用在调用函数时，能找到派生类的版本。打开 [interface.cpp](polymorphism/interface.cpp)。

```cpp
struct Score {
    virtual float compute(float x) const = 0;  // 纯虚函数要求具体实现给出算法。
    virtual ~Score() = default;
};

struct Square final : public Score {
    float compute(float x) const override { return x * x; }
};

struct Double final : public Score {
    float compute(float x) const override { return x + x; }
};

// 这里接收基类引用，运行时根据传进来的对象决定调用哪个 compute。
float evaluate(const Score& method) {
    return method.compute(3);
}
```

这段代码里有四个新关键字。

- `virtual` 写在成员函数前面，这样的函数叫**虚函数**。它告诉编译器：通过基类的引用或指针调用这个函数时，不要按引用的类型来决定调用谁，要等到运行时看对象实际是什么类型。
- 末尾的 `= 0` 表示基类不提供函数体，这样的函数叫**纯虚函数**。含有纯虚函数的类叫**抽象类**，不能直接创建它的对象，只能用来当基类。`Score` 在这里的作用是定一个规矩：凡是打分算法，都必须提供 `compute`。这种只定规矩、不给实现的基类也常被叫作**接口**。
- `override` 写在派生类的函数后面，意思是「我在重写基类的一个虚函数」。它让编译器帮忙核对：如果基类里没有签名完全相同的虚函数，例如函数名拼错了或者少写了 `const`，编译器会报错。
- `final` 写在类名后面，表示不允许再从这个类派生新的类。

主函数里先后把一个 `Square` 和一个 `Double` 交给 `evaluate`，输出是 `9 6`。`evaluate` 里只有一句 `method.compute(3)`，它对 `Square` 和 `Double` 一无所知，却分别执行了求平方和求两倍。本篇开头那一长串 `if` 判断，被这一句调用代替了。以后增加第三种算法，只需要新写一个派生类，`evaluate` 一个字都不用改。

把断点设在 `return method.compute(3);`，两次暂停时分别选择单步进入。第一次会进入 `Square::compute`，第二次会进入 `Double::compute`。

## 对象切片：为什么多态必须通过引用或指针？

`evaluate` 的参数是 `const Score&`，一个引用。如果少写一个 `&`，按值接收会怎样？`Score` 是抽象类，编译器会直接拒绝。但如果基类不是抽象类，编译器不会报错，结果却不是你想要的。打开 [slicing.cpp](polymorphism/slicing.cpp)。

```cpp
struct Operation {
    virtual ~Operation() = default;
    virtual const char* name() const { return "base"; }
};

struct Scan : Operation {
    const char* name() const override { return "scan"; }
};

// 按值接收：形参是一个全新的 Operation 对象，复制时只留下了基类部分。这叫对象切片。
void by_value(Operation op) { std::cout << op.name() << ' '; }

// 按引用接收：形参只是原对象的另一个名字，原对象仍然是完整的 Scan。
void by_reference(const Operation& op) { std::cout << op.name() << '\n'; }

int main() {
    Scan scan;
    by_value(scan);
    by_reference(scan);
}
```

输出是 `base scan`。同一个 `scan` 对象，按值传进去报告自己是 `base`，按引用传进去报告自己是 `scan`。

```text
by_value(scan)                              by_reference(scan)

  main 里的 scan        形参 op               main 里的 scan
  ┌──────────────┐     ┌──────────────┐      ┌──────────────┐
  │ Operation 部分│ ──▶ │ Operation 部分│      │ Operation 部分│ ◀── 形参 op 只是
  ├──────────────┤ 复制 └──────────────┘      ├──────────────┤     它的另一个名字
  │ Scan 部分     │     一个真正的 Operation   │ Scan 部分     │
  └──────────────┘     Scan 部分没有地方放     └──────────────┘
```

图的左半边是按值传递。形参 `op` 的类型是 `Operation`，它是一个独立的新对象，大小只够放下 `Operation` 的成员。用 `scan` 去初始化它时，调用的是 `Operation` 的拷贝构造函数，只有基类部分被复制了过去，派生类的那部分被丢掉。得到的 `op` 从里到外就是一个 `Operation`，调用 `name()` 自然得到 `base`。派生类的部分像是被切掉了，所以这个现象叫**对象切片**。

图的右半边是按引用传递。没有新对象产生，`op` 指的就是 `main` 里那个完整的 `Scan`，虚函数找到了 `Scan` 的版本。

结论：**想要多态，就必须通过引用、指针或智能指针来使用对象，不能按值传递或按值保存基类对象。** 这也是为什么工厂函数返回的都是 `std::unique_ptr<基类>`，容器里存的都是指向基类的智能指针。

**改一处：** 把基类的 `name` 改成纯虚函数，也就是 `virtual const char* name() const = 0;`。本机编译器对 `by_value` 报错 `error: parameter type 'Operation' is an abstract class`。把基类写成抽象类有一个附带的好处：编译器会替你挡住切片这种错误。

## 虚函数表：对象里多了一个指针

`evaluate` 编译的时候根本不知道 `Square` 和 `Double` 的存在，运行时它是怎么找到正确的 `compute` 的？答案藏在对象里面。打开 [vptr_size.cpp](polymorphism/vptr_size.cpp)。

```cpp
struct Plain {
    int id;
    void show() const {}
};

struct Dynamic {
    int id;
    virtual void show() const {}   // 与上面只差一个 virtual。
};

int main() {
    // 三个数依次是：没有虚函数的对象大小、有虚函数的对象大小、一个指针的大小。
    std::cout << sizeof(Plain) << ' ' << sizeof(Dynamic) << ' ' << sizeof(void*) << '\n';
}
```

本机输出是 `4 16 8`。两个结构体的数据成员完全相同，都只有一个 4 字节的 `int`。加了一个 `virtual`，对象就从 4 字节变成了 16 字节。

多出来的是一个 8 字节的指针。编译器为每个含有虚函数的类准备一张表，表里依次记着这个类每个虚函数的实际地址，这张表叫**虚函数表**。每个对象的开头被悄悄塞进一个指针，指向自己所属类的那张表。

```text
  一个 Dynamic 对象（16 字节）              Dynamic 类的虚函数表（整个类共用一张）
  ┌────────────────────────┐              ┌──────────────────────────┐
  │ 指向虚函数表的指针 8 字节 ─┼────────────▶ │ show 的地址：Dynamic::show │
  ├────────────────────────┤              └──────────────────────────┘
  │ id                4 字节 │
  ├────────────────────────┤
  │ 填充              4 字节 │
  └────────────────────────┘
```

对象里依次是：8 字节的表指针，4 字节的 `id`，再加 4 字节的填充。填充的原因和第 1 篇的 [layout.cpp](data/layout.cpp) 一样：对象里有了一个 8 字节的指针，整个对象就要按 8 字节对齐，大小必须是 8 的倍数。

有了这个指针，`method.compute(3)` 在运行时做的事情就清楚了：先从对象开头取出表指针，再到表里取出 `compute` 那一格的函数地址，然后调用它。`Square` 对象的表指针指向 `Square` 的表，里面记的是 `Square::compute`；`Double` 对象的表指针指向 `Double` 的表。对象是在构造时被填上这个指针的，所以无论之后它被当作什么类型的引用传来传去，它都「记得」自己是谁。

回头再看对象切片：按值复制出来的 `Operation` 是用 `Operation` 的构造函数造的，表指针指向 `Operation` 的表，所以调用到的是基类版本。

**改一处，先猜再运行：** 给 `Dynamic` 再加一个虚函数 `virtual void hide() const {}`。输出仍是 `4 16 8`。虚函数再多，每个对象里也只有一个表指针，变长的是那张全类共用的表。

虚函数的代价有两样：每个对象多 8 字节，每次调用多一次查表。对大多数代码这可以忽略；对调用极其频繁的最内层循环，就值得斟酌了。

> 📝 **工程经验**：Hector 在「粗」的地方用虚函数，在「细」的地方避开它。索引是粗粒度的对象，一次查询只调用一次 `Search`，所以 `VectorIndex`（`src/index/api.cppm`）被写成一个全是纯虚函数的接口，`FlatIndex` 等实现用 `final` 和 `override` 去重写。而算一对向量的距离是最内层的操作，一次查询要调用成千上万次，Hector 就不用虚函数，改用上一章讲的函数指针 `DistanceFn`，在创建索引时选好一次。两种做法都实现了「同一个调用点执行不同的算法」，区别在于把选择放在哪一层。

## 基类的析构函数为什么也要写 virtual？

看 [virtual_destructor.cpp](polymorphism/virtual_destructor.cpp)。

```cpp
struct Operation {
    virtual ~Operation() { std::cout << "base\n"; }
};

struct Scan : public Operation {
    ~Scan() override { std::cout << "scan "; }
};

int main() {
    std::unique_ptr<Operation> op = std::make_unique<Scan>();
}   // op 离开作用域。先销毁派生类部分，再销毁基类部分。
```

`op` 的类型是「指向 `Operation` 的独占指针」，实际创建的却是一个 `Scan`。这是多态最常见的用法。离开主函数时，独占指针要 `delete` 它保存的那个 `Operation*`。`delete` 的第一步是执行析构函数，问题是执行哪一个？

析构函数也是成员函数。如果它不是虚函数，编译器只看指针的类型，就只会执行 `~Operation()`，`Scan` 的析构函数被跳过，`Scan` 部分持有的资源就泄漏了，语言标准把这种情况定为未定义行为。把基类的析构函数声明为 `virtual` 以后，`delete` 会通过虚函数表找到实际类型的析构函数，先执行 `~Scan()`，再执行 `~Operation()`，输出是 `scan base`。

规则：**只要一个类打算被当作基类、并且会通过基类指针销毁对象，它的析构函数就必须是虚函数。** 没有什么要清理时，写成 `virtual ~Operation() = default;` 即可，前面的 `Score` 和 `slicing.cpp` 的 `Operation` 都是这样写的。

**改一处：** 把创建对象的那行改为 `std::unique_ptr<Operation> op = std::make_unique<Operation>();`。此时实际对象只是一个基类对象，输出就只有 `base`。

## 工厂函数：让调用者只知道接口

[factory.cpp](polymorphism/factory.cpp) 把「决定创建哪种具体对象」这件事集中到一个函数里，这类函数叫**工厂函数**。

```cpp
// 工厂函数负责创建具体对象。调用者接收一个独占指针，负责管理对象的寿命。
std::unique_ptr<Operation> make_operation() {
    return std::make_unique<Scan>();
}

int main() {
    auto op = make_operation();
    op->execute();
}
```

`make_operation` 的返回类型是 `std::unique_ptr<Operation>`，函数体里创建的却是 `std::make_unique<Scan>()`。指向派生类的独占指针可以自动转换成指向基类的独占指针。`main` 拿到的 `op` 只知道自己指向某种 `Operation`，通过虚函数调用 `execute`，输出是 `scan`。以后工厂改成返回别的操作，`main` 不用改。

这里的 `return` 没有写 `std::move`，原因是上一篇讲的返回值规则：返回的是一个刚造出来的临时对象，编译器会自动处理。

把断点放在 `op->execute();`，先看变量窗口里 `op` 指向的实际对象类型，再选择单步进入，确认运行的是 `Scan` 提供的版本。

> 📝 **工程经验**：工厂函数返回「指向接口的独占指针」是真实工程里创建多态对象的标准写法，它一次说清了两件事：调用方只依赖接口，调用方拥有这个对象。Hector 的 `src/index/api.cppm` 里声明了 `MakeVectorIndex(const DenseIndexConfig &config, const DenseVectorAccessor *accessor)`，它根据配置决定创建逐行扫描索引还是图索引，返回类型是 `absl::StatusOr<std::unique_ptr<VectorIndex>>`。外面那层 `absl::StatusOr` 表示「要么是一个结果，要么是一条错误信息」，第 6 章会讲这类写法，里面的 `std::unique_ptr<VectorIndex>` 就是这里说的指向接口的独占指针。

## 组合：一个对象持有另一个对象

最后读 [composition.cpp](polymorphism/composition.cpp)。

```cpp
class Filter {
public:
    explicit Filter(std::unique_ptr<Scan> input) : input_(std::move(input)) {}

    void execute() const {
        input_->execute();  // 先让输入端读取数据。
        std::cout << "filter\n";
    }

private:
    std::unique_ptr<Scan> input_;  // Filter 持有一个 Scan。
};

int main() {
    Filter filter{std::make_unique<Scan>()};
    filter.execute();
}
```

过滤操作需要先有数据才能过滤，所以它持有一个扫描操作作为自己的输入。一个对象把另一个对象当作成员来使用，这种关系叫**组合**。继承表达的是「A 是一种 B」，组合表达的是「A 有一个 B」。

构造函数那一行现在可以完整地读懂了。形参 `std::unique_ptr<Scan> input` 按值接收独占指针，表示 `Filter` 要接管这个 `Scan`（上一章的函数签名规则）。初始化列表里的 `input_(std::move(input))` 把它再转交给成员，必须写 `std::move` 是因为有名字的形参是左值（上一篇的右值引用一节）。`main` 里传进去的 `std::make_unique<Scan>()` 是一个临时对象，本身就是右值，所以不用写 `std::move`。

输出是 `scan filter`。`filter` 销毁时，成员 `input_` 跟着销毁，它管理的 `Scan` 也随之释放，`Filter` 不需要写析构函数。

真实的查询计划就是这样一层套一层搭起来的。Infinity 的 `PhysicalOperator`（`src/executor/physical_operator.cppm`）用两个独占指针成员持有左右两个子操作，并且子操作的类型是基类 `PhysicalOperator`，这样任何一种操作都可以接在任何一种操作后面，这就把组合和多态合在了一起。读这类代码时，你已经可以分开回答两个问题：当前这个类实现了哪个接口，当前这个对象负责管理哪些子对象。

下一篇：[读真实工程、小结、练习和自测](4-summary.md)
