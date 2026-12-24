#include "storage/table/physical/index_collection.hpp"

#include <cstddef>
#include <stdexcept>
#include <string>
#include <vector>

#include "lmdb.h"
#include "storage/serialization/row_codec.hpp"

namespace {
void put_entry_insert(MDB_txn *txn, MDB_dbi dbi, MDB_val *key, MDB_val *value) {
  const int rc = mdb_put(txn, dbi, key, value, MDB_NODUPDATA | MDB_NOOVERWRITE);
  if (rc != MDB_SUCCESS) {
    throw std::runtime_error(std::string("IndexCollection::Insert failed: ") +
                             mdb_strerror(rc));
  }
}
void put_entry_edit(MDB_txn *txn, MDB_dbi dbi, MDB_val *key, MDB_val *value) {
  const int rc = mdb_put(txn, dbi, key, value, 9);
  if (rc != MDB_SUCCESS) {
    throw std::runtime_error(std::string("IndexCollection::Insert failed: ") +
                             mdb_strerror(rc));
  }
}

} // namespace

IndexCollection::IndexCollection(Instance &instance, const IndexSchema &schema)
    : instance_(instance), schema_(schema), row_codec_(schema.tableSchema) {};

void IndexCollection::Insert(
    const IndexEntry &entry,
    std::optional<std::reference_wrapper<lmdb::Txn>> parent_txn) {
  std::vector<std::byte> key_storage;
  std::vector<std::byte> value_storage;
  MDB_val key = row_codec_.EncodeKeyToMDBVal(entry.GetKey(), key_storage);
  MDB_val value = row_codec_.EncodeKeyToMDBVal(entry.GetId(), value_storage);

  // Participate in a caller-owned transaction, or own and commit one so the
  // insert is durable when this function returns.
  if (parent_txn.has_value()) {
    lmdb::Txn &txn = parent_txn->get();
    const MDB_dbi dbi = instance_.GetDatabaseInstance(schema_.name, txn);
    put_entry_insert(txn.Get(), dbi, &key, &value);
    return;
  }

  lmdb::Txn txn(instance_.GetEnv());
  const MDB_dbi dbi = instance_.GetDatabaseInstance(schema_.name, txn);
  put_entry_insert(txn.Get(), dbi, &key, &value);
  txn.Commit();
};

// Will not bother to check if the element already exists, as that is another
// database fetch. Will either create or overwrite the existing entry
void IndexCollection::Edit(
    const IndexEntry &old_entry, const IndexEntry &new_entry,
    std::optional<std::reference_wrapper<lmdb::Txn>> parent_txn) {
  // Grab the encoded old key, and encoded new key
  std::vector<std::byte> old_key_storage;
  std::vector<std::byte> old_value_storage;
  MDB_val
  // check error code
  // Do a mb_put on the entry
};

void IndexCollection::Delete(
    const IndexEntry &entry,
    std::optional<std::reference_wrapper<lmdb::Txn>> parent_txn) {};

void IndexCollection::Open(std::optional<RowValueKey> low,
                           std::optional<RowValueKey> high) {}

std::optional<RowValue> IndexCollection::GetNext() {}

void IndexCollection::Close() noexcept {}
