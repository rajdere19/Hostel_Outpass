#ifndef STUDENT_H
#define STUDENT_H

#include "user.h"

class Student : public User
{
public:
    Student() = default;
    Student(const QString &id, const QString &name, const QString &branch, int year,
            const QString &room, const QString &phone, const QString &username, const QString &password);
    QString id() const; QString name() const; QString branch() const; int year() const;
    QString room() const; QString phone() const;
    QString passwordHash() const;
    QString displayRole() const override;
    QString toFileString() const;
    static Student fromFileString(const QString &line);

private:
    QString m_id, m_name, m_branch, m_room, m_phone;
    int m_year = 1;
};

#endif
