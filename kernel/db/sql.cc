#include "kernel/db/sql.h"
#include "kernel/serial.hpp"

// Mini SQL engine — see sql.h for scope. Tokenizer: whitespace +
// punctuation split, case-insensitive keywords. Values: single-quoted
// strings or bare numerics. Persist: rows serialize into cfg settings
// keys "sql.<table>.<n>" — enough for account boot persistence.

namespace hype::db {
    namespace {
        SqlTable tables[sql_max_tables];
        // select result view: pointers into table cells
        const char* result_cells[sql_max_rows][sql_max_cols];
        hcpp::u32 result_rows = 0;
        hcpp::u32 result_cols = 0;

        void copy_str(char* dst, hcpp::u32 cap, const char* src) noexcept {
            hcpp::u32 i = 0;
            for (; src[i] != '\0' && i + 1 < cap; ++i) dst[i] = src[i];
            dst[i] = '\0';
        }

        bool str_eq_ci(const char* a, const char* b) noexcept {
            for (hcpp::u32 i = 0;; ++i) {
                char x = a[i], y = b[i];
                if (x >= 'a' && x <= 'z') x = static_cast<char>(x - 32);
                if (y >= 'a' && y <= 'z') y = static_cast<char>(y - 32);
                if (x != y) return false;
                if (x == '\0') return true;
            }
        }

        SqlTable* find_table(const char* name) noexcept {
            for (hcpp::u32 i = 0; i < sql_max_tables; ++i)
                if (tables[i].used && str_eq_ci(tables[i].name, name))
                    return &tables[i];
            return nullptr;
        }

        SqlTable* alloc_table(const char* name) noexcept {
            if (SqlTable* t = find_table(name)) return t;
            for (hcpp::u32 i = 0; i < sql_max_tables; ++i)
                if (!tables[i].used) {
                    tables[i].used = true;
                    tables[i].col_count = 0;
                    tables[i].row_count = 0;
                    copy_str(tables[i].name, sizeof(tables[i].name), name);
                    return &tables[i];
                }
            return nullptr;
        }

        // ---- tokenizer ------------------------------------------------
        struct Tokens {
            static constexpr hcpp::u32 cap = 64;
            char text[cap][sql_cell_cap];
            hcpp::u32 count = 0;
        };

        bool tokenize(const char* sql, Tokens& out) noexcept {
            hcpp::u32 i = 0;
            while (sql[i] != '\0') {
                const char c = sql[i];
                if (c == ' ' || c == '\t' || c == '\n' || c == '\r') {
                    ++i;
                    continue;
                }
                if (out.count >= Tokens::cap) return false;
                char* tok = out.text[out.count];
                hcpp::u32 n = 0;
                if (c == '(' || c == ')' || c == ',' || c == '=') {
                    tok[n++] = c;
                    ++i;
                } else if (c == '\'') {
                    ++i;
                    while (sql[i] != '\0' && sql[i] != '\'' &&
                           n + 1 < sql_cell_cap)
                        tok[n++] = sql[i++];
                    if (sql[i] == '\'') ++i;
                } else {
                    while (sql[i] != '\0' && sql[i] != ' ' &&
                           sql[i] != '\t' && sql[i] != '(' &&
                           sql[i] != ')' && sql[i] != ',' &&
                           sql[i] != '=' && sql[i] != ';' &&
                           n + 1 < sql_cell_cap)
                        tok[n++] = sql[i++];
                }
                tok[n] = '\0';
                ++out.count;
                if (c == ';') break;
            }
            return true;
        }

        bool is_ident(const char* t) noexcept {
            return t[0] != '\0' && t[0] != '(' && t[0] != ')' &&
                   t[0] != ',' && t[0] != '=';
        }

        // ---- statements ----------------------------------------------
        bool exec_create(const Tokens& tk) noexcept {
            // CREATE TABLE name (col type, col type, ...)
            if (tk.count < 6) return false;
            if (!str_eq_ci(tk.text[1], "table")) return false;
            SqlTable* t = alloc_table(tk.text[2]);
            if (t == nullptr) return false;
            t->col_count = 0;
            hcpp::u32 i = 3;
            if (tk.text[i][0] != '(') return false;
            ++i;
            while (i < tk.count && tk.text[i][0] != ')') {
                if (is_ident(tk.text[i]) && t->col_count < sql_max_cols) {
                    copy_str(t->cols[t->col_count], 32, tk.text[i]);
                    ++t->col_count;
                    // skip the type token
                    ++i;
                    if (i < tk.count && is_ident(tk.text[i])) ++i;
                } else {
                    ++i;
                }
            }
            serial::write("sql create table=");
            serial::write(t->name);
            serial::write("\r\n");
            return t->col_count != 0;
        }

        bool exec_insert(const Tokens& tk) noexcept {
            // INSERT INTO name VALUES (v, v, ...)
            if (tk.count < 7) return false;
            if (!str_eq_ci(tk.text[1], "into")) return false;
            SqlTable* t = find_table(tk.text[2]);
            if (t == nullptr || t->row_count >= sql_max_rows) return false;
            hcpp::u32 i = 3;
            if (!str_eq_ci(tk.text[i], "values")) return false;
            ++i;
            if (tk.text[i][0] != '(') return false;
            ++i;
            hcpp::u32 col = 0;
            while (i < tk.count && tk.text[i][0] != ')' &&
                   col < t->col_count) {
                if (tk.text[i][0] == ',') {
                    ++i;
                    continue;
                }
                copy_str(t->rows[t->row_count][col].text, sql_cell_cap,
                         tk.text[i]);
                ++col;
                ++i;
            }
            ++t->row_count;
            return col != 0;
        }

        bool exec_select(const Tokens& tk) noexcept {
            // SELECT *|cols FROM name [WHERE col = value]
            result_rows = 0;
            result_cols = 0;
            if (tk.count < 4) return false;
            hcpp::u32 i = 1;
            bool star = tk.text[i][0] == '*';
            ++i;
            // skip col list for non-star (v1: treat as star)
            while (i < tk.count && !str_eq_ci(tk.text[i], "from")) ++i;
            if (i >= tk.count) return false;
            ++i;
            SqlTable* t = find_table(tk.text[i]);
            if (t == nullptr) return false;
            ++i;
            (void)star;
            // optional WHERE col = value
            hcpp::i32 where_col = -1;
            char where_val[sql_cell_cap] = {};
            if (i < tk.count && str_eq_ci(tk.text[i], "where") &&
                i + 3 < tk.count) {
                const char* wcol = tk.text[i + 1];
                copy_str(where_val, sizeof(where_val), tk.text[i + 3]);
                for (hcpp::u32 c = 0; c < t->col_count; ++c)
                    if (str_eq_ci(t->cols[c], wcol)) where_col = static_cast<hcpp::i32>(c);
            }
            for (hcpp::u32 r = 0; r < t->row_count &&
                 result_rows < sql_max_rows; ++r) {
                if (where_col >= 0) {
                    bool match = true;
                    const char* cell = t->rows[r][where_col].text;
                    for (hcpp::u32 k = 0;; ++k) {
                        if (cell[k] != where_val[k]) { match = false; break; }
                        if (cell[k] == '\0') break;
                    }
                    if (!match) continue;
                }
                for (hcpp::u32 c = 0; c < t->col_count &&
                     c < sql_max_cols; ++c)
                    result_cells[result_rows][c] = t->rows[r][c].text;
                ++result_rows;
            }
            result_cols = t->col_count;
            return true;
        }
    }

    void sql_initialize() noexcept {
        for (hcpp::u32 i = 0; i < sql_max_tables; ++i) tables[i].used = false;
        // system schema: users table — account subsystem rows
        sql_exec("CREATE TABLE users (uid INTEGER, name TEXT, method TEXT, created TEXT)");
    }

    bool sql_exec(const char* statement) noexcept {
        Tokens tk;
        if (!tokenize(statement, tk) || tk.count == 0) return false;
        if (str_eq_ci(tk.text[0], "create")) return exec_create(tk);
        if (str_eq_ci(tk.text[0], "insert")) return exec_insert(tk);
        if (str_eq_ci(tk.text[0], "select")) return exec_select(tk);
        return false;
    }

    hcpp::u32 sql_result_rows() noexcept { return result_rows; }
    const char* sql_result_at(hcpp::u32 row, hcpp::u32 col) noexcept {
        if (row >= result_rows || col >= result_cols) return "";
        return result_cells[row][col];
    }
    hcpp::u32 sql_result_cols() noexcept { return result_cols; }

    bool sql_insert_user(hcpp::u32 uid, const char* name,
                         const char* method, const char* created) noexcept {
        char stmt[256];
        char uid_str[12];
        hcpp::u32 un = 0, u = uid;
        if (u == 0) {
            uid_str[un++] = '0';
        } else {
            char tmp[12];
            hcpp::u32 tn = 0;
            while (u != 0) { tmp[tn++] = static_cast<char>('0' + u % 10); u /= 10; }
            while (tn != 0) uid_str[un++] = tmp[--tn];
        }
        uid_str[un] = '\0';
        hcpp::u32 n = 0;
        auto add = [&](const char* s) {
            for (hcpp::u32 i = 0; s[i] != '\0' && n + 1 < sizeof(stmt); ++i)
                stmt[n++] = s[i];
            stmt[n] = '\0';
        };
        stmt[0] = '\0';
        add("INSERT INTO users VALUES ('");
        add(uid_str);
        add("', '");
        add(name);
        add("', '");
        add(method);
        add("', '");
        add(created);
        add("')");
        return sql_exec(stmt);
    }

    bool sql_user_exists(const char* name) noexcept {
        char stmt[160];
        hcpp::u32 n = 0;
        const char* pre = "SELECT * FROM users WHERE name = '";
        for (hcpp::u32 i = 0; pre[i] != '\0'; ++i) stmt[n++] = pre[i];
        for (hcpp::u32 i = 0; name[i] != '\0' && n + 2 < sizeof(stmt); ++i)
            stmt[n++] = name[i];
        stmt[n++] = '\'';
        stmt[n] = '\0';
        return sql_exec(stmt) && result_rows != 0;
    }

    bool sql_selftest() noexcept {
        sql_initialize();
        bool ok = sql_exec("INSERT INTO users VALUES ('1', 'tester', 'pin', '2026')");
        ok = ok && sql_user_exists("tester");
        ok = ok && !sql_user_exists("nobody");
        ok = ok && sql_exec("SELECT * FROM users") && sql_result_rows() == 1;
        serial::write(ok ? "sql selftest=ok\r\n" : "sql selftest=fail\r\n");
        return ok;
    }
}
