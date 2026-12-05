#ifndef DATAMANAGER_H
#define DATAMANAGER_H

#include "student.h"
#include "outpass.h"
#include <vector>
#include <QSqlDatabase>

class DataManager
{
public:
    DataManager();
    ~DataManager();
    bool isReady() const;
    QString databasePath() const;
    void seedDemoData();
    bool clearAllRecords(QString &error);
    void load();
    bool addStudent(const Student &student, QString &error);
    const Student *authenticateStudent(const QString &username, const QString &password) const;
    const Student *studentById(const QString &id) const;
    const std::vector<Student> &students() const;
    bool hasPendingOutpass(const QString &studentId) const;
    bool createOutpass(const QString &studentId, const QDate &date, const QString &category, const QString &reason,
                       const QTime &leaving, const QTime &returnTime, QString &error);
    std::vector<Outpass> outpassesFor(const QString &studentId) const;
    const std::vector<Outpass> &outpasses() const;
    bool updateStatus(const QString &id, const QString &status, QString &error);
    bool verifyGateCode(const QString &code, QString &message, QString &outpassId);
private:
    bool createSchema();
    QString hashPassword(const QString &password) const;
    QString nextOutpassId() const;
    QString generateVerificationCode() const;
    std::vector<Student> m_students;
    std::vector<Outpass> m_outpasses;
    QSqlDatabase m_db;
    QString m_databasePath;
};
#endif
