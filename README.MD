# Data Structures & C++ Standard Library Components

A collection of custom implementations of fundamental data structures and components inspired by the C++ Standard Library.

The project is developed to explore modern C++ programming techniques and understand the internal mechanisms behind commonly used library components.

All implementations are written from scratch, with a focus on generic programming, memory management, object lifetime, templates, and data structure design.

## Implementations

### 1. List

Custom implementation of a doubly linked list.

**Key features:**
- Circular doubly linked structure with a sentinel node.
- Custom bidirectional iterators.
- Const and non-const iterator support.
- Iterator conversion from `iterator` to `const_iterator`.
- Copy and move semantics.
- Element insertion, removal, and emplacement.
- Range operations: `splice`, `merge`, `remove_if`, and `unique`.
- Stable sorting using a merge sort algorithm.
- Support for move-only types.
- Custom memory management and node lifetime handling.

Source: [`include/list.hpp`](./include/list.hpp)

Tests: [`tests/list_test.cpp`](./tests/list_test.cpp)

### 2. Tuple

Custom implementation of a heterogeneous compile-time container.

**Key features:**
- Variadic templates.
- Recursive composition of tuple elements.
- Compile-time element access through `get<I>()`.
- Perfect forwarding.
- Support for different value categories and const-qualified objects.
- Compile-time type constraints.

Source: [`include/tuple.hpp`](./include/tuple.hpp)

### 3. UnorderedMap

Custom implementation of a hash-table-based associative container.

**Key features:**
- Bucket-based storage.
- Separate chaining for collision resolution.
- Custom iterators.
- Hash caching in nodes.
- Dynamic rehashing.
- Load factor management.
- Key-value storage using `std::pair<const Key, Value>`.
- Element access through `operator[]` and `at()`.

Source: [`include/unordered_map.hpp`](./include/unordered_map.hpp)

### 4. Smart Pointers

Custom implementations of `shared_ptr` and `weak_ptr`.

**Key features:**
- Shared ownership management.
- Custom control block architecture.
- Separate strong and weak reference counters.
- Custom deleter support.
- Converting constructors for compatible pointer types.
- Move and copy semantics.
- `make_shared` and `allocate_shared`.
- `enable_shared_from_this`.

Source: [`include/shared_ptr.hpp`](./include/shared_ptr.hpp)

### 5. Variant

Custom implementation of a type-safe discriminated union.

**Key features:**
- Variadic template-based alternatives.
- Manually managed raw storage.
- Proper alignment using `alignas`.
- Compile-time type and index selection.
- Explicit object construction and destruction.
- Value access through `get`.
- Visitor-based interface through `visit`.
- Support for different value categories.

Source: [`include/variant.hpp`](./include/variant.hpp)

## Technical Concepts

The project involves practical work with:

- **Modern C++ (C++20)** — concepts, constraints, and modern language features.
- **Template Metaprogramming** — variadic templates, type traits, and compile-time type selection.
- **Memory Management** — dynamic allocation, object lifetime, and manual resource management.
- **Move Semantics** — move constructors, move assignment, and perfect forwarding.
- **Iterators** — custom iterator types, const correctness, and iterator interfaces.
- **Generic Programming** — reusable components parameterized by types.
- **Object-Oriented Programming** — inheritance and runtime polymorphism.
- **Data Structures and Algorithms** — linked lists, hash tables, and sorting algorithms.

## Technologies

- C++20
- GCC
- CMake
- GoogleTest
- Linux
- Git

## Building

Clone the repository:

```bash
git clone https://github.com/Jeyleyka/data_structures.git
cd data_structures
```

Configure and build the project:

```bash
cmake -S . -B build
cmake --build build
```

Run tests:

```bash
ctest --test-dir build --output-on-failure
```

GoogleTest is configured through CMake FetchContent.

## Project Structure

```text
.
├── include/              # Refactored component headers
│   ├── list.hpp
│   ├── shared_ptr.hpp
│   ├── tuple.hpp
│   ├── unordered_map.hpp
│   └── variant.hpp
├── tests/
│   └── list_test.cpp
├── CMakeLists.txt
├── list.cpp
├── shared_ptr.cpp
├── tuple.cpp
├── unordered_map.cpp
└── variant.cpp
```

## Project Status
The project is currently undergoing a gradual refactoring process. The list implementation has been moved to a header-only structure and is covered by automated tests. Other components are planned for subsequent refactoring.
