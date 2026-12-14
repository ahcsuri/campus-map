# URI Campus Map

CSC 212 walking map for URI's Kingston campus. Run the commands from the project folder.

## macOS

Install [GNU G++](https://formulae.brew.sh/formula/gcc) and Python with `brew install gcc python` if needed.

```sh
mkdir -p build
g++-16 -std=c++17 -O2 src/route.cpp src/dijkstra.cpp src/scan.cpp src/min_heap.cpp src/heap_search.cpp -o build/route
python3 server.py --open
```

## Windows

Install MinGW-w64 and Python 3, then double-click `start.cmd`. It compiles the router with `g++` and opens the map.

The map opens in preview mode while routing is in progress.

[Map data and credits](data/README.md)
