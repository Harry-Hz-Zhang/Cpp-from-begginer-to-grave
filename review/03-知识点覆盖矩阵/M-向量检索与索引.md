# M　向量检索与索引：覆盖矩阵

结论：第 10 章把距离度量、暴力扫描、Top-K 堆、过滤、分桶、图上的贪心与优先队列搜索、标量量化与重排、稀疏内积、倒排、排名融合和召回率各做了一个能手算核对的小例子，「这些算法想解决什么问题」讲得扎实；但 HNSW 只讲到「在手工连好的图上搜索」，层数怎样随机产生、每层保留多少邻居、怎样用 ef 限制候选、怎样插入新点、怎样裁剪邻居全部没有，全文检索的 BM25 与上界剪枝也没有，而这些正是两个工程索引代码的主体。

本文件共 55 行。状态计数（脚本从下表数出）：完整覆盖 17，基本覆盖 1，部分覆盖 10，仅有提及 7，完全缺失 20，存在错误 0，暂时无法验证 0。优先级计数：P0 0，P1 9，P2 13，P3 16。

读表说明：各列含义与 `H-编译链接与工程组织.md` 相同。审核基线是修订前快照。Infinity 清单在这个领域有 180 多个条目，下表按算法家族合并，证据列保留了被合并的编号范围。

## 一、距离、暴力扫描与结果收集

| 编号 | 知识点 | Hector 证据 | Infinity 证据 | 学习工程对应文件 | 覆盖状态 | 缺少什么 | 建议如何补充 | 优先级 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| M01 | 向量、维度，L2 距离的平方（比较远近时不必开平方） | H-PRE-22；H-DB-31 `src/distance/metric_impl.cpp:15` | I-PRE-31；I-IDX-49 | `10-search/README.md:7`–`30`；`10-search/01-distance/l2.cpp` | 完整覆盖 | 无 | 无 | — |
| M02 | 内积与余弦相似度，归一化 | H-PRE-22；H-DB-31 | I-PRE-31；I-IDX-30 | `10-search/README.md:26`–`37`；`10-search/01-distance/dot.cpp`、`cosine.cpp` | 完整覆盖 | 无 | 无 | — |
| M03 | 把三种度量统一成「越小越好」：内积取负、余弦用一减，这样堆和排序只需要一种比较方向；返回结果时再翻回来 | H-DB-31 `src/common/types.cppm:19`；`src/distance/metric_impl.cpp:15`；H-DB-59 | I-IDX-30 `src/storage/knn_index/knn_hnsw/dist_func_ip.cppm`；I-IDX-67 | `source-guide/Hector.md:118` 一句（索引把内积取负，返回时再把符号改回来）；`10-search/README.md:30` 只说「内积越大分数越高」 | 仅有提及 | 课程自己的例子里 L2 是越小越好，内积是越大越好，两套方向并存。学生读到 `return -dot;` 时不会明白原因。 | 在 `10-search/02-ranking/top_k.cpp` 后加一个例子：同一个最大堆先处理 L2，再处理取负后的内积，说明为什么不需要写第二个堆。 | P1 |
| M04 | 暴力扫描（Flat 索引）：逐行算距离，保留最好的 k 条 | H-DB-39 `src/index/flat_index_impl.cpp:38`–`53` | I-IDX-50 `src/storage/knn_index/merge_knn.cppm:219`；I-IDX-49 | `10-search/README.md:51`–`56`；`10-search/02-ranking/flat.cpp`；`12-mini-engine/src/table.cpp` | 完整覆盖 | 无 | 无 | — |
| M05 | Top-K：用最大堆保留最好的 k 条，新来的比堆顶好才替换 | H-DB-40 `src/index/top_k.cppm:19`–`39`；H-PRE-20 | I-IDX-46、I-IDX-47、I-IDX-48 `src/storage/knn_index/result_handler.cppm` | `10-search/README.md:57`–`79`；`10-search/02-ranking/top_k.cpp` | 完整覆盖 | 无 | 无 | — |
| M06 | 排序的确定性：距离相同时按行号比较；比较器必须满足严格弱序；NaN 的处理 | H-DB-41 `src/common/types_impl.cpp`（`HitLess`）；H-PRE-21；H-PRE-04 | — | `12-mini-engine/include/mini/table.h:22`（距离相同时按写入顺序返回，用 `stable_sort`）；检索「严格弱序」「NaN」为零 | 部分覆盖 | 课程用稳定排序得到了确定的顺序，但没有讲比较器的规则。距离里出现 NaN 时 `a < b` 与 `b < a` 都为假，排序结果未定义，这是 Hector 专门防范的问题。 | 在第 5 章排序一节或第 12 章加一个例子：比较器写成 `<=` 会怎样；再用一句话说明 NaN 必须在入口处拒绝。 | P2 |
| M07 | 手写堆：下标从 1 开始的数组堆与下沉操作 | — | I-IDX-46、I-IDX-47；I-FTS-32 | 第 5 章用 `std::priority_queue`；检索手写堆为零 | 完全缺失 | Infinity 为了少一次分配而手写堆。会用优先队列的学生读它需要知道父子下标的关系。 | 在 `10-search/02-ranking/` 加一个二十行的 `sift_down.cpp`，讲义画出下标 1 到 7 的树。 | P2 |
| M08 | 索引不保存向量，通过访问器（一个可调用对象）回到列存里读 | H-DB-37 `src/common/types.cppm:53`–`75`；`src/index/api.cppm:23`；H-TST-07 `tests/index/fake_accessors.h:18`–`57` | I-IDX-01、I-IDX-29（存储类型作为模板参数） | `10-search/04-quantization/rerank.cpp` 的比较器按行号回到原数组取值，讲义没有把它总结成一种设计 | 部分覆盖 | 没有点明「索引只记行号」这个分工。 | 在第 10 章第 4 节末尾加一段说明并指向 Hector 的 `VectorAccessor`。 | P2 |
| M09 | 工厂函数按配置创建不同的索引 | H-DB-38 `src/index/index_factory_impl.cpp:15`–`24` | I-IDX-32、I-IDX-33 `src/storage/knn_index/knn_hnsw/hnsw_handler.cppm`（用 `std::variant` 收纳全部实例化） | 检索为零 | 完全缺失 | 属于类设计在索引层的应用。 | 在源码导读里加一句指引即可。 | P3 |
| M10 | 暴力 L2 的范数展开：把距离写成两个范数加一次内积，批量用矩阵乘法计算 | — | I-IDX-49 `src/storage/knn_index/knn_flat/knn_flat_l2.cppm` | 检索为零 | 完全缺失 | 属于性能技巧。 | 可跳过。 | P3 |

## 二、过滤

| 编号 | 知识点 | Hector 证据 | Infinity 证据 | 学习工程对应文件 | 覆盖状态 | 缺少什么 | 建议如何补充 | 优先级 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| M11 | 标量过滤：先判断行是否满足条件，再算距离 | H-DB-56 `src/core/api.cppm:88`–`98`；`src/core/filter_impl.cpp:54` | I-IDX-51 `src/storage/knn_index/merge_knn.cppm:214`；I-IDX-63 | `10-search/README.md:81`–`85`；`10-search/02-ranking/filter.cpp`；`12-mini-engine/README.md:88`–`130` | 完整覆盖 | 无 | 无 | — |
| M12 | 用位图表示「哪些行允许返回」，把删除位图与过滤位图叠加 | H-DB-11；H-DB-56 | I-IDX-52 `src/function/table/knn_filter.cppm:27`；I-IDX-53、I-IDX-63、I-IDX-64、I-IDX-65 | `02-syntax/bits/bitmap.cpp` 讲了位图；`filter.cpp` 用的是 `std::vector<bool>` | 部分覆盖 | 位图和过滤各讲了一次，没有连起来：没有「先把过滤条件算成一张位图，再交给索引」的例子。 | 把 `filter.cpp` 改成两步：先生成 `allowed` 位图（未删除并且年份满足），再让扫描循环只看这张位图。 | P2 |
| M13 | 带过滤的图搜索：不满足条件的点仍然可以作为中转点留在候选队列里，只是不能进结果堆 | H-DB-48 `src/index/hnsw/hnsw_impl.cpp:101`–`109`、`284` | I-IDX-12 `src/storage/knn_index/knn_hnsw/hnsw_alg.cppm` | `source-guide/Hector.md:120` 一句 | 仅有提及 | 这是「图索引加过滤」最容易做错的地方：如果把不满足条件的点直接丢掉，图会断开。 | 在 `10-search/03-graph/frontier.cpp` 后加一个变体：给点 3 打上「不允许返回」的标记，对比「遇到就跳过」与「照常展开但不计入结果」两种做法能否到达点 4。 | P1 |

## 三、HNSW

| 编号 | 知识点 | Hector 证据 | Infinity 证据 | 学习工程对应文件 | 覆盖状态 | 缺少什么 | 建议如何补充 | 优先级 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| M14 | 近似最近邻的含义与代价：用召回率换速度 | H-PRE-23 | I-PRE-31 | `10-search/README.md:87`–`93`、`190`–`194` | 完整覆盖 | 无 | 无 | — |
| M15 | 图上的贪心搜索与局部最优 | H-PRE-24；H-DB-44 | I-IDX-20 | `10-search/README.md:95`–`111`；`10-search/03-graph/greedy.cpp` | 完整覆盖 | 无 | 无 | — |
| M16 | 用优先队列保存「已发现但还没展开」的候选，用访问标记避免重复 | H-DB-44 `src/index/hnsw/hnsw_impl.cpp:94`–`125` | I-IDX-06、I-IDX-09 | `10-search/README.md:113`–`129`；`10-search/03-graph/frontier.cpp` | 完整覆盖 | 无 | 无 | — |
| M17 | 单层搜索的完整形式：一个按距离从小到大的候选堆，加一个容量为 ef 的结果堆；当最近的候选比结果堆里最差的还远时停止 | H-DB-44 `src/index/hnsw/hnsw_impl.cpp:94`–`125` | I-IDX-06、I-IDX-07、I-IDX-08、I-IDX-19 `src/storage/knn_index/knn_hnsw/hnsw_alg.cppm` | `10-search/README.md:135` 最后一句承认「没有模拟这个限制」；`source-guide/Hector.md:127` 提到 `ef_search` | 仅有提及 | `frontier.cpp` 会把所有可达的点走完，等于暴力搜索。真实的 `SearchLayer` 靠 ef 和终止条件才比暴力快，这是 HNSW 最核心的二十行代码。 | 新增 `10-search/03-graph/search_layer.cpp`：在 `frontier.cpp` 基础上加一个容量为 `ef` 的最大堆和终止判断，在一张 8 个点的图上分别用 `ef = 1` 和 `ef = 3` 运行，打印访问的点数和结果。 | P1 |
| M18 | 分层结构：上层点少、跨度大，从最高层的入口点逐层贪心下降，到第 0 层再做完整搜索 | H-PRE-24；H-DB-47 `src/index/hnsw/hnsw_impl.cpp:276`–`309` | I-IDX-20；I-IDX-18 | `10-search/README.md:131`–`135`；`10-search/03-graph/layers.cpp` | 基本覆盖 | 两层的换层过程讲清了。上层每层只保留一个最近点、第 0 层才用 ef 这一区别没有讲（依赖 M17）。 | 完成 M17 后，在 `layers.cpp` 的讲解里加一句并把下层的 `walk` 换成 M17 的函数。 | P2 |
| M19 | 每个点出现在哪些层：层数按指数分布随机产生，归一化因子是 1 除以 M 的自然对数；用固定种子保证可重复 | H-DB-43 `src/index/hnsw/hnsw_impl.cpp:25`–`44`；H-PRE-24 | I-IDX-03、I-IDX-04、I-IDX-05 | `10-search/README.md:131` 一句「真实实现还要决定每个点出现在哪些层」 | 仅有提及 | 学生不知道上层为什么点少。 | 新增 `10-search/03-graph/level.cpp`：用 `std::mt19937` 和公式 `floor(-ln(u) / ln(M))` 给 1000 个点生成层数，打印每层的点数，观察每升一层大约缩小到 M 分之一。 | P1 |
| M20 | 参数 M：每个点最多保留多少邻居，第 0 层是 2M；M 对内存、建图时间与召回率的影响 | H-DB-42 `src/index/hnsw/hnsw.cppm:80`–`84`；H-PRE-24 | I-IDX-02、I-IDX-22 | 检索为零；课程的图是手工连线 | 完全缺失 | 这是建索引时用户必须填的参数。 | 并入 M22 的练习，把 M 作为可改的常量。 | P1 |
| M21 | 启发式选邻居：一个候选只有在离新点比离任何已选邻居都近时才被选中，这样邻居会分散在各个方向 | H-DB-46 `src/index/hnsw/hnsw_impl.cpp:128`–`133`、`143` | I-IDX-13、I-IDX-14 | `10-search/README.md:131` 一句「邻居怎么选」 | 仅有提及 | 直接选最近的 M 个会让邻居挤在同一个方向，图的连通性变差。课程没有这个对比。 | 新增 `10-search/03-graph/select.cpp`：一维上的五个候选，分别用「取最近的两个」和启发式规则选邻居，打印两种结果。 | P1 |
| M22 | 插入一个新点的完整流程：定层数，从顶层下降到该层，在每一层搜索候选、选邻居、双向连边，对方超出上限时重新裁剪 | H-DB-47 `src/index/hnsw/hnsw_impl.cpp:227`–`274` | I-IDX-13、I-IDX-14、I-IDX-15、I-IDX-20 | 检索为零；课程的三张图都是手工给定的 | 完全缺失 | 课程只讲了查询，没有讲图是怎样建出来的。学生无法理解 Hector 的 `Insert` 和 Infinity 的 `Build`。 | 新增 `10-search/03-graph/insert.cpp`：只用一层，依次插入 6 个一维点，每插入一个就打印邻接表。用到 M17 的搜索函数和 M21 的选邻函数，总长度控制在 60 行以内。 | P1 |
| M23 | HNSW 的存储结构：邻接表怎样放进连续内存，第 0 层定长、高层按需分配 | H-DB-42 `src/index/hnsw/hnsw.cppm:80`–`84` | I-IDX-21 到 I-IDX-24、I-IDX-27 `src/storage/knn_index/knn_hnsw/data_store/` | 课程用 `std::vector<std::vector<int>>` | 部分覆盖 | 教学用的嵌套数组没有问题，但没有说明真实工程为什么不这样存。 | 在第 10 章第 3 节末尾加一段说明：嵌套数组每个点一次分配，真实工程把第 0 层放进一整块定长记录。 | P2 |
| M24 | 访问标记的两种做法：每次搜索新建一个布尔数组，或者用轮次号避免清零 | H-DB-45 `src/index/hnsw/hnsw_impl.cpp:47`–`57` | I-IDX-09 | `10-search/03-graph/frontier.cpp` 的 `seen` 是每次新建的 | 部分覆盖 | 轮次号的做法没有讲。 | 在 M17 的练习后加一道思考题并指向 Hector 的 `VisitedList`。 | P3 |
| M25 | 并发建图：每个顶点一把锁，入口点由单独的互斥锁保护；离线并行建图 | H-DB-49 `src/index/hnsw/hnsw_impl.cpp:188`–`225` | I-IDX-15 到 I-IDX-18、I-IDX-28、I-IDX-38 | 检索为零 | 完全缺失 | 依赖第 8 章的锁和 M22 的插入流程。 | 完成 M22 后，在 `source-guide/` 两份导读里各加一段指引，不需要练习。 | P2 |
| M26 | 图中已删除节点的清理 | H-DB-50 `src/index/hnsw/hnsw_impl.cpp:330`–`352` | — | 检索为零 | 完全缺失 | 属于进阶内容。 | 第一遍可跳过。 | P3 |
| M27 | 图索引的持久化：保存格式、把指针改写成偏移、用内存映射零拷贝加载 | H-DB-27 | I-IDX-25、I-IDX-26、I-IDX-34、I-IDX-35、I-IDX-36 | 检索为零 | 完全缺失 | 依赖 L 文件的内存映射一行。 | 在 L07 的练习后加一句说明：指针写进文件没有意义，所以要换成偏移。 | P2 |
| M28 | 搜索时的缓存预取 | — | I-IDX-10、I-IDX-11 | 检索为零 | 完全缺失 | 见 O 文件预取一行。 | 与 O 文件对应行合并处理。 | P3 |

## 四、分桶索引与量化

| 编号 | 知识点 | Hector 证据 | Infinity 证据 | 学习工程对应文件 | 覆盖状态 | 缺少什么 | 建议如何补充 | 优先级 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| M29 | 分桶索引（IVF）的查询：先比较各个中心，只扫描最近的 nprobe 个桶；为什么会漏掉最近的点 | — | I-IDX-43、I-IDX-44 `src/storage/knn_index/knn_ivf/ivf_index_storage.cppm` | `10-search/README.md:87`–`93`；`10-search/02-ranking/buckets.cpp`；`source-guide/Infinity.md:122` | 完整覆盖 | 无 | 无 | — |
| M30 | 中心是怎样得到的：k-means 聚类（反复「把点分给最近的中心、把中心移到组内平均值」），簇数与迭代上限，训练集抽样，空簇处理 | — | I-IDX-39 到 I-IDX-42、I-IDX-45 `src/storage/knn_index/knn_ivf/kmeans_partition.cppm` | `buckets.cpp` 的中心是直接给出的；检索 `k-means`、「聚类」为零 | 完全缺失 | 课程只讲了分好桶以后怎么查，没有讲桶是怎样分出来的。 | 新增 `10-search/02-ranking/kmeans.cpp`：6 个一维点、2 个中心，迭代三轮，每轮打印中心位置和分组。 | P2 |
| M31 | 标量量化：把浮点数按比例映射成 8 位整数，误差来自舍入 | H-DB-35 `src/distance/metric_impl.cpp:69`–`97`；H-PRE-25 | I-QNT-12 | `10-search/README.md:137`–`145`；`10-search/04-quantization/int8.cpp` | 完整覆盖 | 无 | 无 | — |
| M32 | 量化粗排加精确重排：先用压缩后的向量多取一些候选，再用原始向量重新打分 | H-DB-51 `src/index/hnsw/int8.cppm:33`–`57` | I-FUS-01；I-QNT-10 | `10-search/README.md:147`–`154`；`10-search/04-quantization/rerank.cpp`；`source-guide/Hector.md:122` | 完整覆盖 | 无 | 无 | — |
| M33 | 在量化后的整数上直接算距离（整数点积），以及用更宽的类型累加避免溢出 | H-DB-35；H-DB-36 `src/distance/metric_impl.cpp:101`–`107`；H-DEP-11（`vdotq_s32`） | I-QNT-05 | `rerank.cpp` 只比较了一维的整数差 | 部分覆盖 | 没有「两个 `int8_t` 数组求点积，结果要用 `int32_t` 装」的例子。127 乘 127 已经超过 `int8_t` 的范围，这是初学者容易写错的地方。 | 在 `int8.cpp` 后加一个十行的整数点积函数，先故意用 `std::int8_t` 累加看错误结果，再改成 `std::int32_t`。 | P2 |
| M34 | 每条向量各自的缩放与偏移（局部自适应量化，LVQ）：先减均值，再按这一条向量自己的范围量化 | — | I-QNT-01 到 I-QNT-06 `src/storage/knn_index/knn_hnsw/data_store/lvq_vec_store.cppm` | `10-search/README.md:141`–`143` 提到「单独记住这行每格代表多大」 | 部分覆盖 | 课程已经是「每行一个步长」，离 LVQ 只差「先减去均值」一步，但没有点出这个名字和这一步。 | 在 `int8.cpp` 讲解后加一段：Infinity 的 LVQ 在此基础上先减去全局均值，并指向源码。 | P3 |
| M35 | 乘积量化（PQ）：把向量切成若干段，每段各自聚类，用质心编号代替原值；查询时先算好查询与各质心的距离表 | — | I-QNT-11、I-QNT-13 到 I-QNT-16 `src/storage/knn_index/knn_ivf/ivf_index_storage_impl.cpp` | 检索「乘积量化」「PQ」为零 | 完全缺失 | 依赖 M30 的 k-means。 | 完成 M30 后可选补一个四维向量切成两段的例子。第一遍可跳过。 | P3 |
| M36 | 一比特量化（RaBitQ）与随机旋转 | — | I-QNT-07、I-QNT-08、I-QNT-09 | 检索为零 | 完全缺失 | 属于较新的研究成果，数学门槛高。 | 第一遍跳过，在源码导读标注。 | P3 |
| M37 | 磁盘图索引（DiskANN 与 Vamana）：入口点取中心点、RobustPrune 裁剪、磁盘上的束搜索 | — | I-IDX-54 到 I-IDX-58 | 检索为零 | 完全缺失 | 理解 M21 以后可以类比阅读。 | 第一遍跳过。 | P3 |

## 五、稀疏向量与全文检索

| 编号 | 知识点 | Hector 证据 | Infinity 证据 | 学习工程对应文件 | 覆盖状态 | 缺少什么 | 建议如何补充 | 优先级 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| M38 | 稀疏向量的表示与内积：两组有序位置上的双指针合并 | H-DB-52 `src/common/types.cppm:41`–`47`；`src/index/flat_sparse_index_impl.cpp` | I-PRE-33；I-SPA-07 | `10-search/README.md:156`–`168`；`10-search/05-sparse/overlap.cpp`；`source-guide/Hector.md:123` | 完整覆盖 | 无 | 无 | — |
| M39 | 倒排索引：每个词对应一份「行号加权重」的列表 | H-DB-53 `src/index/inverted.cppm:26`–`42`；H-PRE-26 | I-PRE-32；I-FTS-05；I-SPA-05 | `10-search/README.md:170`–`172`；`10-search/05-sparse/inverted.cpp` | 完整覆盖 | 无 | 无 | — |
| M40 | 逐项累加（一次处理一个词，把分数记到每一行上） | H-DB-54 `src/index/inverted_impl.cpp:60`–`61` | I-SPA-07 `src/storage/knn_index/sparse/linscan_alg.cppm` | `10-search/README.md:172`；`10-search/05-sparse/inverted.cpp` | 完整覆盖 | 无 | 无 | — |
| M41 | 上界剪枝（WAND）：每个词记下自己能贡献的最高分，如果一行可能得到的最高分还不如当前第 k 名，就整行跳过 | H-DB-55 `src/index/inverted_impl.cpp:81`–`146`；H-TST-13 | I-FTS-28、I-FTS-35、I-FTS-36、I-FTS-37、I-FTS-38；I-SPA-01 到 I-SPA-04 | `source-guide/Hector.md:124` 一句 | 仅有提及 | 这是 Hector 稀疏检索和 Infinity 全文、稀疏检索共用的核心思想，也是倒排索引比暴力扫描快的原因。课程的倒排例子把每个词的每一行都加了一遍。 | 新增 `10-search/05-sparse/upper_bound.cpp`：两个词、五行，先算每个词的最高权重，再只找第 1 名；循环里打印「这一行最多得几分，当前第一名几分，因此跳过」。不必实现完整的 WAND，只演示上界判断。 | P1 |
| M42 | 按块记录最大值的倒排（block-max），块级跳过 | — | I-FTS-13、I-FTS-36；I-SPA-02、I-SPA-05 | 检索为零 | 完全缺失 | 是 M41 的细化。 | 在 M41 的讲解后加一段说明即可。 | P3 |
| M43 | BM25 打分：词频、逆文档频率、文档长度归一化，参数 k1 与 b | H-PRE-26；H-DB-61 `clients/python/hector_client/bm25.py:35`–`68` | I-PRE-32；I-FTS-25、I-FTS-26、I-FTS-27 `src/storage/invertedindex/search/bm25_ranker.cppm` | `source-guide/Infinity.md:126` 说到「词出现的次数、包含它的文档数和文本长度」；检索 `BM25` 在课程正文中为零 | 仅有提及 | 课程倒排例子里的权重是直接给出的。学生不知道这些权重在全文检索里是怎样从文本算出来的。 | 新增 `10-search/05-sparse/bm25.cpp`：三篇各五六个词的文档，手算一个词的逆文档频率和一篇文档的得分，再用程序核对。讲义说明出现次数从 1 增加到 2 时得分增加很多，从 10 增加到 11 时几乎不变。 | P1 |
| M44 | 分词：把文本切成词项，分词器接口，中文分词 | — | I-FTS-04、I-FTS-40、I-FTS-41 `src/common/analyzer/analyzer.cppm:59` | `11-frameworks/query/` 用空格切分查询文本；检索「分词」为零 | 部分覆盖 | 按空格切词出现过，但没有和全文检索联系起来。 | 在 M43 的例子里用 `std::istringstream` 按空格切词，并加一句：中文没有空格，所以 Infinity 接入了 cppjieba。 | P2 |
| M45 | 倒排列表的压缩：文档号增量编码、变长字节编码、按 128 条分块、跳表 | — | I-FTS-07 到 I-FTS-15 | 检索为零 | 完全缺失 | 属于全文索引的存储格式细节。 | 可选。新增一个十几行的增量编码例子：`{3, 7, 8, 20}` 存成 `{3, 4, 1, 12}`。 | P3 |
| M46 | 词典结构（有限状态转换器 FST）与内存词典 | — | I-FTS-03、I-FTS-16 到 I-FTS-19 | 检索为零 | 完全缺失 | 数据结构门槛高。 | 第一遍跳过。 | P3 |
| M47 | 查询迭代器：「跳到不小于某个文档号的下一个文档」接口，AND、OR、AND NOT、短语查询的组合 | H-DB-55（WAND 里用 `lower_bound` 移动游标） | I-FTS-29 到 I-FTS-34、I-FTS-39 `src/storage/invertedindex/search/doc_iterator.cppm` | `10-search/05-sparse/overlap.cpp` 的双指针就是两个列表求交集的最简形式；讲义没有推广 | 部分覆盖 | 没有「多个列表求交集时，落后的一方直接跳到领先一方的位置」这一步。 | 在 `overlap.cpp` 后加一个变体：把「前进一步」换成 `std::lower_bound` 跳转，并打印比较次数。 | P2 |
| M48 | 全文索引的构建流程：内存索引、落盘、外部归并、段合并时重定位文档号 | — | I-FTS-01、I-FTS-02、I-FTS-06、I-FTS-20 到 I-FTS-24 | 检索为零 | 完全缺失 | 属于 Infinity 全文索引的工程实现。 | 第一遍跳过。 | P3 |
| M49 | Infinity 的稀疏索引 BMP 与文档重排 | — | I-SPA-01 到 I-SPA-06、I-SPA-08、I-SPA-09 | 检索为零 | 完全缺失 | 理解 M41 与 M42 以后可以类比阅读。 | 第一遍跳过。 | P3 |

## 六、多路融合、多向量、二级索引与评测

| 编号 | 知识点 | Hector 证据 | Infinity 证据 | 学习工程对应文件 | 覆盖状态 | 缺少什么 | 建议如何补充 | 优先级 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| M50 | 倒数排名融合（RRF）：公式与常数 60 | H-DB-58 `src/core/fusion_impl.cpp:21`–`44` | I-PRE-34；I-FUS-02、I-FUS-03 | `10-search/README.md:174`–`184`；`10-search/06-fusion/rrf.cpp`；`source-guide/Hector.md:125` | 完整覆盖 | 无 | 无 | — |
| M51 | 一次混合查询的完整流程：每一路各取多少候选，融合，去重，截断到最终条数 | H-DB-57 `src/core/table_impl.cpp:543`–`618`；H-DB-58 | I-FUS-04、I-FUS-05、I-FUS-06（加权求和、分数归一化、重排） | `source-guide/Hector.md:127` 的「试一试」讨论了每路候选数；课程代码只有融合这一步 | 部分覆盖 | 「每一路要多取一些」的原因、加权求和这种替代做法都没有例子。 | 在 `rrf.cpp` 后加一个实验：两路各只取 1 条与各取 3 条，比较融合后的第一名是否相同。 | P2 |
| M52 | 多向量检索与 MaxSim | — | I-PRE-33；I-IDX-59 到 I-IDX-62、I-IDX-68 | `10-search/README.md:186`–`188`；`10-search/06-fusion/maxsim.cpp`；`source-guide/Infinity.md:125` | 完整覆盖 | 无 | 无 | — |
| M53 | 召回率的计算 | H-PRE-23；H-TST-13；H-TST-21 | I-PRE-31；I-TST-12 | `10-search/README.md:190`–`194`；`10-search/06-fusion/recall.cpp` | 完整覆盖 | 无 | 无 | — |
| M54 | 二级索引与粗过滤：学习索引（PGM）、最小最大值过滤、布隆类过滤器、低基数列用位图 | — | I-SEC-01 到 I-SEC-09 | 检索为零 | 完全缺失 | 这些结构加速的是标量过滤条件，不影响理解向量检索主线。 | 可选。新增一个最小最大值过滤的例子：每个块记下年份的最小值和最大值，查询 `year >= 2024` 时整块跳过。 | P3 |
| M55 | 客户端侧的文本编码（把文本变成稀疏向量或稠密向量）不在数据库内部完成 | H-DB-61 `clients/python/hector_client/bm25.py:35`–`68`；H-DEP-13 | — | 检索为零 | 完全缺失 | 学生可能以为向量是数据库算出来的。 | 在第 10 章开头加一句说明向量的来源。 | P3 |
