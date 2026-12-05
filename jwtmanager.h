#ifndef JWTMANAGER_H
#define JWTMANAGER_H

#include <QString>

class JwtManager
{
public:
    static QString createToken(const QString &subject, const QString &role, int minutesValid = 60);
    static bool verifyToken(const QString &token, const QString &expectedRole, QString *subject = nullptr);
private:
    static QByteArray base64Url(const QByteArray &data);
    static QByteArray hmacSha256(const QByteArray &data);
};

#endif
