# PostgreSQL Storage Architecture

This folder documents the PostgreSQL persistence code under `src/storage/persistence/postgres` and `include/storage/persistance`.

> Status: `fincore_app` links the adapter and stores fetched quotes and order-book snapshots when a database is available. Integration tests cover it against a real PostgreSQL.

## Documents

- [Component architecture](components.md) — boundaries, ownership, and runtime flow.
- [Data model and lifecycle](data-model.md) — tables, keys, and constraints.
- [Configuration and operation](operations.md) — build dependencies, environment variables, startup, and failure behavior.
- [Known integration gaps](known-gaps.md) — remaining limitations.

## Architecture at a glance

```mermaid
flowchart LR
    A[Ingestion or domain service] -->|MarketDataRepository| B[PostgresMarketDataRepository]
    B -->|validate domain objects| V[Domain validation]
    B -->|prepared statements and transactions| C[PgConnection]
    C -->|libpq| D[(PostgreSQL)]
    M[migration/schema.sql] --> D
```

The persistence port isolates callers from `libpq`. The PostgreSQL adapter owns one connection and is deliberately not thread-safe, so concurrent writers require separate repository instances.

## Source map

| Responsibility | Source |
|---|---|
| Persistence interface and insert summary | `include/storage/persistance/market_data_repository.hpp` |
| libpq connection, result, error, and transaction wrappers | `include/storage/persistance/postgres/pg_connection.hpp`, `src/storage/persistence/postgres/pg_connection.cpp` |
| PostgreSQL repository implementation | `include/storage/persistance/postgres/postgres_market_data_repository.hpp`, `src/storage/persistence/postgres/postgres_market_data_repository.cpp` |
| Database schema | `migration/schema.sql` |
| Build target | `CMakeLists.txt` (`postgres_persistence`) |

Note that the existing directory name is spelled `persistance` in public include paths and namespaces use the correctly spelled `persistence`.
