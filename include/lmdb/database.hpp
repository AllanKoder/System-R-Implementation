#pragma once
#include "lmdb.h"
#include "lmdb/transaction.hpp"
#include "storage/table/table_schema.hpp"

namespace lmdb {
class Database final {
public:
  explicit Database(TableSchema &schema, Txn &txn, const char *name,
                    unsigned int flags = 0);
  ~Database();

  MDB_dbi GetDatabase();

  Database(const Database &other) = delete;
  Database &operator=(const Database &other) = delete;
  Database(Database &&other) noexcept;
  Database &operator=(Database &&other) noexcept;

private:
  MDB_dbi dbi_;
  TableSchema schema_;
};
} // namespace lmdb
