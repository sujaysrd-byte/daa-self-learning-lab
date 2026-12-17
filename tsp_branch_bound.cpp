// Travelling Salesperson Problem (symmetric distances) by best-first
// branch and bound, compared with checking every tour.
// Run with no argument for keyboard input, or with: trace | test | perf
#include "lab_utils.h"
#include <algorithm>
#include <climits>
#include <cstdlib>
#include <numeric>
#include <queue>
#include <vector>
using namespace std;

typedef vector<vector<int>> Matrix;
struct Tour { int cost; vector<int> path; long long examined; };
struct Node { int bound, cost; vector<int> path; };   // partial tour
struct ByBound {                                      // smallest bound first
    bool operator()(const Node& a, const Node& b) const { return a.bound > b.bound; }
};
bool showSteps = false;

// Every city uses two edges of the tour. Keep the edges already chosen, add the
// cheapest edges still possible for the others, and halve the total.
int lowerBound(const Matrix& d, const Node& node) {
    int n = d.size(), start = node.path.front(), current = node.path.back();
    vector<bool> used(n, false);
    for (int v : node.path) used[v] = true;
    long long sum = 2LL * node.cost;
    for (int v = 0; v < n; ++v) {
        bool isEnd = v == start || v == current;
        if (used[v] && !isEnd) continue;              // both edges are already fixed
        int first = INT_MAX, second = INT_MAX;        // two cheapest allowed edges
        for (int w = 0; w < n; ++w) {
            if (w == v || (used[w] && (isEnd || (w != start && w != current)))) continue;
            if (d[v][w] < first) { second = first; first = d[v][w]; }
            else second = min(second, d[v][w]);
        }
        if (second == INT_MAX) second = first;        // only two cities
        bool needsTwo = !used[v] || start == current;
        sum += first + (needsTwo ? second : 0);
    }
    return (sum + 1) / 2;
}

string text(const vector<int>& path) {
    string s;
    for (int v : path) s += (s.empty() ? "" : " ") + to_string(v);
    return s;
}

Tour branchAndBound(const Matrix& d) {
    int n = d.size();
    if (n == 1) return {0, {0, 0}, 1};
    Tour best = {INT_MAX, {}, 0};
    priority_queue<Node, vector<Node>, ByBound> live;
    Node root = {0, 0, {0}};
    root.bound = lowerBound(d, root);
    if (showSteps) cout << "root 0, bound " << root.bound << '\n';
    live.push(root);
    while (!live.empty()) {
        Node node = live.top(); live.pop();
        if (node.bound >= best.cost) {                // nothing left can be better
            if (showSteps) cout << "stop: next bound " << node.bound << " cannot beat " << best.cost
                                << ", so " << live.size() + 1 << " waiting nodes are pruned\n";
            break;
        }
        ++best.examined;
        if (showSteps) cout << "expand " << text(node.path) << " (bound " << node.bound << ")\n";
        for (int v = 1; v < n; ++v) {
            if (find(node.path.begin(), node.path.end(), v) != node.path.end()) continue;
            Node child = node;
            child.cost += d[node.path.back()][v];
            child.path.push_back(v);
            if ((int)child.path.size() == n) {        // complete tour: return to start
                int total = child.cost + d[v][0];
                if (showSteps) cout << "  tour " << text(child.path) << " 0, cost " << total
                                    << (total < best.cost ? ", new best\n" : "\n");
                if (total < best.cost) {
                    best.cost = total;
                    best.path = child.path;
                    best.path.push_back(0);
                }
                continue;
            }
            child.bound = lowerBound(d, child);
            bool keep = child.bound < best.cost;      // prune hopeless branches
            if (showSteps) cout << "  " << text(child.path) << ", bound " << child.bound
                                << (keep ? "\n" : ", pruned\n");
            if (keep) live.push(child);
        }
    }
    return best;
}

// Alternative: try all (n - 1)! orders
Tour exhaustive(const Matrix& d) {
    int n = d.size();
    vector<int> order(n - 1);
    iota(order.begin(), order.end(), 1);
    Tour best = {INT_MAX, {}, 0};
    do {
        ++best.examined;
        int cost = 0, at = 0;
        for (int v : order) { cost += d[at][v]; at = v; }
        cost += d[at][0];
        if (cost < best.cost) {
            best.cost = cost;
            best.path = {0};
            best.path.insert(best.path.end(), order.begin(), order.end());
            best.path.push_back(0);
        }
    } while (next_permutation(order.begin(), order.end()));
    return best;
}

Matrix randomCities(int n) {
    Matrix d(n, vector<int>(n, 0));
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < i; ++j) d[i][j] = d[j][i] = 10 + rand() % 90;
    return d;
}

const Matrix FIVE = {{0,3,1,5,8}, {3,0,6,7,9}, {1,6,0,4,2}, {5,7,4,0,3}, {8,9,2,3,0}};

void trace() {
    showSteps = true;
    Tour t = branchAndBound(FIVE);
    cout << "Best tour " << text(t.path) << ", cost " << t.cost << ", nodes expanded " << t.examined << '\n';
}

void check(const string& type, const string& input, const Matrix& d, int expected) {
    report(type, input, "cost " + to_string(expected), "cost " + to_string(branchAndBound(d).cost));
}

void tests() {
    check("normal, 4 cities", "01=10 02=15 03=20 12=35 13=25 23=30",
          {{0,10,15,20},{10,0,35,25},{15,35,0,30},{20,25,30,0}}, 80);
    check("normal, 5 cities", "01=3 02=1 03=5 04=8 12=6 13=7 14=9 23=4 24=2 34=3", FIVE, 16);
    check("boundary, 1 city", "a single city", {{0}}, 0);
    check("boundary, 2 cities", "01=7", {{0,7},{7,0}}, 14);
    check("boundary, 3 cities", "01=4 02=5 12=6", {{0,4,5},{4,0,6},{5,6,0}}, 15);
    check("special, equal distances", "4 cities, every distance 5",
          {{0,5,5,5},{5,0,5,5},{5,5,0,5},{5,5,5,0}}, 20);
    srand(2);
    bool same = true;
    for (int i = 0; i < 200; ++i) {
        Matrix d = randomCities(3 + i % 6);
        same &= branchAndBound(d).cost == exhaustive(d).cost;
    }
    report("special, stress", "200 random maps checked against every tour", "same", same ? "same" : "different");
}

void perf() {
    cout << "Cities,Branch and bound (ms),Exhaustive search (ms),Nodes expanded,Tours checked\n";
    srand(1);
    const int MAPS = 5;                               // average over five random maps
    for (int n = 5; n <= 10; ++n) {
        double a = 0, b = 0;
        long long nodes = 0, tours = 0;
        for (int i = 0; i < MAPS; ++i) {
            Matrix d = randomCities(n);
            nodes += branchAndBound(d).examined;
            tours += exhaustive(d).examined;
            a += timeMs([&] { sink += branchAndBound(d).cost; });
            b += timeMs([&] { sink += exhaustive(d).cost; });
        }
        cout << n << ',' << a / MAPS << ',' << b / MAPS << ',' << nodes / MAPS << ',' << tours / MAPS << endl;
    }
}

int main(int argc, char** argv) {
    string mode = argc > 1 ? argv[1] : "";
    if (mode == "trace") { trace(); return 0; }
    if (mode == "test")  { tests(); return 0; }
    if (mode == "perf")  { perf();  return 0; }

    int n;                                            // keyboard input: n, then the matrix
    if (!(cin >> n) || n < 1 || n > 11) { cout << "Need 1 to 11 cities\n"; return 1; }
    Matrix d(n, vector<int>(n));
    for (auto& row : d) for (int& x : row) cin >> x;
    Tour t = branchAndBound(d), e = exhaustive(d);
    cout << "Best tour: " << text(t.path) << "\nCost: " << t.cost
         << "\nNodes expanded by branch and bound: " << t.examined
         << "\nTours checked by exhaustive search: " << e.examined << '\n';
}
