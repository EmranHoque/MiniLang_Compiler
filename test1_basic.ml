// Test 1: Basic declarations, assignments, arithmetic, print
int x;
int y = 10;
int z;

x = 5;
z = x + y;
print(z);

int a = 2 * 3 + 4;
print(a);

// Constant folding should simplify 3 * 4
int b = 3 * 4;
print(b);
