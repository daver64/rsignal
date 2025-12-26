# rsignal

Tiny header-only C++17 signal/slot helper with an optional thread-safe dispatcher for queued callbacks. Good for lightweight eventing in tools, games, and utilities where you do not want a full framework.

## Why rsignal?
- Header-only: drop `include/rsignal.h` into your include path.
- Direct or queued delivery: dispatch immediately or hop across threads via `Dispatcher`.
- Grouped connections: bulk-disconnect related listeners.
- Simple API: a single `Signal` type and a small `Dispatcher`.

## Requirements
- C++17 or newer
- Threads: link with `-pthread` (or platform equivalent)

## Install
Copy `include/rsignal.h` into your project, or add `include/` to your compiler include path:

```bash
g++ -std=c++17 -pthread -Iinclude your_app.cpp
```

## Quick start
```cpp
#include "include/rsignal.h"
#include <iostream>

int main() {
    Dispatcher dispatcher;
    Signal<int> sig;

    sig.connect([](int v) { std::cout << "direct: " << v << "\n"; });
    sig.connect(
        [](int v) { std::cout << "queued: " << v << "\n"; },
        ConnectionType::Queued,
        &dispatcher
    );

    sig(42);
    while (!dispatcher.empty()) {
        dispatcher.run_one();
    }
}
```

## Examples

### Grouped connections and bulk disconnect
```cpp
Signal<int, std::string> sig;
int ui_group = 1;

sig.connect(
    [](int code, const std::string& text) {
        std::cout << "ui: " << code << " " << text << "\n";
    },
    ConnectionType::Direct,
    nullptr,
    ui_group
);

sig(1, "hello");
sig.disconnect_group(ui_group); // remove every UI listener at once
sig(2, "only non-ui listeners remain");
```

### Crossing threads with queued delivery
```cpp
Dispatcher dispatcher;
Signal<std::string> job_done;
std::atomic<bool> running{true};

// Worker thread does the heavy lifting
std::thread worker([&] {
    job_done("started");
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    job_done("finished");
    running = false;
});

// UI/main thread consumes via the dispatcher
job_done.connect(
    [](const std::string& status) {
        std::cout << "status: " << status << "\n";
    },
    ConnectionType::Queued,
    &dispatcher
);

while (running || !dispatcher.empty()) {
    dispatcher.run_one();
}

worker.join();
```

### GUI-style handoff to the main thread
Use the dispatcher as a tiny bridge from background threads into a GUI thread that must own UI updates. Here the GUI thread pumps its own loop and drains the dispatcher each frame.

```cpp
Dispatcher ui_dispatcher;
Signal<std::string> notify_ui;
std::atomic<bool> open{true};

// Simulated GUI thread
std::thread gui([&] {
    while (open) {
        poll_gui_events();          // your GUI framework's event pump
        ui_dispatcher.run_one();    // execute at most one queued slot this tick
        render_frame();
    }
});

// Worker thread posts updates to the GUI thread
std::thread worker([&] {
    notify_ui("loading...");
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    notify_ui("ready");
    open = false;
});

notify_ui.connect(
    [](const std::string& text) {
        update_label(text); // safe: runs on the GUI thread
    },
    ConnectionType::Queued,
    &ui_dispatcher
);

worker.join();
gui.join();
```

### Minimal blocking event loop
`Dispatcher::run()` blocks until work arrives and keeps running forever. Useful for service-style threads:
```cpp
Dispatcher dispatcher;
std::thread loop([&]{ dispatcher.run(); });

Signal<> tick;
tick.connect([]{ std::cout << "tick\n"; }, ConnectionType::Queued, &dispatcher);
tick();

// stop by exiting the process or adding your own stopping logic
loop.join();
```

## API cheatsheet
- `Signal<Args...>`
  - `connect(slot, type = ConnectionType::Direct, dispatcher = nullptr, group = 0)`
  - `disconnect_group(int group)`
  - `disconnect_all()`
  - `emit(args...)` or `operator()(args...)`
- `ConnectionType`: `Direct` (invoke immediately) or `Queued` (enqueue to a `Dispatcher`).
- `Dispatcher`
  - `post(std::function<void()>)`: enqueue a task.
  - `run_one()`: execute a single pending task if available (non-blocking).
  - `run()`: blocking loop that waits for and executes tasks.
  - `empty()`: check if any tasks remain.

## Build and test
Run the bundled test harness:

```bash
g++ -std=c++17 -pthread test.cpp -o test
./test
```

## License
MIT. See [LICENSE](LICENSE).
