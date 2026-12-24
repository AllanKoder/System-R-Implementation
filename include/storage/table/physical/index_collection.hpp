#pragma once
#include <functional>
#include <optional>

#include "lmdb.h"
#include "lmdb/transaction.hpp"

#include "main/instance.hpp"
#include "query/iterator/row_iterator.hpp"
#include "storage/serialization/row_codec.hpp"
#include "storage/table/index_entry.hpp"
#include "storage/table/index_schema.hpp"

// Represents the physical IndexCollection, holding the actual LMDB data.
// IndexCollection is an abstraction over the API operations for an index
// Used for the physical operation in the query plan, for scanning, and seeking
// indexes
class IndexCollection final : RowIterator {
public:
  explicit IndexCollection(Instance &instance, const IndexSchema &schema);

  void Insert(const IndexEntry &entry,
              std::optional<std::reference_wrapper<lmdb::Txn>> parent_txn);
  void Edit(const IndexEntry &old_entry, const RowValueKey &new_key_entry,
            std::optional<std::reference_wrapper<lmdb::Txn>> parent_txn);
  void Delete(const IndexEntry &entry,
              std::optional<std::reference_wrapper<lmdb::Txn>> parent_txn);

  // Setup for Scan
  void Open(std::optional<RowValueKey> low = std::nullopt,
            std::optional<RowValueKey> high = std::nullopt);
  std::optional<RowValue> GetNext();
  void Close() noexcept;

private:
  Instance &instance_;
  const IndexSchema &schema_;
  RowCodec row_codec_;
  MDB_dbi dbi_;

  MDB_cursor *cursor_ = nullptr;
};
