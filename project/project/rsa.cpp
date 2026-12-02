#include <iostream>
#include "rsa.h"
using namespace std;

// Every exponent can be written as a sum of powers of 2
uint64 mod_exp(uint64 b, uint64 n, uint64 m) {
	// b = base, n = exponent, m = modulus
    uint64 x = 1 % m; // x is our accumulator and stores our answer so far
    // we start with 1 as it is our multiplicative identity and it initilizes x to 0 when m is 1
    uint64 power = b % m; // current power of the base
    // its base reduced modulus so our power stays in range
    // n is the remaining exponent
    while (n > 0) { // porcesses exponent one binary bit at a time
        if (n % 2 == 1) { // checks if our exponent is odd
            x = mul_mod(x, power, m); // odd means current power must be included
        }
        power = mul_mod(power, power, m); // happens regardless of bit being 0 or 1
        n = n / 2; // removes last binary bit of n
    }
    return x;
}

uint64 encrypt(uint64 M, uint64 n, uint64 e) {
    // M = og message, e = public exponent, n = rsa modulus
    if (M >= n) { // if message is greater than or equal to modulus
        // we want message in range and we dont want different alphabets/nums to have the same index
        throw std::invalid_argument("Message must be less than n");
    }

    return mod_exp(M, e, n); 
}

uint64 decrypt(uint64 C, uint64 n, uint64 d) {
    // C = encrypted message, d = private exponent, n = rsa modulus
    if (C >= n) {
        throw std::invalid_argument("Ciphertext must be less than n");
    }
    return mod_exp(C, d, n);
}