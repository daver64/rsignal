# rsignal

A tiny header-only signal/slot helper with an optional thread-safe dispatcher for queued callbacks. Suitable for small projects that need lightweight eventing without a full framework.

## Features
- Direct and queued connections via a simple `Dispatcher`
- Grouped connections for bulk disconnects
- Thread-safe emission and connection management
- Header-only: just include `include/rsignal.h`

## Getting started
Clone or copy the headers, then build the test harness:

```bash
g++ -std=c++17 -pthread test.cpp -o test
./test
```

## Usage example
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

## License
This project is provided under the MIT License. See [LICENSE](LICENSE).
