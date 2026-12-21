// Test 05: Zero-iteration while loop leaves state untouched
let ran = 0;
let limit = 0;
while (limit > 0) {
    ran = 1;
    limit = limit - 1;
}
print("ran:", ran);
