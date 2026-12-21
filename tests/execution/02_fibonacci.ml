// Test 02: Fibonacci sequence using loop-local temporary variable
let count = 8;
let a = 0;
let b = 1;
let i = 0;
while (i < count) {
    print("Fib:", a);
    let next = a + b;
    a = b;
    b = next;
    i = i + 1;
}
