
#include <atomic>
#include <chrono>
#include <iostream>
#include <thread>

#include "include/rsignal.h"

int main() {
    Dispatcher dispatcher;
    Signal<int, std::string> sig;

    std::atomic<int> direct_count{0};
    std::atomic<int> queued_count{0};

    sig.connect(
        [&](int value, const std::string& text) {
            ++direct_count;
            std::cout << "[direct] value=" << value << " text=" << text << "\n";
        },
        ConnectionType::Direct,
        nullptr,
        1
    );

    sig.connect(
        [&](int value, const std::string& text) {
            ++queued_count;
            std::cout << "[queued] value=" << value << " text=" << text << "\n";
        },
        ConnectionType::Queued,
        &dispatcher,
        2
    );

    sig(1, "hello");
    sig(2, "world");

    while (!dispatcher.empty()) {
        dispatcher.run_one();
    }

    sig.disconnect_group(1);
    sig(3, "only queued remains");

    while (!dispatcher.empty()) {
        dispatcher.run_one();
    }

    sig.disconnect_all();
    sig(4, "no listeners");

    std::cout << "direct_count=" << direct_count.load() << " queued_count=" << queued_count.load() << "\n";
    return 0;
}
