// Skip list with insert, search and delete, compared with std::set
// (a balanced red-black search tree in g++).
// Run with no argument for keyboard input, or with: trace | test | perf
#include "lab_utils.h"
#include <algorithm>
#include <climits>
#include <random>
#include <set>
#include <vector>
using namespace std;

const int MAX_LEVEL = 17;                   // enough for more than 100,000 keys

class SkipList {
    struct Node {
        int key;
        vector<Node*> next;                 // next[i] is the next node on level i
        Node(int k, int height) : key(k), next(height, nullptr) {}
    };
    Node head;
    int levels;                             // levels in use now
    mt19937 coin;

    int randomHeight() {                    // each extra level has probability 1/2
        int h = 1;
        while (h < MAX_LEVEL && (coin() & 1)) ++h;
        return h;
    }
    // before[i] becomes the last node on level i whose key is smaller than key
    Node* findBefore(int key, vector<Node*>& before) {
        Node* x = &head;
        for (int i = levels - 1; i >= 0; --i) {
            while (x->next[i] && x->next[i]->key < key) x = x->next[i];
            before[i] = x;
        }
        return x->next[0];
    }

public:
    SkipList() : head(INT_MIN, MAX_LEVEL), levels(1), coin(12) {}   // fixed seed: repeatable
    ~SkipList() {
        for (Node* x = head.next[0]; x;) { Node* after = x->next[0]; delete x; x = after; }
    }
    SkipList(const SkipList&) = delete;
    SkipList& operator=(const SkipList&) = delete;

    bool insert(int key) {
        vector<Node*> before(MAX_LEVEL, &head);
        Node* found = findBefore(key, before);
        if (found && found->key == key) return false;      // no duplicates
        int height = randomHeight();
        levels = max(levels, height);
        Node* node = new Node(key, height);
        for (int i = 0; i < height; ++i) {                 // link into each level
            node->next[i] = before[i]->next[i];
            before[i]->next[i] = node;
        }
        return true;
    }

    bool search(int key, bool show = false) const {
        const Node* x = &head;
        for (int i = levels - 1; i >= 0; --i) {
            while (x->next[i] && x->next[i]->key < key) {
                x = x->next[i];
                if (show) cout << "  level " << i << ": move right to " << x->key << '\n';
            }
            if (show) cout << "  level " << i << ": next is "
                           << (x->next[i] ? to_string(x->next[i]->key) : "end")
                           << (i ? ", go down" : ", stop") << '\n';
        }
        x = x->next[0];
        return x && x->key == key;
    }

    bool remove(int key) {
        vector<Node*> before(MAX_LEVEL, &head);
        Node* target = findBefore(key, before);
        if (!target || target->key != key) return false;
        for (size_t i = 0; i < target->next.size(); ++i)   // unlink from each level
            before[i]->next[i] = target->next[i];
        delete target;
        while (levels > 1 && !head.next[levels - 1]) --levels;
        return true;
    }

    string keys() const {
        string s;
        for (Node* x = head.next[0]; x; x = x->next[0]) s += (s.empty() ? "" : " ") + to_string(x->key);
        return s.empty() ? "empty" : s;
    }
    void print() const {
        for (int i = levels - 1; i >= 0; --i) {
            cout << "  Level " << i << ":";
            for (Node* x = head.next[i]; x; x = x->next[i]) cout << ' ' << x->key;
            cout << '\n';
        }
    }
};

void trace() {
    SkipList s;
    for (int k : {30, 10, 50, 20, 40, 60}) s.insert(k);
    cout << "After inserting 30 10 50 20 40 60\n"; s.print();
    cout << "Search 40\n";
    cout << (s.search(40, true) ? "  40 found\n" : "  40 missing\n");
    cout << "After deleting 20\n"; s.remove(20); s.print();
}

void tests() {
    { SkipList s; for (int k : {30, 10, 50, 20, 40}) s.insert(k);
      report("normal, insert", "insert 30 10 50 20 40", "10 20 30 40 50", s.keys());
      report("normal, search", "search 40 in that list", "found", s.search(40) ? "found" : "missing");
      s.remove(30);
      report("normal, delete", "delete 30 from that list", "10 20 40 50", s.keys());
      s.remove(10); s.remove(50);
      report("boundary, first and last key", "delete 10 and 50", "20 40", s.keys()); }
    { SkipList s;
      report("boundary, empty list", "search 5 in an empty list", "missing", s.search(5) ? "found" : "missing");
      s.insert(5); s.remove(5);
      report("boundary, only key", "insert 5, delete 5", "empty", s.keys()); }
    { SkipList s; s.insert(7); s.insert(7);
      report("special, duplicate", "insert 7 twice", "7", s.keys());
      report("special, missing key", "delete 99", "not present", s.remove(99) ? "deleted" : "not present"); }
    { SkipList s; set<int> t; mt19937 r(3); bool same = true;
      for (int i = 0; i < 20000; ++i) {
          int k = r() % 500;
          if (r() % 2) same &= s.insert(k) == t.insert(k).second;
          else same &= s.remove(k) == (t.erase(k) == 1);
      }
      report("special, stress", "20000 random operations checked against std::set", "same", same ? "same" : "different"); }
}

void perf() {
    cout << "n,Skip list insert (ms),std::set insert (ms),Skip list search (ms),std::set search (ms),Skip list delete (ms),std::set delete (ms)\n";
    const int RUNS = 15;                                   // fastest of 15 full cycles
    for (int n = 2000; n <= 64000; n *= 2) {
        vector<int> keys(n);
        for (int i = 0; i < n; ++i) keys[i] = i * 2;
        shuffle(keys.begin(), keys.end(), mt19937(1));
        vector<double> t(6, 1e300);
        for (int run = 0; run < RUNS; ++run) {
            SkipList s; set<int> b;
            double mark = nowMs();
            auto lap = [&](double& slot) {
                slot = min(slot, nowMs() - mark);
                mark = nowMs();
            };
            for (int k : keys) s.insert(k);
            lap(t[0]);
            for (int k : keys) b.insert(k);
            lap(t[1]);
            for (int k : keys) sink += s.search(k);
            lap(t[2]);
            for (int k : keys) sink += b.count(k);
            lap(t[3]);
            for (int k : keys) s.remove(k);
            lap(t[4]);
            for (int k : keys) b.erase(k);
            lap(t[5]);
        }
        cout << n;
        for (double x : t) cout << ',' << x;
        cout << endl;
    }
}

int main(int argc, char** argv) {
    string mode = argc > 1 ? argv[1] : "";
    if (mode == "trace") { trace(); return 0; }
    if (mode == "test")  { tests(); return 0; }
    if (mode == "perf")  { perf();  return 0; }

    SkipList s;                             // keyboard input: i key, s key, d key
    char op; int key;
    while (cin >> op >> key) {
        if (op == 'i') cout << "insert " << key << ": " << (s.insert(key) ? "done" : "already present") << '\n';
        else if (op == 's') cout << "search " << key << ": " << (s.search(key) ? "found" : "missing") << '\n';
        else if (op == 'd') cout << "delete " << key << ": " << (s.remove(key) ? "done" : "not present") << '\n';
        else cout << "unknown operation\n";
    }
    cout << "Keys in order: " << s.keys() << "\n";
    s.print();
}
