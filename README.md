# GavetaDB - Database Storage Engine

**Gaveta** is a (WIP) storage engine written in pure C, focusing on raw performance and mainly on my personal desires (the joy of writing C code and learning in the process). This DB primary focus will be a high-performance row-based storage, with the impl of a search lock free B-link tree and some more C optimizations. The ideia is to allow users to create schemas to interact with the generic data structures in the backend using transactions to ensure ACID. You can see a plan of the project [here](#TODO).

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


# TODO

I will migrate this project into a complete storage system.
I'm thinking of a Redis basics and internals first, followed by a B-Link impl and whatever comes to mind later on.

- [X] Logger system
- [ ] pre-commit cfg and tests - I will probably make an agent write them both

- [ ] Generic Data Structures (such as BTree, HashTable, LinkedList, etc)
  - [X] GenericQueue
  - [X] GenericLinkedList
  - [ ] GenericStack
  - [X] GenericHashTable (with user given hash function)
  - [X] GenericDynamicArray (rewrite from previous project)
  - [ ] Migrate these Generics datatype into a simple datatype -> like GenericQueue into Queue

- [ ] Memory Unit upgrade
    - [ ] Curr Allocator Upgrade
      - [ ] PageTable
      - [ ] Slab Alocator 
    - [ ] ArenaAlocator
    - [ ] Dont know anymore


- [ ] Compact DS from redis for somewhat learning - https://deepwiki.com/redis/redis/3.4-compact-data-structures 

- [ ] Compression
    - [ ] LZF 

- [ ] REPL 

- [ ] B-Link Tree Implementation
  - [X] Refactor to use Generic Data Structures
  - [ ] Export API
  - [ ] Upgrade caching layer
  - [ ] Pinning pages for thread safety
  - [ ] Better serialization format
  - [ ] Core Logic

- [ ] Schema creation
- [ ] Transactions
- [ ] Implement lazy write back
- [ ] Query language parser
