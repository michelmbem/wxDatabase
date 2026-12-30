## About the Library 
wxDatabase is built on the excellent work of Joseph Blough called DatabaseLayer.  You can read its story on [history file](HISTORY.md).

 The wxDatabase classes provide a database independent interface similar to JDBC (but only VERY basic functionality). So far, the only database backends supported are SQLite3, MySQL, PostgreSQL, Oracle Instant Client, ODBC, and TDS. Other Backends may be supported but they are not tested. We welcome you to help us testing them.
 
 Of course the no brainer part: Have a database server running ;) 
 
 Although the C++ interface can be common between database, it should be noted that the SQL understood by the different database backends may vary.

The main interfaces of the component are:

 - wxDatabase
 - wxPreparedStatement 
 - wxDatabaseResultSet

**Prerequites**:
wxDatabase is a library that add database support to wxWidgets. So you will need wxWidgets build. wxDatabases works with any wx29 series but you will save yourself a lot of pain by using 3.x instead as we test against that version.

**BUILDING**
To build wxDatabase, you need to have the database development files for the database you want to connect (that is headers and library). 

## Optional vcpkg build on Windows

Use a fresh build directory and a bootstrapped [vcpkg checkout](https://github.com/microsoft/vcpkg).
With Visual Studio 2022 and the C++ desktop tools installed, run in PowerShell
from the project root (adjust the checkout path):

```powershell
$env:VCPKG_ROOT = 'C:\src\vcpkg'
if (!(Test-Path samples/wxDatabaseApp.conf)) {
    Copy-Item samples/wxDatabaseApp.conf.prototype samples/wxDatabaseApp.conf
}
cmake -S . -B build/vcpkg -G "Visual Studio 17 2022" -A x64 -DWXDATABASE_USE_VCPKG=ON -DVCPKG_TARGET_TRIPLET=x64-windows -DENABLE_SQLITE=ON -DBUILD_SAMPLE=ON
cmake --build build/vcpkg --config Release
cmake --install build/vcpkg --config Release --prefix build/stage
```

You can also pass the vcpkg toolchain via `-DCMAKE_TOOLCHAIN_FILE=...`.
With `WXDATABASE_USE_VCPKG` off (the default), the existing dependency
search and bundled sources remain in use.

CMake selects features from [the manifest](cmake/vcpkg/vcpkg.json) before
loading the toolchain. wxWidgets is always included.

| Option | Dependency with vcpkg |
| --- | --- |
| `ENABLE_ODBC` (on by default) | Windows SDK on Windows, unixODBC elsewhere |
| `ENABLE_SQLITE` | sqlite3 in place of the bundled amalgamation |
| `ENABLE_MYSQL` | libmysql |
| `ENABLE_PGS` | libpq |

Use a dynamic Windows triplet for MySQL and PostgreSQL because the backends
load their client DLLs at runtime. FreeTDS and Oracle retain their existing
build procedures. Install any required ODBC drivers and Oracle Instant Client
separately.

The Windows build copies the triplet's top-level runtime DLLs next to
`wxdatabase.dll` in `build/vcpkg/bin/Release`, including transitive dependencies.
Installation places these DLLs and the optional sample in `build/stage/bin`,
headers in `include` and the import library in `lib`. Use separate staging
directories for Debug and Release to avoid mixing DLLs. The build copies
the local sample configuration next to the executable. Installation omits
it to keep credentials private. To run the installed sample, create
`wxDatabaseApp.conf` beside it from the prototype.

## Using Oracle Instant Client

Install Oracle Instant Client Basic for the architecture of your application.
The optional backend embeds Oracle ODPI-C 5.5.0 and loads the client at runtime.
CMake 3.14+ downloads the pinned ODPI-C sources from GitHub when enabled.
For an offline build, pass `-DODPIC_SOURCE_DIR=/path/to/odpi` pointing to
the source tree containing `embed/dpi.c` and `include/dpi.h`.

```sh
cmake -S . -B build-oracle -DENABLE_ORACLE=ON -DENABLE_ODBC=OFF -DBUILD_SAMPLE=ON
cmake --build build-oracle
```

Include `wx/database/oracle/oracle_database.h` and call
`wxOracleDatabase::Open(service, user, password, clientDirectory)`.
The optional last argument selects the Instant Client directory on first load.
The one-argument overload uses external authentication. For
`wxDatabase::GetDatabase`, use a local configuration group like this one.

```ini
[Oracle]
database=//localhost:1521/FREEPDB1
user=example
password=replace-locally
library_path=/absolute/path/to/instantclient
```

The database value can also be a TNS alias. Omit `library_path` when the
client is already discoverable. Keep credentials out of version control.

Use one-based positional bindings with `?` or Oracle placeholders such as
`:1`. Close a result set before executing its statement again. Omit the
trailing semicolon for prepared SQL and SELECT queries. Pass PL/SQL blocks
with their final semicolon to `RunQuery(block, false)` to disable splitting.
Writes commit automatically outside `BeginTransaction()` through `Commit()`
or `RollBack()`. Oracle DDL can implicitly commit an open transaction.

Copy `samples/wxDatabaseApp.conf.prototype` to `samples/wxDatabaseApp.conf`
before configuring the sample if the file is missing. Select Oracle Instant
Client in the menu to use its [Oracle] settings. Leave database empty for
the client-only check. The Oracle test never creates or drops tables.

For automated runs, `wxDatabaseApp --oracle-test` uses environment variables
and ignores the sample configuration. Run `ctest --test-dir build-oracle -R oracle --output-on-failure` with
`WXDATABASE_ORACLE_CLIENT` set to the client directory if needed. By default
the test expects ORA-12541 on localhost port 1. Set `WXDATABASE_ORACLE_SERVICE`,
`WXDATABASE_ORACLE_USER` and `WXDATABASE_ORACLE_PASSWORD` to run read-only
queries against DUAL instead.

## USING ODBC 
To succesfully compile with ODBC you need header and libs for your ODBC driver installed. Here are some places to download the files necessary for ODBC

## USING TDS
To succesfully compile with TDS you need header and libs for FreeTDS driver installed. wxDatabase has been tested with freetds-1.00.24. Download the files from http://www.freetds.org/ and use CMake to build them.

**WINDOWS**
- [PostGreSQL](http://www.postgresql.org/ftp/odbc/versions/msi/) 
- [MySQL](http://dev.mysql.com/downloads/connector/odbc/)
- [Free TDS](http://www.freetds.org/)
- [MariaDB](https://downloads.mariadb.org/connector-odbc/)
- [SQLite3](http://www.ch-werner.de/sqliteodbc/)

**LINUX**

Since Linux have so many distros, I will use Ubuntu (on which I do my development works) as example. It should not be too hard to make your favorite distro work.

First install the ODBC Manager. The Library is tested again [UnixODBC](http://www.unixodbc.org/) but any other manager should work fine. To install UnixODBC in Ubuntu run `sudo apt-get install unixodbc-dev` 

Then install the driver of your choice
- PostGreSQL `sudo apt-get install odbc-postgresql`
- MySQL/MariaDB `sudo apt-get install libmyodbc`
- SQLite3 `sudo apt-get install libsqliteodbc `
- FreeTDS `sudo apt-get install freetds` 

## NATIVE LIBRARIES
### WINDOWS

In Windows, you just need to get development libraries and headers to compile wxDatabase. Here are places you can download the development files:
 1. [MYSQL](https://dev.mysql.com/downloads/connector/c/)
 2. [PostGreSQL](http://www.enterprisedb.com/products-services-training/pgdownload#windows)
 3. [Free TDS](http://www.freetds.org/)
 4. [MariaDB](https://downloads.mariadb.org/connector-c/)

### LINUX
- PostGreSQL `sudo apt-get install postgresql-server-dev-9.4`
- MySQL/MariaDB `sudo apt-get install libmysqlclient-dev` (check [MySQL](http://dev.mysql.com/downloads/repo/apt/) and [MariaDB](https://downloads.mariadb.org/mariadb/repositories/#mirror=webafrica&distro=Ubuntu) articles on how to setup repositories)
- SQLite3 `sudo apt-get install libsqlite3-dev `
- FreeTDS `sudo apt-get install freetds-dev` 
 
**A NOTE ON SQLite3**

SQLite3 comes with wxDatabase distribution. This is the recommended way of bundling the library. However you can use installed SQLite3 library and it should work just fine. However its currently untested and would like to hear from those using the alternative.

## BUILDING
1. Install your compiler tool-set (Library is tested against GCC/MinGW. So reports on other compilers are welcome). Make sure your tool-set bin paths are added to system path.
2. Install CMake and make sure its added to system path
3. Change CMakeList.txt to enable/disable libraries as you want
4. Compile wxWidgets and add the WXWIN environment variable pointing to root folder of wxWidgets to your System environment variables
5. CD to wxDatabase/build on your terminal/CMD window
6. Run CMake command to generate your Makefiles (e.g.`cmake Verbose=1 -G "MinGW Makefiles" ..`). 
7. Run compiler (e.g. `mingw32-make`). If the build finishes successfully the library and samples should be in build directory
8. Run (Optional) install command (e.g. `mingw32-make install`) to install the headers and library to prefix.

## EXAMPLES
See the [samples](samples/) folder for demonstration on how to use wxDatabase library.

## Building Documentation
wxDatabase documentation is built with [Doxygen](http://doxygen.org). Download the latest version and follow the procedure in the next paragraph to build API documentation. You can view documentation on line at [mtangoo.github.io](http://mtangoo.github.io).

To build documentation, change your directory to docs subdirectory. Then Issue `doxygen DoxyFile` command fro terminal/CMD. if successful, it will generate the "html" subdirectory that contains html files for documentation.

## The wxDatabase Team
wxDatabase is community driven and have a number of contributors. The following list includes only collaborators. Once we have a list of contributors, we will have special file for acknowledging them.
- Stefano Mtangoo (@mtangoo)
- Andrew (@manyleaves)
- Patrick Geltinger (@patlkli)

## wxDatabase LICENCE
wxDatabase Library is released under wxWidgets License. If you are using native libraries be sure to check their respective licenses before using them. Please use issue tracker for bug report, or feature requests. Before you ask, please search the issues and the internet as someone might have asked.

### IMPORTANT NOTICE
Please use issue tracker for bugs and feature requests. Questions can be asked at the [forum](https://forums.wxwidgets.org/viewforum.php?f=34)
