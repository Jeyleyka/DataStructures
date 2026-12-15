# Data Structures & C++ Standard Library Components

A collection of custom implementations of fundamental C++ data structures and components inspired by the C++ Standard Library.

This project is developed to explore modern C++ programming techniques and understand the internal mechanisms behind commonly used library components.

The implementations are written from scratch, focusing on generic programming, memory management, object lifetime, templates, and data structure design.

## Implementations

### 1. List

Custom implementation of a doubly linked list.

**Key features:**
- Doubly linked structure with a sentinel node.
- Custom bidirectional iterators.
- Const and non-const iterator support.
- Iterator conversion from `iterator` to `const_iterator`.
- Dynamic node allocation and deallocation.
- Basic container operations.

Source: [`list.cpp`](./list.cpp)

### 2. Tuple

Custom implementation of a heterogeneous compile-time container.

**Key features:**
- Variadic templates.
- Recursive composition of tuple elements.
- Compile-time element access through `get<I>()`.
- Perfect forwarding.
- Support for different value categories and const-qualified objects.
- Compile-time type constraints.

Source: [`tuple.cpp`](./tuple.cpp)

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

Source: [`unordered_map.cpp`](./unordered_map.cpp)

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

Source: [`shared_ptr.cpp`](./shared_ptr.cpp)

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

Source: [`variant.cpp`](./variant.cpp)

## Technical Concepts

The project involves practical work with:

- **Modern C++ (C++20)** — concepts, constraints and modern language features.
- **Template Metaprogramming** — variadic templates, type traits, compile-time type selection.
- **Memory Management** — dynamic allocation, object lifetime and manual resource management.
- **Move Semantics** — move constructors, move assignment and perfect forwarding.
- **Iterators** — custom iterator types, const correctness and iterator interfaces.
- **Generic Programming** — reusable components parameterized by types.
- **Object-Oriented Programming** — inheritance and runtime polymorphism.
- **Data Structures** — linked lists, hash tables and heterogeneous containers.

## Technologies

- C++20
- GCC
- Linux
- Git

## Building

Each implementation is provided as a separate C++ source file.

A C++20-compatible compiler is required.

Example compilation:

```bash
g++ -std=c++20 list.cpp -o list
./list
```

Replace `list.cpp` with the desired implementation file to compile another component.

## Project Status

This is an educational project that evolves alongside my study of modern C++.

The primary objective is to understand the design decisions and low-level mechanisms behind standard library components by implementing them independently.
