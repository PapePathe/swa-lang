# PostgreSQL module

`postgres.swa` wraps libpq. It is not part of the standard library: copy it
into your project, next to the files that use it, and call its functions as
`postgres::name`. Swa loads a module from the calling file's directory before
looking in the standard library.

Programs that use it need libpq (`postgresql-libs` on Arch, `libpq-dev` on
Debian and Ubuntu); `swa build` links it with `-lpq`.

```sh
cp examples/postgres/postgres.swa my-app/
```

`main.swa` lists the server's databases. `postgres::connect("")` uses libpq's
defaults and `PG*` environment variables, so point it at a server with them:

```sh
PGHOST=localhost PGUSER=postgres swa run examples/postgres/main.swa
```

| Function | Does |
|---|---|
| `connect(conninfo)` | opens a connection (libpq returns one even on failure) |
| `connected(conn)` | `true` if the connection succeeded |
| `error_message(conn)` | the last error, from connecting or from a query |
| `close(conn)` | closes the connection |
| `query(conn, sql)` | the result, or `zero` if the query failed |
| `exec(conn, sql)` | runs a statement and frees its result; `true` on success |
| `rows`, `columns`, `column_name(result, column)` | the result's shape |
| `value(result, row, column)` | a value as text; `""` for null |
| `is_null(result, row, column)` | `true` for SQL null |
| `clear(result)` | frees a result |

There are no parameterized queries yet, so values go into the SQL text; never
put untrusted input there. Every value comes back as text.

Run the module's own tests with `swa test examples/postgres/postgres.swa`.
