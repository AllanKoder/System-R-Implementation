#pragma once
#include "lmdb.h"
#include "lmdb/database.hpp"
#include "storage/table/table_schema.hpp"
#include <map>
#include <string>
// Class which holds the entire database instance, it will be passed around in
// order to actually interact with the API's that we want.

// NOTE: Architecture is built around no duplicate key/value pairs. Much easier
// and faster to built around those constraints.
class Instance final {
public:
  // define the virtual memory file upper limit.
  // 1UL << 30 bytes = 1 GB
  explicit Instance(std::string path, size_t database_size_bytes = (1UL << 30));

  MDB_env *GetEnv();
  MDB_dbi GetDatabaseInstance(std::string name);
  MDB_dbi GetDatabaseInstance(std::string name, lmdb::Txn &txn);
  TableSchema GetDatabaseSchema(std::string name);
  // Get Config
  // Get Execution Env
  // Get
private:
  MDB_env *env_;
  std::map<std::string, lmdb::Database> database_instances_;
  std::map<std::string, TableSchema> database_schema_;
};
