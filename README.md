# Order Book and Matching Engine

A limit order book and matching engine in C++. It supports limit orders, market orders, partial fills and cancels, and matches by best price, then oldest order.

[**Browser Demo**](https://YOUR_USERNAME.github.io/YOUR_REPO/web/) - The C++ engine, compiled to WebAssembly, with simulated traders.


## How it works

The book keeps two lists of waiting orders: buys (bids) and sells (asks). Each side is grouped by price, and orders at the same price wait in line, oldest first.

When an order arrives:

1. If the best price on the other side is good enough, it trades there, oldest order first.
2. It moves to the next best price until it's filled, or no price is good enough.
3. If it's a limit order, any unfilled shares wait in the book. If it's a market order, they're dropped.

Trades happen at the waiting order's price. A waiting order can be canceled at any time by its ID.


## Performance

Each row shows a change in one part of the implementation (in bold).

| Implementation | million actions/s | median | 99th percentile |
|---|---|---|---|
| Price Levels - Red-black tree<br>Orders at a Price - Linked list<br>Order Lookup by ID - Hash table | 11.7 | 90 ns | 314 ns |
| Price Levels - Red-black tree<br>Orders at a Price - Linked list<br>Order Lookup by ID - Hash table **w/ space reserved** | 14.4 | 81 ns | 275 ns |
| Price Levels - **Array indexed by price**<br>Orders at a Price - Linked list<br>Order Lookup by ID - Hash table w/ space reserved | 21.5 | 56 ns | 299 ns |
| Price Levels - Array indexed by price<br>Orders at a Price - Linked list **in a preallocated pool**<br>Order Lookup by ID - Hash table w/ space reserved | 22.6 | 50 ns | 185 ns |
| Price Levels - Array indexed by price<br>Orders at a Price - Linked list in a preallocated pool<br>Order Lookup by ID - **Array indexed by ID** | 51.1 | 34 ns | 124 ns |

Measured on an Intel Core Ultra 7 155H with 1,000,000 generated actions: 55% limit orders, 5% market orders, and 40% cancels.

Overall Improvements:

- **4.4x more actions per second** (11.7 to 51.1 million actions/s)
- **62% lower median** (90 to 34 ns)
- **61% lower 99th percentile latency** (314 to 124 ns)


## Testing

- Unit tests cover matching, partial fills, cancels and rejected orders.
- A random test runs 30,000 operations through this book and a second, much simpler one. After every operation it compares the trades, best prices and quantities.


## Limitations

- Prices and order IDs have a fixed range, set when the book is created. Anything outside it is rejected.
- The ID array works well because IDs are small and count up. Large or random IDs would need a hash table.
- Tests and benchmarks use generated orders, not real market data.


## Build and Run

Needs CMake 3.20 or newer and a C++20 compiler.

Tests:

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

Benchmark:

```bash
cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release
cmake --build build-release --target benchmark
./build-release/benchmark
```

Browser Demo (using Emscripten):

```bash
emcc -std=c++20 -O2 --bind src/order_book.cpp web/wrapper.cpp -s MODULARIZE=1 -s EXPORT_NAME=createEngine -s ALLOW_MEMORY_GROWTH=1 -o web/engine.js
python3 -m http.server 8000 -d web
```

Then open http://localhost:8000.