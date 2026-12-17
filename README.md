# URI Campus Map

CSC 212 walking map for URI's Kingston campus. Run the commands from the project folder.

## macOS

Install [GNU G++](https://formulae.brew.sh/formula/gcc) with `brew install gcc` if needed.

```sh
g++-16 -std=c++17 -O2 src/*.cpp -o campus
./campus --open
```

If the map doesn't open, go to [localhost:8080](http://localhost:8080). Press Ctrl+C in Terminal to stop.

## Windows

Install MinGW-w64, then double-click `start.cmd`. It builds the C++ server with `g++` and opens the map.

[Map data and credits](data/README.md)
