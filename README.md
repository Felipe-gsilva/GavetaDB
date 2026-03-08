# GavetaDB - Database Storage Engine

**Gaveta** is a (WIP) database storage engine written in pure C, focusing on raw performance and mainly on my personal desires (the joy of writing C code and learning in the process). This DB primary focus will be a high-performance row-based storage, with the impl of a search lock free B-link tree and some more C optimizations. The ideia is to allow users to create schemas to interact with the generic data structures in the backend using transactions to ensure ACID. You can see a plan of the project [here](ToDo.md).

## Compiling

You will need *cmake* in order to run the code:

``` bash

cmake -S . -B target/
cmake --build target/
./target/gaveta

```

## Testing (with CTest)
You can run the tests using CTest, which is included with CMake:

``` bash
cd target/
make test
```
