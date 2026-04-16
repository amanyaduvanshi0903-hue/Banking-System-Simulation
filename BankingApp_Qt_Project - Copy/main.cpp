#include <QApplication>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QWidget>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QFrame>
#include <QTableView>
#include <QHeaderView>
#include <QSqlTableModel>
#include <QSqlQueryModel>
#include <QDateTime>
#include <QIntValidator>
#include <QDoubleValidator>
#include <QMessageBox>
#include <QGroupBox>
#include <QSplitter>
#include <QStackedWidget>
#include <QSpacerItem>
#include <QSizePolicy>
#include <QDebug>

QSqlDatabase setupDatabase() {
    QSqlDatabase db = QSqlDatabase::addDatabase("QSQLITE");
    db.setDatabaseName("bank.db");
    if (!db.open()) {
        qWarning() << "Failed to open database:" << db.lastError().text();
        return db;
    }

    QSqlQuery query;
    if (!query.exec("CREATE TABLE IF NOT EXISTS accounts (account_number INTEGER PRIMARY KEY, name TEXT, balance REAL)")) {
        qWarning() << "Failed to create accounts table:" << query.lastError().text();
    }
    if (!query.exec("CREATE TABLE IF NOT EXISTS transactions (id INTEGER PRIMARY KEY AUTOINCREMENT, account_number INTEGER, type TEXT, amount REAL, timestamp TEXT, details TEXT)")) {
        qWarning() << "Failed to create transactions table:" << query.lastError().text();
    }

    return db;
}

void recordTransaction(int accountNumber, const QString &type, double amount, const QString &details) {
    QSqlQuery query;
    query.prepare("INSERT INTO transactions (account_number, type, amount, timestamp, details) VALUES (?, ?, ?, ?, ?)");
    query.addBindValue(accountNumber);
    query.addBindValue(type);
    query.addBindValue(amount);
    query.addBindValue(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss"));
    query.addBindValue(details);
    if (!query.exec()) {
        qWarning() << "Failed to record transaction:" << query.lastError().text();
    }
}

void updateModels(QSqlTableModel *accountModel, QSqlQueryModel *transactionModel, int accountNumber = -1) {
    if (accountNumber >= 0) {
        accountModel->setFilter(QString("account_number = %1").arg(accountNumber));
    } else {
        accountModel->setFilter("");
    }
    accountModel->select();
    QString queryText = "SELECT id, account_number, type, amount, timestamp, details FROM transactions";
    if (accountNumber >= 0) {
        queryText += QString(" WHERE account_number = %1").arg(accountNumber);
    }
    queryText += " ORDER BY id DESC";
    transactionModel->setQuery(queryText);
    transactionModel->setHeaderData(0, Qt::Horizontal, "ID");
    transactionModel->setHeaderData(1, Qt::Horizontal, "Account");
    transactionModel->setHeaderData(2, Qt::Horizontal, "Type");
    transactionModel->setHeaderData(3, Qt::Horizontal, "Amount");
    transactionModel->setHeaderData(4, Qt::Horizontal, "Time");
    transactionModel->setHeaderData(5, Qt::Horizontal, "Details");
}

QString formatMoney(double value) {
    return QString("₹%1").arg(value, 0, 'f', 2);
}

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    app.setStyle("Fusion");

    setupDatabase();

    QWidget window;
    window.setObjectName("appWindow");
    window.setWindowTitle("SecureBank - Online Banking");
    window.setMinimumSize(1400, 900);

    // Header
    QFrame *header = new QFrame();
    header->setObjectName("header");
    header->setFixedHeight(90);
    QLabel *logoLabel = new QLabel("SecureBank");
    logoLabel->setObjectName("logo");
    QLabel *headlineLabel = new QLabel("Digital banking, secure and simple.");
    headlineLabel->setObjectName("headline");
    QPushButton *helpBtn = new QPushButton("Help");
    helpBtn->setObjectName("headerButton");
    QPushButton *logoutBtn = new QPushButton("Log out");
    logoutBtn->setObjectName("headerButton");

    QHBoxLayout *headerLayout = new QHBoxLayout(header);
    headerLayout->setContentsMargins(28, 0, 28, 0);
    headerLayout->addWidget(logoLabel);
    headerLayout->addStretch();
    headerLayout->addWidget(headlineLabel);
    headerLayout->addStretch();
    headerLayout->addWidget(helpBtn);
    headerLayout->addWidget(logoutBtn);

    // Sidebar
    QFrame *sidebar = new QFrame();
    sidebar->setObjectName("sidebar");
    sidebar->setFixedWidth(260);
    QLabel *menuTitle = new QLabel("Navigation");
    menuTitle->setObjectName("menuTitle");
    QPushButton *dashboardBtn = new QPushButton("Dashboard");
    QPushButton *accountsBtn = new QPushButton("Accounts");
    QPushButton *transfersBtn = new QPushButton("Transfers");
    QPushButton *historyBtn = new QPushButton("Transactions");
    QPushButton *settingsBtn = new QPushButton("Settings");
    dashboardBtn->setObjectName("navButton");
    accountsBtn->setObjectName("navButton");
    transfersBtn->setObjectName("navButton");
    historyBtn->setObjectName("navButton");
    settingsBtn->setObjectName("navButton");

    QVBoxLayout *sidebarLayout = new QVBoxLayout(sidebar);
    sidebarLayout->setContentsMargins(20, 24, 20, 24);
    sidebarLayout->setSpacing(14);
    sidebarLayout->addWidget(menuTitle);
    sidebarLayout->addWidget(dashboardBtn);
    sidebarLayout->addWidget(accountsBtn);
    sidebarLayout->addWidget(transfersBtn);
    sidebarLayout->addWidget(historyBtn);
    sidebarLayout->addWidget(settingsBtn);
    sidebarLayout->addStretch();

    // Account models
    QSqlTableModel *accountModel = new QSqlTableModel(&window);
    accountModel->setTable("accounts");
    accountModel->setEditStrategy(QSqlTableModel::OnManualSubmit);
    accountModel->select();
    accountModel->setHeaderData(0, Qt::Horizontal, "Account #");
    accountModel->setHeaderData(1, Qt::Horizontal, "Name");
    accountModel->setHeaderData(2, Qt::Horizontal, "Balance");

    QSqlQueryModel *transactionModel = new QSqlQueryModel(&window);

    // Shared widgets
    QLabel *accountsValue = new QLabel("0");
    accountsValue->setObjectName("cardValue");
    QLabel *balanceValue = new QLabel("₹0.00");
    balanceValue->setObjectName("cardValue");
    QLabel *transactionsValue = new QLabel("0");
    transactionsValue->setObjectName("cardValue");
    QLabel *statusLabel = new QLabel("Ready to serve your banking needs.");
    statusLabel->setObjectName("statusLabel");

    QLineEdit *accInput = new QLineEdit();
    accInput->setPlaceholderText("Account Number");
    accInput->setValidator(new QIntValidator(1, 999999999, accInput));

    QLineEdit *nameInput = new QLineEdit();
    nameInput->setPlaceholderText("Customer Name");

    QLineEdit *amountInput = new QLineEdit();
    amountInput->setPlaceholderText("Amount");
    amountInput->setValidator(new QDoubleValidator(0.00, 999999999.99, 2, amountInput));

    QLineEdit *transferToInput = new QLineEdit();
    transferToInput->setPlaceholderText("Transfer To Account");
    transferToInput->setValidator(new QIntValidator(1, 999999999, transferToInput));

    QPushButton *createBtn = new QPushButton("Open Account");
    QPushButton *depositBtn = new QPushButton("Deposit");
    QPushButton *withdrawBtn = new QPushButton("Withdraw");
    QPushButton *transferBtn = new QPushButton("Transfer");
    QPushButton *checkBtn = new QPushButton("Check Balance");

    QTableView *accountTable = new QTableView();
    accountTable->setModel(accountModel);
    accountTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    accountTable->setSelectionMode(QAbstractItemView::SingleSelection);
    accountTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    accountTable->horizontalHeader()->setHighlightSections(false);
    accountTable->verticalHeader()->hide();
    accountTable->setAlternatingRowColors(true);
    accountTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    accountTable->setObjectName("accountTable");

    QTableView *transactionTable = new QTableView();
    transactionTable->setModel(transactionModel);
    transactionTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    transactionTable->horizontalHeader()->setHighlightSections(false);
    transactionTable->verticalHeader()->hide();
    transactionTable->setAlternatingRowColors(true);
    transactionTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    transactionTable->setObjectName("transactionTable");

    int currentAccountNumber = -1;
    QLabel *loginErrorLabel = new QLabel();
    loginErrorLabel->setObjectName("loginErrorLabel");
    loginErrorLabel->setStyleSheet("color: #b91c1c;");
    QLineEdit *loginAccountInput = new QLineEdit();
    loginAccountInput->setPlaceholderText("Enter your account number");
    loginAccountInput->setValidator(new QIntValidator(1, 999999999, loginAccountInput));
    QPushButton *loginBtn = new QPushButton("Access My Dashboard");
    loginBtn->setObjectName("loginButton");

    QLineEdit *newAccountInput = new QLineEdit();
    newAccountInput->setPlaceholderText("Choose an account number");
    newAccountInput->setValidator(new QIntValidator(1, 999999999, newAccountInput));

    QLineEdit *newNameInput = new QLineEdit();
    newNameInput->setPlaceholderText("Customer name");

    QLineEdit *newDepositInput = new QLineEdit();
    newDepositInput->setPlaceholderText("Initial deposit (optional)");
    newDepositInput->setValidator(new QDoubleValidator(0.00, 999999999.99, 2, newDepositInput));

    QPushButton *createAccountBtn = new QPushButton("Create Account");
    createAccountBtn->setObjectName("secondaryButton");

    QLineEdit *transferFromPageInput = new QLineEdit();
    transferFromPageInput->setPlaceholderText("From Account");
    transferFromPageInput->setValidator(new QIntValidator(1, 999999999, transferFromPageInput));

    QLineEdit *transferToPageInput = new QLineEdit();
    transferToPageInput->setPlaceholderText("To Account");
    transferToPageInput->setValidator(new QIntValidator(1, 999999999, transferToPageInput));

    QLineEdit *transferAmountPageInput = new QLineEdit();
    transferAmountPageInput->setPlaceholderText("Amount");
    transferAmountPageInput->setValidator(new QDoubleValidator(0.00, 999999999.99, 2, transferAmountPageInput));

    QPushButton *transferPageBtn = new QPushButton("Transfer");

    auto refreshSummary = [&](int accountNumber = -1) {
        QSqlQuery stats;
        if (accountNumber >= 0) {
            stats.prepare(
                "SELECT "
                "(SELECT COUNT(*) FROM accounts WHERE account_number = ?), "
                "(SELECT COALESCE(balance, 0) FROM accounts WHERE account_number = ?), "
                "(SELECT COUNT(*) FROM transactions WHERE account_number = ?)"
            );
            stats.addBindValue(accountNumber);
            stats.addBindValue(accountNumber);
            stats.addBindValue(accountNumber);
            if (stats.exec() && stats.next()) {
                accountsValue->setText(QString::number(stats.value(0).toInt()));
                balanceValue->setText(formatMoney(stats.value(1).toDouble()));
                transactionsValue->setText(QString::number(stats.value(2).toInt()));
            }
            return;
        }

        if (stats.exec("SELECT COUNT(*), COALESCE(SUM(balance), 0), (SELECT COUNT(*) FROM transactions) FROM accounts") && stats.next()) {
            accountsValue->setText(QString::number(stats.value(0).toInt()));
            balanceValue->setText(formatMoney(stats.value(1).toDouble()));
            transactionsValue->setText(QString::number(stats.value(2).toInt()));
        }
    };

    auto selectedAccountNumber = [&]() -> int {
        QModelIndexList selection = accountTable->selectionModel()->selectedRows();
        if (selection.isEmpty()) {
            return -1;
        }
        return accountModel->data(accountModel->index(selection.first().row(), 0)).toInt();
    };

    auto showStatus = [&](const QString &message, bool success = true) {
        statusLabel->setText(message);
        statusLabel->setStyleSheet(success
            ? "background: qlineargradient(spread:pad, x1:0, y1:0, x2:1, y2:0, stop:0 rgba(127, 29, 29, 0.96), stop:1 rgba(180, 83, 9, 0.96)); border: 1px solid #fb7185; border-radius: 16px; padding: 14px; color: #fff7ed; font-weight: 600;"
            : "background: qlineargradient(spread:pad, x1:0, y1:0, x2:1, y2:0, stop:0 rgba(69, 10, 10, 0.96), stop:1 rgba(127, 29, 29, 0.96)); border: 1px solid #ef4444; border-radius: 16px; padding: 14px; color: #fee2e2; font-weight: 600;");
    };

    auto updateViews = [&](int accountNumber = -1) {
        updateModels(accountModel, transactionModel, accountNumber);
        refreshSummary(accountNumber);
    };

    // Dashboard page
    QWidget *dashboardPage = new QWidget();
    dashboardPage->setObjectName("dashboardPage");
    QVBoxLayout *dashboardLayout = new QVBoxLayout(dashboardPage);
    dashboardLayout->setContentsMargins(24, 24, 24, 24);
    dashboardLayout->setSpacing(20);

    QHBoxLayout *cardLayout = new QHBoxLayout();
    cardLayout->setSpacing(18);

    auto createSummaryCard = [&](const QString &title, QLabel *valueLabel) {
        QGroupBox *card = new QGroupBox(title);
        card->setObjectName("summaryCard");
        QVBoxLayout *cardLayout = new QVBoxLayout(card);
        QLabel *label = valueLabel;
        label->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        cardLayout->addWidget(label);
        cardLayout->addStretch();
        return card;
    };

    cardLayout->addWidget(createSummaryCard("Accounts", accountsValue));
    cardLayout->addWidget(createSummaryCard("Total Balance", balanceValue));
    cardLayout->addWidget(createSummaryCard("Transactions", transactionsValue));

    QGroupBox *quickActions = new QGroupBox("Quick Banking Actions");
    quickActions->setObjectName("actionsGroup");
    QGridLayout *quickLayout = new QGridLayout(quickActions);
    quickLayout->setSpacing(14);
    quickLayout->addWidget(new QLabel("Account #"), 0, 0);
    quickLayout->addWidget(accInput, 0, 1);
    quickLayout->addWidget(new QLabel("Customer Name"), 1, 0);
    quickLayout->addWidget(nameInput, 1, 1);
    quickLayout->addWidget(new QLabel("Amount"), 2, 0);
    quickLayout->addWidget(amountInput, 2, 1);
    quickLayout->addWidget(new QLabel("Transfer To"), 3, 0);
    quickLayout->addWidget(transferToInput, 3, 1);
    quickLayout->addWidget(createBtn, 4, 0);
    quickLayout->addWidget(depositBtn, 4, 1);
    quickLayout->addWidget(withdrawBtn, 5, 0);
    quickLayout->addWidget(transferBtn, 5, 1);
    quickLayout->addWidget(checkBtn, 6, 0, 1, 2);

    QLabel *dashboardInfo = new QLabel("Use the quick actions to open accounts, deposit, withdraw, transfer funds, and check balances.");
    dashboardInfo->setObjectName("sectionInfo");
    dashboardInfo->setWordWrap(true);

    QWidget *loginPage = new QWidget();
    loginPage->setObjectName("loginPage");
    QVBoxLayout *loginLayout = new QVBoxLayout(loginPage);
    loginLayout->setContentsMargins(100, 80, 100, 80);
    loginLayout->setSpacing(24);
    QLabel *loginTitle = new QLabel("Welcome to Prime Bank");
    loginTitle->setObjectName("pageTitle");
    loginTitle->setAlignment(Qt::AlignCenter);
    QLabel *loginSubtitle = new QLabel("Access your dashboard or create a new bank account quickly and securely.");
    loginSubtitle->setObjectName("sectionInfo");
    loginSubtitle->setAlignment(Qt::AlignCenter);
    loginSubtitle->setWordWrap(true);
    loginAccountInput->setFixedHeight(44);
    loginBtn->setFixedHeight(44);
    newAccountInput->setFixedHeight(44);
    newNameInput->setFixedHeight(44);
    newDepositInput->setFixedHeight(44);

    QHBoxLayout *loginArea = new QHBoxLayout();
    loginArea->setSpacing(24);

    QGroupBox *returningBox = new QGroupBox("Existing Customer");
    returningBox->setObjectName("loginCard");
    QVBoxLayout *returningLayout = new QVBoxLayout(returningBox);
    returningLayout->setSpacing(16);
    returningLayout->addWidget(new QLabel("Account Number"));
    returningLayout->addWidget(loginAccountInput);
    returningLayout->addWidget(loginBtn);
    returningLayout->addWidget(loginErrorLabel);

    QGroupBox *newAccountBox = new QGroupBox("Create New Account");
    newAccountBox->setObjectName("loginCard");
    QVBoxLayout *newAccountLayout = new QVBoxLayout(newAccountBox);
    newAccountLayout->setSpacing(16);
    newAccountLayout->addWidget(new QLabel("Account Number"));
    newAccountLayout->addWidget(newAccountInput);
    newAccountLayout->addWidget(new QLabel("Customer Name"));
    newAccountLayout->addWidget(newNameInput);
    newAccountLayout->addWidget(new QLabel("Initial Deposit"));
    newAccountLayout->addWidget(newDepositInput);
    newAccountLayout->addWidget(createAccountBtn);

    loginArea->addWidget(returningBox);
    loginArea->addWidget(newAccountBox);

    loginLayout->addStretch();
    loginLayout->addWidget(loginTitle);
    loginLayout->addWidget(loginSubtitle);
    loginLayout->addLayout(loginArea);
    loginLayout->addStretch();

    // Dashboard page
    dashboardLayout->addLayout(cardLayout);
    dashboardLayout->addWidget(dashboardInfo);
    dashboardLayout->addWidget(quickActions);

    // Accounts page
    QWidget *accountsPage = new QWidget();
    accountsPage->setObjectName("contentPage");
    QVBoxLayout *accountsPageLayout = new QVBoxLayout(accountsPage);
    accountsPageLayout->setContentsMargins(24, 24, 24, 24);
    accountsPageLayout->setSpacing(18);
    QLabel *accountsPageTitle = new QLabel("My Account");
    accountsPageTitle->setObjectName("pageTitle");
    QGroupBox *accountsBox = new QGroupBox();
    accountsBox->setObjectName("tableGroup");
    QVBoxLayout *accountsBoxLayout = new QVBoxLayout(accountsBox);
    accountsBoxLayout->addWidget(accountTable);
    accountsPageLayout->addWidget(accountsPageTitle);
    accountsPageLayout->addWidget(accountsBox);

    // Transfers page
    QWidget *transfersPage = new QWidget();
    transfersPage->setObjectName("contentPage");
    QVBoxLayout *transfersPageLayout = new QVBoxLayout(transfersPage);
    transfersPageLayout->setContentsMargins(24, 24, 24, 24);
    transfersPageLayout->setSpacing(18);
    QLabel *transfersPageTitle = new QLabel("Fund Transfer");
    transfersPageTitle->setObjectName("pageTitle");
    QGroupBox *transferBox = new QGroupBox("Move money quickly");
    transferBox->setObjectName("actionsGroup");
    QGridLayout *transferBoxLayout = new QGridLayout(transferBox);
    transferBoxLayout->setSpacing(14);
    transferBoxLayout->addWidget(new QLabel("From Account"), 0, 0);
    transferBoxLayout->addWidget(transferFromPageInput, 0, 1);
    transferBoxLayout->addWidget(new QLabel("To Account"), 1, 0);
    transferBoxLayout->addWidget(transferToPageInput, 1, 1);
    transferBoxLayout->addWidget(new QLabel("Amount"), 2, 0);
    transferBoxLayout->addWidget(transferAmountPageInput, 2, 1);
    transferBoxLayout->addWidget(transferPageBtn, 3, 0, 1, 2);
    transfersPageLayout->addWidget(transfersPageTitle);
    transfersPageLayout->addWidget(transferBox);

    // History page
    QWidget *historyPage = new QWidget();
    historyPage->setObjectName("contentPage");
    QVBoxLayout *historyPageLayout = new QVBoxLayout(historyPage);
    historyPageLayout->setContentsMargins(24, 24, 24, 24);
    historyPageLayout->setSpacing(18);
    QLabel *historyPageTitle = new QLabel("Transaction History");
    historyPageTitle->setObjectName("pageTitle");
    QGroupBox *historyBox = new QGroupBox();
    historyBox->setObjectName("tableGroup");
    QVBoxLayout *historyBoxLayout = new QVBoxLayout(historyBox);
    historyBoxLayout->addWidget(transactionTable);
    historyPageLayout->addWidget(historyPageTitle);
    historyPageLayout->addWidget(historyBox);

    // Settings page
    QWidget *settingsPage = new QWidget();
    settingsPage->setObjectName("contentPage");
    QVBoxLayout *settingsLayout = new QVBoxLayout(settingsPage);
    settingsLayout->setContentsMargins(24, 24, 24, 24);
    settingsLayout->setSpacing(18);

    QLabel *settingsTitle = new QLabel("Settings");
    settingsTitle->setObjectName("pageTitle");
    QLabel *settingsInfo = new QLabel("Settings are coming soon. For now, manage accounts and transactions from the dashboard.");
    settingsInfo->setWordWrap(true);
    settingsLayout->addWidget(settingsTitle);
    settingsLayout->addWidget(settingsInfo);
    settingsLayout->addStretch();

    // Stacked pages
    QStackedWidget *stackedPages = new QStackedWidget();
    stackedPages->addWidget(dashboardPage);
    stackedPages->addWidget(accountsPage);
    stackedPages->addWidget(transfersPage);
    stackedPages->addWidget(historyPage);
    stackedPages->addWidget(settingsPage);

    QObject::connect(dashboardBtn, &QPushButton::clicked, [stackedPages]() { stackedPages->setCurrentIndex(0); });
    QObject::connect(accountsBtn, &QPushButton::clicked, [stackedPages]() { stackedPages->setCurrentIndex(1); });
    QObject::connect(transfersBtn, &QPushButton::clicked, [stackedPages]() { stackedPages->setCurrentIndex(2); });
    QObject::connect(historyBtn, &QPushButton::clicked, [stackedPages]() { stackedPages->setCurrentIndex(3); });
    QObject::connect(settingsBtn, &QPushButton::clicked, [stackedPages]() { stackedPages->setCurrentIndex(4); });

    QSplitter *mainSplitter = new QSplitter(Qt::Horizontal);
    mainSplitter->addWidget(sidebar);
    mainSplitter->addWidget(stackedPages);
    mainSplitter->setStretchFactor(1, 3);
    mainSplitter->setSizes({260, 1080});

    QWidget *bankPage = new QWidget();
    bankPage->setObjectName("bankPage");
    QVBoxLayout *bankPageLayout = new QVBoxLayout(bankPage);
    bankPageLayout->setContentsMargins(0, 0, 0, 0);
    bankPageLayout->addWidget(mainSplitter);
    bankPageLayout->addWidget(statusLabel);

    QStackedWidget *mainStack = new QStackedWidget();
    mainStack->addWidget(loginPage);
    mainStack->addWidget(bankPage);

    QObject::connect(loginBtn, &QPushButton::clicked, [&]() {
        int accountNumber = loginAccountInput->text().toInt();
        if (!accountNumber) {
            QMessageBox::warning(&window, "Invalid Account", "Please enter a valid account number.");
            return;
        }

        QSqlQuery query;
        query.prepare("SELECT name, balance FROM accounts WHERE account_number = ?");
        query.addBindValue(accountNumber);
        if (!query.exec() || !query.next()) {
            loginErrorLabel->setText("Account not found. Please check your account number.");
            return;
        }

        QString name = query.value(0).toString();
        currentAccountNumber = accountNumber;
        accInput->setText(QString::number(accountNumber));
        nameInput->setText(name);
        transferFromPageInput->setText(QString::number(accountNumber));
        loginErrorLabel->clear();
        accInput->setReadOnly(true);
        nameInput->setReadOnly(true);
        transferFromPageInput->setReadOnly(true);
        showStatus(QString("Welcome back, %1! Your personal dashboard is ready.").arg(name));
        updateViews(currentAccountNumber);
        stackedPages->setCurrentIndex(0);
        mainStack->setCurrentIndex(1);
    });

    QObject::connect(createAccountBtn, &QPushButton::clicked, [&]() {
        int accountNumber = newAccountInput->text().toInt();
        QString name = newNameInput->text().trimmed();
        double depositAmount = newDepositInput->text().toDouble();
        if (!accountNumber || name.isEmpty()) {
            QMessageBox::warning(&window, "Invalid Input", "Please enter a valid account number and customer name.");
            return;
        }

        QSqlQuery query;
        query.prepare("INSERT INTO accounts (account_number, name, balance) VALUES (?, ?, ?)");
        query.addBindValue(accountNumber);
        query.addBindValue(name);
        query.addBindValue(depositAmount);
        if (!query.exec()) {
            QMessageBox::critical(&window, "Create Failed", query.lastError().text());
            return;
        }

        if (depositAmount > 0.0) {
            recordTransaction(accountNumber, "Deposit", depositAmount, "Initial deposit at account opening");
        }

        currentAccountNumber = accountNumber;
        accInput->setText(QString::number(accountNumber));
        nameInput->setText(name);
        transferFromPageInput->setText(QString::number(accountNumber));
        newAccountInput->clear();
        newNameInput->clear();
        newDepositInput->clear();
        loginAccountInput->clear();
        loginErrorLabel->clear();
        accInput->setReadOnly(true);
        nameInput->setReadOnly(true);
        transferFromPageInput->setReadOnly(true);
        showStatus(QString("Account %1 created successfully. Welcome aboard, %2!").arg(accountNumber).arg(name));
        updateViews(accountNumber);
        stackedPages->setCurrentIndex(0);
        mainStack->setCurrentIndex(1);
    });

    QObject::connect(logoutBtn, &QPushButton::clicked, [&]() {
        currentAccountNumber = -1;
        accInput->clear();
        nameInput->clear();
        amountInput->clear();
        transferToInput->clear();
        transferFromPageInput->clear();
        transferToPageInput->clear();
        transferAmountPageInput->clear();
        accInput->setReadOnly(false);
        nameInput->setReadOnly(false);
        transferFromPageInput->setReadOnly(false);
        loginAccountInput->clear();
        loginErrorLabel->clear();
        showStatus("You have logged out. Please enter your account number to access your dashboard.");
        updateViews(-1);
        mainStack->setCurrentIndex(0);
    });

    QVBoxLayout *windowLayout = new QVBoxLayout(&window);
    windowLayout->addWidget(header);
    windowLayout->addWidget(mainStack);
    windowLayout->setContentsMargins(0, 0, 0, 0);

    window.setStyleSheet(R"(
        #appWindow {
            background: qradialgradient(cx:0.12, cy:0.08, radius:1.1, fx:0.15, fy:0.1, stop:0 #3a0d12, stop:0.35 #18090b, stop:1 #070707);
        }
        QWidget {
            background: transparent;
            color: #f5f5f5;
            font-family: 'Segoe UI', sans-serif;
            font-size: 11pt;
        }
        #header {
            background: qlineargradient(spread:pad, x1:0, y1:0, x2:1, y2:0, stop:0 #140406, stop:0.45 #5f0f16, stop:1 #d97706);
            color: white;
            border-bottom: 1px solid rgba(251, 191, 36, 0.45);
        }
        #logo {
            font-size: 28pt;
            font-weight: 800;
            color: white;
            letter-spacing: 1px;
        }
        #headline {
            font-size: 12pt;
            color: #fde68a;
        }
        #headerButton {
            background: rgba(255, 248, 220, 0.08);
            border: 1px solid rgba(255, 255, 255, 0.16);
            color: white;
            padding: 10px 18px;
            border-radius: 14px;
            font-weight: 700;
        }
        #headerButton:hover {
            background: rgba(251, 191, 36, 0.16);
            border: 1px solid rgba(251, 191, 36, 0.4);
        }
        #sidebar {
            background: qlineargradient(spread:pad, x1:0, y1:0, x2:0, y2:1, stop:0 rgba(18, 18, 18, 0.98), stop:0.5 rgba(47, 10, 15, 0.98), stop:1 rgba(12, 12, 12, 0.99));
            border-right: 1px solid rgba(251, 191, 36, 0.18);
            border-top-right-radius: 24px;
            border-bottom-right-radius: 24px;
        }
        #menuTitle {
            font-size: 16pt;
            font-weight: 800;
            color: #fef2f2;
            margin-bottom: 20px;
        }
        #navButton {
            text-align: left;
            background: qlineargradient(spread:pad, x1:0, y1:0, x2:1, y2:0, stop:0 rgba(255, 255, 255, 0.03), stop:1 rgba(255, 255, 255, 0.01));
            border: 1px solid rgba(255, 255, 255, 0.08);
            color: #f8fafc;
            border-radius: 16px;
            padding: 16px 20px;
            font-size: 12pt;
            font-weight: 700;
        }
        #navButton:hover {
            background: qlineargradient(spread:pad, x1:0, y1:0, x2:1, y2:0, stop:0 rgba(153, 27, 27, 0.92), stop:1 rgba(217, 119, 6, 0.72));
            border: 1px solid rgba(251, 191, 36, 0.35);
        }
        #navButton:pressed {
            background: rgba(127, 29, 29, 0.95);
        }
        #summaryCard {
            background: qlineargradient(spread:pad, x1:0, y1:0, x2:1, y2:1, stop:0 rgba(34, 18, 18, 0.98), stop:1 rgba(17, 17, 17, 0.98));
            border: 1px solid rgba(251, 191, 36, 0.16);
            border-radius: 24px;
            padding: 24px;
            min-height: 120px;
        }
        #summaryCard::title {
            subcontrol-origin: margin;
            left: 18px;
            padding: 0 8px;
            color: #fde68a;
            font-weight: 700;
        }
        #summaryCard QLabel {
            font-size: 11pt;
            color: #e5e7eb;
        }
        #cardValue {
            font-size: 30pt;
            font-weight: 700;
            color: #fff7ed;
        }
        #actionsGroup {
            background: qlineargradient(spread:pad, x1:0, y1:0, x2:1, y2:1, stop:0 rgba(25, 25, 25, 0.98), stop:1 rgba(15, 15, 15, 0.98));
            border: 1px solid rgba(251, 191, 36, 0.12);
            border-radius: 24px;
            padding: 24px;
        }
        #actionsGroup::title {
            subcontrol-origin: margin;
            left: 18px;
            padding: 0 10px;
            color: #fca5a5;
            font-weight: 800;
        }
        #actionsGroup QLabel {
            font-weight: 600;
            color: #f3f4f6;
        }
        #tableGroup {
            background: rgba(17, 17, 17, 0.98);
            border: 1px solid rgba(251, 191, 36, 0.12);
            border-radius: 24px;
            padding: 20px;
        }
        #pageTitle {
            font-size: 22pt;
            font-weight: 700;
            color: #fff7ed;
            margin-bottom: 4px;
        }
        #sectionInfo {
            color: #e5e7eb;
            font-size: 11pt;
            line-height: 1.4em;
        }
        #loginCard {
            background: qlineargradient(spread:pad, x1:0, y1:0, x2:1, y2:1, stop:0 rgba(26, 26, 26, 0.98), stop:1 rgba(14, 14, 14, 0.98));
            border: 1px solid rgba(251, 191, 36, 0.14);
            border-radius: 28px;
            padding: 28px;
        }
        #loginCard::title {
            subcontrol-origin: margin;
            left: 18px;
            padding: 0 10px;
            color: #fde68a;
            font-weight: 800;
        }
        #loginCard QLabel {
            color: #f5f5f5;
            font-weight: 600;
        }
        #loginButton {
            background: qlineargradient(spread:pad, x1:0, y1:0, x2:1, y2:0, stop:0 #7f1d1d, stop:0.65 #dc2626, stop:1 #f59e0b);
            color: white;
        }
        QPushButton#secondaryButton {
            background: transparent;
            color: #fde68a;
            border: 2px solid rgba(245, 158, 11, 0.75);
            min-height: 44px;
            font-weight: 700;
        }
        QPushButton#secondaryButton:hover {
            background: rgba(245, 158, 11, 0.12);
        }
        QLineEdit {
            background: rgba(9, 9, 11, 0.96);
            border: 1px solid rgba(255, 255, 255, 0.11);
            border-radius: 14px;
            padding: 13px 14px;
            font-size: 11pt;
            color: #fafafa;
            selection-background-color: #dc2626;
        }
        QLineEdit:focus {
            border: 1px solid #f59e0b;
            background: #111111;
        }
        QPushButton {
            background: qlineargradient(spread:pad, x1:0, y1:0, x2:1, y2:0, stop:0 #7f1d1d, stop:0.6 #dc2626, stop:1 #f59e0b);
            color: white;
            border: none;
            border-radius: 14px;
            min-height: 44px;
            padding: 0 22px;
            font-weight: 700;
            font-size: 11pt;
        }
        QPushButton:hover {
            background: qlineargradient(spread:pad, x1:0, y1:0, x2:1, y2:0, stop:0 #991b1b, stop:0.65 #ef4444, stop:1 #fbbf24);
        }
        QPushButton:pressed {
            background: #450a0a;
        }
        #accountTable, #transactionTable {
            border: 1px solid rgba(255, 255, 255, 0.08);
            border-radius: 18px;
            background: rgba(12, 12, 12, 0.98);
            alternate-background-color: rgba(28, 28, 28, 0.98);
            gridline-color: #27272a;
            color: #f5f5f5;
            selection-background-color: rgba(220, 38, 38, 0.72);
            selection-color: white;
        }
        QHeaderView::section {
            background: qlineargradient(spread:pad, x1:0, y1:0, x2:1, y2:0, stop:0 #221315, stop:1 #371619);
            border: none;
            padding: 12px;
            font-weight: 700;
            color: #fde68a;
            border-bottom: 1px solid rgba(251, 191, 36, 0.14);
        }
        #statusLabel {
            background: rgba(24, 24, 27, 0.96);
            border: 1px solid rgba(251, 191, 36, 0.14);
            border-radius: 18px;
            padding: 14px;
            color: #f5f5f5;
        }
        #dashboardPage, #contentPage, #loginPage, #bankPage, QStackedWidget {
            background: transparent;
        }
        QSplitter::handle {
            background: transparent;
            width: 10px;
        }
        QScrollBar:vertical {
            background: rgba(255, 255, 255, 0.04);
            width: 12px;
            margin: 10px 2px 10px 2px;
            border-radius: 6px;
        }
        QScrollBar::handle:vertical {
            background: rgba(251, 191, 36, 0.45);
            min-height: 30px;
            border-radius: 6px;
        }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical,
        QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical {
            background: none;
            border: none;
        }
    )");

    QObject::connect(createBtn, &QPushButton::clicked, [&]() {
        int accountNumber = accInput->text().toInt();
        QString name = nameInput->text().trimmed();
        double depositAmount = amountInput->text().toDouble();

        if (!accountNumber || name.isEmpty()) {
            QMessageBox::warning(&window, "Invalid Input", "Please enter a valid account number and customer name.");
            return;
        }

        QSqlQuery query;
        query.prepare("INSERT INTO accounts (account_number, name, balance) VALUES (?, ?, ?)");
        query.addBindValue(accountNumber);
        query.addBindValue(name);
        query.addBindValue(depositAmount);
        if (!query.exec()) {
            QMessageBox::critical(&window, "Create Failed", query.lastError().text());
            return;
        }

        if (depositAmount > 0.0) {
            recordTransaction(accountNumber, "Deposit", depositAmount, "Initial deposit at account opening");
        }
        currentAccountNumber = accountNumber;
        accInput->setText(QString::number(accountNumber));
        nameInput->setText(name);
        transferFromPageInput->setText(QString::number(accountNumber));
        accInput->setReadOnly(true);
        nameInput->setReadOnly(true);
        transferFromPageInput->setReadOnly(true);
        showStatus(QString("Account %1 created successfully.").arg(accountNumber));
        updateViews(accountNumber);
    });

    QObject::connect(depositBtn, &QPushButton::clicked, [&]() {
        int accountNumber = accInput->text().toInt();
        double amount = amountInput->text().toDouble();
        if (!accountNumber || amount <= 0.0) {
            QMessageBox::warning(&window, "Invalid Amount", "Please enter a valid account number and deposit amount.");
            return;
        }

        QSqlQuery query;
        query.prepare("UPDATE accounts SET balance = balance + ? WHERE account_number = ?");
        query.addBindValue(amount);
        query.addBindValue(accountNumber);
        if (!query.exec() || query.numRowsAffected() == 0) {
            QMessageBox::critical(&window, "Deposit Failed", "Account not found or deposit failed.");
            return;
        }

        recordTransaction(accountNumber, "Deposit", amount, "Deposit to account");
        showStatus(QString("Deposited %1 to account %2.").arg(formatMoney(amount), QString::number(accountNumber)));
        updateViews(accountNumber);
        amountInput->clear();
    });

    QObject::connect(withdrawBtn, &QPushButton::clicked, [&]() {
        int accountNumber = accInput->text().toInt();
        double amount = amountInput->text().toDouble();
        if (!accountNumber || amount <= 0.0) {
            QMessageBox::warning(&window, "Invalid Amount", "Please enter a valid account number and withdrawal amount.");
            return;
        }

        QSqlQuery balanceQuery;
        balanceQuery.prepare("SELECT balance FROM accounts WHERE account_number = ?");
        balanceQuery.addBindValue(accountNumber);
        if (!balanceQuery.exec() || !balanceQuery.next()) {
            QMessageBox::critical(&window, "Withdraw Failed", "Account not found.");
            return;
        }

        double balance = balanceQuery.value(0).toDouble();
        if (amount > balance) {
            QMessageBox::warning(&window, "Insufficient Funds", "Cannot withdraw more than the available balance.");
            return;
        }

        QSqlQuery query;
        query.prepare("UPDATE accounts SET balance = balance - ? WHERE account_number = ?");
        query.addBindValue(amount);
        query.addBindValue(accountNumber);
        if (!query.exec()) {
            QMessageBox::critical(&window, "Withdraw Failed", "Unable to complete withdrawal.");
            return;
        }

        recordTransaction(accountNumber, "Withdraw", amount, "Cash withdrawal");
        showStatus(QString("Withdrew %1 from account %2.").arg(formatMoney(amount), QString::number(accountNumber)));
        updateViews(accountNumber);
        amountInput->clear();
    });

    auto handleTransfer = [&](QLineEdit *fromInput, QLineEdit *toInput, QLineEdit *amountField) {
        int sourceAccount = fromInput->text().toInt();
        int targetAccount = toInput->text().toInt();
        double amount = amountField->text().toDouble();
        if (!sourceAccount || !targetAccount || sourceAccount == targetAccount || amount <= 0.0) {
            QMessageBox::warning(&window, "Invalid Transfer", "Enter a valid source account, target account, and transfer amount.");
            return;
        }

        QSqlQuery balanceQuery;
        balanceQuery.prepare("SELECT balance FROM accounts WHERE account_number = ?");
        balanceQuery.addBindValue(sourceAccount);
        if (!balanceQuery.exec() || !balanceQuery.next()) {
            QMessageBox::critical(&window, "Transfer Failed", "Source account not found.");
            return;
        }

        double sourceBalance = balanceQuery.value(0).toDouble();
        if (amount > sourceBalance) {
            QMessageBox::warning(&window, "Insufficient Funds", "Source account does not have enough balance.");
            return;
        }

        QSqlQuery targetQuery;
        targetQuery.prepare("SELECT account_number FROM accounts WHERE account_number = ?");
        targetQuery.addBindValue(targetAccount);
        if (!targetQuery.exec() || !targetQuery.next()) {
            QMessageBox::critical(&window, "Transfer Failed", "Destination account not found.");
            return;
        }

        QSqlQuery query;
        query.prepare("UPDATE accounts SET balance = balance - ? WHERE account_number = ?");
        query.addBindValue(amount);
        query.addBindValue(sourceAccount);
        if (!query.exec()) {
            QMessageBox::critical(&window, "Transfer Failed", "Unable to debit source account.");
            return;
        }

        query.prepare("UPDATE accounts SET balance = balance + ? WHERE account_number = ?");
        query.addBindValue(amount);
        query.addBindValue(targetAccount);
        if (!query.exec()) {
            QMessageBox::critical(&window, "Transfer Failed", "Unable to credit destination account.");
            return;
        }

        recordTransaction(sourceAccount, "Transfer Sent", amount, QString("To %1").arg(targetAccount));
        recordTransaction(targetAccount, "Transfer Received", amount, QString("From %1").arg(sourceAccount));
        showStatus(QString("Transferred %1 from %2 to %3.").arg(formatMoney(amount), QString::number(sourceAccount), QString::number(targetAccount)));
        updateViews(sourceAccount);
        toInput->clear();
        amountField->clear();
    };

    QObject::connect(transferBtn, &QPushButton::clicked, [&]() {
        handleTransfer(accInput, transferToInput, amountInput);
    });

    QObject::connect(transferPageBtn, &QPushButton::clicked, [&]() {
        handleTransfer(transferFromPageInput, transferToPageInput, transferAmountPageInput);
    });

    QObject::connect(checkBtn, &QPushButton::clicked, [&]() {
        int accountNumber = accInput->text().toInt();
        if (!accountNumber) {
            QMessageBox::warning(&window, "Invalid Account", "Enter a valid account number to check balance.");
            return;
        }

        QSqlQuery query;
        query.prepare("SELECT name, balance FROM accounts WHERE account_number = ?");
        query.addBindValue(accountNumber);
        if (!query.exec() || !query.next()) {
            QMessageBox::critical(&window, "Not Found", "Account not found.");
            return;
        }

        QString name = query.value(0).toString();
        double balance = query.value(1).toDouble();
        showStatus(QString("%1 (%2) has a balance of %3.").arg(name, QString::number(accountNumber), formatMoney(balance)));
        updateViews(accountNumber);
        QMessageBox::information(&window, "Account Balance",
                                 QString("Account Holder: %1\nAccount Number: %2\nAvailable Balance: %3")
                                     .arg(name, QString::number(accountNumber), formatMoney(balance)));
    });

    QObject::connect(accountTable->selectionModel(), &QItemSelectionModel::selectionChanged, [&](const QItemSelection &, const QItemSelection &) {
        int accountNumber = selectedAccountNumber();
        if (accountNumber < 0) {
            return;
        }
        accInput->setText(QString::number(accountNumber));
        updateViews(accountNumber);
    });

    updateViews();
    window.show();

    return app.exec();
}
