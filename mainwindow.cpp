#include "mainwindow.h"
#include "warden.h"
#include "jwtmanager.h"
#include <QtWidgets>

namespace {
QFrame *createCard(const char *name = "card") {
    auto *f = new QFrame;
    f->setObjectName(name);
    return f;
}

QPixmap loadSvgPixmap(const QString &path, int width, int height) {
    QIcon icon(path);
    if (!icon.isNull()) {
        QPixmap pm = icon.pixmap(width, height);
        if (!pm.isNull()) return pm;
    }
    QPixmap pm(path);
    if (!pm.isNull()) {
        return pm.scaled(width, height, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    }
    return QPixmap();
}

QString formatDateTime(const QString &isoStr) {
    if (isoStr.trimmed().isEmpty()) return "—";
    QDateTime dt = QDateTime::fromString(isoStr, Qt::ISODate);
    if (dt.isValid()) {
        return dt.toString("dd MMM, hh:mm AP");
    }
    return isoStr;
}

class BadgeDelegate : public QStyledItemDelegate {
public:
    explicit BadgeDelegate(QObject *parent = nullptr) : QStyledItemDelegate(parent) {}

    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override {
        painter->save();
        painter->setRenderHint(QPainter::Antialiasing, true);

        QStyleOptionViewItem opt = option;
        initStyleOption(&opt, index);

        if (opt.state & QStyle::State_Selected) {
            painter->fillRect(opt.rect, QColor("#e0e7ff"));
        } else if (index.row() % 2 == 1) {
            painter->fillRect(opt.rect, QColor("#f8fafc"));
        } else {
            painter->fillRect(opt.rect, QColor("#ffffff"));
        }

        painter->setPen(QColor("#f1f5f9"));
        painter->drawLine(opt.rect.bottomLeft(), opt.rect.bottomRight());

        QString text = index.data(Qt::DisplayRole).toString().trimmed();
        if (text.isEmpty() || text == "—") {
            painter->setPen(QColor("#94a3b8"));
            QFont emptyFont("Segoe UI", 11);
            painter->setFont(emptyFont);
            painter->drawText(opt.rect, Qt::AlignCenter, "—");
            painter->restore();
            return;
        }

        QColor bg, fg, border;
        QString upper = text.toUpper();
        QString displayText = text;

        if (upper == "PENDING") {
            bg = QColor("#fef3c7"); fg = QColor("#92400e"); border = QColor("#fcd34d");
            displayText = "⏳ Pending";
        } else if (upper == "APPROVED") {
            bg = QColor("#d1fae5"); fg = QColor("#065f46"); border = QColor("#6ee7b7");
            displayText = "✓ Approved";
        } else if (upper == "OUT") {
            bg = QColor("#e0f2fe"); fg = QColor("#0369a1"); border = QColor("#7dd3fc");
            displayText = "🚶 Out";
        } else if (upper == "RETURNED") {
            bg = QColor("#f1f5f9"); fg = QColor("#334155"); border = QColor("#cbd5e1");
            displayText = "🏠 Returned";
        } else if (upper.contains("LATE")) {
            bg = QColor("#ffe4e6"); fg = QColor("#9f1239"); border = QColor("#fca5a5");
            displayText = "⚠️ Late";
        } else if (upper == "REJECTED") {
            bg = QColor("#fee2e2"); fg = QColor("#991b1b"); border = QColor("#f87171");
            displayText = "✕ Rejected";
        } else {
            bg = QColor("#eff6ff"); fg = QColor("#1d4ed8"); border = QColor("#93c5fd");
            displayText = "🔑 " + text;
        }

        QFont font("Segoe UI", 10, QFont::Bold);
        painter->setFont(font);
        QFontMetrics fm(font);
        int textWidth = fm.horizontalAdvance(displayText);
        int badgeWidth = qMin(textWidth + 20, opt.rect.width() - 8);
        if (badgeWidth < 70) badgeWidth = qMin(70, opt.rect.width() - 4);
        int badgeHeight = 24;

        QRect badgeRect(
            opt.rect.x() + (opt.rect.width() - badgeWidth) / 2,
            opt.rect.y() + (opt.rect.height() - badgeHeight) / 2,
            badgeWidth,
            badgeHeight
        );

        painter->setBrush(bg);
        painter->setPen(QPen(border, 1));
        painter->drawRoundedRect(badgeRect, 6, 6);

        painter->setPen(fg);
        painter->drawText(badgeRect, Qt::AlignCenter, displayText);

        painter->restore();
    }

    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override {
        Q_UNUSED(option);
        QString text = index.data(Qt::DisplayRole).toString();
        QFont font("Segoe UI", 10, QFont::Bold);
        QFontMetrics fm(font);
        int w = fm.horizontalAdvance(text) + 40;
        return QSize(qMax(w, 95), 36);
    }
};

QTableWidgetItem *makeTableItem(const QString &text, Qt::Alignment align = Qt::AlignLeft | Qt::AlignVCenter) {
    auto *item = new QTableWidgetItem(text.isEmpty() ? "—" : text);
    item->setTextAlignment(align);
    return item;
}

QTableWidget *createStyledTable(const QStringList &headers, int stretchCol = -1) {
    auto *t = new QTableWidget;
    t->setColumnCount(headers.size());
    t->setHorizontalHeaderLabels(headers);
    t->setSelectionBehavior(QAbstractItemView::SelectRows);
    t->setSelectionMode(QAbstractItemView::SingleSelection);
    t->setEditTriggers(QAbstractItemView::NoEditTriggers);
    t->setAlternatingRowColors(true);
    t->verticalHeader()->setVisible(false);
    t->verticalHeader()->setDefaultSectionSize(40);
    t->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    t->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    t->setShowGrid(false);
    for (int c = 0; c < headers.size(); ++c) {
        t->horizontalHeader()->setSectionResizeMode(c, QHeaderView::ResizeToContents);
    }
    if (stretchCol >= 0 && stretchCol < headers.size()) {
        t->horizontalHeader()->setSectionResizeMode(stretchCol, QHeaderView::Stretch);
    }
    return t;
}

void formatTableColumns(QTableWidget *t, int stretchCol = -1, int secondStretchCol = -1) {
    if (!t) return;
    t->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    t->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);

    for (int c = 0; c < t->columnCount(); ++c) {
        t->horizontalHeader()->setSectionResizeMode(c, QHeaderView::ResizeToContents);
    }
    t->resizeColumnsToContents();

    for (int c = 0; c < t->columnCount(); ++c) {
        int w = t->columnWidth(c);
        if (w < 85) t->setColumnWidth(c, 85);
        else t->setColumnWidth(c, w + 14);
    }

    if (stretchCol >= 0 && stretchCol < t->columnCount()) {
        t->horizontalHeader()->setSectionResizeMode(stretchCol, QHeaderView::Stretch);
    }
    if (secondStretchCol >= 0 && secondStretchCol < t->columnCount()) {
        t->horizontalHeader()->setSectionResizeMode(secondStretchCol, QHeaderView::Stretch);
    }

    t->horizontalScrollBar()->setValue(0);
}

QString getOutpassStatusLabel(const Outpass &o) {
    if (!o.checkInTime().isEmpty()) {
        return o.returnResult().startsWith("Returned Late") ? "LATE RETURNED" : "RETURNED";
    }
    if (!o.checkOutTime().isEmpty()) {
        return "OUT";
    }
    return o.status().toUpper();
}
}

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
      m_pages(new QStackedWidget),
      m_shell(nullptr),
      m_sidebar(nullptr),
      m_header(nullptr),
      m_headerTitle(nullptr),
      m_headerSubtitle(nullptr),
      m_headerUser(nullptr),
      m_headerRole(nullptr),
      m_avatar(nullptr),
      m_headerClock(nullptr),
      m_studentWelcome(nullptr),
      m_profile(nullptr),
      m_studentActiveBannerCard(nullptr),
      m_studentActivePassBanner(nullptr),
      m_studentMetricTotal(nullptr),
      m_studentMetricApproved(nullptr),
      m_studentMetricPending(nullptr),
      m_studentMetricCompleted(nullptr),
      m_historySearch(nullptr),
      m_historyTable(nullptr),
      m_profileAvatarLabel(nullptr),
      m_profileName(nullptr),
      m_profileDetails(nullptr),
      m_profileHistory(nullptr),
      m_wardenMetricStudents(nullptr),
      m_wardenMetricPending(nullptr),
      m_wardenMetricActive(nullptr),
      m_wardenMetricLate(nullptr),
      m_wardenTabs(nullptr),
      m_studentSearch(nullptr),
      m_studentsTable(nullptr),
      m_pendingTable(nullptr),
      m_gateCode(nullptr),
      m_gateApprovedCodesList(nullptr),
      m_allSearch(nullptr),
      m_allStatusFilter(nullptr),
      m_allTable(nullptr)
{
    setWindowTitle("HostelPass | Enterprise Hostel Outpass Management System");
    setMinimumSize(1120, 720);
    resize(1300, 800);

    createShell();

    m_pages->addWidget(makeWelcome());          // 0: Welcome
    m_pages->addWidget(makeRegister());         // 1: Register
    m_pages->addWidget(makeStudentLogin());     // 2: StudentLogin
    m_pages->addWidget(makeStudentDashboard()); // 3: StudentDashboard
    m_pages->addWidget(makeApply());            // 4: Apply
    m_pages->addWidget(makeHistory());          // 5: History
    m_pages->addWidget(makeProfile());          // 6: Profile
    m_pages->addWidget(makeWardenLogin());      // 7: WardenLogin
    m_pages->addWidget(makeWardenDashboard());  // 8: WardenDashboard

    go(Welcome);
}

void MainWindow::createShell() {
    m_shell = new QWidget;
    auto *root = new QHBoxLayout(m_shell);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // ================= Sidebar =================
    m_sidebar = new QFrame;
    m_sidebar->setObjectName("sidebar");
    m_sidebar->setMinimumWidth(240);
    m_sidebar->setMaximumWidth(240);
    auto *side = new QVBoxLayout(m_sidebar);
    side->setContentsMargins(14, 20, 14, 18);
    side->setSpacing(5);

    // Brand Row with Vector Shield Logo
    auto *brandRow = new QHBoxLayout;
    brandRow->setSpacing(10);
    auto *logo = new QLabel;
    logo->setPixmap(loadSvgPixmap(":/hostelpass/shield.svg", 36, 36));
    brandRow->addWidget(logo);

    auto *brandText = new QVBoxLayout;
    brandText->setSpacing(1);
    auto *brand = new QLabel("HOSTELPASS");
    brand->setObjectName("brandName");
    auto *brandSub = new QLabel("Campus Gate Pass");
    brandSub->setObjectName("brandSub");
    brandText->addWidget(brand);
    brandText->addWidget(brandSub);
    brandRow->addLayout(brandText);
    side->addLayout(brandRow);

    side->addSpacing(18);

    // Student Navigation
    auto *studentLabel = new QLabel("STUDENT MENU");
    studentLabel->setObjectName("sidebarSectionTitle");
    studentLabel->setProperty("studentOnly", true);
    side->addWidget(studentLabel);

    side->addWidget(navButton("▦   Dashboard", StudentDashboard));
    side->addWidget(navButton("＋   Apply Outpass", Apply));
    side->addWidget(navButton("▤   My Outpasses", History));
    side->addWidget(navButton("👤   My Profile", Profile));

    // Warden Navigation
    auto *wardenLabel = new QLabel("WARDEN WORKSPACE");
    wardenLabel->setObjectName("sidebarSectionTitle");
    wardenLabel->setProperty("wardenOnly", true);
    side->addWidget(wardenLabel);

    side->addWidget(navButton("👥   Students Directory", WardenDashboard, 0));
    side->addWidget(navButton("⏳   Pending Approvals", WardenDashboard, 1));
    side->addWidget(navButton("🛡️   Gate Terminal", WardenDashboard, 2));
    side->addWidget(navButton("📋   Outpass Records", WardenDashboard, 3));

    side->addStretch();

    // User Footer Card in Sidebar
    auto *userCard = new QFrame;
    userCard->setObjectName("sidebarUserCard");
    auto *ucLayout = new QVBoxLayout(userCard);
    ucLayout->setContentsMargins(10, 8, 10, 8);
    ucLayout->setSpacing(4);

    auto *uRoleLabel = new QLabel;
    uRoleLabel->setObjectName("brandSub");
    uRoleLabel->setStyleSheet("color: #94a3b8; font-size: 11px;");
    ucLayout->addWidget(uRoleLabel);

    auto *logout = button("⇥  Sign Out", false, "outline-danger");
    logout->setStyleSheet("padding: 7px 12px; font-size: 12px; font-weight: 600;");
    ucLayout->addWidget(logout);
    side->addWidget(userCard);

    connect(logout, &QPushButton::clicked, this, [this] {
        m_studentToken.clear();
        m_wardenToken.clear();
        m_currentStudentId.clear();
        if (m_headerUser) m_headerUser->clear();
        go(Welcome);
    });

    root->addWidget(m_sidebar);

    // ================= Content Area & Header =================
    auto *right = new QWidget;
    auto *rightLayout = new QVBoxLayout(right);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    rightLayout->setSpacing(0);

    m_header = new QFrame;
    m_header->setObjectName("header");
    m_header->setFixedHeight(72);
    auto *head = new QHBoxLayout(m_header);
    head->setContentsMargins(28, 10, 28, 10);
    head->setSpacing(16);

    auto *titlesLayout = new QVBoxLayout;
    titlesLayout->setSpacing(2);
    m_headerTitle = new QLabel;
    m_headerTitle->setObjectName("headerTitle");
    m_headerSubtitle = new QLabel;
    m_headerSubtitle->setObjectName("headerSubtitle");
    titlesLayout->addWidget(m_headerTitle);
    titlesLayout->addWidget(m_headerSubtitle);
    head->addLayout(titlesLayout);

    head->addStretch();

    m_headerClock = new QLabel(QDate::currentDate().toString("ddd, dd MMM yyyy"));
    m_headerClock->setObjectName("headerClock");
    head->addWidget(m_headerClock);

    m_headerRole = new QLabel;
    m_headerRole->setObjectName("roleBadge");
    head->addWidget(m_headerRole);

    m_avatar = new QLabel;
    m_avatar->setObjectName("avatar");
    m_avatar->setFixedSize(40, 40);
    m_avatar->setAlignment(Qt::AlignCenter);
    head->addWidget(m_avatar);

    m_headerUser = new QLabel;
    m_headerUser->setStyleSheet("font-weight: 750; color: #1e293b; font-size: 13px;");
    head->addWidget(m_headerUser);

    rightLayout->addWidget(m_header);
    rightLayout->addWidget(m_pages, 1);
    root->addWidget(right, 1);

    setCentralWidget(m_shell);
}

QPushButton *MainWindow::button(const QString &text, bool primary, const QString &variant) {
    auto *b = new QPushButton(text);
    if (!variant.isEmpty()) {
        b->setProperty("variant", variant);
    } else if (primary) {
        b->setProperty("variant", "primary");
    }
    b->setProperty("primary", primary);
    b->setCursor(Qt::PointingHandCursor);
    return b;
}

QPushButton *MainWindow::navButton(const QString &text, Page page, int wardenTabIndex) {
    auto *b = button(text);
    b->setProperty("nav", true);
    b->setProperty("page", int(page));
    b->setProperty("wardenTabIndex", wardenTabIndex);

    const bool isWardenItem = (page == WardenDashboard);
    b->setProperty("wardenOnly", isWardenItem);
    b->setProperty("studentOnly", !isWardenItem);

    m_navButtons << b;

    connect(b, &QPushButton::clicked, this, [this, page, wardenTabIndex] {
        if (page == WardenDashboard) {
            if (JwtManager::verifyToken(m_wardenToken, "Warden") && m_wardenTabs && wardenTabIndex >= 0) {
                m_wardenTabs->setCurrentIndex(wardenTabIndex);
            }
        }
        go(page);
    });

    return b;
}

QWidget *MainWindow::title(const QString &h, const QString &s) {
    auto *w = new QWidget;
    auto *l = new QVBoxLayout(w);
    l->setContentsMargins(0, 0, 0, 0);
    l->setSpacing(4);
    auto *a = new QLabel(h);
    a->setObjectName("title");
    l->addWidget(a);
    if (!s.isEmpty()) {
        auto *b = new QLabel(s);
        b->setObjectName("subtitle");
        b->setWordWrap(true);
        l->addWidget(b);
    }
    return w;
}

QFrame *MainWindow::metricCard(const QString &value, const QString &label, const QString &icon, const QString &accentColor, QLabel **valueLabelOut) {
    auto *f = createCard("metricCard");
    auto *l = new QVBoxLayout(f);
    l->setContentsMargins(20, 18, 20, 18);
    l->setSpacing(6);

    auto *topRow = new QHBoxLayout;
    auto *iconLabel = new QLabel(icon);
    iconLabel->setStyleSheet(QString("font-size: 22px; color: %1;").arg(accentColor));
    topRow->addWidget(iconLabel);
    topRow->addStretch();

    auto *pill = new QLabel("• Active");
    pill->setStyleSheet("color: #94a3b8; font-size: 11px; font-weight: 600;");
    topRow->addWidget(pill);
    l->addLayout(topRow);

    auto *v = new QLabel(value);
    v->setObjectName("metricValue");
    if (valueLabelOut) *valueLabelOut = v;
    l->addWidget(v);

    auto *n = new QLabel(label);
    n->setObjectName("metricLabel");
    l->addWidget(n);

    return f;
}

void MainWindow::setChrome(bool visible, const QString &heading, const QString &subheading) {
    m_sidebar->setVisible(visible);
    m_header->setVisible(visible);

    if (visible) {
        m_headerTitle->setText(heading);
        m_headerSubtitle->setText(subheading);
    }

    const bool warden = JwtManager::verifyToken(m_wardenToken, "Warden");

    for (auto *nav : m_navButtons) {
        const bool wardenOnly = nav->property("wardenOnly").toBool();
        nav->setVisible(visible && (warden ? wardenOnly : !wardenOnly));
    }

    // Update section titles in sidebar
    for (auto *lbl : m_sidebar->findChildren<QLabel*>()) {
        if (lbl->property("wardenOnly").toBool()) {
            lbl->setVisible(visible && warden);
        } else if (lbl->property("studentOnly").toBool()) {
            lbl->setVisible(visible && !warden);
        }
    }
}

void MainWindow::setActiveNav(Page page, int wardenTabIndex) {
    for (auto *b : m_navButtons) {
        const int p = b->property("page").toInt();
        const int tab = b->property("wardenTabIndex").toInt();

        bool active = (p == int(page));
        if (page == WardenDashboard && tab >= 0) {
            active = (wardenTabIndex == tab);
        }

        b->setProperty("active", active);
        b->style()->unpolish(b);
        b->style()->polish(b);
    }
}

void MainWindow::go(Page page) {
    const bool studentPage = (page == StudentDashboard || page == Apply || page == History || page == Profile);
    if (studentPage && !JwtManager::verifyToken(m_studentToken, "Student")) {
        m_studentToken.clear();
        m_currentStudentId.clear();
        page = Welcome;
    }

    if (page == WardenDashboard && !JwtManager::verifyToken(m_wardenToken, "Warden")) {
        m_wardenToken.clear();
        page = Welcome;
    }

    const bool chrome = (studentPage || page == WardenDashboard);

    QString heading, subheading;
    if (page == WardenDashboard) {
        heading = "Warden Administration Workspace";
        subheading = "Manage hostel outpasses, monitor gate entries, and audit compliance.";
    } else if (page == Apply) {
        heading = "Submit Outpass Request";
        subheading = "Complete the form below to request official hostel exit permission.";
    } else if (page == History) {
        heading = "My Outpass Records";
        subheading = "Track past requests, active passes, and view verified gate codes.";
    } else if (page == Profile) {
        heading = "Student Profile";
        subheading = "Your official hostel registration information and outpass summary.";
    } else if (page == StudentDashboard) {
        heading = "Student Dashboard";
        subheading = "Overview of your current outpass status and quick services.";
    }

    setChrome(chrome, heading, subheading);

    if (chrome) {
        const bool isWarden = (page == WardenDashboard);
        m_headerRole->setText(isWarden ? "🛡️ Warden Administrator" : "🎓 Verified Student");
        m_headerRole->setObjectName(isWarden ? "roleBadgeWarden" : "roleBadge");
        m_headerRole->style()->unpolish(m_headerRole);
        m_headerRole->style()->polish(m_headerRole);

        if (isWarden && m_headerUser) {
            m_headerUser->setText("Hostel Warden");
        }

        // Vector Avatar Image in Header
        const QPixmap avatarPm = loadSvgPixmap(isWarden ? ":/hostelpass/warden_avatar.svg" : ":/hostelpass/student_avatar.svg", 38, 38);
        if (!avatarPm.isNull()) {
            m_avatar->setPixmap(avatarPm);
        }

        m_headerClock->setText(QDate::currentDate().toString("ddd, dd MMM yyyy"));

        int tabIndex = -1;
        if (isWarden && m_wardenTabs) {
            tabIndex = m_wardenTabs->currentIndex();
        }
        setActiveNav(page, tabIndex);
    }

    // Instant, crisp, professional page switch with zero flicker/blinking
    m_pages->setCurrentIndex(page);

    if (page == StudentDashboard) refreshStudent();
    if (page == History) refreshHistory();
    if (page == Profile) refreshProfile();
    if (page == WardenDashboard) refreshWarden();
}

QWidget *MainWindow::makeWelcome() {
    auto *p = new QWidget;
    auto *root = new QVBoxLayout(p);
    root->setContentsMargins(50, 30, 50, 30);
    root->setSpacing(20);

    // Hero Header
    auto *heroBox = new QVBoxLayout;
    heroBox->setSpacing(6);
    heroBox->setAlignment(Qt::AlignCenter);

    auto *logo = new QLabel;
    logo->setPixmap(loadSvgPixmap(":/hostelpass/shield.svg", 68, 68));
    logo->setAlignment(Qt::AlignCenter);
    heroBox->addWidget(logo);

    auto *heroTitle = new QLabel("HostelPass Outpass Portal");
    heroTitle->setStyleSheet("font-size: 28px; font-weight: 850; color: #0f172a;");
    heroTitle->setAlignment(Qt::AlignCenter);
    heroBox->addWidget(heroTitle);

    auto *heroSub = new QLabel("Paperless, Secure & Cryptographically Verified Hostel Gate Management");
    heroSub->setObjectName("subtitle");
    heroSub->setStyleSheet("font-size: 14px; color: #64748b; font-weight: 500;");
    heroSub->setAlignment(Qt::AlignCenter);
    heroBox->addWidget(heroSub);

    // Feature tags
    auto *featureTags = new QHBoxLayout;
    featureTags->setAlignment(Qt::AlignCenter);
    featureTags->setSpacing(14);
    for (const auto &tag : {"🔒 JWT Cryptographic Tokens", "⚡ Instant Warden Approvals", "🛡️ Dual Gate Verification", "📋 Live Audit Logs"}) {
        auto *lbl = new QLabel(tag);
        lbl->setStyleSheet("background: #eff6ff; color: #1d4ed8; border: 1px solid #bfdbfe; border-radius: 12px; padding: 4px 12px; font-weight: 650; font-size: 11px;");
        featureTags->addWidget(lbl);
    }
    heroBox->addLayout(featureTags);
    root->addLayout(heroBox);

    root->addSpacing(6);

    // Portals Row with Rich SVG Illustrations
    auto *portalsRow = new QHBoxLayout;
    portalsRow->setSpacing(24);

    // Student Card with student_portal.svg
    {
        auto *card = createCard("actionCard");
        auto *layout = new QVBoxLayout(card);
        layout->setContentsMargins(26, 22, 26, 22);
        layout->setSpacing(10);

        auto *imgLabel = new QLabel;
        imgLabel->setPixmap(loadSvgPixmap(":/hostelpass/student_portal.svg", 160, 115));
        imgLabel->setAlignment(Qt::AlignCenter);
        layout->addWidget(imgLabel);

        auto *t = new QLabel("Student Portal");
        t->setObjectName("title");
        layout->addWidget(t);

        auto *desc = new QLabel("Apply for hostel leave, receive approved gate codes, and track your check-out/check-in timestamps in real-time.");
        desc->setObjectName("subtitle");
        desc->setWordWrap(true);
        layout->addWidget(desc);

        layout->addStretch();

        auto *loginBtn = button("Sign In as Student", true);
        layout->addWidget(loginBtn);
        connect(loginBtn, &QPushButton::clicked, this, [this] { go(StudentLogin); });

        auto *regBtn = button("Create New Account", false);
        layout->addWidget(regBtn);
        connect(regBtn, &QPushButton::clicked, this, [this] { go(Register); });

        portalsRow->addWidget(card);
    }

    // Warden Card with warden_portal.svg
    {
        auto *card = createCard("actionCard");
        auto *layout = new QVBoxLayout(card);
        layout->setContentsMargins(26, 22, 26, 22);
        layout->setSpacing(10);

        auto *imgLabel = new QLabel;
        imgLabel->setPixmap(loadSvgPixmap(":/hostelpass/warden_portal.svg", 160, 115));
        imgLabel->setAlignment(Qt::AlignCenter);
        layout->addWidget(imgLabel);

        auto *t = new QLabel("Warden Workspace");
        t->setObjectName("title");
        layout->addWidget(t);

        auto *desc = new QLabel("Review pending applications, issue cryptographic verification codes, inspect student records, and verify physical gate exit/entry.");
        desc->setObjectName("subtitle");
        desc->setWordWrap(true);
        layout->addWidget(desc);

        layout->addStretch();

        auto *wardenBtn = button("Sign In as Warden", true);
        layout->addWidget(wardenBtn);
        connect(wardenBtn, &QPushButton::clicked, this, [this] { go(WardenLogin); });

        portalsRow->addWidget(card);
    }

    root->addLayout(portalsRow, 1);
    return p;
}

QWidget *MainWindow::makeRegister() {
    auto *p = new QWidget;
    auto *root = new QVBoxLayout(p);
    root->setContentsMargins(120, 24, 120, 24);
    root->setSpacing(14);

    auto *backBtn = button("← Back to Welcome", false);
    backBtn->setFixedWidth(150);
    connect(backBtn, &QPushButton::clicked, this, [this] { go(Welcome); });
    root->addWidget(backBtn);

    root->addWidget(title("Student Registration", "Create your official hostel account. All information is securely stored."));

    auto *card = createCard("authCard");
    auto *cLayout = new QVBoxLayout(card);
    cLayout->setContentsMargins(32, 26, 32, 26);
    cLayout->setSpacing(14);

    auto *form = new QFormLayout;
    form->setSpacing(12);
    form->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);

    m_regId = new QLineEdit;
    m_regId->setPlaceholderText("e.g. S206");
    m_regName = new QLineEdit;
    m_regName->setPlaceholderText("Official Full Name");
    m_regBranch = new QLineEdit;
    m_regBranch->setPlaceholderText("e.g. Computer Science");
    m_regYear = new QSpinBox;
    m_regYear->setRange(1, 4);
    m_regYear->setValue(2);
    m_regRoom = new QLineEdit;
    m_regRoom->setPlaceholderText("e.g. B-204");
    m_regPhone = new QLineEdit;
    m_regPhone->setPlaceholderText("10-digit mobile number");
    m_regUsername = new QLineEdit;
    m_regUsername->setPlaceholderText("Preferred username");
    m_regPassword = new QLineEdit;
    m_regPassword->setEchoMode(QLineEdit::Password);
    m_regPassword->setPlaceholderText("Secure password");

    form->addRow("Student ID *", m_regId);
    form->addRow("Full Name *", m_regName);
    form->addRow("Department / Branch *", m_regBranch);
    form->addRow("Academic Year *", m_regYear);
    form->addRow("Hostel Room No. *", m_regRoom);
    form->addRow("Phone Number *", m_regPhone);
    form->addRow("Account Username *", m_regUsername);
    form->addRow("Account Password *", m_regPassword);

    cLayout->addLayout(form);

    auto *actions = new QHBoxLayout;
    actions->addStretch();
    auto *cancel = button("Cancel", false);
    auto *save = button("Complete Registration", true);
    actions->addWidget(cancel);
    actions->addWidget(save);
    cLayout->addLayout(actions);

    root->addWidget(card);
    root->addStretch();

    connect(cancel, &QPushButton::clicked, this, [this] { go(Welcome); });
    connect(save, &QPushButton::clicked, this, &MainWindow::registerStudent);

    return p;
}

QWidget *MainWindow::makeStudentLogin() {
    auto *p = new QWidget;
    auto *root = new QVBoxLayout(p);
    root->setContentsMargins(260, 45, 260, 45);
    root->setSpacing(14);

    auto *backBtn = button("← Back to Welcome", false);
    backBtn->setFixedWidth(150);
    connect(backBtn, &QPushButton::clicked, this, [this] { go(Welcome); });
    root->addWidget(backBtn);

    auto *card = createCard("authCard");
    auto *cLayout = new QVBoxLayout(card);
    cLayout->setContentsMargins(36, 28, 36, 28);
    cLayout->setSpacing(14);

    auto *avatarIcon = new QLabel;
    avatarIcon->setPixmap(loadSvgPixmap(":/hostelpass/student_avatar.svg", 56, 56));
    cLayout->addWidget(avatarIcon);

    auto *t = new QLabel("Student Sign In");
    t->setObjectName("title");
    cLayout->addWidget(t);

    auto *sub = new QLabel("Enter your Student ID or username and password to continue.");
    sub->setObjectName("subtitle");
    cLayout->addWidget(sub);

    cLayout->addSpacing(6);

    m_studentLoginUser = new QLineEdit;
    m_studentLoginUser->setPlaceholderText("Username or Student ID (e.g. ishaan or S301)");
    m_studentLoginPassword = new QLineEdit;
    m_studentLoginPassword->setPlaceholderText("Password");
    m_studentLoginPassword->setEchoMode(QLineEdit::Password);

    auto *showPass = new QCheckBox("Show password characters");
    connect(showPass, &QCheckBox::toggled, this, [this](bool checked) {
        m_studentLoginPassword->setEchoMode(checked ? QLineEdit::Normal : QLineEdit::Password);
    });

    cLayout->addWidget(new QLabel("<b>Username / Student ID</b>"));
    cLayout->addWidget(m_studentLoginUser);
    cLayout->addWidget(new QLabel("<b>Password</b>"));
    cLayout->addWidget(m_studentLoginPassword);
    cLayout->addWidget(showPass);

    cLayout->addSpacing(10);

    auto *btnRow = new QHBoxLayout;
    auto *regLink = button("Register", false);
    auto *loginBtn = button("Sign In to Portal", true);
    btnRow->addWidget(regLink);
    btnRow->addStretch();
    btnRow->addWidget(loginBtn);
    cLayout->addLayout(btnRow);

    root->addWidget(card);
    root->addStretch();

    connect(regLink, &QPushButton::clicked, this, [this] { go(Register); });
    connect(loginBtn, &QPushButton::clicked, this, &MainWindow::loginStudent);

    return p;
}

QWidget *MainWindow::makeStudentDashboard() {
    auto *p = new QWidget;
    auto *root = new QVBoxLayout(p);
    root->setContentsMargins(32, 22, 32, 22);
    root->setSpacing(18);

    // Banner Greeting Card
    auto *banner = createCard("bannerCard");
    auto *bLayout = new QHBoxLayout(banner);
    bLayout->setContentsMargins(24, 18, 24, 18);
    bLayout->setSpacing(16);

    auto *bText = new QVBoxLayout;
    bText->setSpacing(4);
    m_studentWelcome = new QLabel("Welcome back!");
    m_studentWelcome->setStyleSheet("font-size: 22px; font-weight: 850; color: #ffffff;");
    bText->addWidget(m_studentWelcome);

    m_profile = new QLabel;
    m_profile->setStyleSheet("color: #94a3b8; font-size: 13px; font-weight: 500;");
    bText->addWidget(m_profile);
    bLayout->addLayout(bText, 1);

    auto *shieldMini = new QLabel;
    shieldMini->setPixmap(loadSvgPixmap(":/hostelpass/shield.svg", 48, 48));
    bLayout->addWidget(shieldMini);
    root->addWidget(banner);

    // Dynamic Live Outpass Status Banner
    m_studentActiveBannerCard = createCard("alertNoticeCard");
    auto *abLayout = new QHBoxLayout(m_studentActiveBannerCard);
    abLayout->setContentsMargins(18, 14, 18, 14);
    m_studentActivePassBanner = new QLabel("Checking outpass status...");
    m_studentActivePassBanner->setStyleSheet("font-size: 13px; font-weight: 650; color: #1e3a8a;");
    m_studentActivePassBanner->setWordWrap(true);
    abLayout->addWidget(m_studentActivePassBanner);
    root->addWidget(m_studentActiveBannerCard);

    // 4 Dynamic Metric Cards
    auto *metrics = new QHBoxLayout;
    metrics->setSpacing(14);
    metrics->addWidget(metricCard("0", "Total Applications", "📋", "#2563eb", &m_studentMetricTotal));
    metrics->addWidget(metricCard("0", "Approved Passes", "✓", "#10b981", &m_studentMetricApproved));
    metrics->addWidget(metricCard("0", "Pending Review", "⏳", "#f59e0b", &m_studentMetricPending));
    metrics->addWidget(metricCard("0", "Completed / Returned", "🏠", "#64748b", &m_studentMetricCompleted));
    root->addLayout(metrics);

    // Quick Action Hub
    auto *sectionLbl = new QLabel("QUICK SERVICES");
    sectionLbl->setObjectName("sectionTitle");
    root->addWidget(sectionLbl);

    auto *actions = new QHBoxLayout;
    actions->setSpacing(16);

    // Action 1: Apply
    {
        auto *c = createCard("actionCard");
        auto *l = new QVBoxLayout(c);
        l->setContentsMargins(22, 18, 22, 18);
        l->setSpacing(8);
        auto *icon = new QLabel("＋");
        icon->setStyleSheet("font-size: 26px; color: #2563eb; font-weight: bold;");
        l->addWidget(icon);
        l->addWidget(title("Apply for Outpass", "Submit an official leave request for warden approval."));
        l->addStretch();
        auto *b = button("Apply Now", true);
        connect(b, &QPushButton::clicked, this, [this] { go(Apply); });
        l->addWidget(b);
        actions->addWidget(c);
    }

    // Action 2: History
    {
        auto *c = createCard("actionCard");
        auto *l = new QVBoxLayout(c);
        l->setContentsMargins(22, 18, 22, 18);
        l->setSpacing(8);
        auto *icon = new QLabel("▤");
        icon->setStyleSheet("font-size: 26px; color: #10b981; font-weight: bold;");
        l->addWidget(icon);
        l->addWidget(title("My Outpasses", "View full outpass history, gate codes & timestamps."));
        l->addStretch();
        auto *b = button("View Records", false);
        connect(b, &QPushButton::clicked, this, [this] { go(History); });
        l->addWidget(b);
        actions->addWidget(c);
    }

    // Action 3: Profile
    {
        auto *c = createCard("actionCard");
        auto *l = new QVBoxLayout(c);
        l->setContentsMargins(22, 18, 22, 18);
        l->setSpacing(8);
        auto *icon = new QLabel("👤");
        icon->setStyleSheet("font-size: 26px; color: #6366f1; font-weight: bold;");
        l->addWidget(icon);
        l->addWidget(title("Student Profile", "Check your registered hostel room, branch & records."));
        l->addStretch();
        auto *b = button("Open Profile", false);
        connect(b, &QPushButton::clicked, this, &MainWindow::showProfile);
        l->addWidget(b);
        actions->addWidget(c);
    }

    root->addLayout(actions, 1);
    return p;
}

QWidget *MainWindow::makeApply() {
    auto *p = new QWidget;
    auto *root = new QVBoxLayout(p);
    root->setContentsMargins(140, 20, 140, 20);
    root->setSpacing(14);

    root->addWidget(title("Apply for an Outpass", "Requests are automatically forwarded to the warden for verification."));

    // Info card
    auto *infoCard = createCard("alertNoticeCard");
    auto *iLayout = new QHBoxLayout(infoCard);
    iLayout->setContentsMargins(16, 12, 16, 12);
    auto *infoText = new QLabel("📌 <b>Notice:</b> Once approved, you will receive a 6-character cryptographic Gate Code. Present this code at the hostel exit gate.");
    infoText->setStyleSheet("color: #1e40af; font-size: 12px;");
    iLayout->addWidget(infoText);
    root->addWidget(infoCard);

    auto *card = createCard("card");
    auto *f = new QFormLayout(card);
    f->setContentsMargins(32, 26, 32, 26);
    f->setSpacing(16);
    f->setLabelAlignment(Qt::AlignRight | Qt::AlignVCenter);

    m_date = new QDateEdit(QDate::currentDate());
    m_date->setCalendarPopup(true);
    m_date->setMinimumDate(QDate::currentDate());

    m_category = new QComboBox;
    m_category->addItems({"Personal", "Medical", "College Work", "Home Visit", "Emergency"});

    m_reason = new QTextEdit;
    m_reason->setPlaceholderText("Explain destination, purpose, or guardian permission details...");
    m_reason->setFixedHeight(90);

    m_leaving = new QTimeEdit(QTime(9, 0));
    m_return = new QTimeEdit(QTime(18, 0));
    m_leaving->setDisplayFormat("hh:mm AP");
    m_return->setDisplayFormat("hh:mm AP");

    f->addRow("Outpass Date *", m_date);
    f->addRow("Reason Category *", m_category);
    f->addRow("Detailed Reason *", m_reason);
    f->addRow("Departure Time *", m_leaving);
    f->addRow("Expected Return *", m_return);

    auto *actions = new QHBoxLayout;
    auto *cancel = button("Cancel", false);
    auto *submit = button("Submit Outpass Application", true);
    actions->addWidget(cancel);
    actions->addStretch();
    actions->addWidget(submit);
    f->addRow(actions);

    root->addWidget(card);
    root->addStretch();

    connect(cancel, &QPushButton::clicked, this, [this] { go(StudentDashboard); });
    connect(submit, &QPushButton::clicked, this, &MainWindow::submitOutpass);

    return p;
}

QWidget *MainWindow::makeHistory() {
    auto *p = new QWidget;
    auto *root = new QVBoxLayout(p);
    root->setContentsMargins(32, 18, 32, 18);
    root->setSpacing(14);

    // Top Header with Live Search
    auto *topRow = new QHBoxLayout;
    topRow->addWidget(title("My Outpass Records", "Audit log of all your previous and active gate passes."));
    topRow->addStretch();

    m_historySearch = new QLineEdit;
    m_historySearch->setPlaceholderText("🔍 Search by ID, reason, or status...");
    m_historySearch->setFixedWidth(280);
    topRow->addWidget(m_historySearch);
    root->addLayout(topRow);

    m_historyTable = createStyledTable({
        "Outpass ID", "Date", "Category", "Reason", "Departure",
        "Expected Return", "Status", "Gate Code", "Check-Out", "Return Result"
    }, 3);
    m_historyTable->setItemDelegateForColumn(6, new BadgeDelegate(m_historyTable));
    m_historyTable->setItemDelegateForColumn(7, new BadgeDelegate(m_historyTable));
    m_historyTable->setSelectionMode(QAbstractItemView::NoSelection);
    root->addWidget(m_historyTable, 1);

    connect(m_historySearch, &QLineEdit::textChanged, this, [this](const QString &query) {
        refreshHistory(query);
    });

    return p;
}

QWidget *MainWindow::makeProfile() {
    auto *p = new QWidget;
    auto *root = new QVBoxLayout(p);
    root->setContentsMargins(32, 18, 32, 18);
    root->setSpacing(16);

    root->addWidget(title("Student Profile", "Official hostel registration records and outpass activity history."));

    // Profile Card with SVG Vector Avatar
    auto *profileCard = createCard("card");
    auto *pl = new QHBoxLayout(profileCard);
    pl->setContentsMargins(28, 22, 28, 22);
    pl->setSpacing(24);

    m_profileAvatarLabel = new QLabel;
    m_profileAvatarLabel->setPixmap(loadSvgPixmap(":/hostelpass/student_avatar.svg", 72, 72));
    pl->addWidget(m_profileAvatarLabel);

    auto *details = new QVBoxLayout;
    details->setSpacing(5);
    m_profileName = new QLabel;
    m_profileName->setObjectName("title");
    details->addWidget(m_profileName);

    m_profileDetails = new QLabel;
    m_profileDetails->setObjectName("subtitle");
    m_profileDetails->setWordWrap(true);
    details->addWidget(m_profileDetails);
    pl->addLayout(details, 1);

    root->addWidget(profileCard);

    root->addWidget(title("Complete Outpass Activity Log", "Every gate pass request, approval, and verification timestamp."));

    m_profileHistory = createStyledTable({
        "Outpass ID", "Date", "Category", "Reason", "Status",
        "Gate Code", "Check-Out", "Check-In", "Return Result"
    }, 3);
    m_profileHistory->setItemDelegateForColumn(4, new BadgeDelegate(m_profileHistory));
    m_profileHistory->setItemDelegateForColumn(5, new BadgeDelegate(m_profileHistory));
    m_profileHistory->setSelectionMode(QAbstractItemView::NoSelection);
    root->addWidget(m_profileHistory, 1);

    return p;
}

QWidget *MainWindow::makeWardenLogin() {
    auto *p = new QWidget;
    auto *root = new QVBoxLayout(p);
    root->setContentsMargins(260, 45, 260, 45);
    root->setSpacing(14);

    auto *backBtn = button("← Back to Welcome", false);
    backBtn->setFixedWidth(150);
    connect(backBtn, &QPushButton::clicked, this, [this] { go(Welcome); });
    root->addWidget(backBtn);

    auto *card = createCard("authCard");
    auto *cLayout = new QVBoxLayout(card);
    cLayout->setContentsMargins(36, 28, 36, 28);
    cLayout->setSpacing(14);

    auto *avatarIcon = new QLabel;
    avatarIcon->setPixmap(loadSvgPixmap(":/hostelpass/warden_avatar.svg", 56, 56));
    cLayout->addWidget(avatarIcon);

    auto *t = new QLabel("Warden Sign In");
    t->setObjectName("title");
    cLayout->addWidget(t);

    auto *sub = new QLabel("Enter administrative credentials to access warden controls.");
    sub->setObjectName("subtitle");
    cLayout->addWidget(sub);

    cLayout->addSpacing(6);

    m_wardenUser = new QLineEdit;
    m_wardenUser->setPlaceholderText("Warden Username (e.g. warden)");
    m_wardenPassword = new QLineEdit;
    m_wardenPassword->setPlaceholderText("Password");
    m_wardenPassword->setEchoMode(QLineEdit::Password);

    auto *showPass = new QCheckBox("Show password characters");
    connect(showPass, &QCheckBox::toggled, this, [this](bool checked) {
        m_wardenPassword->setEchoMode(checked ? QLineEdit::Normal : QLineEdit::Password);
    });

    cLayout->addWidget(new QLabel("<b>Warden Username</b>"));
    cLayout->addWidget(m_wardenUser);
    cLayout->addWidget(new QLabel("<b>Password</b>"));
    cLayout->addWidget(m_wardenPassword);
    cLayout->addWidget(showPass);

    // Quick demo autofill button
    auto *demoBtn = button("⚡ Auto-fill Warden Credentials (warden / warden123)", false);
    demoBtn->setStyleSheet("background: #f8fafc; color: #059669; border: 1px dashed #6ee7b7; padding: 6px; font-size: 12px;");
    connect(demoBtn, &QPushButton::clicked, this, [this] {
        m_wardenUser->setText("warden");
        m_wardenPassword->setText("warden123");
    });
    cLayout->addWidget(demoBtn);

    cLayout->addSpacing(6);

    auto *btnRow = new QHBoxLayout;
    auto *back = button("Cancel", false);
    auto *loginBtn = button("Sign In to Workspace", true);
    btnRow->addWidget(back);
    btnRow->addStretch();
    btnRow->addWidget(loginBtn);
    cLayout->addLayout(btnRow);

    root->addWidget(card);
    root->addStretch();

    connect(back, &QPushButton::clicked, this, [this] { go(Welcome); });
    connect(loginBtn, &QPushButton::clicked, this, &MainWindow::loginWarden);

    return p;
}

QWidget *MainWindow::makeWardenDashboard() {
    auto *p = new QWidget;
    auto *root = new QVBoxLayout(p);
    root->setContentsMargins(30, 18, 30, 18);
    root->setSpacing(16);

    // 4 Real-time Metric Cards
    auto *metrics = new QHBoxLayout;
    metrics->setSpacing(14);
    metrics->addWidget(metricCard("0", "Registered Students", "👥", "#2563eb", &m_wardenMetricStudents));
    metrics->addWidget(metricCard("0", "Pending Approvals", "⏳", "#f59e0b", &m_wardenMetricPending));
    metrics->addWidget(metricCard("0", "Currently Checked Out", "🚶", "#0284c7", &m_wardenMetricActive));
    metrics->addWidget(metricCard("0", "Late Returns / Alerts", "⚠️", "#ef4444", &m_wardenMetricLate));
    root->addLayout(metrics);

    // Warden Modular Tabs
    m_wardenTabs = new QTabWidget;

    // Tab 1: Students Directory
    {
        auto *tabWidget = new QWidget;
        auto *layout = new QVBoxLayout(tabWidget);
        layout->setContentsMargins(16, 16, 16, 16);
        layout->setSpacing(12);

        auto *searchRow = new QHBoxLayout;
        searchRow->addWidget(title("Student Directory", "All registered hostel residents and contact details."));
        searchRow->addStretch();
        m_studentSearch = new QLineEdit;
        m_studentSearch->setPlaceholderText("🔍 Search students by ID, Name, Room, Branch...");
        m_studentSearch->setFixedWidth(300);
        searchRow->addWidget(m_studentSearch);
        layout->addLayout(searchRow);

        m_studentsTable = createStyledTable({"Student ID", "Full Name", "Branch", "Year", "Room", "Phone", "Username"}, 1);
        layout->addWidget(m_studentsTable);
        m_wardenTabs->addTab(tabWidget, "👥 Students Directory");

        connect(m_studentSearch, &QLineEdit::textChanged, this, [this](const QString &query) {
            refreshWarden(query, m_allSearch ? m_allSearch->text() : "", m_allStatusFilter ? m_allStatusFilter->currentText() : "All");
        });
    }

    // Tab 2: Pending Requests
    {
        auto *tabWidget = new QWidget;
        auto *layout = new QVBoxLayout(tabWidget);
        layout->setContentsMargins(16, 16, 16, 16);
        layout->setSpacing(12);

        m_pendingTable = createStyledTable({"Outpass ID", "Student ID", "Student Name", "Date", "Category", "Reason", "Departure", "Expected Return"}, 5);
        layout->addWidget(m_pendingTable);

        auto *actions = new QHBoxLayout;
        auto *reject = button("✕ Reject Selected Request", false, "danger");
        auto *approve = button("✓ Approve Selected (Generate Gate Code)", true, "success");
        actions->addStretch();
        actions->addWidget(reject);
        actions->addWidget(approve);
        layout->addLayout(actions);

        connect(approve, &QPushButton::clicked, this, [this] { processRequest("Approved"); });
        connect(reject, &QPushButton::clicked, this, [this] { processRequest("Rejected"); });

        m_wardenTabs->addTab(tabWidget, "⏳ Pending Requests");
    }

    // Tab 3: Gate Verification Terminal
    {
        auto *tabWidget = new QWidget;
        auto *outerLayout = new QVBoxLayout(tabWidget);
        outerLayout->setContentsMargins(0, 0, 0, 0);

        auto *scroll = new QScrollArea;
        scroll->setWidgetResizable(true);
        scroll->setFrameShape(QFrame::NoFrame);
        scroll->setStyleSheet("QScrollArea { background: transparent; border: none; }");

        auto *inner = new QWidget;
        inner->setStyleSheet("background: transparent;");
        auto *layout = new QVBoxLayout(inner);
        layout->setContentsMargins(20, 14, 20, 14);
        layout->setSpacing(12);

        layout->addWidget(title("Gate Security Verification", "Verify student departures and arrivals in real time."));

        auto *scannerCard = createCard("card");
        auto *scLayout = new QVBoxLayout(scannerCard);
        scLayout->setContentsMargins(26, 18, 26, 18);
        scLayout->setSpacing(10);

        auto *terminalDesc = new QLabel("Enter the student's 6-character Gate Verification Code to record departure or return.");
        terminalDesc->setObjectName("subtitle");
        terminalDesc->setAlignment(Qt::AlignCenter);
        terminalDesc->setWordWrap(true);
        scLayout->addWidget(terminalDesc);

        m_gateCode = new QLineEdit;
        m_gateCode->setObjectName("gateCodeInput");
        m_gateCode->setPlaceholderText("Enter Gate Code (e.g. GV-4P9X2M)");
        m_gateCode->setClearButtonEnabled(true);
        scLayout->addWidget(m_gateCode);

        auto *verifyBtn = button("Verify Gate Code", true);
        verifyBtn->setObjectName("verifyGateBtn");
        scLayout->addWidget(verifyBtn);

        connect(verifyBtn, &QPushButton::clicked, this, &MainWindow::verifyGateCode);

        // Verification Protocol Instructions
        auto *infoBox = new QFrame;
        infoBox->setObjectName("protocolInfoBox");
        infoBox->setStyleSheet("QFrame#protocolInfoBox { background-color: #f8fafc; border: 1px solid #cbd5e1; border-radius: 10px; }");
        auto *ibLayout = new QVBoxLayout(infoBox);
        ibLayout->setContentsMargins(16, 12, 16, 12);
        ibLayout->setSpacing(6);

        auto *protoTitle = new QLabel("Gate Pass Verification Protocol:");
        protoTitle->setStyleSheet("color: #0f172a; font-weight: 750; font-size: 13px; background: transparent; border: none;");
        ibLayout->addWidget(protoTitle);

        auto *step1 = new QLabel("<b>1. First Entry:</b> Records departure (Check-Out) timestamp and activates outpass status.");
        step1->setWordWrap(true);
        step1->setStyleSheet("color: #334155; font-size: 12.5px; background: transparent; border: none;");
        ibLayout->addWidget(step1);

        auto *step2 = new QLabel("<b>2. Second Entry:</b> Records student return (Check-In) and automatically checks for on-time or late return against expected return.");
        step2->setWordWrap(true);
        step2->setStyleSheet("color: #334155; font-size: 12.5px; background: transparent; border: none;");
        ibLayout->addWidget(step2);

        scLayout->addWidget(infoBox);

        layout->addWidget(scannerCard);

        // Quick Active Codes List for easy testing
        m_gateApprovedCodesList = new QLabel;
        m_gateApprovedCodesList->setStyleSheet("color: #334155; font-size: 12.5px; background: #f8fafc; border: 1px solid #e2e8f0; border-radius: 8px; padding: 10px 14px;");
        m_gateApprovedCodesList->setWordWrap(true);
        layout->addWidget(m_gateApprovedCodesList);

        layout->addStretch();

        scroll->setWidget(inner);
        outerLayout->addWidget(scroll);
        m_wardenTabs->addTab(tabWidget, "🛡️ Gate Verification");
    }

    // Tab 4: All Request Records
    {
        auto *tabWidget = new QWidget;
        auto *layout = new QVBoxLayout(tabWidget);
        layout->setContentsMargins(16, 16, 16, 16);
        layout->setSpacing(12);

        auto *filterRow = new QHBoxLayout;
        filterRow->addWidget(title("Complete Outpass Records", "Audit trail of all applications, gate passes, and returns."));
        filterRow->addStretch();

        m_allStatusFilter = new QComboBox;
        m_allStatusFilter->addItems({"All Statuses", "Pending", "Approved", "Out", "Returned", "Late", "Rejected"});
        filterRow->addWidget(m_allStatusFilter);

        m_allSearch = new QLineEdit;
        m_allSearch->setPlaceholderText("🔍 Search by ID, Student, Reason...");
        m_allSearch->setFixedWidth(260);
        filterRow->addWidget(m_allSearch);
        layout->addLayout(filterRow);

        m_allTable = createStyledTable({
            "Outpass ID", "Student ID", "Date", "Category", "Reason", "Departure",
            "Return", "Status", "Gate Code", "Check-Out", "Check-In", "Return Result"
        }, 4);
        m_allTable->setItemDelegateForColumn(7, new BadgeDelegate(m_allTable));
        m_allTable->setItemDelegateForColumn(8, new BadgeDelegate(m_allTable));
        layout->addWidget(m_allTable);

        auto refreshRecords = [this] {
            refreshWarden(
                m_studentSearch ? m_studentSearch->text() : "",
                m_allSearch ? m_allSearch->text() : "",
                m_allStatusFilter ? m_allStatusFilter->currentText() : "All Statuses"
            );
        };

        connect(m_allSearch, &QLineEdit::textChanged, this, refreshRecords);
        connect(m_allStatusFilter, &QComboBox::currentTextChanged, this, refreshRecords);

        m_wardenTabs->addTab(tabWidget, "📋 All Outpass Records");
    }

    root->addWidget(m_wardenTabs, 1);

    // Keep active sidebar nav in sync when tabs change and keep tables scrolled to 0
    connect(m_wardenTabs, &QTabWidget::currentChanged, this, [this](int index) {
        setActiveNav(WardenDashboard, index);
        if (m_studentsTable) m_studentsTable->horizontalScrollBar()->setValue(0);
        if (m_pendingTable) m_pendingTable->horizontalScrollBar()->setValue(0);
        if (m_allTable) m_allTable->horizontalScrollBar()->setValue(0);
    });

    return p;
}

void MainWindow::registerStudent() {
    QStringList required = {
        m_regId->text(), m_regName->text(), m_regBranch->text(),
        m_regRoom->text(), m_regPhone->text(), m_regUsername->text(), m_regPassword->text()
    };

    for (const auto &s : required) {
        if (s.trimmed().isEmpty()) {
            QMessageBox::warning(this, "Complete Profile", "Please complete all fields before creating your account.");
            return;
        }
    }

    QString err;
    Student student(
        m_regId->text().trimmed().toUpper(),
        m_regName->text().trimmed(),
        m_regBranch->text().trimmed(),
        m_regYear->value(),
        m_regRoom->text().trimmed(),
        m_regPhone->text().trimmed(),
        m_regUsername->text().trimmed(),
        m_regPassword->text()
    );

    if (!m_data.addStudent(student, err)) {
        QMessageBox::warning(this, "Registration Error", err);
        return;
    }

    m_data.load();

    m_regId->clear();
    m_regName->clear();
    m_regBranch->clear();
    m_regRoom->clear();
    m_regPhone->clear();
    m_regUsername->clear();
    m_regPassword->clear();
    m_regYear->setValue(2);

    QMessageBox::information(this, "Account Created", "Your student account has been created successfully. You may now sign in.");
    go(StudentLogin);
}

void MainWindow::loginStudent() {
    m_data.load();
    const Student *s = m_data.authenticateStudent(m_studentLoginUser->text().trimmed(), m_studentLoginPassword->text());
    if (!s) {
        QMessageBox::warning(this, "Sign In Failed", "The Student ID/username or password entered is incorrect.");
        return;
    }

    m_currentStudentId = s->id();
    m_studentToken = JwtManager::createToken(s->id(), "Student");
    m_studentLoginPassword->clear();
    go(StudentDashboard);
}

void MainWindow::refreshStudent() {
    m_data.load();
    const Student *s = m_data.studentById(m_currentStudentId);
    if (!s) return;

    m_studentWelcome->setText("Welcome back, " + s->name() + "!");
    m_profile->setText(QString("Student ID: %1   •   %2 (Year %3)   •   Room %4   •   📞 %5")
                       .arg(s->id(), s->branch()).arg(s->year()).arg(s->room(), s->phone()));
    m_headerUser->setText(s->name());

    // Update dynamic metric counters & active status banner
    auto records = m_data.outpassesFor(m_currentStudentId);
    int total = records.size();
    int approved = 0, pending = 0, completed = 0;
    QString activeStatusMessage;

    for (const auto &o : records) {
        const QString st = getOutpassStatusLabel(o);
        if (st == "PENDING") {
            pending++;
            if (activeStatusMessage.isEmpty()) {
                activeStatusMessage = QString("⏳ <b>Pending Review:</b> You have an outpass application submitted on %1 pending warden decision.")
                                      .arg(o.date().toString("dd MMM yyyy"));
            }
        } else if (st == "APPROVED") {
            approved++;
            activeStatusMessage = QString("🟢 <b>Approved Pass Ready:</b> Gate Verification Code: <b style='color:#1d4ed8; font-family:monospace; font-size:14px;'>%1</b> (Valid for %2, Departure: %3).")
                                  .arg(o.verificationCode(), o.date().toString("dd MMM yyyy"), o.leavingTime().toString("hh:mm AP"));
        } else if (st == "OUT") {
            approved++;
            activeStatusMessage = QString("🚶 <b>Currently Checked Out:</b> Departure was recorded at %1. Expected return by: %2. Please present code <b style='font-family:monospace;'>%3</b> upon return.")
                                  .arg(o.checkOutTime(), o.returnTime().toString("hh:mm AP"), o.verificationCode());
        } else if (st == "RETURNED" || st.contains("LATE")) {
            completed++;
        }
    }

    if (activeStatusMessage.isEmpty()) {
        activeStatusMessage = "✨ <b>All Clear:</b> No active outpass pending. You are currently registered inside the hostel.";
    }

    if (m_studentActivePassBanner) m_studentActivePassBanner->setText(activeStatusMessage);
    if (m_studentMetricTotal) m_studentMetricTotal->setText(QString::number(total));
    if (m_studentMetricApproved) m_studentMetricApproved->setText(QString::number(approved));
    if (m_studentMetricPending) m_studentMetricPending->setText(QString::number(pending));
    if (m_studentMetricCompleted) m_studentMetricCompleted->setText(QString::number(completed));
}

void MainWindow::showProfile() {
    go(Profile);
}

void MainWindow::submitOutpass() {
    QString subject;
    if (!JwtManager::verifyToken(m_studentToken, "Student", &subject) || subject.compare(m_currentStudentId, Qt::CaseInsensitive) != 0) {
        QMessageBox::warning(this, "Session Expired", "Your authentication session has expired. Please sign in again.");
        go(Welcome);
        return;
    }

    if (m_return->time() <= m_leaving->time()) {
        QMessageBox::warning(this, "Check Expected Return Time", "Expected return time must be later than departure time (e.g. Departure: 09:00 AM, Return: 06:00 PM).");
        return;
    }

    if (m_reason->toPlainText().trimmed().isEmpty()) {
        QMessageBox::warning(this, "Reason Required", "Please provide a reason or destination for your outpass.");
        return;
    }

    if (QMessageBox::question(this, "Confirm Submission", "Submit this outpass request for warden review?") != QMessageBox::Yes) {
        return;
    }

    QString err;
    if (!m_data.createOutpass(m_currentStudentId, m_date->date(), m_category->currentText(),
                              m_reason->toPlainText().trimmed(), m_leaving->time(), m_return->time(), err)) {
        QMessageBox::warning(this, "Application Error", err);
        return;
    }

    // Clear and reset form fields
    m_reason->clear();
    m_date->setDate(QDate::currentDate());
    m_category->setCurrentIndex(0);
    m_leaving->setTime(QTime(9, 0));
    m_return->setTime(QTime(18, 0));

    // Instantly reload and refresh data across the session
    m_data.load();
    if (m_historySearch) m_historySearch->clear();
    refreshStudent();
    refreshHistory();

    QMessageBox::information(this, "Application Submitted",
                             "Your outpass application has been submitted successfully.\n\nYou can track the warden's review in the 'My Outpasses' tab.");
    go(History);
}

void MainWindow::refreshHistory(const QString &filterText) {
    m_data.load();
    auto records = m_data.outpassesFor(m_currentStudentId);
    const QString query = filterText.trimmed().toLower();

    m_historyTable->setRowCount(0);
    int rowIdx = 0;

    for (const auto &o : records) {
        const QString status = getOutpassStatusLabel(o);

        if (!query.isEmpty()) {
            const QString searchable = (o.id() + " " + o.category() + " " + o.reason() + " " + status + " " + o.verificationCode()).toLower();
            if (!searchable.contains(query)) continue;
        }

        m_historyTable->insertRow(rowIdx);
        m_historyTable->setItem(rowIdx, 0, makeTableItem(o.id(), Qt::AlignCenter));
        m_historyTable->setItem(rowIdx, 1, makeTableItem(o.date().toString("dd MMM yyyy"), Qt::AlignCenter));
        m_historyTable->setItem(rowIdx, 2, makeTableItem(o.category(), Qt::AlignCenter));
        m_historyTable->setItem(rowIdx, 3, makeTableItem(o.reason(), Qt::AlignLeft | Qt::AlignVCenter));
        m_historyTable->setItem(rowIdx, 4, makeTableItem(o.leavingTime().toString("hh:mm AP"), Qt::AlignCenter));
        m_historyTable->setItem(rowIdx, 5, makeTableItem(o.returnTime().toString("hh:mm AP"), Qt::AlignCenter));
        m_historyTable->setItem(rowIdx, 6, makeTableItem(status, Qt::AlignCenter));
        m_historyTable->setItem(rowIdx, 7, makeTableItem(o.verificationCode(), Qt::AlignCenter));
        m_historyTable->setItem(rowIdx, 8, makeTableItem(formatDateTime(o.checkOutTime()), Qt::AlignCenter));
        m_historyTable->setItem(rowIdx, 9, makeTableItem(o.returnResult().isEmpty() ? "—" : o.returnResult(), Qt::AlignCenter));

        rowIdx++;
    }
    formatTableColumns(m_historyTable, 3);
}

void MainWindow::refreshProfile() {
    m_data.load();
    const Student *s = m_data.studentById(m_currentStudentId);
    if (!s) return;

    m_profileName->setText(s->name());
    m_profileDetails->setText(
        QString("Student ID: <b>%1</b> &nbsp;•&nbsp; %2 (Year %3) &nbsp;•&nbsp; Room: <b>%4</b><br>"
                "Phone: <b>%5</b> &nbsp;•&nbsp; Account: <b>@%6</b>")
        .arg(s->id(), s->branch()).arg(s->year()).arg(s->room(), s->phone(), s->username())
    );

    const auto records = m_data.outpassesFor(m_currentStudentId);
    m_profileHistory->setRowCount(0);
    int rowIdx = 0;

    for (const auto &o : records) {
        const QString status = getOutpassStatusLabel(o);

        m_profileHistory->insertRow(rowIdx);
        m_profileHistory->setItem(rowIdx, 0, makeTableItem(o.id(), Qt::AlignCenter));
        m_profileHistory->setItem(rowIdx, 1, makeTableItem(o.date().toString("dd MMM yyyy"), Qt::AlignCenter));
        m_profileHistory->setItem(rowIdx, 2, makeTableItem(o.category(), Qt::AlignCenter));
        m_profileHistory->setItem(rowIdx, 3, makeTableItem(o.reason(), Qt::AlignLeft | Qt::AlignVCenter));
        m_profileHistory->setItem(rowIdx, 4, makeTableItem(status, Qt::AlignCenter));
        m_profileHistory->setItem(rowIdx, 5, makeTableItem(o.verificationCode(), Qt::AlignCenter));
        m_profileHistory->setItem(rowIdx, 6, makeTableItem(formatDateTime(o.checkOutTime()), Qt::AlignCenter));
        m_profileHistory->setItem(rowIdx, 7, makeTableItem(formatDateTime(o.checkInTime()), Qt::AlignCenter));
        m_profileHistory->setItem(rowIdx, 8, makeTableItem(o.returnResult().isEmpty() ? "—" : o.returnResult(), Qt::AlignCenter));

        rowIdx++;
    }
    formatTableColumns(m_profileHistory, 3);
}

void MainWindow::loginWarden() {
    m_data.load();
    Warden w;
    if (m_wardenUser->text().trimmed() != w.username() || !w.checkPassword(m_wardenPassword->text())) {
        QMessageBox::warning(this, "Sign In Failed", "Invalid warden credentials.");
        return;
    }

    m_wardenToken = JwtManager::createToken(w.username(), "Warden");
    m_wardenPassword->clear();
    go(WardenDashboard);
}

void MainWindow::refreshWarden(const QString &studentFilter, const QString &historyFilter, const QString &historyStatus) {
    m_data.load(); // Reload freshest data directly from SQLite
    if (m_headerUser) m_headerUser->setText("Hostel Warden");

    // 1. Populate Students Table
    const auto &students = m_data.students();
    const QString sQuery = studentFilter.trimmed().toLower();

    m_studentsTable->setRowCount(0);
    int sRow = 0;
    for (const auto &s : students) {
        if (!sQuery.isEmpty()) {
            const QString searchable = (s.id() + " " + s.name() + " " + s.branch() + " " + s.room() + " " + s.phone() + " " + s.username()).toLower();
            if (!searchable.contains(sQuery)) continue;
        }

        m_studentsTable->insertRow(sRow);
        m_studentsTable->setItem(sRow, 0, makeTableItem(s.id(), Qt::AlignCenter));
        m_studentsTable->setItem(sRow, 1, makeTableItem(s.name(), Qt::AlignLeft | Qt::AlignVCenter));
        m_studentsTable->setItem(sRow, 2, makeTableItem(s.branch(), Qt::AlignLeft | Qt::AlignVCenter));
        m_studentsTable->setItem(sRow, 3, makeTableItem(QString::number(s.year()), Qt::AlignCenter));
        m_studentsTable->setItem(sRow, 4, makeTableItem(s.room(), Qt::AlignCenter));
        m_studentsTable->setItem(sRow, 5, makeTableItem(s.phone(), Qt::AlignCenter));
        m_studentsTable->setItem(sRow, 6, makeTableItem(s.username(), Qt::AlignCenter));
        sRow++;
    }
    formatTableColumns(m_studentsTable, 1, 2);

    // 2. Populate Pending Table & All Table
    const auto &passes = m_data.outpasses();
    const QString hQuery = historyFilter.trimmed().toLower();
    const QString hStatus = historyStatus.trimmed().toLower();

    m_pendingTable->setRowCount(0);
    m_allTable->setRowCount(0);

    int pendingCount = 0;
    int activeCount = 0;
    int lateCount = 0;
    int allRow = 0;
    QStringList activeCodesList;

    for (const auto &o : passes) {
        const QString status = getOutpassStatusLabel(o);

        if (o.isPending()) {
            const Student *st = m_data.studentById(o.studentId());
            const QString studentName = st ? st->name() : "—";

            m_pendingTable->insertRow(pendingCount);
            m_pendingTable->setItem(pendingCount, 0, makeTableItem(o.id(), Qt::AlignCenter));
            m_pendingTable->setItem(pendingCount, 1, makeTableItem(o.studentId(), Qt::AlignCenter));
            m_pendingTable->setItem(pendingCount, 2, makeTableItem(studentName, Qt::AlignLeft | Qt::AlignVCenter));
            m_pendingTable->setItem(pendingCount, 3, makeTableItem(o.date().toString("dd MMM yyyy"), Qt::AlignCenter));
            m_pendingTable->setItem(pendingCount, 4, makeTableItem(o.category(), Qt::AlignCenter));
            m_pendingTable->setItem(pendingCount, 5, makeTableItem(o.reason(), Qt::AlignLeft | Qt::AlignVCenter));
            m_pendingTable->setItem(pendingCount, 6, makeTableItem(o.leavingTime().toString("hh:mm AP"), Qt::AlignCenter));
            m_pendingTable->setItem(pendingCount, 7, makeTableItem(o.returnTime().toString("hh:mm AP"), Qt::AlignCenter));
            pendingCount++;
        }

        if (!o.checkOutTime().isEmpty() && o.checkInTime().isEmpty()) {
            activeCount++;
        }
        if (o.returnResult().startsWith("Returned Late")) {
            lateCount++;
        }
        if (status == "APPROVED" || status == "OUT") {
            activeCodesList << QString("<b>%1</b> (%2: %3)").arg(o.verificationCode(), o.studentId(), status);
        }

        // Apply filters to All Records table
        bool match = true;
        if (!hQuery.isEmpty()) {
            const QString searchable = (o.id() + " " + o.studentId() + " " + o.category() + " " + o.reason() + " " + status + " " + o.verificationCode()).toLower();
            if (!searchable.contains(hQuery)) match = false;
        }

        if (match && !hStatus.isEmpty() && hStatus != "all statuses" && hStatus != "all") {
            if (hStatus == "pending" && status != "PENDING") match = false;
            else if (hStatus == "approved" && status != "APPROVED") match = false;
            else if (hStatus == "out" && status != "OUT") match = false;
            else if (hStatus == "returned" && status != "RETURNED") match = false;
            else if (hStatus == "late" && !status.contains("LATE")) match = false;
            else if (hStatus == "rejected" && status != "REJECTED") match = false;
        }

        if (match) {
            m_allTable->insertRow(allRow);
            m_allTable->setItem(allRow, 0, makeTableItem(o.id(), Qt::AlignCenter));
            m_allTable->setItem(allRow, 1, makeTableItem(o.studentId(), Qt::AlignCenter));
            m_allTable->setItem(allRow, 2, makeTableItem(o.date().toString("dd MMM yyyy"), Qt::AlignCenter));
            m_allTable->setItem(allRow, 3, makeTableItem(o.category(), Qt::AlignCenter));
            m_allTable->setItem(allRow, 4, makeTableItem(o.reason(), Qt::AlignLeft | Qt::AlignVCenter));
            m_allTable->setItem(allRow, 5, makeTableItem(o.leavingTime().toString("hh:mm AP"), Qt::AlignCenter));
            m_allTable->setItem(allRow, 6, makeTableItem(o.returnTime().toString("hh:mm AP"), Qt::AlignCenter));

            m_allTable->setItem(allRow, 7, makeTableItem(status, Qt::AlignCenter));
            m_allTable->setItem(allRow, 8, makeTableItem(o.verificationCode(), Qt::AlignCenter));

            m_allTable->setItem(allRow, 9, makeTableItem(formatDateTime(o.checkOutTime()), Qt::AlignCenter));
            m_allTable->setItem(allRow, 10, makeTableItem(formatDateTime(o.checkInTime()), Qt::AlignCenter));
            m_allTable->setItem(allRow, 11, makeTableItem(o.returnResult().isEmpty() ? "—" : o.returnResult(), Qt::AlignCenter));

            allRow++;
        }
    }
    formatTableColumns(m_pendingTable, 5);
    formatTableColumns(m_allTable, 4);

    // Update Live Metric Cards
    if (m_wardenMetricStudents) m_wardenMetricStudents->setText(QString::number(students.size()));
    if (m_wardenMetricPending) m_wardenMetricPending->setText(QString::number(pendingCount));
    if (m_wardenMetricActive) m_wardenMetricActive->setText(QString::number(activeCount));
    if (m_wardenMetricLate) m_wardenMetricLate->setText(QString::number(lateCount));

    // Update Gate Tab active codes list hint
    if (m_gateApprovedCodesList) {
        if (activeCodesList.isEmpty()) {
            m_gateApprovedCodesList->setText("<i>No approved passes currently awaiting check-out or check-in.</i>");
        } else {
            m_gateApprovedCodesList->setText("<b>Currently Active Gate Codes for Testing:</b> " + activeCodesList.join(" &nbsp;|&nbsp; "));
        }
    }

    // Update Pending Tab label badge count
    if (m_wardenTabs) {
        m_wardenTabs->setTabText(1, QString("⏳ Pending Requests (%1)").arg(pendingCount));
    }
}

void MainWindow::processRequest(const QString &status) {
    if (!JwtManager::verifyToken(m_wardenToken, "Warden")) {
        go(Welcome);
        return;
    }

    const int row = m_pendingTable->currentRow();
    if (row < 0) {
        QMessageBox::warning(this, "Select a Request", "Please select a pending request from the table first.");
        return;
    }

    const QString id = m_pendingTable->item(row, 0)->text();
    if (QMessageBox::question(this, status + " Outpass",
                              QString("Are you sure you want to mark outpass application <b>%1</b> as <b>%2</b>?")
                              .arg(id, status)) != QMessageBox::Yes) {
        return;
    }

    QString err;
    if (!m_data.updateStatus(id, status, err)) {
        QMessageBox::warning(this, "Action Failed", err);
        return;
    }

    refreshWarden();

    if (status == "Approved") {
        QString code;
        for (const auto &o : m_data.outpasses()) {
            if (o.id() == id) {
                code = o.verificationCode();
                break;
            }
        }
        QMessageBox::information(this, "Outpass Approved",
                                 QString("Outpass <b>%1</b> has been approved successfully.<br><br>"
                                         "Generated Gate Verification Code:<br>"
                                         "<b style='font-size:16px; font-family:monospace; color:#1d4ed8; background:#eff6ff; padding:4px 8px;'>%2</b><br><br>"
                                         "The student can now present this code at the gate terminal.").arg(id, code));
    } else {
        QMessageBox::information(this, "Outpass Rejected", QString("Outpass <b>%1</b> has been marked as Rejected.").arg(id));
    }
}

void MainWindow::verifyGateCode() {
    if (!JwtManager::verifyToken(m_wardenToken, "Warden")) {
        go(Welcome);
        return;
    }

    const QString inputCode = m_gateCode->text().trimmed();
    if (inputCode.isEmpty()) {
        QMessageBox::warning(this, "Gate Code Required", "Please enter the student's Gate Verification Code.");
        return;
    }

    QString msg, id;
    if (!m_data.verifyGateCode(inputCode, msg, id)) {
        QMessageBox::warning(this, "Verification Unsuccessful", msg);
        return;
    }

    m_gateCode->clear();
    refreshWarden();

    QMessageBox::information(this, "Gate Verification Verified",
                             QString("<b>Outpass Record: %1</b><br><br>%2").arg(id, msg));
}
