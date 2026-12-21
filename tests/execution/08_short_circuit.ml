// Test 08: Short-circuit && and || prevent division by zero
let x = 0;
let a = (x != 0 && (10 / x) > 1);
let b = (x == 0 || (10 / x) > 1);
let c = (1 && 5);
let d = (0 || 0);
print(a, b, c, d);
