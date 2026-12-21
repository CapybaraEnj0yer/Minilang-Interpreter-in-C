// Error test: block-scoped variable is inaccessible after block exits
{
    let scoped = 42;
}
print(scoped);
