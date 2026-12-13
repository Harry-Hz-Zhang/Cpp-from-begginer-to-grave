// 这个示例回答：写入者还没提交时，读者看到什么？时间戳又是谁分配的？
#include <iostream>
#include <vector>

struct Version {
    int commit_time;  // 0 表示这个版本已经写进数组，但是还没有提交。
    int score;
};

// 全局只有一个时钟。每次提交把它加一，并把新的时刻盖在版本上。
int clock_now = 1;
std::vector<Version> history{{1, 4}};  // 时刻 1 提交的第一个版本，分数是 4。

// 读者只看「提交时刻不晚于自己开始时刻」的版本里最新的那一个。
int read(int begin_time) {
    int score = 0;
    for (const Version& version : history) {
        if (version.commit_time != 0 && version.commit_time <= begin_time) {
            score = version.score;
        }
    }
    return score;
}

int main() {
    const int early_reader = clock_now;  // 这位读者在时刻 1 开始，之后一直按时刻 1 读。

    history.push_back({0, 6});  // 写入者把 6 放进了数组，还没有提交。
    std::cout << "uncommitted: early=" << read(early_reader) << " new=" << read(clock_now) << '\n';

    history.back().commit_time = ++clock_now;  // 提交：时钟走到 2，新版本盖上时刻 2。
    const int late_reader = clock_now;         // 这位读者在提交之后才开始。
    std::cout << "committed: early=" << read(early_reader) << " late=" << read(late_reader) << '\n';
}
