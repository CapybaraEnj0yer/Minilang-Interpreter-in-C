// Test 10: Nested if/else conditionals and string escape sequences
let score = 85;
if (score >= 90) {
    print("A");
} else {
    if (score >= 80) {
        print("B\t\"ok\"\\done");
    } else {
        print("C");
    }
}
print("line1\nline2");
