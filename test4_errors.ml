// Test 4: Semantic errors – compiler should report them
int x = 10;
int x = 20;        // Error: redeclared in same scope
y = 5;             // Error: undeclared variable
int z = true;      // Error: type mismatch (bool assigned to int)
