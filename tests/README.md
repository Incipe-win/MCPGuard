# Tests

Unit tests are built and run through xmake:

```sh
xmake test
```

The current suite uses Catch2 and covers parser, policy engine, secret scanner, and InMemoryRateLimiter behavior without requiring MySQL or Redis.
