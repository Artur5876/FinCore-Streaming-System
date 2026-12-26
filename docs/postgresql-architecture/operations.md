# Configuration and Operation

## Build integration

CMake requires PostgreSQL and builds `postgres_persistence` from the connection and repository sources. The library links `fincore_domain` and `PostgreSQL::PostgreSQL`.

`fincore_app` links `postgres_persistence`; its `postgres` command mode exposes
repository writes and latest-quote reads. Running it without arguments retains
the interactive Redis/API workflow and also persists fetched quotes and derived
order-book snapshots to PostgreSQL.

## Runtime configuration

`ConnectionConfig::from_environment()` reads:

| Variable | Default | Meaning |
|---|---|---|
| `FINCORE_DB_HOST` | `127.0.0.1` | Database host |
| `FINCORE_DB_PORT` | `5434` | Database port |
| `FINCORE_DB_NAME` | `mydb` | Database name |
| `FINCORE_DB_USER` | `StaticGhost` | Login role |
| `FINCORE_DB_PASSWORD` | development password | Login password |
| `FINCORE_DB_APPLICATION_NAME` | `fincore-cpp` | PostgreSQL session application name |
| `FINCORE_DB_CONNECT_TIMEOUT` | `5` | Positive timeout in seconds |

The timeout parser rejects empty-invalid, non-numeric, zero, and negative explicit values. The connection session is switched to UTC immediately after connecting.

Compose reads the same port, name, user, and password variables, so both sides stay aligned.

## Startup

1. Start PostgreSQL with `./scripts/run_docker.sh postgres`. A new volume gets `migration/schema.sql` automatically.
2. For any other database, apply `migration/schema.sql` with `psql` and set `FINCORE_DB_*`.
3. Run `./build/fincore_app`. It registers its symbols and the `ALPHA_VANTAGE` source before the first quote.

The repository prepares its SQL statements during construction, so a missing table, column, or schema fails early.

## Error and transaction behavior

- Connection and query failures throw `DatabaseError`.
- PostgreSQL SQLSTATE is retained when the server supplies one.
- An invalid environment timeout throws `std::invalid_argument`.
- Batch domain validation happens before `BEGIN`, avoiding a partially started write for invalid input.
- A SQL failure during a batch unwinds the stack and triggers best-effort rollback.
- Empty batches return immediately without opening a transaction.

## Deployment notes

For production, inject secrets externally, restrict network exposure, and run versioned migrations through a deployment process rather than embedding default passwords in SQL.
