// Test 5: Complex program exercising optimisations
// Constant folding: 2*3+4 -> 10, dead code, algebraic simplifications

int n = 5;
int result = 1;
int i = 1;

// compute factorial of n
while (i < n) {
    i = i + 1;
    result = result * i;
}
print(result);   // 120

// algebraic: x * 1 = x, x + 0 = x
int a = n * 1;
int b = a + 0;
print(b);        // 5

// constant folding: all literals
int c = 6 * 7;
print(c);        // 42

// bool expressions
bool gt  = n > 3;
bool eq  = n == 5;
bool both = gt && eq;
if (both) {
    print(n);
}

// nested while
int outer = 0;
int inner = 0;
int cnt = 0;
while (outer < 3) {
    inner = 0;
    while (inner < 3) {
        cnt = cnt + 1;
        inner = inner + 1;
    }
    outer = outer + 1;
}
print(cnt);   // 9
