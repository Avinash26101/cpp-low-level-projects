# Multithreaded In-Memory Key-Value Store

A small Redis-style TCP key-value store in C++17 with:

- Concurrent `GET`, `PUT`, `DEL`, `SIZE`
- Fixed-size worker thread pool
- LRU eviction
- Append-only persistence log
- Simple TCP text protocol
- Benchmark client

## Build

```powershell
cmake -S . -B build
cmake --build build --config Release
```

## Run Server

```powershell
.\build\Release\kvstore_server.exe 6379 4 10000 data.aof
```

Arguments:

```text
kvstore_server [port] [workers] [capacity] [persistence_file]
```

## Protocol

Commands are newline-delimited:

```text
PUT key value
GET key
DEL key
SIZE
PING
QUIT
```

Responses:

```text
OK
VALUE some-value
NOT_FOUND
ERROR message
PONG
```

Values are single-line strings. Spaces inside values are preserved after the key.

## Benchmark

```powershell
.\build\Release\kv_benchmark.exe 127.0.0.1 6379 8 10000
```

Arguments:

```text
kv_benchmark [host] [port] [clients] [operations_per_client]
```
