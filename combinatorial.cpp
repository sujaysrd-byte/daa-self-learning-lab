// Generating permutations, combinations and subsets.
// Run with no argument for keyboard input, or with: trace | test | perf
#include "lab_utils.h"
#include <algorithm>
#include <functional>
#include <numeric>
#include <vector>
using namespace std;

typedef function<void(const vector<int>&)> Visit;   // called once per object

// Johnson-Trotter: each permutation differs from the last by one adjacent swap.
void johnsonTrotter(int n, const Visit& visit) {
    vector<int> p(n), dir(n + 1, -1);               // every element points left
    iota(p.begin(), p.end(), 1);
    while (true) {
        visit(p);
        int at = -1;                                // position of largest mobile element
        for (int i = 0; i < n; ++i) {
            int j = i + dir[p[i]];
            if (j >= 0 && j < n && p[j] < p[i] && (at < 0 || p[i] > p[at])) at = i;
        }
        if (at < 0) return;                         // nothing can move: finished
        int moved = p[at];
        swap(p[at], p[at + dir[moved]]);
        for (int v = moved + 1; v <= n; ++v) dir[v] = -dir[v];
    }
}

// Alternative: lexicographic order
void lexicographic(int n, const Visit& visit) {
    vector<int> p(n);
    iota(p.begin(), p.end(), 1);
    while (true) {
        visit(p);
        int i = n - 2;
        while (i >= 0 && p[i] > p[i + 1]) --i;      // last ascent
        if (i < 0) return;
        int j = n - 1;
        while (p[j] < p[i]) --j;                    // smallest larger item on the right
        swap(p[i], p[j]);
        reverse(p.begin() + i + 1, p.end());
    }
}

// All k-element combinations of 1..n by backtracking
void combinations(int n, int k, int from, vector<int>& chosen, const Visit& visit) {
    if ((int)chosen.size() == k) { visit(chosen); return; }
    int needed = k - chosen.size();
    for (int v = from; v <= n - needed + 1; ++v) {  // leave enough items to finish
        chosen.push_back(v);
        combinations(n, k, v + 1, chosen, visit);
        chosen.pop_back();                          // undo the choice
    }
}

// All subsets of 1..n: bit i of the counter says whether item i + 1 is included
void subsets(int n, const Visit& visit) {
    vector<int> s;
    for (long mask = 0; mask < (1L << n); ++mask) {
        s.clear();
        for (int i = 0; i < n; ++i) if (mask & (1L << i)) s.push_back(i + 1);
        visit(s);
    }
}

typedef function<void(const Visit&)> Generator;
string list(const Generator& generate) {            // collects objects as text
    string out;
    generate([&](const vector<int>& v) {
        if (!out.empty()) out += ' ';
        if (v.empty()) out += "{}";
        for (int x : v) out += to_string(x);
    });
    return out.empty() ? "none" : out;
}
string permText(int n) { return list([=](const Visit& f) { johnsonTrotter(n, f); }); }
string subsetText(int n) { return list([=](const Visit& f) { subsets(n, f); }); }
string combText(int n, int k) {
    return list([=](const Visit& f) { vector<int> c; combinations(n, k, 1, c, f); });
}
long countPerms(int n) {
    long c = 0;
    johnsonTrotter(n, [&](const vector<int>&) { ++c; });
    return c;
}

void trace() {
    cout << "Johnson-Trotter for n = 3\n";
    vector<int> before;
    johnsonTrotter(3, [&](const vector<int>& p) {
        for (int x : p) cout << x << ' ';
        if (before.empty()) cout << "  start, all arrows point left";
        else for (int i = 0; i < 2; ++i)
            if (before[i] != p[i]) {
                cout << "  swapped positions " << i + 1 << " and " << i + 2
                     << ", moving " << max(p[i], p[i + 1]);
                break;
            }
        cout << '\n';
        before = p;
    });
    cout << "\nCombinations of 4 items taken 2: " << combText(4, 2) << "\n\nSubsets for n = 3\n";
    int mask = 0;
    subsets(3, [&](const vector<int>& s) {
        cout << "counter " << mask << " = " << (mask >> 2 & 1) << (mask >> 1 & 1) << (mask & 1) << " -> {";
        for (size_t i = 0; i < s.size(); ++i) cout << (i ? "," : "") << s[i];
        cout << "}\n";
        ++mask;
    });
}

void tests() {
    report("normal, permutations", "n = 3", "123 132 312 321 231 213", permText(3));
    report("normal, combinations", "n = 4, k = 2", "12 13 14 23 24 34", combText(4, 2));
    report("normal, subsets", "n = 3", "{} 1 2 12 3 13 23 123", subsetText(3));
    report("boundary, one permutation", "n = 1", "1", permText(1));
    report("boundary, empty set", "subsets of n = 0", "{}", subsetText(0));
    report("boundary, choose all", "n = 3, k = 3", "123", combText(3, 3));
    report("special, choose none", "n = 4, k = 0", "{}", combText(4, 0));
    report("special, k larger than n", "n = 2, k = 3", "none", combText(2, 3));
    report("special, count check", "permutations of n = 7", "5040", to_string(countPerms(7)));
}

void perf() {
    cout << "n,Johnson-Trotter (ms),Lexicographic (ms),Combinations k = n/2 (ms),Subsets (ms),Permutations generated\n";
    Visit use = [](const vector<int>& v) { sink += v.empty() ? 0 : v[0]; };
    for (int n = 4; n <= 9; ++n) {
        double a = timeMs([&] { johnsonTrotter(n, use); });
        double b = timeMs([&] { lexicographic(n, use); });
        double c = timeMs([&] { vector<int> s; combinations(n, n / 2, 1, s, use); });
        double d = timeMs([&] { subsets(n, use); });
        cout << n << ',' << a << ',' << b << ',' << c << ',' << d << ',' << countPerms(n) << endl;
    }
}

int main(int argc, char** argv) {
    string mode = argc > 1 ? argv[1] : "";
    if (mode == "trace") { trace(); return 0; }
    if (mode == "test")  { tests(); return 0; }
    if (mode == "perf")  { perf();  return 0; }

    int n, k;                                       // keyboard input: n and k
    if (!(cin >> n >> k) || n < 1 || n > 8 || k < 0) { cout << "Need 1 <= n <= 8 and k >= 0\n"; return 1; }
    cout << "Permutations: " << permText(n) << "\n"
         << "Combinations (k = " << k << "): " << combText(n, k) << "\n"
         << "Subsets: " << subsetText(n) << "\n";
}
