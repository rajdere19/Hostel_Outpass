#include "user.h"

User::User(const QString &username, const QString &password)
    : m_username(username), m_password(password) {}

QString User::username() const { return m_username; }
bool User::checkPassword(const QString &password) const { return m_password == password; }
