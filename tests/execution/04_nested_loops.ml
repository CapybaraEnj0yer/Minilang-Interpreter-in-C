// Test 04: Nested while loops
let i = 1;
while (i <= 3) {
    let j = 1;
    while (j <= i) {
        print(i, j);
        j = j + 1;
    }
    i = i + 1;
}
