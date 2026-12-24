#include "storage/table/physical/index_collection.hpp"

#include <cstddef>
#include <cstring>
#include <stdexcept>
#include <string>
#include <vector>

#include "lmdb.h"
#include "lmdb/transaction.hpp"
#include "storage/serialization/row_codec.hpp"
#include "storage/table/index_entry.hpp"

namespace {
bool same_bytes(const MDB_val &lhs, const MDB_val &rhs) {
  return lhs.mv_size == rhs.mv_size &&
         (lhs.mv_size == 0 ||
          std::memcmp(lhs.mv_data, rhs.mv_data, lhs.mv_size) == 0);
}

void insert_entry(MDB_txn *txn, MDB_dbi dbi, MDB_val *key, MDB_val *value) {
  const int rc = mdb_put(txn, dbi, key, value, MDB_NOOVERWRITE);
  if (rc != MDB_SUCCESS) {
    throw std::runtime_error(
        std::string("IndexCollection::insert_entry failed: ") +
        mdb_strerror(rc));
  }
}
void delete_entry(MDB_txn *txn, MDB_dbi dbi, MDB_val *key, MDB_val *value) {
  const int rc = mdb_del(txn, dbi, key, value);
  if (rc != MDB_SUCCESS) {
    throw std::runtime_error(
        std::string("IndexCollection::delete_entry failed: ") +
        mdb_strerror(rc));
  }
}

} // namespace

IndexCollection::IndexCollection(Instance &instance, const IndexSchema &schema)
    : instance_(instance), schema_(schema), row_codec_(schema.tableSchema),
      dbi_(instance.GetDatabaseInstance(schema.name)) {};

void IndexCollection::Insert(
    const IndexEntry &entry,
    std::optional<std::reference_wrapper<lmdb::Txn>> parent_txn) {
  std::vector<std::byte> key_storage;
  std::vector<std::byte> value_storage;
  MDB_val key = row_codec_.EncodeKeyToMDBVal(entry.GetKey(), key_storage);
  MDB_val value = row_codec_.EncodeKeyToMDBVal(entry.GetId(), value_storage);

  // Participate in a caller-owned transaction
  lmdb::Txn txn(instance_.GetEnv(), parent_txn);
  insert_entry(txn.Get(), dbi_, &key, &value);
  txn.Commit();
};

// Verifies the exact old entry exists, then replaces it with the new entry.
// Uses a nested transaction when the caller owns the parent so a failed insert
// rolls back the preceding delete instead of leaving the parent transaction
// partially modified.
void IndexCollection::Edit(
    const IndexEntry &old_entry, const RowValueKey &new_key_entry,
    std::optional<std::reference_wrapper<lmdb::Txn>> parent_txn) {
  std::vector<std::byte> old_key_storage;
  std::vector<std::byte> old_value_storage;
  std::vector<std::byte> new_key_storage;
  MDB_val old_key =
      row_codec_.EncodeKeyToMDBVal(old_entry.GetKey(), old_key_storage);
  MDB_val old_value =
      row_codec_.EncodeKeyToMDBVal(old_entry.GetId(), old_value_storage);
  MDB_val new_key =
      row_codec_.EncodeKeyToMDBVal(new_key_entry, new_key_storage);

  lmdb::Txn txn(instance_.GetEnv(), parent_txn);

  // mdb_get overwrites the data MDB_val with a pointer to LMDB's stored value,
  // so keep it separate from the encoded old id used for deletion.
  MDB_val stored_value{};
  const int rc = mdb_get(txn.Get(), dbi_, &old_key, &stored_value);
  if (rc != MDB_SUCCESS) {
    throw std::runtime_error(
        std::string("IndexCollection::Edit old entry not found: ") +
        mdb_strerror(rc));
  }
  if (!same_bytes(stored_value, old_value)) {
    throw std::runtime_error(
        "IndexCollection::Edit old entry id does not match stored value");
  }

  delete_entry(txn.Get(), dbi_, &old_key, &old_value);
  insert_entry(txn.Get(), dbi_, &new_key, &old_value);
  txn.Commit();
};

void IndexCollection::Delete(
    const IndexEntry &entry,
    std::optional<std::reference_wrapper<lmdb::Txn>> parent_txn) {
  std::vector<std::byte> key_storage;
  std::vector<std::byte> value_storage;
  MDB_val key = row_codec_.EncodeKeyToMDBVal(entry.GetKey(), key_storage);
  MDB_val value = row_codec_.EncodeKeyToMDBVal(entry.GetId(), value_storage);

  lmdb::Txn txn(instance_.GetEnv(), parent_txn);

  // mdb_get overwrites the data MDB_val with a pointer to LMDB's stored value,
  // so keep it separate from the encoded old id used for deletion.
  MDB_val stored_value{};
  const int rc = mdb_get(txn.Get(), dbi_, &key, &stored_value);
  if (rc != MDB_SUCCESS) {
    throw std::runtime_error(
        std::string("IndexCollection::Delete old entry not found: ") +
        mdb_strerror(rc));
  }
  if (!same_bytes(stored_value, value)) {
    throw std::runtime_error(
        "IndexCollection::Delete old entry id does not match stored value");
  }

  delete_entry(txn.Get(), dbi_, &key, &value);
  txn.Commit();
};

void IndexCollection::Open(std::optional<RowValueKey> low,
                           std::optional<RowValueKey> high) {}

std::optional<RowValue> IndexCollection::GetNext() {}

void IndexCollection::Close() noexcept {}
