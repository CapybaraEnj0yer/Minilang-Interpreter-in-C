// Repeatedly squaring a large finite number overflows IEEE-754 double to Inf
let x = 100000000000000000000;
let i = 0;
while (i < 20) {
    x = x * x;
    i = i + 1;
}
print(x);
