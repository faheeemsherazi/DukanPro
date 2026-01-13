#include "CustomerHistoryDialog.h"
#include "../../db/DatabaseManager.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>
#include <QPushButton>
#include <QGroupBox>
#include <QStandardPaths>
#include <QDesktopServices>
#include <QFile>
#include <QTextStream>
#include <QUrl>
#include <QDateTime>

CustomerHistoryDialog::CustomerHistoryDialog(int customerId, const QString &customerName, QWidget *parent)
    : QDialog(parent), m_customerId(customerId), m_customerName(customerName) {

    setWindowTitle("Customer Ledger - " + m_customerName);
    resize(1000, 700);
    setupUI();
    loadVisits();
}

void CustomerHistoryDialog::setupUI() {
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setSpacing(15);
    mainLayout->setContentsMargins(20, 20, 20, 20);

    this->setStyleSheet("QDialog { background-color: #f4f6f7; }");

    // --- 1. TOP CONTROL BAR ---
    QGroupBox *ctrlBox = new QGroupBox("Filter Records", this);

    QString proStyle = R"(
        QGroupBox { font-weight: bold; color: #2c3e50; border: 1px solid #bdc3c7; border-radius: 6px; margin-top: 12px; background-color: white; }
        QGroupBox::title { subcontrol-origin: margin; left: 15px; padding: 0 5px; color: #2c3e50; }
        QLabel { font-weight: bold; color: #7f8c8d; }
        QDateEdit { background-color: #f9f9f9; color: #2c3e50; border: 1px solid #bdc3c7; border-radius: 4px; padding: 5px 10px; font-size: 14px; }
        QDateEdit::drop-down { subcontrol-origin: padding; subcontrol-position: top right; width: 30px; border-left-width: 1px; border-left-color: #bdc3c7; border-left-style: solid; border-top-right-radius: 4px; border-bottom-right-radius: 4px; background-color: #ecf0f1; }
        QCalendarWidget QWidget#qt_calendar_navigationbar { background-color: #2c3e50; }
        QCalendarWidget QToolButton { color: white; background-color: transparent; }
        QCalendarWidget QHeaderView::section { background-color: #2c3e50; color: white; }
        QCalendarWidget QAbstractItemView { color: black; background-color: white; selection-background-color: #3498db; }
    )";
    ctrlBox->setStyleSheet(proStyle);

    QHBoxLayout *ctrlLayout = new QHBoxLayout(ctrlBox);
    ctrlLayout->setContentsMargins(15, 20, 15, 15);
    ctrlLayout->setSpacing(15);

    ctrlLayout->addWidget(new QLabel("From Date:", this));
    m_dateFrom = new QDateEdit(QDate::currentDate().addDays(-30), this);
    m_dateFrom->setCalendarPopup(true);
    m_dateFrom->setDisplayFormat("dd MMM yyyy");
    m_dateFrom->setFixedWidth(140);
    ctrlLayout->addWidget(m_dateFrom);

    ctrlLayout->addWidget(new QLabel("To Date:", this));
    m_dateTo = new QDateEdit(QDate::currentDate(), this);
    m_dateTo->setCalendarPopup(true);
    m_dateTo->setDisplayFormat("dd MMM yyyy");
    m_dateTo->setFixedWidth(140);
    ctrlLayout->addWidget(m_dateTo);

    QPushButton *btnFilter = new QPushButton("Refresh List", this);
    btnFilter->setCursor(Qt::PointingHandCursor);
    btnFilter->setStyleSheet("QPushButton { background-color: #34495e; color: white; border-radius: 4px; padding: 6px 15px; font-weight: bold; } QPushButton:hover { background-color: #2c3e50; }");
    connect(btnFilter, &QPushButton::clicked, this, &CustomerHistoryDialog::loadVisits);
    ctrlLayout->addWidget(btnFilter);

    ctrlLayout->addStretch();

    QPushButton *btnPrint = new QPushButton("🖨 Print Statement", this);
    btnPrint->setCursor(Qt::PointingHandCursor);
    btnPrint->setStyleSheet("QPushButton { background-color: #27ae60; color: white; border-radius: 4px; padding: 6px 15px; font-weight: bold; } QPushButton:hover { background-color: #219150; }");
    connect(btnPrint, &QPushButton::clicked, this, &CustomerHistoryDialog::onPrintReport);
    ctrlLayout->addWidget(btnPrint);

    mainLayout->addWidget(ctrlBox);

    // --- 2. MAIN CONTENT ---
    QHBoxLayout *contentLayout = new QHBoxLayout;
    QString tableStyle = R"(
        QGroupBox { font-weight: bold; color: #2c3e50; border: 1px solid #bdc3c7; border-radius: 6px; margin-top: 10px; background: white;}
        QGroupBox::title { subcontrol-origin: margin; left: 10px; padding: 0 5px;}
        QTableWidget { background-color: white; alternate-background-color: #f0f3f5; color: #2c3e50; gridline-color: #ecf0f1; border: none; selection-background-color: #3498db; selection-color: white; }
        QHeaderView::section { background-color: #2c3e50; color: white; padding: 8px; font-weight: bold; border: none; }
    )";

    // LEFT: Visits
    QGroupBox *grpVisits = new QGroupBox("1. Select Invoice", this);
    grpVisits->setStyleSheet(tableStyle);
    QVBoxLayout *visitLayout = new QVBoxLayout(grpVisits);

    m_visitTable = new QTableWidget(this);
    m_visitTable->setColumnCount(5);
    m_visitTable->setHorizontalHeaderLabels({"ID", "Date", "Total", "Paid", "Mode"});
    m_visitTable->hideColumn(0);
    m_visitTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_visitTable->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_visitTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_visitTable->setAlternatingRowColors(true);
    connect(m_visitTable, &QTableWidget::itemSelectionChanged, this, &CustomerHistoryDialog::onVisitSelected);

    visitLayout->addWidget(m_visitTable);

    // RIGHT: Items
    QGroupBox *grpItems = new QGroupBox("2. Items in Invoice", this);
    grpItems->setStyleSheet(tableStyle);
    QVBoxLayout *itemLayout = new QVBoxLayout(grpItems);

    m_itemsTable = new QTableWidget(this);
    m_itemsTable->setColumnCount(4);
    m_itemsTable->setHorizontalHeaderLabels({"Item", "Qty", "Price", "Subtotal"});
    m_itemsTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_itemsTable->verticalHeader()->setVisible(false);
    m_itemsTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_itemsTable->setAlternatingRowColors(true);

    itemLayout->addWidget(m_itemsTable);

    contentLayout->addWidget(grpVisits, 55);
    contentLayout->addWidget(grpItems, 45);

    mainLayout->addLayout(contentLayout);
}

void CustomerHistoryDialog::loadVisits() {
    m_visitTable->setRowCount(0);
    m_itemsTable->setRowCount(0);

    QSqlQuery q;
    q.prepare("SELECT id, timestamp, total_amount, paid_amount, payment_mode FROM sales "
              "WHERE customer_id = :cid "
              "AND date(timestamp) BETWEEN :d1 AND :d2 "
              "ORDER BY id DESC");

    q.bindValue(":cid", m_customerId);
    q.bindValue(":d1", m_dateFrom->date().toString("yyyy-MM-dd"));
    q.bindValue(":d2", m_dateTo->date().toString("yyyy-MM-dd"));
    q.exec();

    int row = 0;
    while (q.next()) {
        m_visitTable->insertRow(row);
        m_visitTable->setItem(row, 0, new QTableWidgetItem(q.value(0).toString()));
        QDateTime dt = QDateTime::fromString(q.value(1).toString(), "yyyy-MM-dd HH:mm:ss");
        m_visitTable->setItem(row, 1, new QTableWidgetItem(dt.toString("dd MMM - hh:mm AP")));
        m_visitTable->setItem(row, 2, new QTableWidgetItem("Rs. " + q.value(2).toString()));
        m_visitTable->setItem(row, 3, new QTableWidgetItem("Rs. " + q.value(3).toString()));
        m_visitTable->setItem(row, 4, new QTableWidgetItem(q.value(4).toString()));
        row++;
    }
}

void CustomerHistoryDialog::onVisitSelected() {
    m_itemsTable->setRowCount(0);
    int row = m_visitTable->currentRow();
    if (row < 0) return;

    QString saleId = m_visitTable->item(row, 0)->text();

    QSqlQuery q;
    q.prepare("SELECT product_name, qty, price, subtotal FROM sale_items WHERE sale_id = :sid");
    q.bindValue(":sid", saleId);
    q.exec();

    int r = 0;
    while(q.next()) {
        m_itemsTable->insertRow(r);
        m_itemsTable->setItem(r, 0, new QTableWidgetItem(q.value(0).toString()));
        m_itemsTable->setItem(r, 1, new QTableWidgetItem(q.value(1).toString()));
        m_itemsTable->setItem(r, 2, new QTableWidgetItem(q.value(2).toString()));
        m_itemsTable->setItem(r, 3, new QTableWidgetItem(q.value(3).toString()));
        r++;
    }
}

void CustomerHistoryDialog::onPrintReport() {
    double totalBilledRange = 0;
    double totalPaidRange = 0;
    double currentGlobalDebt = 0;

    // 1. Get Current Final Debt
    QSqlQuery debtQ;
    debtQ.exec(QString("SELECT total_debt FROM customers WHERE id=%1").arg(m_customerId));
    if(debtQ.next()) currentGlobalDebt = debtQ.value(0).toDouble();

    // 2. Calculate Opening Balance
    double netChangeSinceStart = 0;
    QSqlQuery historyQ;
    historyQ.prepare("SELECT SUM(total_amount - paid_amount) FROM sales WHERE customer_id = :cid AND date(timestamp) >= :d1");
    historyQ.bindValue(":cid", m_customerId);
    historyQ.bindValue(":d1", m_dateFrom->date().toString("yyyy-MM-dd"));
    if (historyQ.exec() && historyQ.next()) {
        netChangeSinceStart = historyQ.value(0).toDouble();
    }
    double runningBalance = currentGlobalDebt - netChangeSinceStart;

    // 3. Get Shop Details
    QString shopName = "Syed's Shop"; // Clean Fallback
    QString shopAddress = "Market";

    QSqlQuery shopQ;
    if (shopQ.exec("SELECT shop_name, address FROM settings ORDER BY id DESC LIMIT 1")) {
        if (shopQ.next()) {
             shopName = shopQ.value(0).toString();
             shopAddress = shopQ.value(1).toString();
        }
    }

    // 4. Prepare HTML
    QString fileName = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation) + "/FullHistory_" + m_customerName + ".html";
    QFile file(fileName);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) return;

    QTextStream out(&file);
    out << "<html><head><style>"
        << "body { font-family: Arial, sans-serif; padding: 20px; font-size: 12px; }"
        << "h1, h3 { color: #2c3e50; margin: 5px; }"
        << ".header-box { text-align: center; border-bottom: 2px solid #2c3e50; padding-bottom: 10px; margin-bottom: 20px; }"
        << "table { width: 100%; border-collapse: collapse; margin-top: 10px; }"
        << "th { background-color: #34495e; color: white; padding: 8px; text-align: left; }"
        << "td { border: 1px solid #ddd; padding: 6px; vertical-align: top; }"
        << ".items-cell { font-size: 11px; color: #555; }"
        << ".amount { text-align: right; }"
        << ".debt-red { color: red; font-weight: bold; }"
        << ".debt-green { color: green; font-weight: bold; }"
        << ".balance-col { font-weight: bold; color: #2c3e50; }"
        << ".summary-box { float: right; width: 300px; border: 2px solid #2c3e50; padding: 10px; margin-top: 20px; background: #f9f9f9; }"
        << "</style></head><body>";

    out << "<div class='header-box'>";
    out << "<h1>" << shopName << "</h1>";
    out << "<p>" << shopAddress << "</p>";
    out << "<h3>Customer Ledger: " << m_customerName << "</h3>";
    out << "<p>Statement Period: <b>" << m_dateFrom->date().toString("dd MMM yyyy")
        << "</b> to <b>" << m_dateTo->date().toString("dd MMM yyyy") << "</b></p>";

    out << "<p style='text-align: right;'><b>Opening Balance: Rs. " << runningBalance << "</b></p>";
    out << "</div>";

    out << "<table>";
    out << "<tr>"
        << "<th width='15%'>Date / Invoice</th>"
        << "<th width='30%'>Items</th>"
        << "<th width='10%' class='amount'>Bill</th>"
        << "<th width='10%' class='amount'>Paid</th>"
        << "<th width='15%' class='amount'>Change</th>"
        << "<th width='15%' class='amount'>Remaining Total Debt</th>"
        << "</tr>";

    // 5. Fetch Transactions
    QSqlQuery q;
    q.prepare("SELECT id, timestamp, total_amount, paid_amount FROM sales "
              "WHERE customer_id = :cid "
              "AND date(timestamp) BETWEEN :d1 AND :d2 "
              "ORDER BY timestamp ASC");

    q.bindValue(":cid", m_customerId);
    q.bindValue(":d1", m_dateFrom->date().toString("yyyy-MM-dd"));
    q.bindValue(":d2", m_dateTo->date().toString("yyyy-MM-dd"));
    q.exec();

    while (q.next()) {
        QString saleId = q.value(0).toString();
        QString dateStr = QDateTime::fromString(q.value(1).toString(), "yyyy-MM-dd HH:mm:ss").toString("dd-MM-yy hh:mm AP");
        double total = q.value(2).toDouble();
        double paid = q.value(3).toDouble();

        double balanceChange = total - paid;
        runningBalance += balanceChange;

        totalBilledRange += total;
        totalPaidRange += paid;

        // Fetch Items
        QString itemListHtml = "";
        QSqlQuery qItems;
        qItems.prepare("SELECT product_name, qty, price, subtotal FROM sale_items WHERE sale_id = :sid");
        qItems.bindValue(":sid", saleId);
        qItems.exec();

        while(qItems.next()){
            itemListHtml += "<b>" + qItems.value(0).toString() + "</b> (" + qItems.value(1).toString() + " x " + qItems.value(2).toString() + ") = " + qItems.value(3).toString() + "<br>";
        }

        if (itemListHtml.isEmpty() && total == 0 && paid > 0) {
            itemListHtml = "<span style='color: #27ae60; font-weight: bold; font-style: italic;'>Previous Loan Payment / Udhaar Received</span>";
        }

        out << "<tr>";
        out << "<td><b>" << dateStr << "</b><br><small>INV-" << saleId << "</small></td>";
        out << "<td class='items-cell'>" << itemListHtml << "</td>";
        out << "<td class='amount'>Rs. " << total << "</td>";
        out << "<td class='amount'>Rs. " << paid << "</td>";

        // Change Column
        if (balanceChange > 0) {
            out << "<td class='amount debt-red'>+ " << balanceChange << "</td>";
        } else if (balanceChange < 0) {
            out << "<td class='amount debt-green'>" << balanceChange << "</td>";
        } else {
            out << "<td class='amount'>-</td>";
        }

        // REMAINING TOTAL DEBT COLUMN
        out << "<td class='amount balance-col'>Rs. " << runningBalance << "</td>";

        out << "</tr>";
    }

    out << "</table>";

    // 6. Summary Logic (Dynamic Label)
    QString finalLabel = "Net Closing Balance: Rs. " + QString::number(currentGlobalDebt);
    if (currentGlobalDebt > 0) {
        finalLabel += " <small>(Debt)</small>"; // Only show (Debt) if > 0
    }

    out << "<div class='summary-box'>";
    out << "<p>Total Bill (This Period): <b>Rs. " << totalBilledRange << "</b></p>";
    out << "<p>Total Paid (This Period): <b>Rs. " << totalPaidRange << "</b></p>";
    out << "<hr>";
    out << "<h3 style='text-align:right; color:red;'>" << finalLabel << "</h3>";
    out << "</div>";

    out << "</body></html>";
    file.close();
    QDesktopServices::openUrl(QUrl::fromLocalFile(fileName));
}