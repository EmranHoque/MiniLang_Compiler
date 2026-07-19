// Test 3: Block scoping
int x = 1;
{
    int x = 2;      // inner x shadows outer x
    print(x);       // should print 2
    {
        int x = 3;
        print(x);   // should print 3
    }
    print(x);       // should print 2 again
}
print(x);           // should print 1
