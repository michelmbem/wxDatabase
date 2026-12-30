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

#if wxUSE_DATABASE_ODBC
    #include <wx/database/odbc/odbc_database.h>
#endif
#if wxUSE_DATABASE_SQLITE
    #include <wx/database/sqlite3/sqlite_database.h>
#endif
#if wxUSE_DATABASE_TDS
    #include <config.h>
    #include <freetds/tds.h>
    #include <wx/database/tds/tds_database.h>
#endif
#if wxUSE_DATABASE_MYSQL
    #include <wx/database/mysql/mysql_database.h>
#endif
#if wxUSE_DATABASE_POSTGRESQL
    #include <wx/database/postgresql/postgresql_database.h>
#endif
#if wxUSE_DATABASE_ORACLE
    #include <wx/database/oracle/oracle_database.h>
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
    void RunDatabaseTest(const std::unique_ptr<wxDatabase>& database, const wxString& backendName);

#if wxUSE_DATABASE_ODBC
    void TestODBC();
#endif
#if wxUSE_DATABASE_SQLITE
    void TestSQLite();
#endif
#if wxUSE_DATABASE_TDS
    void TestTDS();
#endif
#if wxUSE_DATABASE_MYSQL
    void TestMySQL();
#endif
#if wxUSE_DATABASE_POSTGRESQL
    void TestPostgreSQL();
#endif
#if wxUSE_DATABASE_ORACLE
    bool TestOracle(bool interactive);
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
    return std::make_unique<wxFileConfig>(wxEmptyString, wxEmptyString, GetSampleConfigPath(),
        wxEmptyString, wxCONFIG_USE_LOCAL_FILE);
}

bool wxDatabaseApp::OnInit()
{
    return true;
}

int wxDatabaseApp::OnRun()
{
#if wxUSE_DATABASE_ORACLE
    if (argc == 2 && wxString(argv[1]) == "--oracle-test")
    {
        try
        {
            return TestOracle(false) ? 0 : 1;
        }
        catch (const wxDatabaseException& e)
        {
            wxPuts(e.GetErrorMessage());
            return 1;
        }
    }
#endif
    for (;;)
    {
        std::cout << "\nwxDatabaseApp - select a backend to test\n";
        long nextChoice = 1;
#if wxUSE_DATABASE_ODBC
        const long odbcChoice = nextChoice++;
#endif
#if wxUSE_DATABASE_SQLITE
        const long sqliteChoice = nextChoice++;
#endif
#if wxUSE_DATABASE_TDS
        const long tdsChoice = nextChoice++;
#endif
#if wxUSE_DATABASE_MYSQL
        const long mysqlChoice = nextChoice++;
#endif
#if wxUSE_DATABASE_POSTGRESQL
        const long postgresChoice = nextChoice++;
#endif

#if wxUSE_DATABASE_ODBC
        std::cout << odbcChoice << ". ODBC\n";
#endif
#if wxUSE_DATABASE_SQLITE
        std::cout << sqliteChoice << ". SQLite\n";
#endif
#if wxUSE_DATABASE_TDS
        std::cout << tdsChoice << ". (Free)TDS\n";
#endif
#if wxUSE_DATABASE_MYSQL
        std::cout << mysqlChoice << ". MySQL\n";
#endif
#if wxUSE_DATABASE_POSTGRESQL
        std::cout << postgresChoice << ". PostgreSQL\n";
#endif
#if wxUSE_DATABASE_ORACLE
        const long oracleChoice = nextChoice++;
        std::cout << oracleChoice << ". Oracle Instant Client\n";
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
#if wxUSE_DATABASE_ODBC
            if (choice == odbcChoice) { TestODBC(); handled = true; }
#endif
#if wxUSE_DATABASE_SQLITE
            if (choice == sqliteChoice) { TestSQLite(); handled = true; }
#endif
#if wxUSE_DATABASE_TDS
            if (choice == tdsChoice) { TestTDS(); handled = true; }
#endif
#if wxUSE_DATABASE_MYSQL
            if (choice == mysqlChoice) { TestMySQL(); handled = true; }
#endif
#if wxUSE_DATABASE_POSTGRESQL
            if (choice == postgresChoice) { TestPostgreSQL(); handled = true; }
#endif
#if wxUSE_DATABASE_ORACLE
            if (choice == oracleChoice)
            {
                wxPuts(TestOracle(true) ? "Oracle: test passed." : "Oracle: test failed.");
                handled = true;
            }
#endif
            if (!handled)
                std::cout << "That backend is not enabled in this build.\n";
        }
        catch (const wxDatabaseException& e)
        {
            const wxString errorMessage = e.GetErrorMessage().IsEmpty()
                ? "The backend did not provide an error message."
                : e.GetErrorMessage();
            wxPuts(wxString::Format("Error (%d): %s", e.GetErrorCode(), errorMessage.c_str()));
        }
    }
}

void wxDatabaseApp::RunDatabaseTest(const std::unique_ptr<wxDatabase>& database, const wxString& backendName)
{
    if (!(database && database->IsOpen()))
    {
        wxPuts(backendName + ": connection is not open.");
        return;
    }

    const wxString dropTestTable = "DROP TABLE IF EXISTS wxDatabaseAppTest";
    const std::vector<std::tuple<int, wxString>> testData = {
        {1, wxT("wxDatabase")},
        {2, wxT("backend test")},
        {3, wxT("apple juice")},
        {4, wxT("tomato sauce")},
        {5, wxT("hot pepper")},
    };

    wxPuts(backendName + ": removing previous test table...");
    database->RunQuery(dropTestTable);

    wxPuts(backendName + ": creating test table...");
    database->RunQuery("CREATE TABLE wxDatabaseAppTest (ID INTEGER PRIMARY KEY, Name VARCHAR(50) NOT NULL)");

    wxPuts(backendName + ": inserting test rows...");
    wxPreparedStatement* stmt = database->PrepareStatement("INSERT INTO wxDatabaseAppTest (ID, Name) VALUES (?, ?)");
    for (const auto& test : testData)
    {
        stmt->SetParamInt(1, std::get<0>(test));
        stmt->SetParamString(2, std::get<1>(test));
        stmt->ExecuteUpdate();
    }
    database->CloseStatement(stmt);

    wxPuts(backendName + ": reading test rows...");
    wxDatabaseResultSet* results = database->RunQueryWithResults("SELECT ID, Name FROM wxDatabaseAppTest ORDER BY ID");
    while (results->Next())
    {
        wxPuts(wxString::Format("ID: %d  Name: %s", results->GetResultInt("ID"),
            results->GetResultString("Name").c_str()));
    }
    database->CloseResultSet(results);

    wxPuts(backendName + ": removing test table...");
    database->RunQuery(dropTestTable);

    wxPuts(backendName + ": closing connection...");
    database->Close();

    wxPuts(backendName + ": test complete.");
}

#if wxUSE_DATABASE_ODBC
void wxDatabaseApp::TestODBC()
{
    const std::unique_ptr<wxFileConfig> config = LoadSampleConfig();

    wxString connection;
    config->Read("/ODBC/Connection", &connection);

    const std::unique_ptr<wxDatabase> database = std::make_unique<wxOdbcDatabase>();
    reinterpret_cast<wxOdbcDatabase*>(database.get())->Open(connection);
    RunDatabaseTest(database, "ODBC");
}
#endif

#if wxUSE_DATABASE_SQLITE
void wxDatabaseApp::TestSQLite()
{
    const std::unique_ptr<wxFileConfig> config = LoadSampleConfig();
    const wxFileName executablePath(wxStandardPaths::Get().GetExecutablePath());

    wxString databaseName;
    config->Read("/SQLite/database", &databaseName);

    wxFileName dbPath(databaseName);
    if (!dbPath.IsAbsolute()) dbPath.SetPath(executablePath.GetPath());
    if (wxFileExists(dbPath.GetFullPath())) wxRemoveFile(dbPath.GetFullPath());

    const std::unique_ptr<wxDatabase> database = std::make_unique<wxSqliteDatabase>(dbPath.GetFullPath(), false);
    RunDatabaseTest(database, "SQLite");
}
#endif

#if wxUSE_DATABASE_TDS
void wxDatabaseApp::TestTDS()
{
    const std::unique_ptr<wxFileConfig> config = LoadSampleConfig();

    wxString freetds, host, databaseName, user, password, version;
    config->Read("/TDS/freetds", &freetds);
    config->Read("/TDS/server", &host);
    config->Read("/TDS/database", &databaseName);
    config->Read("/TDS/user", &user);
    config->Read("/TDS/password", &password);
    config->Read("/TDS/version", &version);

    int tdsVersion = wxTdsDatabase::TDS_74;
    if (version == "4.2") tdsVersion = wxTdsDatabase::TDS_42;
    else if (version == "4.6") tdsVersion = wxTdsDatabase::TDS_46;
    else if (version == "5.0") tdsVersion = wxTdsDatabase::TDS_50;
    else if (version == "7.0") tdsVersion = wxTdsDatabase::TDS_70;
    else if (version == "7.1") tdsVersion = wxTdsDatabase::TDS_71;
    else if (version == "7.2") tdsVersion = wxTdsDatabase::TDS_72;
    else if (version == "7.3") tdsVersion = wxTdsDatabase::TDS_73;
    else if (version == "8.0") tdsVersion = wxTdsDatabase::TDS_80;

    const std::unique_ptr<wxDatabase> connection = std::make_unique<wxTdsDatabase>(
        freetds, host, databaseName, user, password, tdsVersion);
    RunDatabaseTest(connection, "(Free)TDS");
}
#endif

#if wxUSE_DATABASE_MYSQL
void wxDatabaseApp::TestMySQL()
{
    const std::unique_ptr<wxFileConfig> config = LoadSampleConfig();

    wxString host, databaseName, user, password;
    config->Read("/MySQL/server", &host);
    config->Read("/MySQL/database", &databaseName);
    config->Read("/MySQL/user", &user);
    config->Read("/MySQL/password", &password);

    const std::unique_ptr<wxDatabase> connection = std::make_unique<wxMysqlDatabase>(
        host, databaseName, user, password);
    RunDatabaseTest(connection, "MySQL");
}
#endif

#if wxUSE_DATABASE_POSTGRESQL
void wxDatabaseApp::TestPostgreSQL()
{
    const std::unique_ptr<wxFileConfig> config = LoadSampleConfig();

    wxString host, databaseName, user, password;
    int port;
    config->Read("/PostgreSQL/server", &host);
    config->Read("/PostgreSQL/port", &port);
    config->Read("/PostgreSQL/database", &databaseName);
    config->Read("/PostgreSQL/user", &user);
    config->Read("/PostgreSQL/password", &password);

    const std::unique_ptr<wxDatabase> connection = std::make_unique<wxPostgresDatabase>(
        host, port, databaseName, user, password);
    RunDatabaseTest(connection, "PostgreSQL");
}
#endif

#if wxUSE_DATABASE_ORACLE
bool wxDatabaseApp::TestOracle(bool interactive)
{
    wxString path, service, user, password;
    if (interactive)
    {
        const auto config = LoadSampleConfig();
        config->Read("/Oracle/library_path", &path);
        config->Read("/Oracle/database", &service);
        config->Read("/Oracle/user", &user);
        config->Read("/Oracle/password", &password);
    }
    else
    {
        wxGetEnv("WXDATABASE_ORACLE_CLIENT", &path);
        wxGetEnv("WXDATABASE_ORACLE_SERVICE", &service);
        wxGetEnv("WXDATABASE_ORACLE_USER", &user);
        wxGetEnv("WXDATABASE_ORACLE_PASSWORD", &password);
    }
    if (service.empty())
    {
        // An unused local port exercises client loading without a real account.
        wxFileConfig config("oracle-test", "", "", "", 0);
        config.Write("/Oracle/database", "//127.0.0.1:1/unavailable");
        config.Write("/Oracle/user", "test");
        config.Write("/Oracle/password", "test");
        config.Write("/Oracle/library_path", path);
        wxString error;
        delete wxDatabase::GetDatabase(config, &error);
        if (error.Contains("ORA-12541"))
        {
            wxPuts("Oracle: Instant Client loaded. No service configured, SQL checks skipped.");
            return true;
        }
        wxPuts(error);
        return false;
    }

    wxOracleDatabase db;
    if (!db.Open(service, user, password, path)) return false;
    db.BeginTransaction();
    auto* stmt = db.PrepareStatement("SELECT ? AS id, ? AS label, '?' AS literal, "
                                     "CAST(? AS VARCHAR2(10)) AS nullable FROM dual");
    if (!stmt || stmt->GetParameterCount() != 3) return false;
    for (int i = 1; i <= 2; ++i)
    {
        stmt->SetParamInt(1, i);
        stmt->SetParamString(2, wxString::FromUTF8("Montréal"));
        stmt->SetParamNull(3);
        auto* rows = stmt->RunQueryWithResults();
        if (!rows || rows->GetMetaData()->GetColumnCount() != 4 || !rows->Next()
            || rows->GetResultInt("id") != i || rows->GetResultString(2) != wxString::FromUTF8("Montréal")
            || rows->GetResultString(3) != "?" || !rows->IsFieldNull(4) || rows->Next())
            return false;
        stmt->CloseResultSet(rows);
    }
    db.CloseStatement(stmt);
    db.RollBack();
    if (db.GetSingleResultInt("SELECT 42 FROM dual", 1) != 42) return false;
    return db.Close() && !db.IsOpen();
}
#endif
