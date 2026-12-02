#include <iostream>
#include <iomanip>
#include <vector>
#include <string>
#include <memory>

#include <mysql_driver.h>
#include <mysql_connection.h>

#include <cppconn/statement.h>
#include <cppconn/resultset.h>
#include <cppconn/resultset_metadata.h>
#include <cppconn/exception.h>

using namespace std;

class Query
{
public:
    int number;
    string description;
    string sql;
    bool isSelect;

    Query(int n, string d, string s, bool selectQuery)
        : number(n),
          description(move(d)),
          sql(move(s)),
          isSelect(selectQuery)
    {
    }
};

class DatabaseManager
{
private:
    sql::mysql::MySQL_Driver *driver;
    unique_ptr<sql::Connection> conn;

public:
    DatabaseManager() : driver(nullptr), conn(nullptr) {}

    // Prevent accidental double-free from copying connection ownership
    DatabaseManager(const DatabaseManager &) = delete;
    DatabaseManager &operator=(const DatabaseManager &) = delete;

    void connect(const string &password)
    {
        driver = sql::mysql::get_mysql_driver_instance();

        conn.reset(driver->connect(
            "tcp://mysql.eecs.ku.edu:3306",
            "348f26_i415k377",
            password));

        conn->setSchema("348f26_i415k377");

        cout << "\nConnected successfully!\n";
    }

    void executeQuery(const Query &q) const
    {
        if (!conn)
        {
            throw runtime_error("Database connection is not initialized.");
        }

        constexpr int colWidth = 20;

        cout << "\n============================================================\n";
        cout << "Query " << q.number << '\n';
        cout << q.description << '\n';
        cout << "============================================================\n";
        cout << "SQL: " << q.sql << "\n\n";

        unique_ptr<sql::Statement> stmt(conn->createStatement());

        if (q.isSelect)
        {
            unique_ptr<sql::ResultSet> res(stmt->executeQuery(q.sql));
            sql::ResultSetMetaData *meta = res->getMetaData();
            int cols = meta->getColumnCount();

            cout << left;
            for (int i = 1; i <= cols; i++)
            {
                cout << setw(colWidth) << meta->getColumnLabel(i);
            }
            cout << '\n';

            cout << string(static_cast<size_t>(cols) * colWidth, '-') << '\n';

            while (res->next())
            {
                for (int i = 1; i <= cols; i++)
                {
                    string value = res->isNull(i) ? "NULL" : res->getString(i);
                    cout << setw(colWidth) << value;
                }
                cout << '\n';
            }
        }
        else
        {
            int affectedRows = stmt->executeUpdate(q.sql);
            cout << "Statement executed successfully (" << affectedRows << " row(s) affected).\n";
        }
    }
};

int main()
{
    try
    {
        string password;
        cout << "Enter MySQL password: ";
        cin >> password;

        DatabaseManager db;
        db.connect(password);

        vector<Query> queries = {
            {1,
             "Retrieve all students majoring in IS.",
             "SELECT * FROM Student WHERE StdMajor = 'IS';",
             true},
            {2,
             "Find students enrolled in more than two courses.",
             "SELECT StdNo FROM Enrollment GROUP BY StdNo HAVING COUNT(*) > 2;",
             true},
            {3,
             "List professors employed more than 15 years.",
             "SELECT FacFirstName, FacLastName FROM Faculty WHERE YEAR(FacHireDate) <= 2010;",
             true},
            {4,
             "Retrieve course numbers offered in Summer 2020.",
             "SELECT CourseNo FROM Offering WHERE OffTerm = 'SUMMER' AND OffYear = 2020;",
             true},
            {5,
             "Professors living in ZIP code 98114.",
             "SELECT FacFirstName, FacLastName FROM Faculty WHERE FacZipCode LIKE '98114%';",
             true},
            {6,
             "Retrieve second-highest GPA.",
             "SELECT DISTINCT StdGPA FROM Student ORDER BY StdGPA DESC LIMIT 1 OFFSET 1;",
             true},
            {7,
             "People appearing in both Student and Faculty.",
             "SELECT S.StdFirstName, S.StdLastName FROM Student S "
             "JOIN Faculty F ON S.StdFirstName = F.FacFirstName AND S.StdLastName = F.FacLastName;",
             true},
            {8,
             "Student number, name, and number of selected courses.",
             "SELECT S.StdNo, S.StdFirstName, S.StdLastName, COUNT(E.OfferNo) AS NumberOfCourses "
             "FROM Student S LEFT JOIN Enrollment E ON S.StdNo = E.StdNo "
             "GROUP BY S.StdNo, S.StdFirstName, S.StdLastName;",
             true},
            {9,
             "Top three highest-paid professors.",
             "SELECT FacFirstName, FacLastName, FacSalary FROM Faculty ORDER BY FacSalary DESC LIMIT 3;",
             true},
            {10,
             "Insert Alice Smith.",
             "INSERT INTO Student (StdNo, StdFirstName, StdLastName, StdCity, StdState, StdZip, StdMajor, StdClass, StdGPA) "
             "VALUES ('888-88-8888', 'ALICE', 'SMITH', 'TOPEKA', 'KS', '66610-1234', 'CS', 'JR', 3.85);",
             false},
            {11,
             "Students with no enrollment records.",
             "SELECT * FROM Student S WHERE NOT EXISTS (SELECT * FROM Enrollment E WHERE E.StdNo = S.StdNo);",
             true},
            {12,
             "Update Bob Norbert's city and ZIP code.",
             "UPDATE Student SET StdCity = 'OVERLAND PARK', StdState = 'KS', StdZip = '66210-1234' "
             "WHERE StdFirstName = 'BOB' AND StdLastName = 'NORBERT';",
             false}
        };

        for (const Query &q : queries)
        {
            db.executeQuery(q);
        }
    }
    catch (const sql::SQLException &e)
    {
        cerr << "\nSQL Error: " << e.what()
             << " (MySQL error code: " << e.getErrorCode() << ")\n";
        return 1;
    }
    catch (const exception &e)
    {
        cerr << "\nError: " << e.what() << '\n';
        return 1;
    }

    return 0;
}