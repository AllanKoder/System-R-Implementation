#include "lmdb/database.hpp"
#include "lmdb.h"
#include "lmdb/lmdb_utils.h"
#include "lmdb/transaction.hpp"
#include "storage/table/table_schema.hpp"
#include <utility>

namespace lmdb {
Database::Database(TableSchema &schema, lmdb::Txn &txn, const char *name,
                   unsigned int flags)
    : schema_(schema) {
  LMDB_CHECK(mdb_open(txn.Get(), name, flags, &dbi_));
}

Database::~Database() = default;

Database::Database(Database &&other) noexcept
    : dbi_(other.dbi_), schema_(std::move(other.schema_)) {
  other.dbi_ = 0;
}

Database &Database::operator=(Database &&other) noexcept {
  if (this != &other) {
    dbi_ = other.dbi_;
    schema_ = std::move(other.schema_);
    other.dbi_ = 0;
  }
  return *this;
}

MDB_dbi Database::GetDatabase() { return dbi_; }
} // namespace lmdb
