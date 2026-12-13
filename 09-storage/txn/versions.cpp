#include <iostream>

struct Version {
    int begin;  // 从这个时刻开始，这个版本可见。
    int end;    // 到了这个时刻，就不再显示这个版本。
    int score;
};

int main() {
    // 同一条记录在时刻 12 从 4 分改成 6 分，在时刻 20 删除。
    const Version history[]{{8, 12, 4}, {12, 20, 6}};
    for (int time : {10, 12, 15}) {
        for (const Version& version : history) {
            if (version.begin <= time && time < version.end) {
                std::cout << "at" << time << '=' << version.score << '\n';
            }
        }
    }
}
