# 第 6 章 第 2 篇　把操作交给别的代码，以及参数包

[回到本章目录](README.md)

上一篇的模板参数代表「一种数据的类型」。这一篇先看模板参数代表「一段操作」的情况，再学带省略号的参数包。两样合在一起，就能读懂 Infinity 里那段很长的哈希函数。最后两节标了「进阶」，第一遍可以跳过。

## [对象后面为什么也能加括号？](templates/functor.cpp)

假设搜索时只接受距离小于或等于 3 的点。`s06_functor` 让对象 `near` 记住上限 3。

```cpp
struct Within {
    int limit;
    bool operator()(int distance) const {
        return distance <= limit;
    }
};

Within near{3};
std::cout << near(2) << ' ' << near(5) << '\n';
```

写 `near(2)` 时，编译器会调用这个对象的成员函数 `operator()`，把距离 2 传进去。这样的对象叫**函数对象**。它比普通函数多一样本事：可以用成员变量记住一些数据，这里记住的是上限。

距离 2 符合要求，距离 5 超出了上限，所以结果是 `1 0`。把 `Within near{3}` 的上限改成 5，结果就会变成 `1 1`。

[第 5 章第 4 篇](../05-standard/4-algorithm.md)讲过，lambda（也叫匿名函数）就是编译器替你写的函数对象：方括号里捕获的变量变成成员，圆括号和花括号变成 `operator()`。所以下文说「可调用对象」时，指的是三样东西：普通函数、函数对象、lambda。它们的共同点是后面都能加圆括号调用。

Infinity 在 `src/storage/catalog/meta/meta_tree.cppm` 里定义了函数对象 `MetaTree::MyHash`。它的 `operator()` 把一组值算成一个整数，供哈希表查找时使用。本篇后半段会逐行读它。

## [遍历时，谁决定每一行要做什么？](templates/callback.cpp)

在 `s06_callback` 中，遍历函数负责挑出可见行，调用方负责决定拿行号做什么。这次调用方交给它一段打印行号的小函数。每遇到一条可见记录，遍历函数就调用一次收到的函数。这种传进去、再由对方调用的函数叫**回调**。

```cpp
void for_each_visible(const std::function<void(std::size_t)>& visit) {
    bool visible[]{true, false, true};
    for (std::size_t row = 0; row < 3; ++row) {
        if (visible[row]) {
            visit(row);
        }
    }
}
```

看 `std::function<void(std::size_t)>` 时，先读括号里的 `std::size_t`。调用者会传进一个行号。前面的 `void` 表示不用把结果返回给调用者。`std::function` 可以保存符合这个要求的任何可调用对象。

第 0 行和第 2 行可见，程序会依次打印两行。

```text
row=0
row=2
```

把中间的 `false` 改成 `true`，你会在两行之间看到 `row=1`。再对照 Hector 的 `src/common/bitmap_impl.cpp`，看看 `Bitmap::ForEachSet` 在哪里把行号交给了回调。

## [接收一段操作，除了 std::function 还能怎么写？](templates/callable_param.cpp)

上一节的形参类型是 `std::function`。学过模板以后，还有第二种写法：把「可调用对象的类型」留成模板参数。运行 `s06_callable_param`。

```cpp
template<class Fn>
int apply_twice(const Fn& fn, int x) {
    return fn(fn(x));
}

int apply_twice_erased(const std::function<int(int)>& fn, int x) {
    return fn(fn(x));
}

int add_one(int x) { return x + 1; }
struct AddThree {
    int operator()(int x) const { return x + 3; }
};

int main() {
    auto twice = [](int x) { return x * 2; };
    std::cout << apply_twice(add_one, 1) << ' ' << apply_twice(AddThree{}, 1) << ' '
              << apply_twice(twice, 1) << ' ' << apply_twice_erased(twice, 1) << '\n';
}
```

1. `apply_twice` 是函数模板，`Fn` 代表「调用方传进来的那个可调用对象的类型」。函数体把 `fn` 连用两次。
2. `apply_twice_erased` 做的事情相同，形参类型固定为 `std::function<int(int)>`。
3. `main` 里依次传入普通函数 `add_one`、函数对象 `AddThree{}`、lambda `twice`。三次调用中 `Fn` 分别被推断成三种不同的类型，编译器生成三份 `apply_twice`。

预期输出：

```text
3 7 4 4
```

1 加两次 1 得 3，加两次 3 得 7，乘两次 2 得 4。

两种写法的差别在于「类型什么时候确定」。

| 比较项 | 模板参数 `template<class Fn>` | `std::function<int(int)>` |
| --- | --- | --- |
| `fn` 的真实类型 | 编译期就知道，每种类型生成一份函数。 | 被包装起来了，函数只生成一份。 |
| 调用的开销 | 编译器看得见函数体，通常能内联，和手写循环一样快。 | 每次调用要经过一次间接跳转，可能还要分配堆内存。 |
| 能不能存成成员变量、放进容器 | 不方便，因为每个 lambda 的类型都不同，而且写不出名字。 | 可以，`std::vector<std::function<void()>>` 很常见。 |
| 函数体放在哪里 | 必须放在头文件或模块接口里。 | 可以放在 `.cpp` 里。 |

**改一处，先猜结果，再运行。** 把最后一个调用换成 `apply_twice_erased(AddThree{}, 1)`，输出变成 `3 7 4 7`，说明 `std::function` 同样接得住函数对象。再试 `apply_twice(5, 1)`，编译失败：

```text
called object type 'int' is not a function or function pointer
```

模板对 `Fn` 没有任何限制，把 5 代进去以后 `fn(x)` 不成立，报错又指向了模板内部。想让报错回到调用处，可以把模板头改成 `template<std::invocable<int> Fn>`，这是标准库提供的概念，要求 `Fn` 能用一个 `int` 调用。

> 📝 **工程经验**：选哪一种，看这段操作会被调用多少次。Hector 的两处代码正好是一对例子。HNSW 搜索的 `SearchLayer`（`src/index/hnsw/hnsw.cppm` 第 64 行）声明为 `template <class ScoreFn>`，打分函数在一次查询里要被调用成千上万次，用模板才能让编译器把它内联进循环。位图的 `ForEachSet`（`src/common/bitmap.cppm` 第 32 行）形参是 `const std::function<void(size_t)> &fn`，它不在最热的路径上，用 `std::function` 换来的好处是函数体可以留在实现文件里，接口也更好读。拿不准时先用 `std::function`，量出来慢了再改成模板。

## [函数刚写完，最后为什么又多出一对括号？](templates/immediate.cpp)

运行 `s06_immediate`。调用者想取 5 条记录，实际只有 3 条。程序在定义 lambda 的同时执行它，把返回的 3 交给 count，所以输出 `take=3`。

```cpp
int count = [&]() -> int {
    if (requested < available) return requested;
    return available;
}();
```

| 从左往右看 | 这部分负责什么？ |
| --- | --- |
| `[&]` | 这次函数体需要借用外面的 requested 和 available。 |
| `()` | 这次调用不需要另外传入实参。 |
| `-> int` | 这里声明返回值是整数。 |
| `{ ... }` | 函数体决定应该返回哪个数。里面的 return 只结束这次 lambda 调用。 |
| 右花括号后的 `()` | 程序立刻调用刚写好的函数，把计算结果交给 count。 |

把 requested 改成 2，这次走到第一个 return 就结束了，但 main 还在继续，所以你仍能看到 `take=2`。

> 📝 **工程经验**：这种「写完立刻调用」的 lambda 解决的是一个很具体的问题：一段逻辑里有好几处要提前 `return`，可是不管从哪里出来，后面都还有一步收尾工作必须做。把这段逻辑包进 lambda 以后，里面的 `return` 只退出 lambda，外层函数还能继续往下走。Hector 的 `src/server/hector_service.cpp` 里，`CreateTable` 等多个 RPC 处理函数都写成 `const absl::Status status = [&]() -> absl::Status { ... }();`，内部任何一步出错都直接返回错误状态，外层拿到 `status` 以后统一执行 `Finish`，把状态转成回复。RPC 是第 11 章的内容。

## [lambda 的参数写 auto 是什么意思？](templates/generic_lambda.cpp)

lambda 是编译器替你写的类。那么能不能让这个类的 `operator()` 也是一个模板？可以，把形参类型写成 `auto` 就行。运行 `s06_generic_lambda`。

```cpp
auto show = [](const auto& value) { std::cout << value << ' '; };
show(7);
show(std::string{"cat"});

auto count = [](const auto&... items) { return sizeof...(items); };
std::cout << count(1, 2.5, 'c') << '\n';
```

1. `show` 的形参类型是 `const auto&`。同一个 lambda 既能收整数又能收字符串，每种实参类型编译器生成一份 `operator()`。这叫**泛型 lambda**。
2. `count` 的形参是 `const auto&... items`，多了一个省略号，表示它能接任意多个、任意类型的实参。省略号的语法下一节马上讲。

预期输出：

```text
7 cat 3
```

把 `show` 这个 lambda 还原成编译器生成的类，大致是下面的样子。可以看到 `auto` 只是「省掉模板头」的简写。

```cpp
struct Show {
    template<class T>
    void operator()(const T& value) const { std::cout << value << ' '; }
};
```

**改一处，先猜结果，再运行。** 把 `count(1, 2.5, 'c')` 改成 `count()`，输出的最后一个数变成 0。

## [省略号是作者没写完，还是能直接编译的语法？](templates/pack.cpp)

从这一节到 `MyHash` 带读，属于「理解即可」的内容：要求能读懂，不要求第一遍就会写。

`s06_pack` 接收任意多个整数，把它们加起来。

```cpp
template<class... Values>
void sum(Values... values) {
    std::cout << "count=" << sizeof...(values);
    std::cout << " sum=" << (0 + ... + values) << '\n';
}
```

先看 `sum(2, 4, 6)`。三个数字都是整数，模板里的 `class... Values` 在这次调用中对应三个类型，形参 `Values... values` 对应三个值。这样的一组参数叫**参数包**，带参数包的模板叫可变参数模板。省略号是正式的语法，一共出现在三种位置：

| 位置 | 例子 | 读作 |
| --- | --- | --- |
| 模板头里，名字的左边 | `class... Values` | Values 是一包类型，可以有零个或多个。 |
| 形参里，名字的左边 | `Values... values` | values 是一包值，类型依次对应上面那一包。 |
| 函数体里，名字的右边 | `values...` | 把这一包展开，下一节讲。 |

`sizeof...(values)` 数出参数个数，得到 3。不要把它读成求字节数的 `sizeof`。`(0 + ... + values)` 让编译器把同一个加法重复应用到包里的每个值，这叫**折叠表达式**。这次计算相当于 `((0 + 2) + 4) + 6`，因此第一行打印 `count=3 sum=12`。

第二次调用 `sum()` 没有提供参数，初始值 0 被留下来，第二行打印 `count=0 sum=0`。试着让第一次调用只传 2 和 4，个数变成 2，和变成 6。

### [怎样把收到的一包参数原样交给另一个函数？](templates/pack_call.cpp)

参数包最常见的用途并不是求和，而是「转手」：我收到一包参数，自己不关心里面是什么，原样交给下一个函数。运行 `s06_pack_call`。

```cpp
void show(int id, const std::string& name) {
    std::cout << id << ' ' << name << '\n';
}

template<class... Args>
void logged(const Args&... args) {
    std::cout << sizeof...(args) << " args: ";
    show(args...);
}

int main() {
    logged(7, std::string{"cat"});
}
```

关键是 `show(args...)`。名字后面跟省略号叫**包展开**，编译器把它替换成用逗号隔开的一串实参。这次调用里 `Args` 是 `int` 和 `std::string`，编译器实际生成的函数如下。

```cpp
void logged(const int& a0, const std::string& a1) {
    std::cout << 2 << " args: ";
    show(a0, a1);
}
```

预期输出是 `2 args: 7 cat`。

省略号前面可以是一个更大的式子，这时整个式子对包里的每一项各重复一次。例如 `f(g(args)...)` 展开成 `f(g(a0), g(a1))`。读的时候找到省略号，它左边紧挨着的那一整个式子就是被重复的样式。

**改一处，读一次报错。** 把调用改成 `logged(7, std::string{"cat"}, 1)`。`logged` 本身接得住三个参数，可是展开以后变成 `show(a0, a1, a2)`，而 `show` 只收两个，报错是 `no matching function for call to 'show'`。

你早就用过这种转手了：[第 5 章的 `emplace_back`](../05-standard/1-containers.md)和第 3 章的 `std::make_unique` 都是「收下任意一包参数，原样交给元素的构造函数」。

### [折叠表达式的省略号写在左边和右边有什么不同？](templates/fold_forms.cpp)

`pack.cpp` 里的折叠带着初始值 0。折叠表达式一共有四种形态，区别是有没有初始值，以及从哪一头开始算。下面用 `+` 和三个值 a、b、c 举例，换成别的二元运算符也一样。

| 写法 | 名字 | 展开以后 | 包是空的时候 |
| --- | --- | --- | --- |
| `(0 + ... + values)` | 二元左折叠 | `((0 + a) + b) + c` | 得到初始值 0。 |
| `(values + ... + 0)` | 二元右折叠 | `a + (b + (c + 0))` | 得到初始值 0。 |
| `(... + values)` | 一元左折叠 | `(a + b) + c` | 编译失败。 |
| `(values + ...)` | 一元右折叠 | `a + (b + c)` | 编译失败。 |

记法：**省略号在哪一边，括号就从哪一边开始套。** 对加法和异或来说，从哪边开始结果都一样，所以读代码时主要看「有没有初始值」。

`s06_fold_forms` 用的是没有初始值的一元左折叠，而且被重复的样式不是单独一个名字，而是一个小式子。

```cpp
template<class First, class... Rest>
unsigned mix(First first, Rest... rest) {
    return first ^ (... ^ (rest << 1));
}

std::cout << mix(1u, 2u, 3u) << ' ' << (1u ^ ((2u << 1) ^ (3u << 1))) << '\n';
```

1. 模板头是「一个普通参数加一个参数包」。`First` 接住第一个实参，`Rest` 接住剩下的全部。
2. `(... ^ (rest << 1))` 里，被重复的样式是 `(rest << 1)`。对 `mix(1u, 2u, 3u)` 来说，包里是 2 和 3，展开成 `(2u << 1) ^ (3u << 1)`。
3. 最前面再和 `first` 异或一次。

预期输出是 `3 3`。右边那个数是手工展开的式子算出来的，两个数相同，说明展开没有读错。

**改一处，读一次报错。** 把调用改成只有一个实参的 `mix(1u)`。这时包是空的，没有初始值的折叠无从算起，报错是：

```text
unary fold expression has empty expansion for operator '^' with no fallback value
```

## [一组数据存在一个对象里，函数却要两个实参，怎么传？](templates/tuple.cpp)

同一张表里有许多行。现在用表名和行号共同定位一条记录。`std::tuple<std::string, int>` 是一个**元组**，按位置存放两个类型可以不同的值。和第 5 章的 `pair` 相比，元组还能继续添加第三种、第四种类型。学过参数包以后可以看出来，`std::tuple` 本身就是一个可变参数的类模板。

```cpp
std::tuple<std::string, int> key{"books", 7};
describe(std::get<0>(key), std::get<1>(key));
std::apply(describe, key);
```

`s06_tuple` 的第一次调用用 `std::get<0>(key)` 取出表名，再用 `std::get<1>(key)` 取出行号。这里尖括号里的数是编译时确定的位置，也就是上一篇讲的非类型模板参数。第二次的 `std::apply(describe, key)` 自动按位置把这些值当作实参传给 describe，相当于替你写了上面那一行。两行都打印 `books 7`。

## [怎样给任意元组算哈希值？](templates/mini_hash.cpp)

上一篇给自己的结构体 `RowId` 写过哈希。现在键换成了元组，例如「表名加行号」。元组的成员个数和类型都不固定，总不能给每一种组合各写一个哈希类。这正是参数包的用武之地。`s06_mini_hash` 里的 `TupleHash` 是 Infinity `MyHash` 的缩小版，写法逐项对应。

```cpp
struct TupleHash {
    template<typename T, typename... Ts>
    static std::size_t combine(T&& first, Ts&&... rest) {
        return std::hash<std::decay_t<T>>{}(first) ^ (... ^ (std::hash<std::decay_t<Ts>>{}(rest) << 1));
    }

    template<typename Tuple>
    std::size_t operator()(const Tuple& key) const noexcept {
        return std::apply([](auto&&... elems) { return TupleHash::combine(std::forward<decltype(elems)>(elems)...); }, key);
    }
};
```

这十行里没有一种新语法，全部是前面学过的写法叠在一起。读它的办法是**从外往里、每次只认一种写法**。哈希表调用的是下面的 `operator()`，所以从它读起。

| 第几步 | 看哪一小段 | 它是哪种写法 | 在哪个小示例里学过 |
| --- | --- | --- | --- |
| 1 | `struct TupleHash { ... operator()(...) ... }` | 函数对象。哈希表会写 `hasher(key)` 来调用它。 | `functor.cpp`、`hash_specialize.cpp` |
| 2 | `template<typename Tuple>` 写在 `operator()` 上面 | 成员函数模板。任何类型的元组都能传进来。 | `square_of.cpp`、`generic_lambda.cpp` 后面的 `Show` |
| 3 | `std::apply(某个 lambda, key)` | 把元组 `key` 拆成一个个实参，交给那个 lambda。 | `tuple.cpp` |
| 4 | `[](auto&&... elems) { ... }` | 泛型 lambda，形参是参数包，一次接住拆出来的全部元素。 | `generic_lambda.cpp` |
| 5 | `combine(std::forward<decltype(elems)>(elems)...)` | 包展开。省略号左边的样式对每个元素重复一次，再把它们一起交给 `combine`。 | `pack_call.cpp` |
| 6 | `template<typename T, typename... Ts>` 和 `(T&& first, Ts&&... rest)` | 一个普通参数加一个参数包：第一个元素归 `first`，其余归 `rest`。 | `fold_forms.cpp` |
| 7 | `std::hash<std::decay_t<T>>{}(first)` | 先用 `decay_t` 把 `T` 剥成干净的类型，再创建临时哈希对象并立刻调用。 | `decay.cpp`、`hash_specialize.cpp` |
| 8 | `(... ^ (std::hash<...>{}(rest) << 1))` | 一元左折叠：其余元素各自算哈希、左移一位，再用异或连起来。 | `fold_forms.cpp` |

第 5 步和第 6 步里的 `std::forward` 与 `&&` 是下一节（进阶）的内容。现在可以先把 `std::forward<decltype(elems)>(elems)` 整个读成 `elems`，把 `T&&` 读成「接住任何实参的引用」，对理解这段代码算什么没有影响。

第 7 步为什么需要 `decay_t`？因为元素是按引用传进来的，`T` 可能被推断成 `const std::string&` 这样带修饰的类型，而标准库只为干净的 `std::string` 提供了 `std::hash`。

把键 `std::tuple<std::string, int>{"books", 7}` 代进去，这十行最后算的就是下面这一个式子。

```cpp
std::hash<std::string>{}("books") ^ (std::hash<int>{}(7) << 1)
```

示例的 `main` 把这个手工展开的式子也算了一遍，和 `TupleHash` 的结果比较。预期输出：

```text
10 1
```

`10` 表示 `{"books", 7}` 在集合里、`{"books", 8}` 不在。后面的 `1` 表示手工展开的结果和 `TupleHash` 算出来的完全相同。

### 带读：Infinity 的 MyHash

现在打开 Infinity 的 `src/storage/catalog/meta/meta_tree.cppm`，第 132 行起就是原版。

```cpp
struct MyHash {
    template <typename T, typename... Ts>
    static size_t GetHash(T &&t, Ts &&...args) {
        return std::hash<std::decay_t<T>>{}(t) ^ (... ^ (std::hash<std::decay_t<Ts>>{}(args) << 1));
    }

    template <typename T> // is_tuple_like
    size_t operator()(const T &tuple) const noexcept {
        return std::apply([](auto &&...elems) { return MyHash::GetHash(std::forward<decltype(elems)>(elems)...); }, tuple);
    }
};
```

和课程里的缩小版相比，只有名字不同：`combine` 在这里叫 `GetHash`，`first`、`rest` 叫 `t`、`args`，`key` 叫 `tuple`。请照着上面的八步表格自己再走一遍。紧接着的第 181 行起是它的六处用法，例如：

```cpp
std::unordered_set<std::tuple<std::string, std::string, SegmentID>, MyHash> segment_dic_;
```

这是一个集合，键是「库名、表名、段号」三元组，第二个模板实参指定用 `MyHash` 算哈希。六个集合的元组长度从三到五不等，全都共用这一个 `MyHash`，这就是它要写成可变参数模板的原因。

读完还能看出一个隐含的限制：`GetHash` 里的折叠没有初始值，上一节讲过，这种折叠在包为空时编译失败。所以 `MyHash` 只能用于至少有两个元素的元组。六处用法都满足这一点。

> 📝 **工程经验**：遇到这样一长行模板代码，不要试图一眼看穿，照三步来：先找最外层的函数调用（这里是 `std::apply`），弄清它的输入和输出；再找省略号，确定被重复的样式是哪一段；最后代入一个具体的小例子，把不含省略号的式子写出来。工程里把哈希写成这样而不是给每种元组各写一个类，是因为元数据的键经常调整，今天是三元组，明天可能加一个字段变成四元组，可变参数的写法让哈希函数完全不用跟着改。

## 进阶：[不转发会多付出什么代价？](templates/forward_why.cpp)

**从这里到本篇结束是进阶内容，第一遍可以跳过，直接去读[第 3 篇](3-values.md)。** 等你读真实工程时反复撞见 `std::forward`，再回来看。

读这一节之前，请确认你还记得[第 4 章第 2 篇](../04-classes/2-lifetime.md)的三件事：

- 有名字、之后还能再用的东西叫**左值**；用完就没有了的临时值叫**右值**。
- 复制一个对象要把它的内容抄一份，**移动**只是把内容转交过去，对大对象来说便宜得多。只有右值才允许被移动。
- `std::move(a)` 自己不搬任何东西，它只是把左值 `a` 标记成「可以当右值对待」。

那一篇的 [rvalue_binding.cpp](../04-classes/lifetime/rvalue_binding.cpp) 还演示过一件反直觉的事：**一个右值引用类型的形参，只要有名字，在函数体里它就是左值。** 道理是它有名字，函数体里可以反复用它，编译器不敢擅自把它的内容搬走。

这条规则给「转手」带来了麻烦。运行 `s06_forward_why`。`Page` 的拷贝构造打印 `copy`，移动构造打印 `move`，这样就能看见每次走的是哪一条路。

```cpp
template<class T>
Page make_plain(T&& source) { return Page(source); }

template<class T>
Page make_forward(T&& source) { return Page(std::forward<T>(source)); }

int main() {
    Page kept;
    make_plain(Page{});
    make_forward(Page{});
    make_forward(kept);
}
```

1. `make_plain(Page{})`：调用方给的是临时对象，本来可以移动。可是进了函数以后 `source` 有了名字，成了左值，`Page(source)` 选中的是拷贝构造。打印 `copy`。这一次拷贝是白白多付的。
2. `make_forward(Page{})`：`std::forward<T>(source)` 把「调用方给的是右值」这件事还原出来，选中移动构造。打印 `move`。
3. `make_forward(kept)`：调用方给的是左值，之后还要用 `kept`，所以 `std::forward` 还原出来的仍是左值，走拷贝。打印 `copy`。这是对的。

预期输出：

```text
copy move copy 
```

`std::forward` 做的事可以概括成一句话：**调用方给我的是右值，我就按右值往下传；给我的是左值，我就按左值往下传。** 它和 `std::move` 的区别是，`std::move` 不管三七二十一都标成右值，`std::forward` 是有条件的。

**改一处，先猜结果，再运行。** 把最后一次调用改成 `make_forward(std::move(kept))`，输出变成 `copy move move`。调用方明确交出了 `kept`，转发把这个意思一路带到了构造函数。

### [参数明明来自一个临时值，为什么传下去却成了左值？](templates/forward.cpp)

上一节看到了转发的效果，这一节看它是怎样做到的。`s06_forward` 有两个同名的 `accept` 函数。接收 `int&` 的版本打印 `left`，接收 `int&&` 的版本打印 `right`。两个函数只报告自己被选中，没有转移资源。我们用它们观察中间的 `relay` 函数把实参怎样传了下去。

```cpp
template<class T>
void relay(T&& value) {
    accept(value);
    accept(std::forward<T>(value));
}
```

这里的 T 由这一次函数调用推断，`T&&` 是**转发引用**，可以接住左值或右值。它和第 4 章的右值引用写法相同、含义不同，区分办法是看 `T` 是不是「这个函数自己的模板参数，并且正在被推断」。进入函数后，直接写形参名 `value` 得到的表达式始终是左值。第二行的 `std::forward<T>` 借助先前推断出的 T，保留原始实参的值类别。

| 调用 | 编译器推断出的 T | 第一次调用 accept | 第二次调用 accept |
| --- | --- | --- | --- |
| `relay(id)` | `int&` | 打印 left。 | 打印 left。 |
| `relay(9)` | `int` | 打印 left。 | 打印 right。 |

秘密在推断规则里：传入左值时，编译器故意把 `T` 推断成带引用的 `int&`；传入右值时推断成不带引用的 `int`。「调用方给的是左值还是右值」这条信息就这样记在了 `T` 里，`std::forward<T>` 再把它读出来。

第一行看起来像把 `int&` 和 `&&` 连在一起。C++ 会把这个组合折叠成 `int&`，因此原变量可以传进来。这条规则叫引用折叠，记住「只要有一个是单个 `&`，结果就是单个 `&`」即可。现在把第二句临时改成和第一句一样。四行就全是 left。改回去，观察哪一行变化了。

回头看 `MyHash` 里的 `std::forward<decltype(elems)>(elems)`。泛型 lambda 的形参写的是 `auto&&`，没有一个叫 `T` 的名字可用，于是用 `decltype(elems)` 取出 `elems` 的声明类型来代替，效果相同。

**每个 `T&&` 都能两边通吃吗？** 读 Infinity 的 `BlockingQueue<T>::Enqueue(T&& task)` 时，T 在创建队列时已经确定。这个成员函数不会因为本次传入一个左值就重新推断类的 T，所以这里的 `T&&` 是普通的右值引用，只接右值。它另有一个 `Enqueue(const T& task)` 重载负责接左值。

> 📝 **工程经验**：`T&&` 加 `std::forward` 这一对几乎只出现在一种场合：一个模板函数收下参数，自己不用，原样交给另一个函数或构造函数。看到它们就读成「原样转手，不多复制」。Infinity 的 `src/storage/common/rcu_multimap.cppm` 第 366 行起是一个典型：`template <typename... Args> void RcuMultiMap<Key, Value>::emplace(const Key &key, Args &&...args) { Value value(std::forward<Args>(args)...); ...}`，它把收到的一包参数原样交给 `Value` 的构造函数。标准库的 `emplace_back` 和 `std::make_unique` 内部也是这样写的。业务代码里很少需要亲手写转发，知道它在省什么就够了。

### [为什么成员函数括号后还有两个 &？](templates/consume.cpp)

`s06_consume` 里有一个查询结果 `result`，它保存了两个行号 7 和 9。调用者想把这批行号拿走。请分清代码里两处 `std::move` 各自用在谁身上。

```cpp
struct Result {
    std::vector<int> ids;
    std::vector<int> take() && {
        return std::move(ids);
    }
};

Result result{{7, 9}};
auto ids = std::move(result).take();
```

直接写变量名 `result` 时，这个表达式是左值，你可以反复用这个名字找到同一个对象。临时创建的对象表达式，例如 `Result{{7, 9}}`，属于右值。对这个例子来说，右值还可以是你明确表示愿意交出内容的已有对象，例如 `std::move(result)`。

成员函数声明末尾的 `&&` 限定了调用方式。`take() &&` 只允许在合适的右值上调用。因此调用方写 `std::move(result).take()`。这里的 `std::move` 让表达式成为右值，数组还没有被搬走。

进入函数后，`return std::move(ids);` 才让返回的数组通过移动构造接手成员数组的内容。调用方对拿到的数组调用 `front()`，看到的第一个行号是 `7`。后续代码直接使用拿到的数组就好，不要依赖原来的容器一定为空。

对照第 4 章学过的写法：括号后面的 `const` 限定「调用这个函数的对象是只读的」，括号后面的 `&&` 限定「调用这个函数的对象是右值」。两者都是在约束点号左边的那个对象。

**改一处，读一次报错。** 把调用改成 `result.take()`，编译失败：

```text
'this' argument to member function 'take' is an lvalue, but function has rvalue ref-qualifier
```

> 📝 **工程经验**：给「取走内部数据」的函数加上 `&&`，是为了让调用处必须写出 `std::move`，把「这个对象从此作废」变成代码里看得见的一个词。否则有人调用完 `take()` 又接着用原对象，读到的是被搬空的数据，这种错误很难查。Hector 的 `src/index/top_k.cppm` 第 38 行是 `std::vector<Hit> Take() &&`，调用处 `src/index/hnsw/hnsw_impl.cpp` 第 124 行写作 `return std::move(best).Take();`，一眼就能看出 `best` 到此为止。

## 进阶：[类为什么把自己填进基类的尖括号？](templates/crtp.cpp)

**这一节第一遍可以跳过。**

读 Infinity 时会看到 `class CastTable : public Singleton<CastTable>` 这样的声明：一个类继承了一个模板，模板实参又是它自己。这种写法有个拗口的名字叫「奇异递归模板模式」，英文缩写 CRTP。运行 `s06_crtp`。

```cpp
template<class T>
class Singleton {
public:
    static T& instance() {
        static T object;
        return object;
    }
};

class Config : public Singleton<Config> {
public:
    int rows{3};
};

class Cache : public Singleton<Cache> {
public:
    int pages{8};
};
```

1. `Singleton<T>` 是一个类模板，它有一个静态成员函数 `instance()`，返回类型是 `T&`。
2. 函数里的 `static T object;` 是[第 2 章讲过的局部静态变量](../02-syntax/3-functions.md)：第一次调用时创建，以后每次调用都返回同一个对象。
3. `Config` 继承 `Singleton<Config>`。把 `T` 换成 `Config`，它就得到了一个 `static Config& instance()`。`Cache` 同理，得到 `static Cache& instance()`。两者各有各的那一个对象。

这样看就不奇怪了：基类需要知道「派生类是谁」才能写出正确的返回类型，而模板参数正是把这个信息递给基类的通道。整个程序里只有一个对象的类叫**单例**，`Singleton<T>` 把「怎样做成单例」这段代码只写了一遍，任何类继承它就自动获得。

预期输出：

```text
5 8 1
```

`Config` 的 `rows` 被改成了 5，`Cache` 的 `pages` 仍是 8，最后的 1 表示两次调用 `Config::instance()` 拿到的是同一个地址。

**改一处，先猜结果，再运行。** 在打印之前加一句 `Cache::instance().pages = 1;`，输出变成 `5 1 1`。改的是 `Cache` 的那一个对象，`Config` 不受影响。

和第 4 章的虚函数比较一下：虚函数让基类在运行时调用到派生类的函数，要查一次虚函数表；CRTP 让基类在编译期就知道派生类的类型，没有运行时开销，代价是每个派生类各有一个不同的基类，它们不能放进同一个「基类指针的数组」里。

> 📝 **工程经验**：单例适合「全进程确实只该有一份」的东西，例如配置、类型转换表。Infinity 的 `src/common/singleton.cppm` 就是上面这个模板（它的局部静态变量名叫 `instance`），`src` 目录里有五个类继承了它，包括 `src/function/cast/cast_table.cppm` 第 24 行的 `CastTable` 和 `src/main/infinity_context.cppm` 第 34 行的 `InfinityContext`。不要因为方便就把什么都做成单例：单例等于全局变量，任何函数都能偷偷改它，测试时也很难替换成假的。新写的类优先通过构造函数参数把依赖传进去。

## 这一篇讲了什么？

| 看到的写法 | 读作 |
| --- | --- |
| `对象(实参)`，类里有 `operator()` | 函数对象，像函数一样调用，可以带着数据。 |
| `std::function<返回类型(参数类型)>` | 能装下任何符合这个签名的可调用对象。 |
| `template<class Fn>` 加 `fn(...)` | 把可调用对象的类型留成模板参数，调用可以内联。 |
| `[...]() { ... }()` | 写完立刻调用的 lambda。 |
| `[](auto x)` | 泛型 lambda，`operator()` 是模板。 |
| `class... Ts`、`Ts... args`、`args...` | 一包类型、一包值、把包展开。 |
| `(... op 式子)`、`(初值 op ... op 式子)` | 折叠表达式，把运算符套到包里的每一项上。 |
| `std::apply(f, 元组)` | 把元组拆成实参去调用 f。 |
| `T&&` 加 `std::forward<T>(x)`（进阶） | 原样转手，左值还是左值，右值还是右值。 |
| `class A : public Base<A>`（进阶） | 把自己的类型告诉基类模板。 |

下一篇请读[表示「没有」「几选一」和「成功或失败」的类型](3-values.md)。
