#include <cstdio>
#include <iostream>

int main() {
    std::FILE* log = std::tmpfile();
    if (!log) {
        std::perror("tmpfile");
        return 1;
    }

    // 为了能直接读懂日志，先用文字写三行。每行记录序号和新分数。
    if (std::fputs("1 4\n2 6\n3 9\n", log) == EOF) {
        std::perror("fputs");
        return 1;
    }
    std::rewind(log);  // 回到文件开头，接下来只读文件里的内容。

    int score = 6;
    const int through = 2;  // 这份检查点已经保存了第 2 条修改。
    int number = 0, value = 0;
    while (std::fscanf(log, "%d %d", &number, &value) == 2) {
        if (number > through) {
            score = value;
            std::cout << "apply=" << number << " value=" << score << '\n';
        }
    }
    std::fclose(log);  // 关闭时系统自动删除临时文件。
}
