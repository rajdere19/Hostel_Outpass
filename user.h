#ifndef USER_H
#define USER_H

#include <QString>

class User
{
public:
    User(const QString &username = {}, const QString &password = {});
    virtual ~User() = default;
    QString username() const;
    bool checkPassword(const QString &password) const;
    virtual QString displayRole() const = 0;

protected:
    QString m_username;
    QString m_password;
};

#endif
