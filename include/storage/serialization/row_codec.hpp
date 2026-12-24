#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <variant>
#include <vector>

#include "lmdb.h"
#include "storage/table/table_schema.hpp"

// One row in schema column order. std::monostate represents SQL NULL.
using RowValue =
    std::variant<std::monostate, bool, std::int8_t, std::int16_t, std::int32_t,
                 std::int64_t, float, double, std::string>;

// Only valid key options
using RowValueKey = std::variant<std::int8_t, std::int16_t, std::int32_t,
                                 std::int64_t, std::string>;

using RowValues = std::vector<RowValue>;

class RowCodec {
public:
  explicit RowCodec(TableSchema schema);

  std::vector<std::byte> Encode(const RowValues &row_values) const;
  RowValues Decode(const std::vector<std::byte> &bytes) const;

  // Encodes a single index key in an order-preserving byte representation so
  // LMDB's default memcmp ordering matches SQL ordering. Integer widths come
  // from the variant alternative; string keys are raw bytes plus a trailing
  // 0x00 terminator so the empty string is still a non-empty LMDB key.
  std::vector<std::byte> EncodeKey(const RowValueKey &key) const;
  RowValueKey DecodeKey(const std::vector<std::byte> &bytes,
                        ColumnType type) const;

  // Non-owning views over encoded buffers for LMDB. The storage vector must
  // outlive the returned MDB_val and must not be modified or reallocated while
  // the MDB_val is in use.
  static MDB_val ToMDBVal(std::vector<std::byte> &bytes) noexcept;
  MDB_val EncodeToMDBVal(const RowValues &row_values,
                         std::vector<std::byte> &storage) const;
  MDB_val EncodeKeyToMDBVal(const RowValueKey &key,
                            std::vector<std::byte> &storage) const;

private:
  TableSchema schema_;
};
