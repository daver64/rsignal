#pragma once

#include <functional>
#include <vector>
#include <queue>
#include <mutex>
#include <condition_variable>
#include <algorithm>
#include <stdexcept>

//
// Connection type
//
enum class ConnectionType {
    Direct,
    Queued
};

//
// Dispatcher: simple thread-safe task queue
//
class Dispatcher {
public:
    Dispatcher() = default;
    Dispatcher(const Dispatcher&) = delete;
    Dispatcher& operator=(const Dispatcher&) = delete;

    void post(std::function<void()> fn) {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            queue_.push(std::move(fn));
        }
        cv_.notify_one();
    }

    // Non-blocking: execute one pending task if available
    void run_one() {
        std::function<void()> fn;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            if (queue_.empty())
                return;
            fn = std::move(queue_.front());
            queue_.pop();
        }
        fn();
    }

    // Blocking event loop
    void run() {
        for (;;) {
            std::function<void()> fn;
            {
                std::unique_lock<std::mutex> lock(mutex_);
                cv_.wait(lock, [&]{ return !queue_.empty(); });
                fn = std::move(queue_.front());
                queue_.pop();
            }
            fn();
        }
    }

    bool empty() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return queue_.empty();
    }

private:
    mutable std::mutex mutex_;
    std::condition_variable cv_;
    std::queue<std::function<void()>> queue_;
};

//
// Signal
//
template<typename... Args>
class Signal {
public:
    using Slot = std::function<void(Args...)>;

    struct Connection {
        Slot slot;
        ConnectionType type;
        Dispatcher* dispatcher;
        int group;
    };

    Signal() = default;
    Signal(const Signal&) = delete;
    Signal& operator=(const Signal&) = delete;

    // Connect a slot
    void connect(
        Slot slot,
        ConnectionType type = ConnectionType::Direct,
        Dispatcher* dispatcher = nullptr,
        int group = 0
    ) {
        if (type == ConnectionType::Queued && dispatcher == nullptr)
            throw std::logic_error("Queued connection requires dispatcher");

        std::lock_guard<std::mutex> lock(mutex_);
        connections_.push_back({std::move(slot), type, dispatcher, group});
    }

    // Remove all connections belonging to a group
    void disconnect_group(int group) {
        std::lock_guard<std::mutex> lock(mutex_);
        connections_.erase(
            std::remove_if(
                connections_.begin(),
                connections_.end(),
                [&](const Connection& c) { return c.group == group; }
            ),
            connections_.end()
        );
    }

    // Remove all connections
    void disconnect_all() {
        std::lock_guard<std::mutex> lock(mutex_);
        connections_.clear();
    }

    // Emit the signal
    void emit(Args... args) {
        std::vector<Connection> snapshot;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            snapshot = connections_;
        }

        for (auto& c : snapshot) {
            if (c.type == ConnectionType::Direct) {
                c.slot(args...);
            } else {
                c.dispatcher->post(
                    std::bind(c.slot, args...)
                );
            }
        }
    }

    // Convenience operator
    void operator()(Args... args) {
        emit(std::forward<Args>(args)...);
    }

private:
    std::mutex mutex_;
    std::vector<Connection> connections_;
};
