// Test 11: Per-iteration block scope inside while loop
let x = 100;
let i = 1;
while (i <= 3) {
    let x = i * 10;
    print("iter:", x);
    i = i + 1;
}
print("after:", x);
