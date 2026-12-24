#include "main/instance.hpp"
#include "lmdb.h"
#include "lmdb/database.hpp"
#include "lmdb/lmdb_utils.h"
#include "storage/table/table_schema.hpp"

Instance::Instance(std::string path, size_t database_size_bytes) {
  LMDB_CHECK(mdb_env_create(&env_));
  LMDB_CHECK(mdb_env_set_maxdbs(env_, 128));
  LMDB_CHECK(mdb_env_set_mapsize(env_, database_size_bytes));
  // default flags are fine
  // Permissions: (Owner can read + write, Group can read+write, Other can only
  // read)
  LMDB_CHECK(mdb_env_open(env_, path.data(), 0, 0664));
}

TableSchema Instance::GetDatabaseSchema(std::string name) {
  auto it = database_schema_.find(name);
  if (it == database_schema_.end()) {
    return TableSchema({});
  }
  return it->second;
}

MDB_dbi Instance::GetDatabaseInstance(std::string name) {
  auto it = database_instances_.find(name);
  if (it != database_instances_.end()) {
    return it->second.GetDatabase();
  }
  // Make a TXN just to open the database.
  lmdb::Txn txn(env_);
  const MDB_dbi dbi = GetDatabaseInstance(std::move(name), txn);
  txn.Commit();
  return dbi;
}

MDB_dbi Instance::GetDatabaseInstance(std::string name, lmdb::Txn &txn) {
  auto it = database_instances_.find(name);
  if (it != database_instances_.end()) {
    return it->second.GetDatabase();
  }
  TableSchema schema = GetDatabaseSchema(name);
  lmdb::Database db(schema, txn, name.c_str(), MDB_CREATE | MDB_NODUPDATA);
  it = database_instances_.emplace(std::move(name), std::move(db)).first;
  return it->second.GetDatabase();
}

MDB_env *Instance::GetEnv() { return env_; }
