#include "storage/persistance/postgres/postgres_market_data_repository.hpp"

#include <gtest/gtest.h>

#include <chrono>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

namespace fincore::persistence::postgres {
namespace {

using domain::Decimal;

class PostgresRepositoryIntegrationTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Unique per test, so suites can run in parallel. Symbols hold 16 characters.
        const auto ticks = std::chrono::steady_clock::now().time_since_epoch().count();
        symbol_ = "IT" + std::to_string(ticks % 100'000'000'000'000LL);

        const auto config = ConnectionConfig::from_environment();
        try {
            verifier_ = std::make_unique<PgConnection>(config);
        } catch (const DatabaseError& error) {
            GTEST_SKIP() << "PostgreSQL is unavailable: " << error.what();
        }
        if (verifier_->execute("SELECT to_regclass('fincore.quotes')").is_null(0, 0)) {
            GTEST_SKIP() << "migration/schema.sql has not been applied";
        }

        repository_ = std::make_unique<PostgresMarketDataRepository>(config);
        repository_->upsert_data_source({symbol_, "Integration test", std::nullopt, true});
        repository_->upsert_instrument(
            {symbol_, "Integration test", domain::AssetClass::equity, "TEST", 2, true});
    }

    // Removes only the rows created for this test's unique symbol.
    void TearDown() override {
        if (!repository_) {
            return;
        }
        for (const char* table : {"quotes", "ticks", "order_book_snapshots",
                                  "technical_indicators", "instruments"}) {
            (void)verifier_->execute_params(
                "DELETE FROM fincore." + std::string{table} + " WHERE symbol = $1", {symbol_});
        }
        (void)verifier_->execute_params(
            "DELETE FROM fincore.data_sources WHERE code = $1", {symbol_});
    }

    domain::Quote quote_at(std::chrono::seconds epoch, const char* price) const {
        return {symbol_, symbol_, domain::Timestamp{epoch},
                Decimal::from_string(price), Decimal::from_string("100"),
                Decimal::from_string("110"), Decimal::from_string("90"),
                Decimal::from_string("42000000"), std::nullopt};
    }

    std::string symbol_;
    std::unique_ptr<PgConnection> verifier_;
    std::unique_ptr<PostgresMarketDataRepository> repository_;
};

TEST_F(PostgresRepositoryIntegrationTest, LatestQuoteRoundTripsNewestRow) {
    const std::vector quotes{quote_at(std::chrono::seconds{1'700'000'100}, "101.12345678"),
                             quote_at(std::chrono::seconds{1'700'000'000}, "99.5")};
    EXPECT_EQ(repository_->insert_quotes(quotes).inserted, 2U);

    const auto latest = repository_->latest_quote(symbol_, symbol_);
    ASSERT_TRUE(latest.has_value());
    EXPECT_EQ(latest->timestamp, quotes[0].timestamp);
    EXPECT_EQ(latest->price.to_string(), "101.12345678");
    EXPECT_EQ(latest->volume.to_string(), "42000000.00000000");
    EXPECT_FALSE(latest->change_pct.has_value());
}

TEST_F(PostgresRepositoryIntegrationTest, DuplicateQuoteIsIgnored) {
    const std::vector quotes{quote_at(std::chrono::seconds{1'700'000'000}, "101")};
    EXPECT_EQ(repository_->insert_quotes(quotes).inserted, 1U);
    EXPECT_EQ(repository_->insert_quotes(quotes).duplicates(), 1U);
}

TEST_F(PostgresRepositoryIntegrationTest, FailedBatchRollsBack) {
    auto unknown = quote_at(std::chrono::seconds{1'700'000'100}, "101");
    unknown.symbol = "X" + symbol_.substr(1);  // Not registered: foreign key fails.
    const std::vector quotes{quote_at(std::chrono::seconds{1'700'000'000}, "101"), unknown};

    EXPECT_THROW((void)repository_->insert_quotes(quotes), DatabaseError);
    EXPECT_FALSE(repository_->latest_quote(symbol_, symbol_).has_value());
}

TEST_F(PostgresRepositoryIntegrationTest, StoresTicksSnapshotsAndIndicators) {
    const domain::Timestamp now{std::chrono::seconds{1'700'000'000}};
    const auto one = Decimal::from_string("1");

    const std::vector<domain::Tick> ticks{
        {symbol_, symbol_, now, "T1", one, one, domain::TradeSide::bid},
        {symbol_, symbol_, now, "T1", one, one, domain::TradeSide::bid}};
    EXPECT_EQ(repository_->insert_ticks(ticks).inserted, 1U);

    const std::vector<domain::OrderBookSnapshot> snapshots{
        {symbol_, symbol_, now, one, one, Decimal::from_string("0.5"), one, one}};
    EXPECT_EQ(repository_->insert_order_book_snapshots(snapshots).inserted, 1U);

    const std::vector<domain::TechnicalIndicator> indicators{
        {symbol_, symbol_, "RSI", now, one, R"({"period": 14})"}};
    EXPECT_EQ(repository_->insert_technical_indicators(indicators).inserted, 1U);
}

}  // namespace
}  // namespace fincore::persistence::postgres
