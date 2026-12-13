#include "lesson/distance.h"
#include <benchmark/benchmark.h>

static void MeasureDistance(benchmark::State& state) {
    // 框架决定重复多少轮，循环体里只放想测的计算。
    for (auto _ : state) {
        int result = lesson::squared_distance(2, 7);
        benchmark::DoNotOptimize(result); // 让编译器保留这次计算的结果。
    }
}

BENCHMARK(MeasureDistance);
