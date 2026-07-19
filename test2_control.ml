// Test 2: if-else and while loops
int i = 0;
int sum = 0;

while (i < 10) {
    sum = sum + i;
    i = i + 1;
}
print(sum);

int x = 42;
if (x > 40) {
    print(x);
} else {
    int neg = 0 - x;
    print(neg);
}

// Nested if
bool flag = true;
if (flag) {
    int val = 100;
    print(val);
}
