# Data Model and Lifecycle

`migration/schema.sql` creates everything in the `fincore` schema. It needs no PostgreSQL extensions.

## Logical model

```mermaid
erDiagram
    INSTRUMENTS ||--o{ QUOTES : symbol
    INSTRUMENTS ||--o{ TICKS : symbol
    DATA_SOURCES ||--o{ QUOTES : source
    DATA_SOURCES ||--o{ TICKS : source
    INSTRUMENTS ||--o{ ORDER_BOOK_SNAPSHOTS : symbol
    INSTRUMENTS ||--o{ TECHNICAL_INDICATORS : symbol
    DATA_SOURCES ||--o{ ORDER_BOOK_SNAPSHOTS : source
    DATA_SOURCES ||--o{ TECHNICAL_INDICATORS : source

    INSTRUMENTS {
        varchar symbol PK
        varchar name
        varchar asset_class
        varchar exchange
        smallint tick_size_decimals
        boolean is_active
    }
    DATA_SOURCES {
        varchar code PK
        varchar display_name
        text base_url
        boolean is_active
    }
    QUOTES {
        varchar symbol FK
        varchar source FK
        timestamptz timestamp
        numeric price
        numeric open
        numeric high
        numeric low
        numeric volume
        numeric change_pct
    }
    TICKS {
        varchar symbol FK
        varchar source FK
        timestamptz timestamp
        varchar trade_id
        numeric price
        numeric size
        char side
    }
    ORDER_BOOK_SNAPSHOTS {
        varchar symbol FK
        varchar source FK
        timestamptz snapshot_time
        numeric best_bid
        numeric best_ask
        numeric mid_price
        numeric spread
        numeric imbalance
        numeric total_bid_vol
        numeric total_ask_vol
    }
    TECHNICAL_INDICATORS {
        varchar symbol FK
        varchar source FK
        varchar indicator_name
        timestamptz timestamp
        numeric value
        jsonb parameters
    }
```

Prices are `NUMERIC(20,8)` and volumes `NUMERIC(24,8)`, matching the eight fractional digits of `domain::Decimal`. `mid_price` and `spread` are stored generated columns.

## Integrity and deduplication

Inserts use `ON CONFLICT DO NOTHING` on these keys:

- quotes: `(symbol, source, timestamp)`;
- ticks with a trade ID: `(source, symbol, trade_id)`;
- snapshots: `(symbol, source, snapshot_time)`;
- indicators: `(symbol, source, indicator_name, timestamp, parameters)`.

Foreign keys require the instrument and data source to exist first. Check constraints repeat the C++ validation rules in the database.

## Lifecycle

There is no partitioning, compression, or retention policy.
