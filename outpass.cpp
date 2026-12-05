#include "outpass.h"
#include <QStringList>

Outpass::Outpass(const QString&i,const QString&s,const QDate&d,const QString&c,const QString&r,const QTime&l,const QTime&rt,const QString&st,const QString&code,const QString&out,const QString&in,const QString&result)
    : m_id(i),m_studentId(s),m_category(c),m_reason(r),m_status(st),m_code(code),m_checkOut(out),m_checkIn(in),m_returnResult(result),m_date(d),m_leaving(l),m_return(rt){}

QString Outpass::id() const { return m_id; }
QString Outpass::studentId() const { return m_studentId; }
QDate Outpass::date() const { return m_date; }
QString Outpass::category() const { return m_category; }
QString Outpass::reason() const { return m_reason; }
QTime Outpass::leavingTime() const { return m_leaving; }
QTime Outpass::returnTime() const { return m_return; }
QString Outpass::status() const { return m_status; }
bool Outpass::isPending() const { return m_status.compare("Pending", Qt::CaseInsensitive) == 0; }
QString Outpass::verificationCode() const { return m_code; }
QString Outpass::checkOutTime() const { return m_checkOut; }
QString Outpass::checkInTime() const { return m_checkIn; }
QString Outpass::returnResult() const { return m_returnResult; }
void Outpass::updateStatus(const QString &s) { m_status = s; }

QString Outpass::toFileString() const {
    return QStringList{m_id,m_studentId,m_date.toString(Qt::ISODate),m_category,m_reason,m_leaving.toString("HH:mm"),m_return.toString("HH:mm"),m_status,m_code,m_checkOut,m_checkIn,m_returnResult}.join('|');
}

Outpass Outpass::fromFileString(const QString &line) {
    const auto p = line.split('|');
    if (p.size() != 12) return {};
    return Outpass(p[0],p[1],QDate::fromString(p[2],Qt::ISODate),p[3],p[4],QTime::fromString(p[5],"HH:mm"),QTime::fromString(p[6],"HH:mm"),p[7],p[8],p[9],p[10],p[11]);
}
