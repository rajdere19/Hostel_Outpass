#ifndef OUTPASS_H
#define OUTPASS_H

#include <QString>
#include <QDate>
#include <QTime>

class Outpass {
public:
    Outpass() = default;
    Outpass(const QString &id, const QString &studentId, const QDate &date, const QString &category, const QString &reason,
            const QTime &leaving, const QTime &returnTime, const QString &status="Pending", const QString &code={},
            const QString &checkOut={}, const QString &checkIn={}, const QString &returnResult={});
    QString id() const; QString studentId() const; QDate date() const; QString category() const; QString reason() const;
    QTime leavingTime() const; QTime returnTime() const; QString status() const; bool isPending() const;
    QString verificationCode() const; QString checkOutTime() const; QString checkInTime() const; QString returnResult() const;
    void updateStatus(const QString &status);
    QString toFileString() const; static Outpass fromFileString(const QString &line);
private:
    QString m_id,m_studentId,m_category,m_reason,m_status,m_code,m_checkOut,m_checkIn,m_returnResult;
    QDate m_date; QTime m_leaving,m_return;
};
#endif
