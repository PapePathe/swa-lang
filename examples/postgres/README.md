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
| `connect(conninfo)` | opens a connection; returns the connection and an error |
| `close(conn)` | closes the connection |
| `query(conn, sql)` | runs a query; returns the result and an error |
| `exec(conn, sql)` | runs a statement and frees its result; returns an error |
| `query_params(conn, sql, count, values)` | like `query`, with `$1`, `$2`, … taken from `values` |
| `exec_params(conn, sql, count, values)` | like `exec`, with parameters |
| `rows`, `columns`, `column_name(result, column)` | the result's shape |
| `value(result, row, column)` | a value as text; `""` for null |
| `is_null(result, row, column)` | `true` for SQL null |
| `clear(result)` | frees a result |

The error is `zero` when everything went well. Otherwise it carries
PostgreSQL's message, which ends with a new line:

```swa
let result *byte, err error := postgres::query(conn, "select nope");
if err != zero {
  print(err);
}
```

Pass values as parameters rather than putting them in the SQL text, so that
input can never change the query. Parameters are an array of strings, which
PostgreSQL converts to the column's type:

```swa
let values [2]string := ["ada", "36"];
let err error := postgres::exec_params(conn,
    "insert into people values ($1, $2)", 2, values);

let minimum [1]string := ["30"];
let result *byte, err error := postgres::query_params(conn,
    "select name from people where age > $1", 1, minimum);
```

`count` must not be larger than the array. Every value comes back as text.

Run the module's own tests with `swa test examples/postgres/postgres.swa`.
