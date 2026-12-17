// Strassen's matrix multiplication compared with the conventional method.
// Run with no argument for keyboard input, or with: trace | test | perf
#include "lab_utils.h"
#include <cstdlib>
#include <sstream>
#include <vector>
using namespace std;

typedef vector<vector<long long>> Matrix;
long long multiplications = 0;              // scalar multiplications performed

Matrix zero(int n) { return Matrix(n, vector<long long>(n, 0)); }

// Returns A + sign * B
Matrix combine(const Matrix& A, const Matrix& B, int sign) {
    int n = A.size();
    Matrix C = zero(n);
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j) C[i][j] = A[i][j] + sign * B[i][j];
    return C;
}
Matrix add(const Matrix& A, const Matrix& B) { return combine(A, B, 1); }
Matrix sub(const Matrix& A, const Matrix& B) { return combine(A, B, -1); }

// Conventional method: three nested loops, n^3 multiplications
Matrix conventional(const Matrix& A, const Matrix& B) {
    int n = A.size();
    Matrix C = zero(n);
    for (int i = 0; i < n; ++i)
        for (int k = 0; k < n; ++k)
            for (int j = 0; j < n; ++j) C[i][j] += A[i][k] * B[k][j];
    multiplications += (long long)n * n * n;
    return C;
}

// Copies the h x h block of M that starts at (row, col)
Matrix block(const Matrix& M, int row, int col, int h) {
    Matrix R = zero(h);
    for (int i = 0; i < h; ++i)
        for (int j = 0; j < h; ++j) R[i][j] = M[row + i][col + j];
    return R;
}

// n must be a power of two. Blocks of size <= cutoff use the conventional method.
Matrix strassenRec(const Matrix& A, const Matrix& B, int cutoff) {
    int n = A.size();
    if (n <= cutoff) return conventional(A, B);
    int h = n / 2;

    // Step 1: divide both matrices into four blocks
    Matrix A11 = block(A, 0, 0, h), A12 = block(A, 0, h, h);
    Matrix A21 = block(A, h, 0, h), A22 = block(A, h, h, h);
    Matrix B11 = block(B, 0, 0, h), B12 = block(B, 0, h, h);
    Matrix B21 = block(B, h, 0, h), B22 = block(B, h, h, h);

    // Step 2: seven recursive products instead of eight
    Matrix M1 = strassenRec(add(A11, A22), add(B11, B22), cutoff);
    Matrix M2 = strassenRec(add(A21, A22), B11, cutoff);
    Matrix M3 = strassenRec(A11, sub(B12, B22), cutoff);
    Matrix M4 = strassenRec(A22, sub(B21, B11), cutoff);
    Matrix M5 = strassenRec(add(A11, A12), B22, cutoff);
    Matrix M6 = strassenRec(sub(A21, A11), add(B11, B12), cutoff);
    Matrix M7 = strassenRec(sub(A12, A22), add(B21, B22), cutoff);

    // Step 3: combine the products into the four blocks of the answer
    Matrix C = zero(n);
    for (int i = 0; i < h; ++i)
        for (int j = 0; j < h; ++j) {
            C[i][j]         = M1[i][j] + M4[i][j] - M5[i][j] + M7[i][j];
            C[i][j + h]     = M3[i][j] + M5[i][j];
            C[i + h][j]     = M2[i][j] + M4[i][j];
            C[i + h][j + h] = M1[i][j] - M2[i][j] + M3[i][j] + M6[i][j];
        }
    return C;
}

// Pads with zeros to the next power of two, multiplies, then trims the result
Matrix strassen(Matrix A, Matrix B, int cutoff) {
    int n = A.size(), size = 1;
    while (size < n) size *= 2;
    for (Matrix* M : {&A, &B}) {
        for (auto& row : *M) row.resize(size, 0);
        M->resize(size, vector<long long>(size, 0));
    }
    return block(strassenRec(A, B, cutoff), 0, 0, n);
}

string text(const Matrix& M) {              // [1 2; 3 4]
    ostringstream out;
    out << "[";
    for (size_t i = 0; i < M.size(); ++i) {
        if (i) out << "; ";
        for (size_t j = 0; j < M.size(); ++j) out << (j ? " " : "") << M[i][j];
    }
    out << "]";
    return out.str();
}

void trace() {
    cout << "A = [1 3; 7 5], B = [6 8; 4 2]\n"
         << "M1 = (A11+A22)(B11+B22) = (1+5)(6+2) = " << (1+5)*(6+2) << "\n"
         << "M2 = (A21+A22)B11       = (7+5)6     = " << (7+5)*6 << "\n"
         << "M3 = A11(B12-B22)       = 1(8-2)     = " << 1*(8-2) << "\n"
         << "M4 = A22(B21-B11)       = 5(4-6)     = " << 5*(4-6) << "\n"
         << "M5 = (A11+A12)B22       = (1+3)2     = " << (1+3)*2 << "\n"
         << "M6 = (A21-A11)(B11+B12) = (7-1)(6+8) = " << (7-1)*(6+8) << "\n"
         << "M7 = (A12-A22)(B21+B22) = (3-5)(4+2) = " << (3-5)*(4+2) << "\n"
         << "C11 = M1+M4-M5+M7 = 48-10-8-12 = " << 48-10-8-12 << "\n"
         << "C12 = M3+M5       = 6+8        = " << 6+8 << "\n"
         << "C21 = M2+M4       = 72-10      = " << 72-10 << "\n"
         << "C22 = M1-M2+M3+M6 = 48-72+6+84 = " << 48-72+6+84 << "\n"
         << "Program result: " << text(strassen({{1,3},{7,5}}, {{6,8},{4,2}}, 1)) << "\n";
}

void check(const string& type, const Matrix& A, const Matrix& B, const string& expected) {
    report(type, "A = " + text(A) + ", B = " + text(B), expected, text(strassen(A, B, 1)));
}

void tests() {
    check("normal", {{1,2},{3,4}}, {{5,6},{7,8}}, "[19 22; 43 50]");
    check("normal, 4 x 4", {{1,2,3,4},{5,6,7,8},{9,10,11,12},{13,14,15,16}},
          {{1,0,0,0},{0,2,0,0},{0,0,3,0},{0,0,0,4}},
          "[1 4 9 16; 5 12 21 32; 9 20 33 48; 13 28 45 64]");
    check("boundary, 1 x 1", {{7}}, {{6}}, "[42]");
    check("special, size not a power of two", {{1,2,3},{4,5,6},{7,8,9}},
          {{1,0,0},{0,1,0},{0,0,1}}, "[1 2 3; 4 5 6; 7 8 9]");
    check("special, zero matrix", {{3,4},{5,6}}, {{0,0},{0,0}}, "[0 0; 0 0]");
    check("special, negative values", {{-1,2},{3,-4}}, {{2,-3},{-5,1}}, "[-12 5; 26 -13]");
}

void perf() {
    cout << "n,Conventional (ms),Strassen (ms),Conventional multiplications,Strassen multiplications\n";
    srand(1);
    for (int n = 64; n <= 512; n *= 2) {
        Matrix A = zero(n), B = zero(n);
        for (int i = 0; i < n; ++i)
            for (int j = 0; j < n; ++j) { A[i][j] = rand() % 10; B[i][j] = rand() % 10; }
        multiplications = 0; conventional(A, B);
        long long plain = multiplications;
        multiplications = 0; strassen(A, B, 64);
        long long fast = multiplications;
        double t1 = timeMs([&] { sink += conventional(A, B)[0][0]; });
        double t2 = timeMs([&] { sink += strassen(A, B, 64)[0][0]; });
        cout << n << ',' << t1 << ',' << t2 << ',' << plain << ',' << fast << endl;
    }
}

int main(int argc, char** argv) {
    string mode = argc > 1 ? argv[1] : "";
    if (mode == "trace") { trace(); return 0; }
    if (mode == "test")  { tests(); return 0; }
    if (mode == "perf")  { perf();  return 0; }

    int n;                                  // keyboard input: n, then A, then B
    if (!(cin >> n) || n < 1) { cout << "Invalid size\n"; return 1; }
    Matrix A = zero(n), B = zero(n);
    for (Matrix* M : {&A, &B})
        for (auto& row : *M) for (auto& x : row) cin >> x;
    Matrix C = strassen(A, B, 1);
    cout << "Product:\n";
    for (auto& row : C) { for (long long x : row) cout << x << ' '; cout << '\n'; }
    cout << "Multiplications by Strassen: " << multiplications << "\n"
         << "Multiplications by conventional method: " << n * n * n << "\n";
}
