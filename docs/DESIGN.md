# Design

`osweb` maps operating-system concepts to concrete modules. `scripts/check_layers.sh` enforces include direction.

## OS topic map

| Topic | File | Function |
| --- | --- | --- |
| Descriptor ownership; `close` retried on `EINTR`. | `src/common/fd.cpp` | `Fd::~Fd`, `Fd::reset`, `close_retrying` |
| Expected failures as values. | `src/common/result.hpp` | `Result::success`, `Result::failure` |
| Injectable time for deadlines in tests. | `src/common/clock.cpp` | `Clock::now` |
| Backpressure on bounded work queues. | `src/common/bounded_queue.hpp` | `BoundedQueue::push`, `BoundedQueue::try_push` |
| HTTP/1.1 request parsing (subset). | `src/http/parser.cpp` | `parse_request` |
| Response assembly and conditional GET. | `src/http/response.cpp` | `build_response_headers`, `client_cache_fresh` |
| Listening and accepted sockets. | `src/net/listener.cpp` | `Listener::bind_listen`, `Listener::accept_client` |
| Read/write with deadline ticks. | `src/net/connection_io.cpp` | `read_request`, `send_all` |
| Document-root confinement. | `src/fs/path_resolver.cpp` | `PathResolver::open_path` |
| Zero-copy payload transfer. | `src/platform/sendfile_ops.cpp` | `sendfile_chunk` |
| Sharded in-memory cache. | `src/cache/lru_cache.cpp` | `ShardedLruCache::get`, `ShardedLruCache::put` |
| Worker pool and 503 on overload. | `src/core/thread_pool.cpp` | `ThreadPool::try_submit` |
| Request serving and cache integration. | `src/core/serve_connection.cpp` | `serve_connection`, `send_get_body` |
| Signal-driven graceful shutdown. | `src/core/shutdown.cpp` | `ShutdownSignal::run_signal_thread` |
| Async logging without blocking workers. | `src/log/async_logger.cpp` | `AsyncLogger::info`, `AsyncLogger::run_writer` |
| Staged scheduling policies. | `src/core/scheduler_policy.cpp` | `SchedulerPolicy::pop_next` |

## Lock inventory

| Lock | Location | Protects |
| --- | --- | --- |
| `LruShard::mutex_` | `src/cache/lru_cache.cpp` | Per-shard LRU map and order |
| `BoundedQueue::mutex_` | `src/common/bounded_queue.hpp` | Queue deque and condition waits |
| `AsyncLogger` queue | `src/log/async_logger.cpp` | Log line queue |

Connection counting for pool mode uses `std::atomic<std::size_t>` (`ServeContext::active_connections`); no mutex on the accept path.

## Module direction

`main` may use every layer. `core` composes `net`, `http`, `fs`, `cache`, and `log`. Those five may use `common` and `platform` only. `common` and `platform` may use only each other.