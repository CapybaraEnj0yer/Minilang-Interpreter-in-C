// Scope demonstration: shadowing and outer-variable assignment
let x = 10;
print("Outer x:", x);
{
    let x = 20;
    print("Inner shadowed x:", x);
}
{
    x = x + 5;
}
print("Updated outer x:", x);