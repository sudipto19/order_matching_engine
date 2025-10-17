# Orderbook

A limit order matching engine implementation in C++20.

## What it does

This is an orderbook that matches buy and sell orders. It supports different order types and maintains price-time priority.

## Building

Compile with g++:

```bash
g++ -std=c++20 -o orderbook.exe main.cpp Orderbook.cpp -I. -O2
```

Or open `Orderbook.sln` in Visual Studio.

## Running tests

Compile the test runner:

```bash
g++ -std=c++20 -o test_runner.exe simple_test.cpp Orderbook.cpp -I. -O2
./test_runner.exe
```

Test files are in `OrderbookTest/TestFiles/`. Format is:
- `A` = Add order
- `C` = Cancel order  
- `M` = Modify order
- `R` = Expected result

Example:
```
A B GoodTillCancel 100 10 1    # Add buy order at price 100
A S GoodTillCancel 100 10 2    # Add sell order at price 100 (matches!)
R 0 0 0                         # Expect 0 orders remaining
```

## Order types

- **GoodTillCancel** - Stays in the book until filled or cancelled
- **FillAndKill** - Fill what you can immediately, cancel the rest
- **FillOrKill** - Fill completely or cancel the entire order
- **GoodForDay** - Automatically cancelled at end of day
- **Market** - Execute at best available price

## Project structure

- `Orderbook.h/cpp` - Main orderbook implementation
- `Order.h` - Order class
- `Trade.h` - Trade information
- `main.cpp` - Basic entry point (currently minimal)
- `simple_test.cpp` - Test runner
- `OrderbookTest/` - Test suite with test cases

## Notes

The main program doesn't do much by itself. Run the tests to see it in action.
