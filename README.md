# Redis-like Key-Value Server (C++)

A lightweight, single-threaded, event-driven key-value server and client written from scratch in C++ using POSIX sockets and `poll()`.

## Overview

This project implements a networked in-memory key-value store modeled after Redis. It handles multiple concurrent client connections on a single thread using non-blocking I/O, a custom length-prefixed binary protocol, and manual buffer management without external networking frameworks.

## Highlights

- **Event-Driven Concurrency:** Single-threaded `poll()` event loop managing multiple non-blocking client sockets simultaneously.
- **Custom Buffer Management:** Replaces `std::vector` front-erasure with a custom `Buffer` struct (`begin`, `end`, `data_begin`, `data_end`) that supports O(1) consumption and `memmove`-based compaction before reallocating.
- **Binary Wire Protocol:** Length-prefixed framing (`[4-byte total len][4-byte arg count][4-byte arg len][arg bytes]...`) with support for pipelined requests.
- **In-Memory Store:** Supports `get`, `set` (using O(1) string swap), and `del` commands with structured status codes (`RES_OK`, `RES_NX`, `RES_ERR`).

## Build & Run

Compile the server and client with `g++`:

```bash
g++ -Wall -Wextra -O2 -o server src/server_event.cpp
g++ -Wall -Wextra -O2 -o client src/client.cpp
```

Start the server:

```bash
./server
```

In another terminal, run commands with the client:

```bash
./client set k1 hello1
./client get k1
./client del k1
```

## Future Features & Goals


## Acknowledgments

Built as a systems programming exercise following the architecture and concepts from [Build Your Own Redis with C/C++](https://build-your-own.org/redis), with ongoing extensions and refactoring.
