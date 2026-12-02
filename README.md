# RSA Project

A from-scratch RSA implementation in C++ with a test suite, a key-breaking demo, and a small desktop GUI built with Dear ImGui. Written for a Discrete Structures course.

## Features

- Modular arithmetic built from scratch: `mul_mod`, `mod_exp`, `gcd`, `extended_gcd`, `mod_inverse`
- Primality testing by trial division
- Key generation from two primes `p`, `q` and a public exponent `e`
- Text encryption and decryption (letters A-Z packed into blocks that fit under the modulus)
- A brute-force factoring demo that recovers a private key from a small public key
- A GUI with Encrypt, Decrypt and Generate Keys panels

## Project structure

```
RSA-Project/
└── project/
    ├── project.slnx
    └── project/
        ├── rsa.h / rsa.cpp     core RSA functions
        ├── test_rsa.cpp        tests (assert-based)
        ├── break_key.cpp       factoring demo
        ├── gui.cpp             Dear ImGui front end (Win32 + DirectX11)
        └── imgui/              Dear ImGui source files
```

The GUI only calls the functions declared in `rsa.h`. The core files contain no GUI code.

## Requirements

- Windows
- Visual Studio with the "Desktop development with C++" workload
- [Dear ImGui](https://github.com/ocornut/imgui) source files in the `imgui` folder (core files plus the `imgui_impl_win32` and `imgui_impl_dx11` backends)

## Building and running

Each of `test_rsa.cpp`, `break_key.cpp` and `gui.cpp` has its own `main`, so **only one `main` may be active at a time**. Comment out the other two (Ctrl+K, Ctrl+C to comment, Ctrl+K, Ctrl+U to uncomment), save, then build and run.

Project settings needed for the GUI:

- C/C++ -> General -> Additional Include Directories: `$(ProjectDir)imgui`
- Precompiled Header: Not Using
- The ImGui `.cpp` files are included in the project
- `d3d11.lib` and `d3dcompiler.lib` are linked automatically through `#pragma comment` in `gui.cpp`
- Linker -> System -> SubSystem: Console

Run the tests in a **Debug** configuration. `assert` is compiled out in Release builds, so a Release run prints "All tests passed" without checking anything.

## Using the GUI

Each panel is independent and runs only when you click its own button.

| Panel | Inputs | Output |
|---|---|---|
| Generate Keys | `p`, `q`, `e` | `n` and private exponent `d` |
| Encrypt | `n`, `e`, message | Ciphertext blocks separated by spaces |
| Decrypt | `n`, `d`, ciphertext | Plaintext |

Errors from the core (for example a non-prime `p`) appear in red under the panel.

### Example values

| Action | Input | Expected output |
|---|---|---|
| Generate Keys | `p = 43`, `q = 59`, `e = 13` | `n = 2537, d = 937` |
| Encrypt | `n = 2537`, `e = 13`, `STOP` | `2081 2182` |
| Decrypt | `n = 2537`, `d = 937`, `0981 0461` | `HELP` |

## Core API (`rsa.h`)

| Function | Purpose |
|---|---|
| `mul_mod(a, b, m)` | `a * b mod m` without forming the full product |
| `mod_exp(b, n, m)` | `b^n mod m` by repeated squaring |
| `gcd(a, b)` | Euclidean algorithm |
| `extended_gcd(a, b, s, t)` | Returns `g = gcd(a, b)` with `g = s*a + t*b` |
| `mod_inverse(a, m)` | Modular inverse, throws if none exists |
| `is_prime(n)` | Trial division |
| `generate_keys(p, q, e, n, d)` | Builds the public modulus and private exponent |
| `encrypt(M, n, e)` / `decrypt(C, n, d)` | Single-number RSA |
| `block_size(n)` | How many letters fit in one block |
| `encrypt_text(text, n, e)` / `decrypt_text(blocks, n, d)` | Text interface |

Invalid input throws `std::invalid_argument`.

## How text is encoded

Only letters are kept and converted to uppercase (`A = 00` ... `Z = 25`). The text is padded with `X` to a multiple of the block size, and each block of `k` letters becomes one number, two digits per letter. The block size `k` is the largest value for which the biggest possible block (`ZZ...Z`) is still smaller than `n`. Each ciphertext block is zero-padded to the number of digits in `n`.

## Limitations

- `p` and `q` should stay below 2^31 so `p * q` and `(p - 1) * (q - 1)` fit in 64 bits. This is not enforced in code.
- Only the letters A-Z are supported. Digits, spaces and punctuation are dropped during encryption.
- Decryption expects well-formed ciphertext: blocks separated by single spaces, digits only.
- This is an educational implementation. Do not use it to protect real data: the keys are tiny, there is no padding scheme, and primality testing is trial division.

## Key-breaking demo

`break_key.cpp` factors a small public modulus by trial division, rebuilds `phi` and the private exponent, and decrypts a given ciphertext. It illustrates why RSA needs large primes.

## Credits

Dear ImGui by Omar Cornut and contributors, MIT licensed. See `imgui/LICENSE.txt`.