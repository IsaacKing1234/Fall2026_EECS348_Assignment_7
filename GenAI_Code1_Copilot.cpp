#include <iostream>
#include <iomanip>
#include <vector>
#include <string>

#include <mysql_driver.h>
#include <mysql_connection.h>

#include <cppconn/statement.h>
#include <cppconn/resultset.h>
#include <cppconn/exception.h>

using namespace std;

class Query
{
public:
    int number;
    string description;
    string sql;
    bool isSelect;

    Query(int n,
          string d,
          string s,
          bool selectQuery)
    {
        number = n;
        description = d;
        sql = s;
        isSelect = selectQuery;
    }
};

class DatabaseManager
{
private:
    sql::mysql::MySQL_Driver *driver;
    sql::Connection *conn;

public:
    DatabaseManager()
    {
        driver = nullptr;
        conn = nullptr;
    }

    ~DatabaseManager()
    {
        if (conn != nullptr)
        {
            delete conn;
        }
    }

    void connect(string password)
    {
        driver = sql::mysql::get_mysql_driver_instance();

        conn = driver->connect(
            "tcp://mysql.eecs.ku.edu:3306",
            "348f26_i415k377",
            password);

        conn->setSchema("348f26_i415k377");

        cout << "\nConnected successfully!\n";
    }

    void executeQuery(Query q)
    {
        cout << "\n============================================================\n";
        cout << "Query " << q.number << endl;
        cout << q.description << endl;
        cout << "============================================================\n";
        cout << "SQL: " << q.sql << "\n\n";

        sql::Statement *stmt = conn->createStatement();

        if (q.isSelect)
        {
            sql::ResultSet *res =
                stmt->executeQuery(q.sql);

            int cols = res->getMetaData()->getColumnCount();

            // Print column headings
            for (int i = 1; i <= cols; i++)
            {
                cout << setw(20)
                     << res->getMetaData()->getColumnLabel(i);
            }

            cout << endl;

            for (int i = 0; i < cols * 20; i++)
            {
                cout << "-";
            }

            cout << endl;

            while (res->next())
            {
                for (int i = 1; i <= cols; i++)
                {
                    cout << setw(20)
                         << res->getString(i);
                }

                cout << endl;
            }

            delete res;
        }
        else
        {
            stmt->execute(q.sql);

            cout << "Statement executed successfully.\n";
        }

        delete stmt;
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

        vector<Query> queries;

        queries.push_back(
            Query(
                1,
                "Retrieve all students majoring in IS.",
                "SELECT * FROM Student WHERE StdMajor='IS';",
                true));

        queries.push_back(
            Query(
                2,
                "Find students enrolled in more than two courses.",
                "SELECT StdNo FROM Enrollment "
                "GROUP BY StdNo "
                "HAVING COUNT(*) > 2;",
                true));

        queries.push_back(
            Query(
                3,
                "List professors employed more than 15 years.",
                "SELECT FacFirstName, FacLastName "
                "FROM Faculty "
                "WHERE YEAR(FacHireDate) <= 2010;",
                true));

        queries.push_back(
            Query(
                4,
                "Retrieve course numbers offered in Summer 2020.",
                "SELECT CourseNo "
                "FROM Offering "
                "WHERE OffTerm='SUMMER' "
                "AND OffYear=2020;",
                true));

        queries.push_back(
            Query(
                5,
                "Professors living in ZIP code 98114.",
                "SELECT FacFirstName, FacLastName "
                "FROM Faculty "
                "WHERE FacZipCode LIKE '98114%';",
                true));

        queries.push_back(
            Query(
                6,
                "Retrieve second-highest GPA.",
                "SELECT DISTINCT StdGPA "
                "FROM Student "
                "ORDER BY StdGPA DESC "
                "LIMIT 1 OFFSET 1;",
                true));

        queries.push_back(
            Query(
                7,
                "People appearing in both Student and Faculty.",
                "SELECT S.StdFirstName, S.StdLastName "
                "FROM Student S "
                "JOIN Faculty F "
                "ON S.StdFirstName = F.FacFirstName "
                "AND S.StdLastName = F.FacLastName;",
                true));

        queries.push_back(
            Query(
                8,
                "Student number, name, and number of selected courses.",
                "SELECT S.StdNo, S.StdFirstName, "
                "S.StdLastName, COUNT(E.OfferNo) "
                "AS NumberOfCourses "
                "FROM Student S "
                "LEFT JOIN Enrollment E "
                "ON S.StdNo = E.StdNo "
                "GROUP BY S.StdNo, "
                "S.StdFirstName, "
                "S.StdLastName;",
                true));

        queries.push_back(
            Query(
                9,
                "Top three highest-paid professors.",
                "SELECT FacFirstName, FacLastName, FacSalary "
                "FROM Faculty "
                "ORDER BY FacSalary DESC "
                "LIMIT 3;",
                true));

        queries.push_back(
            Query(
                10,
                "Insert Alice Smith.",
                "INSERT INTO Student "
                "(StdNo, StdFirstName, StdLastName, "
                "StdCity, StdState, StdZip, "
                "StdMajor, StdClass, StdGPA) "
                "VALUES "
                "('888-88-8888', 'ALICE', 'SMITH', "
                "'TOPEKA', 'KS', '66610-1234', "
                "'CS', 'JR', 3.85);",
                false));

        queries.push_back(
            Query(
                11,
                "Students with no enrollment records.",
                "SELECT * "
                "FROM Student S "
                "WHERE NOT EXISTS "
                "(SELECT * "
                "FROM Enrollment E "
                "WHERE E.StdNo = S.StdNo);",
                true));

        queries.push_back(
            Query(
                12,
                "Update Bob Norbert's city and ZIP code.",
                "UPDATE Student "
                "SET StdCity='OVERLAND PARK', "
                "StdState='KS', "
                "StdZip='66210-1234' "
                "WHERE StdFirstName='BOB' "
                "AND StdLastName='NORBERT';",
                false));

        for (size_t i = 0; i < queries.size(); i++)
        {
            db.executeQuery(queries[i]);
        }
    }
    catch (sql::SQLException &e)
    {
        cout << "\nSQL Error: "
             << e.what()
             << endl;
    }

    return 0;
}