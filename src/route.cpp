#include "dijkstra.hpp"
#include "server.h"
#include <algorithm>
#include <charconv>
#include <chrono>
#include <fstream>
#include <iostream>
#include <regex>
#include <set>
#include <sstream>
#include <stdexcept>

struct Walkway {
    int from, to, centimeters, stairs;
};

struct Campus {
    int vertices = 0;
    std::vector<Walkway> edges;
    std::set<int> places;
};

std::string readFile(const std::string& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) throw std::runtime_error("Cannot open " + path + ". Run from the project folder.");
    std::ostringstream contents;
    contents << file.rdbuf();
    return contents.str();
}

// Walkways are the four-number rows in campus.json. Keep their order for closures.
Campus loadCampus(const std::string& data) {
    Campus campus;
    const std::regex edge(R"(\[\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)\s*,\s*([01])\s*\])");
    const std::regex place(R"("vertex"\s*:\s*(\d+))");
    const std::sregex_iterator end;
    for (std::sregex_iterator it(data.begin(), data.end(), edge); it != end; ++it) {
        const auto& row = *it;
        int a = std::stoi(row[1]), b = std::stoi(row[2]);
        campus.edges.push_back({a, b, std::stoi(row[3]), std::stoi(row[4])});
        campus.vertices = std::max({campus.vertices, a + 1, b + 1});
    }
    for (std::sregex_iterator it(data.begin(), data.end(), place); it != end; ++it)
        campus.places.insert(std::stoi((*it)[1]));
    if (campus.places.empty() || *campus.places.rbegin() >= campus.vertices)
        throw std::runtime_error("Invalid campus data");
    return campus;
}

int readId(const std::string& text) {
    int id;
    const char* end = text.data() + text.size();
    auto result = std::from_chars(text.data(), end, id);
    if (result.ec != std::errc{} || result.ptr != end || id < 0)
        throw std::invalid_argument("Invalid ID");
    return id;
}

// Both searches use the same graph after stairs and closed paths are filtered.
Graph buildGraph(const Campus& campus, bool avoidStairs, const std::string& closed) {
    std::vector<bool> blocked(campus.edges.size());
    // URLSearchParams encodes commas as %2C.
    static const std::regex comma("%2[Cc]");
    std::istringstream ids(std::regex_replace(closed, comma, ","));
    std::string value;
    while (std::getline(ids, value, ',')) {
        size_t id = readId(value);
        if (id >= blocked.size()) throw std::invalid_argument("Unknown walkway");
        blocked[id] = true;
    }

    Graph graph(campus.vertices);
    for (size_t i = 0; i < campus.edges.size(); ++i) {
        const auto& edge = campus.edges[i];
        if (blocked[i] || (avoidStairs && edge.stairs)) continue;
        addWalkway(graph, edge.from, edge.to, edge.centimeters);
    }
    return graph;
}

void printArray(std::ostream& out, const std::vector<int>& values) {
    out << '[';
    for (size_t i = 0; i < values.size(); ++i) {
        if (i) out << ',';
        out << values[i];
    }
    out << ']';
}

// Time just the searches, then send the path and replay data to the map.
std::string route(const Graph& graph, int start, int goal) {
    using Clock = std::chrono::steady_clock;
    using Micros = std::chrono::duration<double, std::micro>;
    auto before = Clock::now();
    Result scan = shortestPath(graph, start, goal, Method::Scan);
    auto middle = Clock::now();
    Result heap = shortestPath(graph, start, goal, Method::Heap);
    auto after = Clock::now();
    if (scan.centimeters != heap.centimeters || scan.path != heap.path ||
        scan.settled != heap.settled)
        throw std::logic_error("algorithms disagree");

    std::ostringstream out;
    out << "{\"centimeters\":" << heap.centimeters
        << ",\"scanUs\":" << Micros(middle - before).count()
        << ",\"heapUs\":" << Micros(after - middle).count()
        << ",\"scanVisits\":" << scan.scanVisits
        << ",\"updates\":" << heap.heapUpdates
        << ",\"edgesChecked\":" << heap.edgesChecked
        << ",\"path\":";
    printArray(out, heap.path);
    out << ",\"settled\":";
    printArray(out, heap.settled);
    out << '}';
    return out.str();
}

int main(int argc, char* argv[]) {
    try {
        bool openBrowser = argc > 1 && std::string(argv[1]) == "--open";
        const std::map<std::string, Response> files = {
            {"/", {"text/html", readFile("web/index.html")}},
            {"/app.js", {"text/javascript", readFile("web/app.js")}},
            {"/map.js", {"text/javascript", readFile("web/map.js")}},
            {"/style.css", {"text/css", readFile("web/style.css")}},
            {"/campus.json", {"application/json", readFile("data/campus.json")}},
            {"/map.json", {"application/json", readFile("data/map.json")}}
        };
        const Campus campus = loadCampus(files.at("/campus.json").body);
        serve(8080, [&](const Request& req) -> Response {
            auto file = files.find(req.path == "/index.html" ? "/" : req.path);
            if (file != files.end()) return file->second;
            if (req.path != "/route") return {"text/plain", "Not found", "404 Not Found"};

            auto args = req.query;
            int start = readId(args["start"]), goal = readId(args["goal"]);
            if (!campus.places.count(start) || !campus.places.count(goal))
                throw std::invalid_argument("Unknown location");
            auto graph = buildGraph(campus, args["stairs"] == "avoid", args["closed"]);
            return {"application/json", route(graph, start, goal)};
        }, openBrowser);
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
