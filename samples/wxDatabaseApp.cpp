// For compilers that support precompilation, includes "wx/wx.h".
#include <wx/wxprec.h>
#ifndef WX_PRECOMP
    #include <wx/wx.h>
#endif

#include <wx/filename.h>
#include <wx/fileconf.h>
#include <wx/stdpaths.h>
#include <wx/database/wxprec.h>

#include <iostream>
#include <memory>
#include <string>

#if wxUSE_DATABASE_SQLITE
    #include <wx/database/sqlite3/sqlite_database.h>
#endif
#if wxUSE_DATABASE_POSTGRESQL
    #include <wx/database/postgresql/postgresql_database.h>
#endif
#if wxUSE_DATABASE_MYSQL
    #include <wx/database/mysql/mysql_database.h>
#endif
#if wxUSE_DATABASE_ODBC
    #include <wx/database/odbc/odbc_database.h>
#endif
#if wxUSE_DATABASE_TDS
    #include <config.h>
    #include <freetds/tds.h>
    #include <wx/database/tds/tds_database.h>
#endif

/**
 * Console sample that runs a small create/insert/select test against any
 * backend enabled when wxDatabase was built.
 */
class wxDatabaseApp : public wxAppConsole
{
public:
    bool OnInit();
    int OnRun();

private:
    void RunDatabaseTest(std::unique_ptr<wxDatabase>& database, const wxString& backendName);

#if wxUSE_DATABASE_SQLITE
    void TestSQLite();
#endif
#if wxUSE_DATABASE_POSTGRESQL
    void TestPostgreSQL();
#endif
#if wxUSE_DATABASE_MYSQL
    void TestMySQL();
#endif
#if wxUSE_DATABASE_ODBC
    void TestODBC();
#endif
#if wxUSE_DATABASE_TDS
    void TestTDS();
#endif
};

wxIMPLEMENT_APP(wxDatabaseApp);

static wxString GetSampleConfigPath()
{
    wxFileName path(wxStandardPaths::Get().GetExecutablePath());
    path.SetFullName("wxDatabaseApp.conf");
    return path.GetFullPath();
}

static std::unique_ptr<wxFileConfig> LoadSampleConfig()
{
    return std::unique_ptr<wxFileConfig>(new wxFileConfig(
        wxEmptyString, wxEmptyString, GetSampleConfigPath(), wxEmptyString, wxCONFIG_USE_LOCAL_FILE));
}

bool wxDatabaseApp::OnInit()
{
    return true;
}

int wxDatabaseApp::OnRun()
{
    for (;;)
    {
        std::cout << "\nwxDatabaseApp - select a backend to test\n";
        long nextChoice = 1;
#if wxUSE_DATABASE_SQLITE
        const long sqliteChoice = nextChoice++;
#endif
#if wxUSE_DATABASE_POSTGRESQL
        const long postgresChoice = nextChoice++;
#endif
#if wxUSE_DATABASE_MYSQL
        const long mysqlChoice = nextChoice++;
#endif
#if wxUSE_DATABASE_ODBC
        const long odbcChoice = nextChoice++;
#endif
#if wxUSE_DATABASE_TDS
        const long tdsChoice = nextChoice++;
#endif
#if wxUSE_DATABASE_SQLITE
        std::cout << sqliteChoice << ". SQLite (local file wxDatabase.db)\n";
#endif
#if wxUSE_DATABASE_POSTGRESQL
        std::cout << postgresChoice << ". PostgreSQL\n";
#endif
#if wxUSE_DATABASE_MYSQL
        std::cout << mysqlChoice << ". MySQL\n";
#endif
#if wxUSE_DATABASE_ODBC
        std::cout << odbcChoice << ". ODBC\n";
#endif
#if wxUSE_DATABASE_TDS
        std::cout << tdsChoice << ". TDS / FreeTDS\n";
#endif
        std::cout << "0. Exit\nChoice: " << std::flush;

        std::string input;
        if (!std::getline(std::cin, input))
            return 0;

        long choice = -1;
        if (!wxString::FromUTF8(input.c_str()).ToLong(&choice))
        {
            std::cout << "Invalid choice.\n";
            continue;
        }
        if (choice == 0)
            return 0;

        try
        {
            bool handled = false;
#if wxUSE_DATABASE_SQLITE
            if (choice == sqliteChoice) { TestSQLite(); handled = true; }
#endif
#if wxUSE_DATABASE_POSTGRESQL
            if (choice == postgresChoice) { TestPostgreSQL(); handled = true; }
#endif
#if wxUSE_DATABASE_MYSQL
            if (choice == mysqlChoice) { TestMySQL(); handled = true; }
#endif
#if wxUSE_DATABASE_ODBC
            if (choice == odbcChoice) { TestODBC(); handled = true; }
#endif
#if wxUSE_DATABASE_TDS
            if (choice == tdsChoice) { TestTDS(); handled = true; }
#endif
            if (!handled)
                std::cout << "That backend is not enabled in this build.\n";
        }
        catch (wxDatabaseException& e)
        {
            const wxString errorMessage = e.GetErrorMessage().IsEmpty()
                ? "The backend did not provide an error message."
                : e.GetErrorMessage();
            wxPuts(wxString::Format("Error (%d): %s", e.GetErrorCode(), errorMessage.c_str()));
        }
    }
}

void wxDatabaseApp::RunDatabaseTest(std::unique_ptr<wxDatabase>& database, const wxString& backendName)
{
    if (!database.get() || !database->IsOpen())
    {
        wxPuts(backendName + ": connection is not open.");
        return;
    }

    const bool isTds = backendName == "TDS / FreeTDS";
    const wxString dropTestTableIfPresent = isTds
        ? "IF OBJECT_ID('wxDatabaseAppTest', 'U') IS NOT NULL DROP TABLE wxDatabaseAppTest;"
        : "DROP TABLE IF EXISTS wxDatabaseAppTest;";
    const wxString dropTestTable = isTds
        ? "DROP TABLE wxDatabaseAppTest;"
        : dropTestTableIfPresent;

    wxPuts(backendName + ": removing previous test table...");
    database->RunQuery(dropTestTableIfPresent);
    wxPuts(backendName + ": creating test table...");
    database->RunQuery("CREATE TABLE wxDatabaseAppTest (ID INTEGER PRIMARY KEY, Name VARCHAR(50) NOT NULL);");
    wxPuts(backendName + ": inserting test rows...");
    const int firstInsertCount = database->RunQuery("INSERT INTO wxDatabaseAppTest (ID, Name) VALUES (1, 'wxDatabase');");
    const int secondInsertCount = database->RunQuery("INSERT INTO wxDatabaseAppTest (ID, Name) VALUES (2, 'backend test');");
    wxPuts(wxString::Format("%s: insert affected-row counts: %d, %d",
        backendName.c_str(), firstInsertCount, secondInsertCount));

    wxPuts(backendName + ": reading test rows...");
    wxDatabaseResultSet* results = database->RunQueryWithResults(
        "SELECT ID, Name FROM wxDatabaseAppTest ORDER BY ID;");
    int rowsRead = 0;
    if (results)
    {
        while (results->Next())
        {
            ++rowsRead;
            wxPuts(wxString::Format("ID: %d  Name: %s",
                results->GetResultInt("ID"), results->GetResultString("Name").c_str()));
        }
        database->CloseResultSet(results);
    }
    if (rowsRead == 0)
        wxPuts(backendName + ": SELECT returned no rows.");

    wxPuts(backendName + ": removing test table...");
    database->RunQuery(dropTestTable);
    wxPuts(backendName + ": test table removed.");
    wxPuts(backendName + ": closing connection...");
    database->Close();
    wxPuts(backendName + ": test complete.");
}

#if wxUSE_DATABASE_SQLITE
void wxDatabaseApp::TestSQLite()
{
    std::unique_ptr<wxFileConfig> config = LoadSampleConfig();
    wxFileName executablePath(wxStandardPaths::Get().GetExecutablePath());
    wxString databaseName;
    config->Read("/SQLite/database", &databaseName, "wxDatabase.db");
    wxFileName dbPath(databaseName);
    if (!dbPath.IsAbsolute())
        dbPath.SetPath(executablePath.GetPath());
    if (wxFileExists(dbPath.GetFullPath()))
        wxRemoveFile(dbPath.GetFullPath());

    wxPuts("SQLite file: " + dbPath.GetFullPath());
    std::unique_ptr<wxDatabase> database(new wxSqliteDatabase(dbPath.GetFullPath(), false));
    RunDatabaseTest(database, "SQLite");
}
#endif

#if wxUSE_DATABASE_POSTGRESQL
void wxDatabaseApp::TestPostgreSQL()
{
    std::unique_ptr<wxFileConfig> config = LoadSampleConfig();
    wxString host, databaseName, user, password;
    long port = 5432;
    config->Read("/PostgreSQL/server", &host, "localhost");
    config->Read("/PostgreSQL/port", &port, 5432L);
    config->Read("/PostgreSQL/database", &databaseName, "dbname");
    config->Read("/PostgreSQL/user", &user, "user");
    config->Read("/PostgreSQL/password", &password, "secret");
    wxPuts(wxString::Format("PostgreSQL: host=%s port=%ld dbname=%s user=%s password=%s",
        host.c_str(), port, databaseName.c_str(), user.c_str(), password.c_str()));
    std::unique_ptr<wxDatabase> connection(
        new wxPostgresDatabase(host, (int)port, databaseName, user, password));
    RunDatabaseTest(connection, "PostgreSQL");
}
#endif

#if wxUSE_DATABASE_MYSQL
void wxDatabaseApp::TestMySQL()
{
    std::unique_ptr<wxFileConfig> config = LoadSampleConfig();
    wxString host, databaseName, user, password;
    config->Read("/MySQL/server", &host, "127.0.0.1");
    config->Read("/MySQL/database", &databaseName, "dbname");
    config->Read("/MySQL/user", &user, "user");
    config->Read("/MySQL/password", &password, "secret");
    wxPuts(wxString::Format("MySQL: host=%s port=3306 dbname=%s user=%s password=%s",
        host.c_str(), databaseName.c_str(), user.c_str(), password.c_str()));
    std::unique_ptr<wxDatabase> connection(
        new wxMysqlDatabase(host, databaseName, user, password));
    RunDatabaseTest(connection, "MySQL");
}
#endif

#if wxUSE_DATABASE_ODBC
void wxDatabaseApp::TestODBC()
{
    std::unique_ptr<wxFileConfig> config = LoadSampleConfig();
    wxString configuredConnection;
    config->Read("/ODBC/Connection", &configuredConnection,
        "DRIVER={ODBC driver name};SERVER=localhost;PORT=<database port>;DATABASE=dbname;UID=user;PWD=secret;");
    wxPuts("Configured ODBC connection: " + configuredConnection);
    std::cout << "ODBC connection string (press Enter to use the config file value): " << std::flush;
    std::string connection;
    if (!std::getline(std::cin, connection))
        return;
    wxString connectionString = connection.empty() ? configuredConnection : wxString::FromUTF8(connection.c_str());

    std::unique_ptr<wxDatabase> database(new wxOdbcDatabase());
    static_cast<wxOdbcDatabase*>(database.get())->Open(connectionString);
    RunDatabaseTest(database, "ODBC");
}
#endif

#if wxUSE_DATABASE_TDS
void wxDatabaseApp::TestTDS()
{
    std::unique_ptr<wxFileConfig> config = LoadSampleConfig();
    wxString freetds, host, databaseName, user, password, version;
    config->Read("/TDS/freetds", &freetds, wxEmptyString);
    config->Read("/TDS/server", &host, "localhost:1433");
    config->Read("/TDS/database", &databaseName, "dbname");
    config->Read("/TDS/user", &user, "user");
    config->Read("/TDS/password", &password, "secret");
    config->Read("/TDS/version", &version, "7.4");
    int tdsVersion = wxTdsDatabase::TDS_74;
    if (version == "4.2") tdsVersion = wxTdsDatabase::TDS_42;
    else if (version == "4.6") tdsVersion = wxTdsDatabase::TDS_46;
    else if (version == "5.0") tdsVersion = wxTdsDatabase::TDS_50;
    else if (version == "7.0") tdsVersion = wxTdsDatabase::TDS_70;
    else if (version == "7.1") tdsVersion = wxTdsDatabase::TDS_71;
    else if (version == "7.2") tdsVersion = wxTdsDatabase::TDS_72;
    else if (version == "7.3") tdsVersion = wxTdsDatabase::TDS_73;
    else if (version == "8.0") tdsVersion = wxTdsDatabase::TDS_80;
    wxPuts(wxString::Format("TDS: server=%s database=%s user=%s password=*** version=%s",
        host.c_str(), databaseName.c_str(), user.c_str(), version.c_str()));
    std::unique_ptr<wxDatabase> connection(
        new wxTdsDatabase(freetds, host, databaseName, user, password, tdsVersion));
    RunDatabaseTest(connection, "TDS / FreeTDS");
}
#endif
