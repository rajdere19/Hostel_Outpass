#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QList>
#include "datamanager.h"

class QStackedWidget;
class QLineEdit;
class QComboBox;
class QSpinBox;
class QDateEdit;
class QTimeEdit;
class QTextEdit;
class QTableWidget;
class QLabel;
class QWidget;
class QPushButton;
class QFrame;
class QTabWidget;
class QProgressBar;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

private:
    enum Page {
        Welcome,
        Register,
        StudentLogin,
        StudentDashboard,
        Apply,
        History,
        Profile,
        WardenLogin,
        WardenDashboard
    };

    // Page Builders
    QWidget *makeWelcome();
    QWidget *makeRegister();
    QWidget *makeStudentLogin();
    QWidget *makeStudentDashboard();
    QWidget *makeApply();
    QWidget *makeHistory();
    QWidget *makeProfile();
    QWidget *makeWardenLogin();
    QWidget *makeWardenDashboard();

    // Shell & Navigation
    void createShell();
    void setChrome(bool visible, const QString &title = QString(), const QString &subtitle = QString());
    void setActiveNav(Page page, int wardenTabIndex = -1);

    // Modular UI Component Helpers
    QPushButton *button(const QString &text, bool primary = false, const QString &variant = QString());
    QPushButton *navButton(const QString &text, Page page, int wardenTabIndex = -1);
    QWidget *title(const QString &heading, const QString &subheading = QString());
    QFrame *metricCard(const QString &value, const QString &label, const QString &icon, const QString &accentColor, QLabel **valueLabelOut = nullptr);

    // State & Refresh
    void go(Page page);
    void refreshStudent();
    void refreshHistory(const QString &filterText = QString());
    void refreshProfile();
    void refreshWarden(const QString &studentFilter = QString(), const QString &historyFilter = QString(), const QString &historyStatus = QString());

    // Business Actions
    void registerStudent();
    void loginStudent();
    void submitOutpass();
    void loginWarden();
    void showProfile();
    void processRequest(const QString &status);
    void verifyGateCode();

    // Data & Core state
    DataManager m_data;
    QStackedWidget *m_pages;
    QWidget *m_shell;
    QFrame *m_sidebar;
    QFrame *m_header;
    QLabel *m_headerTitle;
    QLabel *m_headerSubtitle;
    QLabel *m_headerUser;
    QLabel *m_headerRole;
    QLabel *m_avatar;
    QLabel *m_headerClock;
    QList<QPushButton*> m_navButtons;

    QString m_currentStudentId;
    QString m_studentToken;
    QString m_wardenToken;

    // Student Registration inputs
    QLineEdit *m_regId;
    QLineEdit *m_regName;
    QLineEdit *m_regBranch;
    QLineEdit *m_regRoom;
    QLineEdit *m_regPhone;
    QLineEdit *m_regUsername;
    QLineEdit *m_regPassword;
    QSpinBox *m_regYear;

    // Student Login inputs
    QLineEdit *m_studentLoginUser;
    QLineEdit *m_studentLoginPassword;

    // Student Dashboard widgets
    QLabel *m_studentWelcome;
    QLabel *m_profile;
    QFrame *m_studentActiveBannerCard;
    QLabel *m_studentActivePassBanner;
    QLabel *m_studentMetricTotal;
    QLabel *m_studentMetricApproved;
    QLabel *m_studentMetricPending;
    QLabel *m_studentMetricCompleted;

    // Student Apply inputs
    QDateEdit *m_date;
    QComboBox *m_category;
    QTextEdit *m_reason;
    QTimeEdit *m_leaving;
    QTimeEdit *m_return;

    // Student History & Profile widgets
    QLineEdit *m_historySearch;
    QTableWidget *m_historyTable;
    QLabel *m_profileAvatarLabel;
    QLabel *m_profileName;
    QLabel *m_profileDetails;
    QTableWidget *m_profileHistory;

    // Warden Login inputs
    QLineEdit *m_wardenUser;
    QLineEdit *m_wardenPassword;

    // Warden Dashboard widgets
    QLabel *m_wardenMetricStudents;
    QLabel *m_wardenMetricPending;
    QLabel *m_wardenMetricActive;
    QLabel *m_wardenMetricLate;
    QTabWidget *m_wardenTabs;
    QLineEdit *m_studentSearch;
    QTableWidget *m_studentsTable;
    QTableWidget *m_pendingTable;
    QLineEdit *m_gateCode;
    QLabel *m_gateApprovedCodesList;
    QLineEdit *m_allSearch;
    QComboBox *m_allStatusFilter;
    QTableWidget *m_allTable;
};

#endif // MAINWINDOW_H
