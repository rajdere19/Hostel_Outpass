#include "datamanager.h"
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QRegularExpression>
#include <QSqlError>
#include <QSqlQuery>
#include <algorithm>
#include <QDateTime>
#include <QRandomGenerator>

DataManager::DataManager()
{
    const QString folder = QDir(QCoreApplication::applicationDirPath()).filePath("database");
    QDir().mkpath(folder);
    m_databasePath = folder + "/hostelpass.db";
    m_db = QSqlDatabase::addDatabase("QSQLITE", "hostelpass_connection");
    m_db.setDatabaseName(m_databasePath);
    if (m_db.open() && createSchema()) load();
}
DataManager::~DataManager() { if (m_db.isOpen()) m_db.close(); }
bool DataManager::isReady() const { return m_db.isOpen(); }
QString DataManager::databasePath() const { return m_databasePath; }
bool DataManager::clearAllRecords(QString &error)
{
    if (!isReady()) { error = "Database connection is unavailable."; return false; }
    if (!m_db.transaction()) { error = "Could not start the database cleanup."; return false; }
    QSqlQuery q(m_db);
    if (!q.exec("DELETE FROM outpasses") || !q.exec("DELETE FROM students") || !m_db.commit()) {
        m_db.rollback(); error = "Could not delete the database records."; return false;
    }
    load(); return true;
}
void DataManager::seedDemoData()
{
    if (!isReady() || !m_students.empty()) return;
    m_db.transaction();
    const struct { const char *id; const char *name; const char *branch; int year; const char *room; const char *phone; const char *username; } demoStudents[] = {
        {"S301", "Ishaan Verma", "Computer Science", 2, "B-104", "9820112233", "ishaan"},
        {"S302", "Meera Nair", "Information Technology", 3, "G-212", "9820223344", "meera"},
        {"S303", "Siddharth Rao", "Electronics & Comm", 4, "A-309", "9820334455", "siddharth"},
        {"S304", "Kavya Sharma", "Mechanical", 1, "G-108", "9820445566", "kavya"},
        {"S305", "Arjun Reddy", "Data Science", 2, "C-215", "9820556677", "arjun"},
        {"S306", "Nandini Iyer", "Civil Engineering", 3, "G-305", "9820667788", "nandini"}
    };
    QSqlQuery studentQuery(m_db);
    studentQuery.prepare("INSERT INTO students(student_id,name,branch,year,room_number,phone,username,password_hash) VALUES(?,?,?,?,?,?,?,?)");
    for (const auto &s : demoStudents) {
        studentQuery.addBindValue(s.id);
        studentQuery.addBindValue(s.name);
        studentQuery.addBindValue(s.branch);
        studentQuery.addBindValue(s.year);
        studentQuery.addBindValue(s.room);
        studentQuery.addBindValue(s.phone);
        studentQuery.addBindValue(s.username);
        studentQuery.addBindValue(hashPassword("student123"));
        studentQuery.exec();
        studentQuery.finish();
    }
    const struct { const char *id; const char *student; const char *date; const char *category; const char *reason; const char *leave; const char *returnTime; const char *status; const char *code; const char *checkOut; const char *checkIn; const char *result; } demoOutpasses[] = {
        {"OP301", "S301", "2026-12-06", "Home Visit", "Weekend family visit in Pune", "08:30", "20:00", "Pending", nullptr, "", "", ""},
        {"OP302", "S304", "2026-12-06", "Medical", "Dental clinic appointment", "10:00", "13:30", "Pending", nullptr, "", "", ""},
        {"OP303", "S302", "2026-12-05", "College Work", "Hackathon preparation at main lab", "09:00", "21:00", "Approved", "GV-4P9X2M", "", "", ""},
        {"OP304", "S305", "2026-12-05", "Personal", "Bank KYC and document update", "11:00", "17:30", "Approved", "GV-7T3K8W", "2026-12-05T11:12:00", "", ""},
        {"OP305", "S303", "2026-12-03", "Personal", "Purchased academic reference books", "14:00", "19:00", "Approved", "GV-2N6Q5R", "2026-12-03T14:08:00", "2026-12-03T18:45:00", "Returned On Time"},
        {"OP306", "S306", "2026-12-02", "Home Visit", "Attended cousin's graduation dinner", "16:00", "20:30", "Approved", "GV-9M5L3B", "2026-12-02T16:10:00", "2026-12-02T21:45:00", "Returned Late by 1h 15m"},
        {"OP307", "S301", "2026-12-01", "Personal", "Late night movie screening", "20:00", "23:30", "Rejected", nullptr, "", "", ""}
    };
    QSqlQuery outpassQuery(m_db);
    outpassQuery.prepare("INSERT INTO outpasses(outpass_id,student_id,outpass_date,category,reason,leaving_time,return_time,status,verification_code,check_out_time,check_in_time,return_result) VALUES(?,?,?,?,?,?,?,?,?,?,?,?)");
    for (const auto &o : demoOutpasses) {
        outpassQuery.addBindValue(o.id);
        outpassQuery.addBindValue(o.student);
        outpassQuery.addBindValue(o.date);
        outpassQuery.addBindValue(o.category);
        outpassQuery.addBindValue(o.reason);
        outpassQuery.addBindValue(o.leave);
        outpassQuery.addBindValue(o.returnTime);
        outpassQuery.addBindValue(o.status);
        outpassQuery.addBindValue(o.code ? QVariant(o.code) : QVariant());
        outpassQuery.addBindValue(o.checkOut);
        outpassQuery.addBindValue(o.checkIn);
        outpassQuery.addBindValue(o.result);
        outpassQuery.exec();
        outpassQuery.finish();
    }
    m_db.commit();
    load();
}
bool DataManager::createSchema()
{
    QSqlQuery q(m_db);
    const bool tablesCreated = q.exec("CREATE TABLE IF NOT EXISTS students (student_id TEXT PRIMARY KEY, name TEXT NOT NULL, branch TEXT NOT NULL, year INTEGER NOT NULL, room_number TEXT NOT NULL, phone TEXT NOT NULL, username TEXT UNIQUE NOT NULL, password_hash TEXT NOT NULL, created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP)")
        && q.exec("CREATE TABLE IF NOT EXISTS outpasses (outpass_id TEXT PRIMARY KEY, student_id TEXT NOT NULL, outpass_date TEXT NOT NULL, category TEXT NOT NULL, reason TEXT NOT NULL, leaving_time TEXT NOT NULL, return_time TEXT NOT NULL, status TEXT NOT NULL CHECK(status IN ('Pending','Approved','Rejected')), verification_code TEXT UNIQUE, check_out_time TEXT, check_in_time TEXT, return_result TEXT, created_at TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP, FOREIGN KEY(student_id) REFERENCES students(student_id))")
        && q.exec("CREATE INDEX IF NOT EXISTS idx_outpasses_student ON outpasses(student_id)")
        && q.exec("CREATE INDEX IF NOT EXISTS idx_outpasses_status ON outpasses(status)");
    if (!tablesCreated) return false;
    q.exec("ALTER TABLE outpasses ADD COLUMN verification_code TEXT");
    q.exec("ALTER TABLE outpasses ADD COLUMN check_out_time TEXT");
    q.exec("ALTER TABLE outpasses ADD COLUMN check_in_time TEXT");
    q.exec("ALTER TABLE outpasses ADD COLUMN return_result TEXT");
    return true;
}
QString DataManager::hashPassword(const QString &password) const
{
    // A per-application salt keeps raw passwords out of the SQLite database.
    return QCryptographicHash::hash(("HostelPass-2026:" + password).toUtf8(), QCryptographicHash::Sha256).toHex();
}
void DataManager::load()
{
    m_students.clear(); m_outpasses.clear();
    QSqlQuery students(m_db); students.exec("SELECT student_id,name,branch,year,room_number,phone,username,password_hash FROM students ORDER BY student_id");
    while (students.next()) m_students.emplace_back(students.value(0).toString().trimmed().toUpper(), students.value(1).toString(), students.value(2).toString(), students.value(3).toInt(), students.value(4).toString(), students.value(5).toString(), students.value(6).toString(), students.value(7).toString());
    QSqlQuery outpasses(m_db); outpasses.exec("SELECT outpass_id,student_id,outpass_date,category,reason,leaving_time,return_time,status,verification_code,check_out_time,check_in_time,return_result FROM outpasses ORDER BY rowid DESC");
    while (outpasses.next()) m_outpasses.emplace_back(outpasses.value(0).toString(),outpasses.value(1).toString().trimmed().toUpper(),QDate::fromString(outpasses.value(2).toString(),Qt::ISODate),outpasses.value(3).toString(),outpasses.value(4).toString(),QTime::fromString(outpasses.value(5).toString(),"HH:mm"),QTime::fromString(outpasses.value(6).toString(),"HH:mm"),outpasses.value(7).toString(),outpasses.value(8).toString(),outpasses.value(9).toString(),outpasses.value(10).toString(),outpasses.value(11).toString());
}
bool DataManager::addStudent(const Student &s, QString &error)
{
    if (!isReady()) { error = "Database connection is unavailable."; return false; }
    if (!QRegularExpression("^S[0-9]{3,}$", QRegularExpression::CaseInsensitiveOption).match(s.id()).hasMatch()) { error="Student ID must look like S101."; return false; }
    if (!QRegularExpression("^[0-9]{10}$").match(s.phone()).hasMatch()) { error="Phone number must contain exactly 10 digits."; return false; }
    QSqlQuery q(m_db); q.prepare("INSERT INTO students(student_id,name,branch,year,room_number,phone,username,password_hash) VALUES(?,?,?,?,?,?,?,?)");
    q.addBindValue(s.id().trimmed().toUpper());q.addBindValue(s.name().trimmed());q.addBindValue(s.branch().trimmed());q.addBindValue(s.year());q.addBindValue(s.room().trimmed());q.addBindValue(s.phone().trimmed());q.addBindValue(s.username().trimmed());q.addBindValue(hashPassword(s.passwordHash()));
    if (!q.exec()) { error = q.lastError().text().contains("UNIQUE",Qt::CaseInsensitive) ? "Student ID or username already exists." : "Could not save the student record."; return false; }
    load(); return true;
}
const Student *DataManager::authenticateStudent(const QString &username, const QString &password) const
{
    const QString hash = hashPassword(password);
    for (const auto &s : m_students) if ((s.username().compare(username.trimmed(),Qt::CaseInsensitive)==0 || s.id().compare(username.trimmed(),Qt::CaseInsensitive)==0) && s.checkPassword(hash)) return &s;
    return nullptr;
}
const Student *DataManager::studentById(const QString &id) const { for(const auto&s:m_students) if(s.id().compare(id.trimmed(),Qt::CaseInsensitive)==0) return &s; return nullptr; }
const std::vector<Student> &DataManager::students() const { return m_students; }
bool DataManager::hasPendingOutpass(const QString &studentId) const { for(const auto&o:m_outpasses) if(o.studentId().compare(studentId.trimmed(),Qt::CaseInsensitive)==0 && o.isPending()) return true; return false; }
QString DataManager::nextOutpassId() const { int max=100; for(const auto&o:m_outpasses){bool ok=false;int n=o.id().mid(2).toInt(&ok);if(ok)max=std::max(max,n);}return "OP"+QString::number(max+1); }
QString DataManager::generateVerificationCode() const { const QString alphabet="ABCDEFGHJKLMNPQRSTUVWXYZ23456789"; QString code; do { code="GV-"; for(int i=0;i<6;i++) code+=alphabet.at(QRandomGenerator::global()->bounded(alphabet.size())); bool found=false; for(const auto&o:m_outpasses) if(o.verificationCode()==code) found=true; if(!found) return code; } while(true); }
bool DataManager::createOutpass(const QString &sid,const QDate &date,const QString &category,const QString &reason,const QTime &leaving,const QTime &returnTime,QString &error)
{
    if (!isReady()) {error="Database connection is unavailable.";return false;}
    const QString studentIdUpper = sid.trimmed().toUpper();
    if(category.isEmpty()||reason.trimmed().isEmpty()){error="Please select a category and enter the reason.";return false;}
    if(hasPendingOutpass(studentIdUpper)){error="You already have an active pending outpass request.";return false;}
    QSqlQuery q(m_db);q.prepare("INSERT INTO outpasses(outpass_id,student_id,outpass_date,category,reason,leaving_time,return_time,status) VALUES(?,?,?,?,?,?,?,?)");
    q.addBindValue(nextOutpassId());
    q.addBindValue(studentIdUpper);
    q.addBindValue(date.toString(Qt::ISODate));
    q.addBindValue(category.trimmed());
    q.addBindValue(reason.trimmed());
    q.addBindValue(leaving.toString("HH:mm"));
    q.addBindValue(returnTime.toString("HH:mm"));
    q.addBindValue("Pending");
    if(!q.exec()){error="Could not save the outpass request: " + q.lastError().text();return false;}
    load();
    return true;
}
std::vector<Outpass> DataManager::outpassesFor(const QString &id) const {std::vector<Outpass> result;const QString idUpper=id.trimmed().toUpper();for(const auto&o:m_outpasses)if(o.studentId().compare(idUpper,Qt::CaseInsensitive)==0)result.push_back(o);return result;}
const std::vector<Outpass> &DataManager::outpasses() const{return m_outpasses;}
bool DataManager::updateStatus(const QString&id,const QString&status,QString&error){if(status!="Approved"&&status!="Rejected"){error="Invalid decision.";return false;}QSqlQuery q(m_db);if(status=="Approved"){q.prepare("UPDATE outpasses SET status=?, verification_code=? WHERE outpass_id=? AND status='Pending'");q.addBindValue(status);q.addBindValue(generateVerificationCode());q.addBindValue(id);}else{q.prepare("UPDATE outpasses SET status=? WHERE outpass_id=? AND status='Pending'");q.addBindValue(status);q.addBindValue(id);}if(!q.exec()||q.numRowsAffected()!=1){error="This request has already been processed or was not found.";return false;}load();return true;}
bool DataManager::verifyGateCode(const QString &code, QString &message, QString &outpassId){QSqlQuery q(m_db);q.prepare("SELECT outpass_id,outpass_date,return_time,check_out_time,check_in_time FROM outpasses WHERE verification_code=? AND status='Approved'");q.addBindValue(code.trimmed().toUpper());if(!q.exec()||!q.next()){message="Invalid verification code or request is not approved.";return false;}outpassId=q.value(0).toString();const QString now=QDateTime::currentDateTime().toString(Qt::ISODate);if(q.value(4).toString().isEmpty()){if(q.value(3).toString().isEmpty()){QSqlQuery u(m_db);u.prepare("UPDATE outpasses SET check_out_time=? WHERE outpass_id=?");u.addBindValue(now);u.addBindValue(outpassId);u.exec();message="Check-out recorded at "+QDateTime::currentDateTime().toString("dd MMM yyyy hh:mm AP")+".";}else{const QDateTime expected(QDate::fromString(q.value(1).toString(),Qt::ISODate),QTime::fromString(q.value(2).toString(),"HH:mm"));const qint64 late=expected.secsTo(QDateTime::currentDateTime());QString result=late>0?QString("Returned Late by %1h %2m").arg(late/3600).arg((late%3600)/60):"Returned On Time";QSqlQuery u(m_db);u.prepare("UPDATE outpasses SET check_in_time=?, return_result=? WHERE outpass_id=?");u.addBindValue(now);u.addBindValue(result);u.addBindValue(outpassId);u.exec();message="Check-in recorded. "+result+".";}}else{message="This outpass was already checked in.";return false;}load();return true;}
