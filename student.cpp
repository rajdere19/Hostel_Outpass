#include "student.h"
#include <QStringList>

Student::Student(const QString &id, const QString &name, const QString &branch, int year,
                 const QString &room, const QString &phone, const QString &username, const QString &password)
    : User(username, password), m_id(id), m_name(name), m_branch(branch), m_room(room), m_phone(phone), m_year(year) {}
QString Student::id() const { return m_id; } QString Student::name() const { return m_name; }
QString Student::branch() const { return m_branch; } int Student::year() const { return m_year; }
QString Student::room() const { return m_room; } QString Student::phone() const { return m_phone; }
QString Student::passwordHash() const { return m_password; }
QString Student::displayRole() const { return "Student"; }
QString Student::toFileString() const { return QStringList{m_id,m_name,m_branch,QString::number(m_year),m_room,m_phone,m_username,m_password}.join('|'); }
Student Student::fromFileString(const QString &line) {
    const QStringList p = line.split('|');
    if (p.size() != 8) return {};
    return Student(p[0],p[1],p[2],p[3].toInt(),p[4],p[5],p[6],p[7]);
}
