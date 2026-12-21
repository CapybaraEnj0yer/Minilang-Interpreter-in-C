// Test 01: Iterative factorial calculation and 0! edge case
let n = 5;
let fact = 1;
while (n > 1) {
    fact = fact * n;
    n = n - 1;
}
print("5! =", fact);

let z = 0;
let fact0 = 1;
while (z > 1) {
    fact0 = fact0 * z;
    z = z - 1;
}
print("0! =", fact0);
