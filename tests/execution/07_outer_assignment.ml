// Test 07: Assigning to outer variables from nested blocks
let total = 1;
{
    total = total + 9;
    {
        total = total * 2;
    }
}
print("total:", total);
