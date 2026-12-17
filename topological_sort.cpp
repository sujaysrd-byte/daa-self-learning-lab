// Topological sorting by DFS, compared with Kahn's source-removal method.
// Run with no argument for keyboard input, or with: trace | test | perf
#include "lab_utils.h"
#include <algorithm>
#include <cstdlib>
#include <queue>
#include <vector>
using namespace std;

typedef vector<vector<int>> Graph;          // adjacency list
enum Colour { WHITE, GREY, BLACK };         // unvisited, on the DFS stack, finished
bool showSteps = false;

// Returns false when a back edge (a cycle) is found
bool dfs(const Graph& g, int u, vector<Colour>& colour, vector<int>& finished) {
    colour[u] = GREY;
    if (showSteps) cout << "enter " << u << '\n';
    for (int v : g[u]) {
        if (colour[v] == GREY) {            // edge back to the current path
            if (showSteps) cout << "back edge " << u << " -> " << v << ", cycle\n";
            return false;
        }
        if (colour[v] == WHITE && !dfs(g, v, colour, finished)) return false;
    }
    colour[u] = BLACK;
    finished.push_back(u);                  // everything reachable from u is finished
    if (showSteps) {
        cout << "finish " << u << ", finished list:";
        for (int x : finished) cout << ' ' << x;
        cout << '\n';
    }
    return true;
}

// Returns an empty vector when the graph has a cycle
vector<int> dfsSort(const Graph& g) {
    vector<Colour> colour(g.size(), WHITE);
    vector<int> finished;
    for (size_t u = 0; u < g.size(); ++u)
        if (colour[u] == WHITE && !dfs(g, u, colour, finished)) return {};
    reverse(finished.begin(), finished.end());
    return finished;
}

// Alternative: repeatedly remove a vertex that has no incoming edges
vector<int> kahnSort(const Graph& g) {
    vector<int> indegree(g.size(), 0), order;
    for (auto& row : g) for (int v : row) ++indegree[v];
    queue<int> ready;
    for (size_t u = 0; u < g.size(); ++u) if (!indegree[u]) ready.push(u);
    while (!ready.empty()) {
        int u = ready.front(); ready.pop();
        order.push_back(u);
        for (int v : g[u]) if (--indegree[v] == 0) ready.push(v);
    }
    return order.size() == g.size() ? order : vector<int>();
}

Graph build(int n, const vector<pair<int,int>>& edges) {
    Graph g(n);
    for (auto& e : edges) g[e.first].push_back(e.second);
    return g;
}

string text(const vector<int>& order) {
    if (order.empty()) return "cycle found, no order";
    string s;
    for (int v : order) s += (s.empty() ? "" : " ") + to_string(v);
    return s;
}

void trace() {
    showSteps = true;
    cout << "Edges: 5->2 5->0 4->0 4->1 2->3 3->1\n";
    vector<int> order = dfsSort(build(6, {{5,2},{5,0},{4,0},{4,1},{2,3},{3,1}}));
    cout << "Reverse of finished list: " << text(order) << '\n';
}

void check(const string& type, int n, const vector<pair<int,int>>& edges, const string& expected) {
    string input = to_string(n) + " vertices, edges:";
    for (auto& e : edges) input += " " + to_string(e.first) + "->" + to_string(e.second);
    if (edges.empty()) input += " none";
    report(type, input, expected, text(dfsSort(build(n, edges))));
}

void tests() {
    check("normal", 6, {{5,2},{5,0},{4,0},{4,1},{2,3},{3,1}}, "5 4 2 3 1 0");
    check("normal, chain", 4, {{0,1},{1,2},{2,3}}, "0 1 2 3");
    check("boundary, one vertex", 1, {}, "0");
    check("boundary, no edges", 3, {}, "2 1 0");
    check("special, two components", 4, {{0,1},{2,3}}, "2 3 0 1");
    check("special, cycle", 3, {{0,1},{1,2},{2,0}}, "cycle found, no order");
    check("special, self loop", 2, {{0,1},{1,1}}, "cycle found, no order");
}

void perf() {
    cout << "Vertices,DFS (ms),Kahn (ms),Edges\n";
    srand(1);
    for (int n = 1000; n <= 32000; n *= 2) {
        Graph g(n);
        for (int i = 0; i < 4 * n; ++i) {   // random edges from lower to higher: no cycle
            int a = (rand() * 32768LL + rand()) % n, b = (rand() * 32768LL + rand()) % n;
            if (a == b) b = (a + 1) % n;
            g[min(a, b)].push_back(max(a, b));
        }
        double a = timeMs([&] { sink += dfsSort(g)[0]; });
        double b = timeMs([&] { sink += kahnSort(g)[0]; });
        cout << n << ',' << a << ',' << b << ',' << 4 * n << endl;
    }
}

int main(int argc, char** argv) {
    string mode = argc > 1 ? argv[1] : "";
    if (mode == "trace") { trace(); return 0; }
    if (mode == "test")  { tests(); return 0; }
    if (mode == "perf")  { perf();  return 0; }

    int n, m;                               // keyboard input: V, E, then each edge
    if (!(cin >> n >> m) || n < 1 || m < 0) { cout << "Invalid input\n"; return 1; }
    Graph g(n);
    for (int i = 0, a, b; i < m; ++i) {
        if (!(cin >> a >> b) || a < 0 || b < 0 || a >= n || b >= n) { cout << "Invalid edge\n"; return 1; }
        g[a].push_back(b);
    }
    cout << "DFS order : " << text(dfsSort(g)) << "\n"
         << "Kahn order: " << text(kahnSort(g)) << "\n";
}
