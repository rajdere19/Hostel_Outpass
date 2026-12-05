#include "jwtmanager.h"
#include <QCryptographicHash>
#include <QDateTime>
#include <QJsonDocument>
#include <QJsonObject>

namespace { const QByteArray secret = "HostelPass-JWT-signing-key-change-before-production"; }
QByteArray JwtManager::base64Url(const QByteArray &data) { return data.toBase64(QByteArray::Base64UrlEncoding | QByteArray::OmitTrailingEquals); }
QByteArray JwtManager::hmacSha256(const QByteArray &data)
{
    QByteArray key=secret; if(key.size()>64) key=QCryptographicHash::hash(key,QCryptographicHash::Sha256); key=key.leftJustified(64,'\0',true); QByteArray outer(64,char(0x5c));QByteArray inner(64,'6');for(int i=0;i<64;i++){outer[i]=char(outer[i]^key[i]);inner[i]=char(inner[i]^key[i]);}return QCryptographicHash::hash(outer+QCryptographicHash::hash(inner+data,QCryptographicHash::Sha256),QCryptographicHash::Sha256);
}
QString JwtManager::createToken(const QString &subject,const QString &role,int minutesValid)
{
    const QByteArray header=base64Url(QJsonDocument(QJsonObject{{"alg","HS256"},{"typ","JWT"}}).toJson(QJsonDocument::Compact));
    const QByteArray payload=base64Url(QJsonDocument(QJsonObject{{"sub",subject},{"role",role},{"iat",double(QDateTime::currentSecsSinceEpoch())},{"exp",double(QDateTime::currentSecsSinceEpoch()+minutesValid*60)}}).toJson(QJsonDocument::Compact));
    const QByteArray signedPart=header+"."+payload;return signedPart+"."+base64Url(hmacSha256(signedPart));
}
bool JwtManager::verifyToken(const QString &token,const QString &expectedRole,QString *subject)
{
    const QList<QByteArray> parts=token.toUtf8().split('.');if(parts.size()!=3||base64Url(hmacSha256(parts[0]+"."+parts[1]))!=parts[2])return false;QJsonParseError error;const QJsonDocument doc=QJsonDocument::fromJson(QByteArray::fromBase64(parts[1],QByteArray::Base64UrlEncoding),&error);if(error.error!=QJsonParseError::NoError||!doc.isObject())return false;const QJsonObject p=doc.object();if(p.value("role").toString()!=expectedRole||p.value("exp").toVariant().toLongLong()<=QDateTime::currentSecsSinceEpoch())return false;if(subject)*subject=p.value("sub").toString();return true;
}
