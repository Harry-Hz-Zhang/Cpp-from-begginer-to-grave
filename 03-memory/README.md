# 第 3 章　变量、地址和内存有什么关系？

读到一个指针，先问它指向谁，再问谁负责让那个对象活到最后一次使用。这两个问题会一直陪你读完 Hector 和 Infinity：一行向量能不能交给搜索函数，一块缓冲区什么时候可以回收，都要靠它们来回答。

这一章的内容比较多，所以讲义拆成了六篇。这一页是目录，请按下面的顺序读。

| 顺序 | 讲义 | 这一篇回答什么问题？ | 第一遍怎么读？ |
| --- | --- | --- | --- |
| 1 | [地址、指针和引用](1-address.md) | 指针里存的是什么？引用和指针差在哪里？星号两边的 `const` 各管什么？ | 必读。 |
| 2 | [栈、堆和对象的寿命](2-lifetime.md) | 函数结束后什么还活着？`new` 和 `delete` 各做了哪两件事？写错了怎样让错误现形？ | 必读。 |
| 3 | [谁负责释放：三种智能指针](3-owner.md) | 独占指针怎样替我们执行 `delete`？共享指针的计数存在哪里？怎样从函数签名读出所有权？ | 必读。 |
| 4 | [借用一段数据：视图](4-view.md) | `span` 借来的数据什么时候会失效？临时对象活到哪一刻？ | 必读。 |
| 5 | [进阶选读](5-advanced.md) | 对齐、在已有内存上构造对象、把文件映射成内存，各是什么意思？ | 第一遍可以跳过。 |
| 6 | [读真实工程、小结、练习和自测](6-summary.md) | 学完这一章应该会什么？ | 小结和自测必读。 |

## 开始之前要知道的三件事

**每个示例都是一个独立的小程序。** 表格里的「运行目标」就是它在 CLion 右上角下拉框里的名字。选中以后点绿色三角运行，方法和第 1 章、第 2 章相同。

**讲义里的「改一处」实验，做完以后请把代码改回原样。** 每个示例都有一条自动测试按原来的输出核对，不改回去测试就会失败。这句提醒全章只说这一次。

**表格里的地址是为了方便手算而假设的。** 讲义经常写「假设 `row` 放在地址 100」。真实运行时你看到的是以 `0x` 开头的一长串十六进制数，而且每次运行都可能不同。

## 先亲手把 7 改成 9

打开 [pointer.cpp](address/pointer.cpp)，在 `*address = 9;` 这一行设置断点，再调试 `s03_pointer`。程序刚停下时，这一行还没执行。你应该能在变量窗口里看到 `row` 的值是 7。执行一次单步越过后，`row` 变成了 9。

```cpp
int row{7};
int* address = &row;  // 声明中的 * 表示指针。表达式中的 & 取得 row 的地址。
std::cout << &row << ' ' << address << '\n';

*address = 9;         // 表达式中的 * 表示访问指针指向的对象。这次改的就是 row。
std::cout << "row=" << row << '\n';
```

程序里没有任何一行写着 `row = 9`，`row` 却变了。原因是 `address` 里保存着 `row` 的位置，`*address = 9` 的意思是「到这个位置去，把那里的值改成 9」。这就是这一章要讲清楚的第一件事，请接着读[第 1 篇](1-address.md)。

## 示例目录

第一遍先练到 `s03_locked`，每次都在纸上画出变量名、保存的值、指向谁。第二遍再看数组、函数调用和对象的寿命，最后才需要分辨不同的智能指针。表中给出适合核对的那部分输出。

### 第 1 篇的示例

| 文件 | 运行目标 | 问题 | 输出中的关键部分 |
| --- | --- | --- | --- |
| [address/pointer.cpp](address/pointer.cpp) | `s03_pointer` | 一个地址能帮我改到哪个变量？ | `row=9` |
| [address/rebind.cpp](address/rebind.cpp) | `s03_rebind` | 把一个地址复制给另一个指针，两个指针以后还会一起走吗？ | `9 12 9` |
| [address/reference.cpp](address/reference.cpp) | `s03_reference` | 函数能改掉调用方的变量吗？ | `7 8` |
| [address/auto_ref.cpp](address/auto_ref.cpp) | `s03_auto_ref` | 明明拿到的是引用，为什么改不到原值？ | `7 8 9` |
| [address/readonly.cpp](address/readonly.cpp) | `s03_readonly` | 只读的引用能看到原值发生变化吗？ | `7 8` |
| [address/locked.cpp](address/locked.cpp) | `s03_locked` | 指向的值和地址都禁止改动时，原变量还会变吗？ | `7 9` |
| [address/offset.cpp](address/offset.cpp) | `s03_offset` | 指针加一会前进多少？ | `4 4` |
| [address/array_extent.cpp](address/array_extent.cpp) | `s03_array_extent` | 一个数组能装几个数，怎样从字节数算出来？ | `3 3 2` |
| [address/array_parameter.cpp](address/array_parameter.cpp) | `s03_array_parameter` | 传数组给函数后，为什么还要传长度？ | `6 15` |
| [address/cursor.cpp](address/cursor.cpp) | `s03_cursor` | 为什么指针也要按引用传？ | `A B` |
| [address/indirect.cpp](address/indirect.cpp) | `s03_indirect` | 一个指针怎样找到另一个指针？ | `7 12` |
| [address/void_pointer.cpp](address/void_pointer.cpp) | `s03_void_pointer` | 只拿到一段数据的地址，怎样按原类型读回值？（选读） | `7` |
| [address/function_pointer.cpp](address/function_pointer.cpp) | `s03_function_pointer` | 函数也有地址吗？ | `9 6` |

### 第 2 篇的示例

| 文件 | 运行目标 | 问题 | 输出中的关键部分 |
| --- | --- | --- | --- |
| [lifetime/stack.cpp](lifetime/stack.cpp) | `s03_stack` | 每次调用函数时，局部变量会保留吗？ | `1:1 1:2` |
| [lifetime/frames.cpp](lifetime/frames.cpp) | `s03_frames` | 函数调用自己时，外层的变量会被内层覆盖吗？ | `in2 in1 in0 out0 out1 out2 done` |
| [lifetime/heap.cpp](lifetime/heap.cpp) | `s03_heap` | 离开函数后，哪些数据还能用？ | `row=7` |
| [lifetime/array_heap.cpp](lifetime/array_heap.cpp) | `s03_array_heap` | 如果一次创建三个整数，该释放几次？ | `3 5 7` |
| [lifetime/scope_object.cpp](lifetime/scope_object.cpp) | `s03_scope_object` | 对象出生和消失时，能不能各自动执行一段代码？ | `open1 use1 close1 end` |
| [lifetime/object_heap.cpp](lifetime/object_heap.cpp) | `s03_object_heap` | 对一个对象写 `new` 和 `delete`，各做了哪两件事？ | `open1 use1 close1 end` |

下面这些是**故意写错**的程序，用来观察错误现象。它们不参加默认构建，也没有自动测试，运行方法见[第 2 篇的「让错误现形」一节](2-lifetime.md#asan)。

| 文件 | 运行目标 | 故意犯的错误 | 会看到什么 |
| --- | --- | --- | --- |
| [errors/leak.cpp](errors/leak.cpp) | `s03_bad_leak` | 忘记写 `delete`。 | 输出里没有 `close1`。 |
| [errors/use_after_delete.cpp](errors/use_after_delete.cpp) | `s03_bad_use_after_delete` | 释放以后继续读。 | 报告 `heap-use-after-free`。 |
| [errors/out_of_bounds.cpp](errors/out_of_bounds.cpp) | `s03_bad_out_of_bounds` | 循环多走一步，读到数组外面。 | 报告 `stack-buffer-overflow`。 |
| [errors/dangling_local.cpp](errors/dangling_local.cpp) | `s03_bad_dangling_local` | 返回局部变量的地址。 | 编译时就有警告。 |
| [errors/cycle.cpp](errors/cycle.cpp) | `s03_bad_cycle` | 两个对象用共享指针互相持有。 | 输出里没有 `free`。 |
| [errors/view_dangling.cpp](errors/view_dangling.cpp) | `s03_bad_view_dangling` | 让视图去看一个临时字符串。 | 编译时有警告，运行时报告 `heap-use-after-free`。 |

### 第 3 篇的示例

| 文件 | 运行目标 | 问题 | 输出中的关键部分 |
| --- | --- | --- | --- |
| [owner/unique_object.cpp](owner/unique_object.cpp) | `s03_unique_object` | 谁在什么时候替我们执行 `delete`？ | `open2 use2 close2 end` |
| [owner/unique.cpp](owner/unique.cpp) | `s03_unique` | 怎样把释放责任交给另一个变量？ | `empty=1 row=7` |
| [owner/borrow.cpp](owner/borrow.cpp) | `s03_borrow` | 只让一个函数读数据，所有权会被带走吗？ | `7 7` |
| [owner/sink.cpp](owner/sink.cpp) | `s03_sink` | 只看形参类型，怎样判断函数是借用还是接管？ | `peek7 still=1 consume7 close7 still=0` |
| [owner/deleter.cpp](owner/deleter.cpp) | `s03_deleter` | 独占指针能不能负责关闭一个文件？ | `written closing done` |
| [owner/shared.cpp](owner/shared.cpp) | `s03_shared` | 两个对象都在使用数据时，什么时候可以释放？ | `1 2 1` |
| [owner/shared_object.cpp](owner/shared_object.cpp) | `s03_shared_object` | 共享的对象到底在哪一刻析构？ | `open7 1 2 1 close7 end` |
| [owner/shared_param.cpp](owner/shared_param.cpp) | `s03_shared_param` | 按值传共享指针和按引用传，计数有什么不同？ | `open7 2 1 close7 end` |
| [owner/cycle_fixed.cpp](owner/cycle_fixed.cpp) | `s03_cycle_fixed` | 两个对象要互相找到对方，怎样写才能正常释放？ | `1 1 free2 free1 end` |
| [owner/weak.cpp](owner/weak.cpp) | `s03_weak` | 怎样观察对象，又不延长它的寿命？ | `7 expired=1` |

### 第 4 篇和第 5 篇的示例

| 文件 | 运行目标 | 问题 | 输出中的关键部分 |
| --- | --- | --- | --- |
| [view/span.cpp](view/span.cpp) | `s03_span` | 函数能只借用向量的后两个元素吗？ | `2 4 9` |
| [view/mutable_span.cpp](view/mutable_span.cpp) | `s03_mutable_span` | 怎样让函数直接修改原来那一行？ | `2 8 12` |
| [view/row_slice.cpp](view/row_slice.cpp) | `s03_row_slice` | 六个数连在一起，怎样只取第二行？ | `4 5 6` |
| [view/invalidate.cpp](view/invalidate.cpp) | `s03_invalidate` | 追加元素以后，之前记下的地址还指着原来的元素吗？ | `moved=1 stale=1 size=1` |
| [view/temporary.cpp](view/temporary.cpp) | `s03_temporary` | 没有名字的临时对象活到哪一刻？ | `make1 1 gone1 next make2 kept2 gone2 end` |
| [view/bytes.cpp](view/bytes.cpp) | `s03_bytes` | 一段数据中有零字节时，复制会在中间停下吗？（选读） | `3 1` |
| [advanced/align.cpp](advanced/align.cpp) | `s03_align` | 怎样查询和指定对齐要求？（选读） | `4 16 64 64 1` |
| [advanced/placement.cpp](advanced/placement.cpp) | `s03_placement` | 能不能先准备内存，以后再构造对象？（选读） | `room open3 use3 close3 end` |
| [advanced/map_file.cpp](advanced/map_file.cpp) | `s03_map_file` | 能不能把文件当成一段内存来读？（选读） | `rows` |

准备好以后，请从[第 1 篇　地址、指针和引用](1-address.md)开始。
