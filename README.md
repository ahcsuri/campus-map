# URI Campus Map

CSC 212 walking map for URI's Kingston campus.

## macOS

In Terminal or the VS Code terminal, run `xcode-select --install` if you need Apple's Command Line Tools. Wait for installation to finish.

Clone the project once. Skip this step if it's already on your Desktop.

```sh
cd ~/Desktop
git clone https://github.com/ahcsuri/campus-map.git
```

Enter the project folder, compile and run the map.

```sh
cd ~/Desktop/campus-map
g++ -std=c++17 -O2 src/*.cpp -o campus
./campus --open
```

On macOS, `g++` usually runs Apple Clang. For [GNU G++](https://formulae.brew.sh/formula/gcc), run `brew install gcc` and use `g++-16` above.

If the map doesn't open, go to [localhost:8080](http://localhost:8080). Press Ctrl+C in Terminal to stop.

## Windows

Install MinGW-w64, then double-click `start.cmd`. It builds the C++ server with `g++` and opens the map.

[Map data and credits](data/README.md)
