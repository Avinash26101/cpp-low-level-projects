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
.\build\Release\kvstore_server.exe 6379 4 10000 data.aof 64
```

Arguments:

```text
kvstore_server [port] [workers] [capacity] [persistence_file|off] [shards]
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
.\build\Release\kv_benchmark.exe 127.0.0.1 6379 32 50000 1024 50
```

Arguments:

```text
kv_benchmark [host] [port] [clients] [operations_per_client] [pipeline_depth] [get_percent]
```

## Performance Mode

For memory-only throughput benchmarks, disable persistence and use pipelined requests:

```powershell
.\build\Release\kvstore_server.exe 6384 32 1000000 off 256
.\build\Release\kv_benchmark.exe 127.0.0.1 6384 32 50000 1024 50
```

Representative result on this machine:

```text
operations: 1600000
clients: 32
pipeline_depth: 1024
get_percent: 50
throughput_ops_sec: 303872
```

The store uses sharded synchronization and batched TCP responses in this mode.
