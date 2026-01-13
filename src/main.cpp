#include <iostream>
#include "thread_pool.hpp"

int main(void) {
    ThreadPool<std::function<int (void)>, int> tp;
    for (int i = 0; i < 10; i++) {
        std::future<int> f = tp.dispatch_task([i] { std::cout << std::this_thread::get_id() << ' ' << i << '\n'; return i; });
    }
}
