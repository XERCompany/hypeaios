#pragma once

// HypeAI SQL database engine (user directive: OOBE must register the
// account into the system SQL database). Minimal self-written engine:
// in-memory + persist-through-settings tables, exact-column schema,
// a compact SQL subset parser (CREATE TABLE / INSERT / SELECT with
// WHERE equality). No third-party code — the grammar follows the SQL
// standard facts for those statements only.

#include "hcpp/types.hpp"

namespace hype::db {

    constexpr hcpp::u32 sql_max_tables = 8;
    constexpr hcpp::u32 sql_max_cols = 8;
    constexpr hcpp::u32 sql_max_rows = 64;
    constexpr hcpp::u32 sql_cell_cap = 96;

    struct SqlCell {
        char text[sql_cell_cap];
    };

    struct SqlTable {
        char name[32];
        char cols[sql_max_cols][32];
        hcpp::u32 col_count;
        SqlCell rows[sql_max_rows][sql_max_cols];
        hcpp::u32 row_count;
        bool used;
    };

    void sql_initialize() noexcept;

    // Executes one SQL statement (single statement, no semicolon
    // chaining). Returns true on success; results of SELECT land in
    // the result view below.
    bool sql_exec(const char* statement) noexcept;

    // SELECT result view: valid until the next sql_exec.
    hcpp::u32 sql_result_rows() noexcept;
    const char* sql_result_at(hcpp::u32 row, hcpp::u32 col) noexcept;
    hcpp::u32 sql_result_cols() noexcept;

    // Convenience: direct typed access to the users table for the
    // account subsystem.
    bool sql_insert_user(hcpp::u32 uid, const char* name,
                         const char* method, const char* created) noexcept;
    bool sql_user_exists(const char* name) noexcept;

    bool sql_selftest() noexcept;
}
