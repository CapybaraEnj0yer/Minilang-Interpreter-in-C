// Test 03: Sequence sum and average
let n = 5;
let i = 1;
let sum = 0;
while (i <= n) {
    sum = sum + i * 10;
    i = i + 1;
}
let avg = sum / n;
print("Sum:", sum, "Avg:", avg);
