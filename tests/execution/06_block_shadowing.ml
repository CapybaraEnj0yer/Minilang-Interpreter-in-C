// Test 06: Multi-level lexical block shadowing and self-referencing initializer
let x = 10;
print(x);
{
    let x = x + 5;
    print(x);
    {
        let x = 99;
        print(x);
    }
    print(x);
}
print(x);
