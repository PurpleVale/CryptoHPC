# CryptoHPC

A C++ library implementing **RSA** and **Diffie-Hellman (DH)** on top of a shared, arbitrary-precision integer engine (`CryptoInt`), with hybrid parallelism (OpenMP / MPI / CUDA) for the computationally heavy parts.

Developed for the *Advanced Methods for Scientific Computing* course.\
Politecnico di Milano - 2026-2027\
**Authors**: [Vale Turco](https://github.com/PurpleVale) and [Bianca Michielan](https://github.com/BiancaMichielan)

---

## Table of contents
1. [To do](#to-do)
2. [Goal and Motivation](#goal-and-motivation)
3. [Architecture](#architecture)
4. [Project structure](#project-structure)
5. [Build instructions](#build-instructions)
6. [Usage](#usage)
7. [Testing](#testing)
8. [Design decisions](#design-decisions)
9. [Parallelization](#parallelization)
10. [Benchmarks](#benchmarks)
11. [References](#references)
12. [License](#license)

---

## To Do
* Define `CryptoInt` and unit tests
* Define the modular arithmetic
* Randomness and primes
* Diffie-Hellman implementation
* RSA implementation
* Parallelism and Benchmarks

---

## Goal and Motivation
RSA and Diffie-Hellman are different algorithms, but they share the same computational building blocks:

| Building block                  | RSA                                  | Diffie-Hellman                         |
|---------------------------------|--------------------------------------|----------------------------------------|
| Large prime generation          | `p`, `q`                             | `p`                                    |
| Random number generation        | prime candidates                     | private exponents `a`, `b`             |
| Modular exponentiation          | `c = m^e mod N`, `m = c^d mod N`     | `A = g^a mod p`, `K = B^a mod p`, ...  |
| Big-integer arithmetic          | `N = p·q`, `φ(N)`, extended Euclid   | all operations modulo `p`              |

Native integer types overflow immediately at these sizes (1024–4096 bits), so we implement the arithmetic ourselves. The project unifies both algorithms over a single `CryptoInt<bits>` core, using C++ concepts, compile-time bit-width specialization and ... (*to be added*). This choice lets us study how the same core can be accelerated with different parallel paradigms.

---

## Architecture
To be added.

### Algorithms steps
The initial design is based on two concept maps of the main steps of each algorithm.

**RSA**
1. Generate random primes `p`, `q` (prime search + PRNG)
2. Compute `N = p·q` (big-integer multiplication)
3. Compute `φ(N) = (p-1)(q-1)`
4. Choose `e < φ(N)` with `gcd(e, φ(N)) = 1` (we use the known prime `2^16 + 1 = 65537`)
5. Compute `d` such that `d·e ≡ 1 (mod φ(N))` (extended Euclidean algorithm)
6. Save keys: private `(d, p, q, φ(N))`, public `(e, N)`
7. Encrypt / decrypt: `c = m^e mod N`, `m = c^d mod N`
    - `e` is small, so encryption needs only ~17 modular multiplications
    - `d` is huge, so decryption uses the **Chinese Remainder Theorem** (two independent half-size exponentiations, which can run in parallel).

**Diffie-Hellman**
1. Generate public parameters `(p, g)`: a large prime and a small generating element
2. Each party picks a private random number (`a`, `b`)
3. Compute public numbers `A = g^a mod p`, `B = g^b mod p`
4. Exchange `A` and `B` over a channel (socket / API)
5. Compute the shared secret `K = B^a mod p = A^b mod p = g^(ab) mod p

---

## Project structure
To be updated:
```
CryptoHPC/
├── .gitignore
├── CMakeLists.txt
├── LICENSE
├── README.md
├── compose.dev.yaml             # Docker Compose dev configuration
├── assets/                      # GUI assets
├── docker/                      # Docker setup
├── src/
│   ├── main.cpp                 # demo
│   ├── CMakeLists.txt  
│   ├── cryptohpc/
│   │   ├── CMakeLists.txt
│   │   ├── cryptohpc.hpp        # types, constants, enums
│   │   ├── cryptoint.hpp        # arbitrary-precision integer
│   │   ├── ciphers.hpp          # Cipher<RSA>, Cipher<XOR>
│   │   └── keymanagers.hpp      # KeyManager<Symmetric/Asymmetric>
│   └──gui/
│       ├── CMakeLists.txt
│       └── gui.cpp                  # GUI front-end
└── tests/                           # unit tests (to do)
        ├── CMakeLists.txt
        ├── test_Ciphers.cpp
        ├── test_CryptoInt.cpp
        └── test_KeyManagers.cpp 
```

---

## Build instructions
### Requirements
To be added.
* A C++20 compiler 
* CMake ≥ 3.20
* *Optional:* OpenMP, an MPI implementation, CUDA Toolkit.

### Build
To be added.

### CMake options
To build the unit tests, to enable MPI parallelism, ...

---

## Usage
To be added: is it needed?\
To define two examples of Application Programming Interfaces for both RSA and Diffie-Hellman.

---

## Testing
To be added.
To do: Unit Tests and Usage examples + Test coverage.\
Tests compare our results against reference values to check correctness.

---

## Design decisions
To be added. Examples by now:
* The **size** of the integers (`CryptoInt<bits>`) **is fixed**. It is a template parameter, stored in a `std::array` of 64-bit limbs. The allowed sizes are: 64 to 4096 bits.
* Partial template specialization of (whole) classes in `ciphers.hpp` and `keymanagers.hpp`.
* ecc. ecc.

---

## Parallelization
To be added.

---

## Benchmarks
To be added.

---

## References
To be added.\
Lists of bibliography sites and papers we are reading.

---

## License
This project is licensed under the MIT License. See the [LICENSE](LICENSE) file for details.