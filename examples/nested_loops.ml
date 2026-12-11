// Nested-loop pattern generator
let i = 1;
while (i <= 3) {
    let j = 1;
    while (j <= i) {
        print("Star", j);
        j = j + 1;
    }
    i = i + 1;
}