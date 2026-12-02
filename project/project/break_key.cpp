//#include <iostream>
//#include <string>
//#include "rsa.h"
//
//using namespace std;
//
//int main() {
//    // Given public key
//    uint64 n = 1000036000099;
//    uint64 e = 65537;
//
//    // Given ciphertext
//    string ciphertext = "0614157364221 0502078796304 0031583460315";
//
//    // Factor n to find p
//    uint64 p = 0;
//    // we start finding divisors from 2
//    for (uint64 i = 2; i <= n / i; i++) { // if a number has two factors, at least one of them must be less than or equal to its square root
//        // this is why we stop at square root of n
//        if (n % i == 0) { // the moment n is divisible by our divisor that is our p
//            p = i;
//            break;
//        }
//    }
//    // calculate q
//    uint64 q = n / p;
//
//    // calculate Euler's totient
//    uint64 phi = (p - 1) * (q - 1);
//
//    // recover the private key
//    uint64 d = mod_inverse(e, phi);
//
//    // decrypt the ciphertext
//    string message = decrypt_text(ciphertext, n, d);
//
//    // print the results
//    cout << "p = " << p << endl;
//    cout << "q = " << q << endl;
//    cout << "Private key d = " << d << endl;
//    cout << "Decrypted message = " << message << endl;
//
//    return 0;
//}
