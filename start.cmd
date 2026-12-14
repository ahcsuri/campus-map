@echo off
setlocal
cd /d "%~dp0"
if not exist build mkdir build
g++ -std=c++17 -O2 src/route.cpp src/dijkstra.cpp src/scan.cpp src/min_heap.cpp src/heap_search.cpp -o build/route.exe || goto failed
python server.py --open || goto failed
exit /b 0
:failed
echo Check the setup steps in README.md.
pause
exit /b 1
