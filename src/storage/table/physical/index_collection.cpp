#include "storage/table/physical/index_collection.hpp"

#include <stdexcept>
#include <string>
#include <vector>

#include "lmdb.h"
#include "storage/serialization/row_codec.hpp"

namespace {
void put_entry(MDB_txn *txn, MDB_dbi dbi, MDB_val *key, MDB_val *value) {
  const int rc = mdb_put(txn, dbi, key, value, 0);
  if (rc != MDB_SUCCESS) {
    throw std::runtime_error(std::string("IndexCollection::Insert failed: ") +
                             mdb_strerror(rc));
  }
}
} // namespace

IndexCollection::IndexCollection(Instance &instance, const IndexSchema &schema)
    : instance_(instance), schema_(schema) {};

void IndexCollection::Insert(
    const IndexEntry &entry,
    std::optional<std::reference_wrapper<lmdb::Txn>> parent_txn) {
  const RowCodec codec(schema_.tableSchema);
  std::vector<std::byte> key_storage;
  std::vector<std::byte> value_storage;
  MDB_val key = codec.EncodeKeyToMDBVal(entry.GetKey(), key_storage);
  MDB_val value = codec.EncodeKeyToMDBVal(entry.GetId(), value_storage);

  // When the caller supplies a transaction, participate in it and let the
  // caller decide whether to commit or abort. Otherwise own and commit the
  // transaction so the insert is durable when this function returns.
  if (parent_txn.has_value()) {
    lmdb::Txn &txn = parent_txn->get();
    const MDB_dbi dbi =
        instance_.GetDatabaseInstance(schema_.name, txn);
    put_entry(txn.Get(), dbi, &key, &value);
    return;
  }

  lmdb::Txn txn(instance_.GetEnv());
  const MDB_dbi dbi = instance_.GetDatabaseInstance(schema_.name, txn);
  put_entry(txn.Get(), dbi, &key, &value);
  txn.Commit();
};

void IndexCollection::Edit(
    const IndexEntry &old_entry, const IndexEntry &new_entry,
    std::optional<std::reference_wrapper<lmdb::Txn>> parent_txn) {};

void IndexCollection::Delete(
    const IndexEntry &entry,
    std::optional<std::reference_wrapper<lmdb::Txn>> parent_txn) {};

void IndexCollection::Open(std::optional<RowValueKey> low,
                           std::optional<RowValueKey> high) {}

std::optional<RowValue> IndexCollection::GetNext() {}

void IndexCollection::Close() noexcept {}
