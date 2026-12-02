#include <iostream>
#include <cctype>
#include <vector>
#include "rsa.h"
using namespace std;


// multiplies two numbers under a modulus without ever forming a * b
uint64 mul_mod(uint64 a, uint64 b, uint64 m) {
    // a and b are the numbers being multiplied, m = modulus
    a = a % m; // reduce a first so it is already in range
    b = b % m; // same for b
    uint64 result = 0; // result is our accumulator and stores the answer so far
    // we start with 0 as it is our additive identity, same way mod_exp starts with 1
    while (b > 0) { // processes b one binary bit at a time
        if (b % 2 == 1) { // checks if the current bit of b is 1
            result = (result + a) % m; // bit is 1 so the current multiple of a must be included
        }
        a = (a + a) % m; // a doubles every step regardless of the bit, % m keeps it below m
        b = b / 2; // removes last binary bit of b
    }
    return result;
}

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

// finds the greatest common divisor using the euclidean algorithm
uint64 gcd(uint64 a, uint64 b) {
    // a and b are the two numbers we want the gcd of
    while (b != 0) { // we keep going until the remainder becomes 0
        uint64 r = a % b; // remainder of a divided by b
        a = b; // b becomes the new a
        b = r; // remainder becomes the new b
    }
    return a; // when b hits 0, a holds the gcd, which also gives gcd(a, 0) = a
}

// finds g = gcd(a, b) along with s and t such that g = s*a + t*b
long long extended_gcd(long long a, long long b, long long& s, long long& t) {
    // a and b are the two numbers, s and t are passed by reference so we can return them too
    vector<long long> quotients; // saves every quotient from the forward division
    long long r0 = a; // r0 and r1 are the current pair of remainders
    long long r1 = b;
    // step 1: divide forward
    while (r1 != 0) { // we keep dividing till the remainder becomes 0
        quotients.push_back(r0 / r1); // save the quotient, we need it for the backward step
        long long r = r0 % r1; // remainder of this division
        r0 = r1; // r1 becomes the new r0
        r1 = r; // remainder becomes the new r1
    }
    // r0 is now the gcd since r1 hit 0
    long long g = r0;
    // step 2: substitute backward
    long long x = 1; // we start with g = 1*g + 0*0
    long long y = 0;
    for (int i = quotients.size() - 1; i >= 0; i--) { // go from the last quotient to the first
        long long q = quotients[i];
        long long next = x - q * y; // new y, we need the old x and y so we cant overwrite them yet
        x = y; // y becomes the new x
        y = next;
    }
    s = x; // now g = x*a + y*b
    t = y;
    return g;
}

// finds the number x between 0 and m - 1 such that a * x leaves remainder 1 when divided by m
uint64 mod_inverse(uint64 a, uint64 m) {
    // a = number we want the inverse of, m = modulus
    long long s, t; // s and t get filled in by extended_gcd
    long long g = extended_gcd((long long)a, (long long)m, s, t); // g = s*a + t*m
    if (g != 1) { // an inverse only exists when a and m share no common factor
        throw std::invalid_argument("no inverse");
    }
    // g = 1 means s*a + t*m = 1, so s*a leaves remainder 1 mod m and s is an inverse
    // but s can be negative so we bring it into the range 0 to m - 1
    long long r = s % (long long)m; // the cast to long long matters, if m stays uint64 then a negative s turns into a huge positive number
    if (r < 0) { // % can leave a negative remainder in C++
        r += m; // adding m shifts it into the valid range
    }
    return r;
}

// checks whether n is prime using trial division
bool is_prime(uint64 n) {
    if (n < 2) { // 0 and 1 are not prime
        return false;
    }
    // if n has a divisor other than 1 and n, the smaller one is at most the square root of n
    // so we can stop once d * d goes past n
    for (uint64 d = 2; d <= n / d; d++) { // d <= n / d means the same as d * d <= n but cant overflow
        if (n % d == 0) { // d divides n so n is composite
            return false;
        }
    }
    return true; // no divisor found, so n is prime
}

// builds the rsa public modulus n and private exponent d from two primes p, q and public exponent e
void generate_keys(uint64 p, uint64 q, uint64 e, uint64& n, uint64& d) {
    // p and q are the primes, e = public exponent, n and d are passed by reference so we can return them
    if (!is_prime(p) || !is_prime(q)) { // both of them have to be prime
        throw std::invalid_argument("p and q must both be prime");
    }
    if (p == q) { // n would be p squared and phi would no longer be (p - 1)(q - 1)
        throw std::invalid_argument("p and q must be different");
    }
    uint64 phi = (p - 1) * (q - 1); // Euler's totient of n, safe to compute since p and q are prime so both are at least 2
    if (e <= 1 || e >= phi || gcd(e, phi) != 1) { // e must be in range and share no factor with phi or it has no inverse
        throw std::invalid_argument("e must be between 1 and phi and coprime to phi");
    }
    n = p * q; // public modulus, fits in 64 bits since p and q are below 2^31
    d = mod_inverse(e, phi); // private exponent, e * d leaves remainder 1 when divided by phi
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

// deciding how many letters fit into one rsa message block
int block_size(uint64 n) { // rsa modulus n
    if (25 >= n) { // smallest block candidate is 25 representing z, if 25 is greater than or equal to n, we cant even fit 1 letter
        // rsa message block must be strictly smaller
        throw std::invalid_argument("Modulus too small");
    }

    uint64 z = 25; // largest possible one letter block
    int k = 1; // currently, one letter fits

    while (k < 9) { // 9 cos uint64 has max capacity of 2^63 so it can fit 9 z(s) at max
        uint64 next = z * 100 + 25; 
        // calculate the largest possible block with one additional letter
        if (next >= n) { // we check if the new candidate even fits
            break;
        }
        z = next; // update
        k++; // letter increased
    }
    return k;
}


string encrypt_text(const string& text, uint64 n, uint64 e) {
    int k = block_size(n); // we get block size so we know how many letters we can safely fit in one rsa message
    // keep only letters and convert them to uppercase
    string clean = "";
    for (int i = 0; i < text.length(); i++) {
        char c = text[i];
        // we use unsigned char as some chars can have numeric values that dont fall in signed char and we use static cast for conversion
        if (isalpha(static_cast<unsigned char>(c))) { // isalpha checks whether the character is a letter
            clean += toupper(static_cast<unsigned char>(c)); // we add the uppercase letter to our message
        }
    }
    while (clean.length() % k != 0) { // since every block must contain exactly k letters
        // if that isnt the case we add X till length is fully divisible by k
        clean += 'X';
    }
    // convert each block into a number and encrypt it
    string result = ""; // this will store our final message
    int width = to_string(n).length(); // determines how many digits every ciphertext block must have

    // we have two loops cos M is reset at every block e.g. if we have STOP, after ST M will be reset to process OP
    // moreover, we process two letters at a time cos our rsa modulus is 2537 and it cant handle more than 2
    for (int i = 0; i < clean.length(); i += k) {
        // we process one block at a time and move through the cleaned message in jumps of k
        uint64 M = 0;
        // convert k letters into one number
        for (int j = 0; j < k; j++) {
            M = M * 100 + (clean[i + j] - 'A'); 
            // x 100 shifts letter making room for another
        }
        // encrypt the number
        uint64 C = encrypt(M, n, e);
        // convert ciphertext to a string
        string block = to_string(C);
        while (block.length() < width) { // to make sure block has required width we add required num of 0s at front
            block = '0' + block;
        }
        // separate ciphertext blocks with one space
        if (result != "") { // if result contains smth, we add space
            result += ' ';
        }
        result += block;
    }
    return result;
}


string decrypt_text(const string& blocks, uint64 n, uint64 d) {
    int k = block_size(n); // block size so we know how many letters can fit into one message
    string result = "";
    if (blocks == "") {
        return "";
    }
    uint64 num = 0; // running variable for num we're currently processing
    // Read the ciphertext one character at a time
    for (int i = 0; i <= blocks.length(); i++) {
        // If we reach a space or the end, we have a complete number
        if (i == blocks.length() || blocks[i] == ' ') { // we separate the numbers like if we have 2345 6784, we handle them both separately
            // decrypt the number (one block basically)
            uint64 M = decrypt(num, n, d);
            string block = "";
            // extract k letters from right to left
            for (int j = 0; j < k; j++) { 
                uint64 value = M % 100; // we extract last two digits
                M = M / 100; // process the remaining block
                // check whether the value represents a valid letter
                if (value > 25) {
                    throw std::invalid_argument("Invalid decrypted value");
                }
                // convert the value into a letter
                char c = 'A' + value;
                // add the letter to the beginning
                block = c + block;
            }
            result += block;
            // Reset num for the next ciphertext block
            num = 0;
        }
        else { // in the case we havent reached a space or the end of the num
            // build the current number digit by digit
            num = num * 10 + (blocks[i] - '0'); // subtracting 0 gives numerical val
        }
    }
    return result;
}

