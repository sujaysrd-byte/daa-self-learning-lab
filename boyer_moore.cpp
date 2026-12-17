// Boyer-Moore string matching (bad-character and good-suffix rules)
// compared with brute force.
// Run with no argument for keyboard input, or with: trace | test | perf
#include "lab_utils.h"
#include <algorithm>
#include <random>
#include <vector>
using namespace std;

long long comparisons = 0;                  // character comparisons
bool showSteps = false;

// last[c] = last position of c in the pattern, or -1
vector<int> badCharacter(const string& p) {
    vector<int> last(256, -1);
    for (size_t i = 0; i < p.size(); ++i) last[(unsigned char)p[i]] = i;
    return last;
}

// shift[j] = safe shift when p[j..m-1] has matched and p[j-1] has not
vector<int> goodSuffix(const string& p) {
    int m = p.size();
    vector<int> shift(m + 1, 0), border(m + 1);
    int i = m, j = m + 1;
    border[i] = j;
    while (i > 0) {                         // case 1: the suffix occurs again in p
        while (j <= m && p[i - 1] != p[j - 1]) {
            if (!shift[j]) shift[j] = j - i;
            j = border[j];
        }
        border[--i] = --j;
    }
    j = border[0];
    for (i = 0; i <= m; ++i) {              // case 2: part of the suffix is a prefix of p
        if (!shift[i]) shift[i] = j;
        if (i == j) j = border[j];
    }
    return shift;
}

// Returns the start index of every match
vector<int> boyerMoore(const string& t, const string& p) {
    vector<int> found;
    int n = t.size(), m = p.size();
    if (m == 0 || m > n) return found;
    const vector<int> last = badCharacter(p), suffix = goodSuffix(p);
    for (int s = 0; s <= n - m;) {
        int j = m - 1;
        while (j >= 0) {                    // compare from right to left
            ++comparisons;
            if (p[j] != t[s + j]) break;
            --j;
        }
        if (j < 0) {
            if (showSteps) cout << "shift " << s << ": match, move by " << suffix[0] << '\n';
            found.push_back(s);
            s += suffix[0];
        } else {
            int bad = max(1, j - last[(unsigned char)t[s + j]]);
            int good = suffix[j + 1];
            if (showSteps) cout << "shift " << s << ": text '" << t[s + j] << "' != pattern '" << p[j]
                                << "', bad character " << bad << ", good suffix " << good
                                << ", move by " << max(bad, good) << '\n';
            s += max(bad, good);            // take the larger safe shift
        }
    }
    return found;
}

// Alternative: try every alignment, comparing from left to right
vector<int> bruteForce(const string& t, const string& p) {
    vector<int> found;
    int n = t.size(), m = p.size();
    if (m == 0) return found;
    for (int s = 0; s <= n - m; ++s) {
        int j = 0;
        while (j < m) {
            ++comparisons;
            if (p[j] != t[s + j]) break;
            ++j;
        }
        if (j == m) found.push_back(s);
    }
    return found;
}

string text(const vector<int>& v) {
    string s;
    for (int x : v) s += (s.empty() ? "" : " ") + to_string(x);
    return s.empty() ? "not found" : s;
}

void trace() {
    showSteps = true;
    string t = "HERE IS A SIMPLE EXAMPLE", p = "EXAMPLE";
    cout << "Text: " << t << "\nPattern: " << p << '\n';
    vector<int> found = boyerMoore(t, p);
    long long bm = comparisons;
    comparisons = 0;
    bruteForce(t, p);
    cout << "Found at " << text(found) << "\nComparisons: Boyer-Moore " << bm
         << ", brute force " << comparisons << '\n';
}

void check(const string& type, const string& t, const string& p, const string& expected) {
    report(type, "text " + (t.empty() ? "(empty)" : t) + ", pattern " + p, expected, text(boyerMoore(t, p)));
}

void tests() {
    check("normal", "HERE IS A SIMPLE EXAMPLE", "EXAMPLE", "17");
    check("normal, two matches", "BIGDATAANALYSISDATA", "DATA", "3 15");
    check("boundary, pattern equals text", "HELLO", "HELLO", "0");
    check("boundary, pattern longer than text", "HI", "HELLO", "not found");
    check("boundary, empty text", "", "A", "not found");
    check("special, overlapping matches", "AAAAA", "AAA", "0 1 2");
    check("special, no match", "ABCDEFGH", "XYZ", "not found");
    mt19937 r(5);
    bool same = true;
    for (int i = 0; i < 5000; ++i) {
        string t, p;
        for (int k = r() % 30; k > 0; --k) t += char('A' + r() % 2);
        for (int k = 1 + r() % 5; k > 0; --k) p += char('A' + r() % 2);
        same &= boyerMoore(t, p) == bruteForce(t, p);
    }
    report("special, stress", "5000 random texts checked against brute force", "same", same ? "same" : "different");
}

void perf() {
    cout << "Text length,Boyer-Moore (ms),Brute force (ms),Boyer-Moore comparisons,Brute force comparisons\n";
    mt19937 r(1);
    const string p = "algorithmics";        // 12 letters
    for (int n = 20000; n <= 640000; n *= 2) {
        string t;
        for (int i = 0; i < n; ++i) t += char('a' + r() % 26);
        comparisons = 0; boyerMoore(t, p); long long c1 = comparisons;
        comparisons = 0; bruteForce(t, p); long long c2 = comparisons;
        double a = timeMs([&] { sink += boyerMoore(t, p).size(); });
        double b = timeMs([&] { sink += bruteForce(t, p).size(); });
        cout << n << ',' << a << ',' << b << ',' << c1 << ',' << c2 << endl;
    }
}

int main(int argc, char** argv) {
    string mode = argc > 1 ? argv[1] : "";
    if (mode == "trace") { trace(); return 0; }
    if (mode == "test")  { tests(); return 0; }
    if (mode == "perf")  { perf();  return 0; }

    string t, p;                            // keyboard input: text line, pattern line
    getline(cin, t);
    getline(cin, p);
    if (p.empty()) { cout << "Pattern must not be empty\n"; return 1; }
    cout << "Found at index: " << text(boyerMoore(t, p)) << "\nBoyer-Moore comparisons: " << comparisons << '\n';
    comparisons = 0;
    bruteForce(t, p);
    cout << "Brute force comparisons: " << comparisons << '\n';
}
