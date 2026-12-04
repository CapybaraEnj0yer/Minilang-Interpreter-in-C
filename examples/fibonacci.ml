// Fibonacci sequence generator
let n = 8;
let a = 0;
let b = 1;
let i = 0;
while (i < n) {
    print("Fib:", a);
    let temp = a + b;
    a = b;
    b = temp;
    i = i + 1;
}