#include <QSplitter>
#include <QShortcut>
#include <QInputDialog>
#include <QJsonArray>
#include <QJsonDocument>
#include "PosWidget.h"
#include "../../db/DatabaseManager.h"
#include "PaymentDialog.h"
#include "SelectCustomerDialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QMessageBox>
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>
#include <QDesktopServices>
#include <QUrl>
#include <QUrlQuery> // <--- Added for safe WhatsApp links
#include <QFile>
#include <QTextStream>
#include <QDir>
#include <QStandardPaths>
#include <QDateTime>

PosWidget::PosWidget(QWidget *parent) : QWidget(parent) {
    setupUI();
    m_searchTimer = new QTimer(this);
    m_searchTimer->setSingleShot(true);
    connect(m_searchTimer, &QTimer::timeout, this, &PosWidget::executeSearch);

    updateProductTable();

    m_selectedCustomerId = 0;
}

void PosWidget::setupUI() {
    auto split = new QSplitter;
    auto root = new QVBoxLayout(this);
    root->addWidget(split);
    auto pane = [split](QString title){
        auto box = new QFrame;
        box->setObjectName("panel");
        split->addWidget(box);
        auto layout = new QVBoxLayout(box);
        layout->setContentsMargins(16,16,16,16);
        layout->setSpacing(12);
        auto caption = new QLabel(title);
        caption->setObjectName("heading");
        layout->addWidget(caption);
        return layout;
    };
    auto grid = [](QVBoxLayout *layout,QStringList headers) {
        auto t=new QTableWidget(0,headers.size());
        t->setHorizontalHeaderLabels(headers);
        t->setSelectionBehavior(QAbstractItemView::SelectRows);
        t->setSelectionMode(QAbstractItemView::SingleSelection);
        t->setEditTriggers(QAbstractItemView::NoEditTriggers);
        t->setShowGrid(false);
        t->verticalHeader()->hide();
        t->verticalHeader()->setDefaultSectionSize(46);
        t->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
        t->setAlternatingRowColors(true);
        layout->addWidget(t,1);
        return t;
    };
    auto button = [this](QLayout *layout,QString text,auto fn){
        auto b=new QPushButton(text);
        layout->addWidget(b);
        connect(b,&QPushButton::clicked,this,fn);
        return b;
    };
    auto catalog=pane("Product catalog");
    m_searchBar=new QLineEdit;
    m_searchBar->setPlaceholderText("Scan barcode or search products    /    Ctrl+K");
    m_searchBar->setClearButtonEnabled(true);
    catalog->addWidget(m_searchBar);
    m_productTable=grid(catalog,{"Barcode","Product","Price","Stock"});
    m_productTable->horizontalHeader()->setSectionResizeMode(3,QHeaderView::ResizeToContents);
    connect(m_searchBar,&QLineEdit::textChanged,this,&PosWidget::onSearchProduct);
    connect(m_searchBar,&QLineEdit::returnPressed,this,[this]{
        auto code=m_searchBar->text().trimmed();
        if(code.isEmpty()) return;
        executeSearch();
        if(!m_productTable->rowCount() || m_productTable->item(0,0)->text()!=code){
            QMessageBox::information(this,"Barcode","No exact match. Select a product to add it.");
            return;
        }
        m_productTable->selectRow(0);
        onAddToBill();
        m_searchBar->clear();
        executeSearch();
    });
    connect(m_productTable,&QTableWidget::cellDoubleClicked,this,&PosWidget::onAddToBill);
    button(catalog,"+  Add selected product",&PosWidget::onAddToBill);
    auto basket=pane("Current sale");
    split->setChildrenCollapsible(false);
    split->setSizes({530,460});
    auto account=new QHBoxLayout;
    basket->addLayout(account);
    m_lblCustomerName=new QLabel("Walk-in");
    m_lblCustomerName->setTextFormat(Qt::PlainText);
    m_lblCustomerName->setWordWrap(true);
    account->addWidget(m_lblCustomerName,1);
    button(account,"Customer",&PosWidget::onSelectCustomer);
    button(account,"Walk-in",[this]{
        m_selectedCustomerId=0;
        m_selectedCustomerName.clear();
        m_lblCustomerName->setText("Walk-in");
    });
    m_cartTable=grid(basket,{"Item","Qty","Unit","Total"});
    m_cartTable->horizontalHeader()->setSectionResizeMode(1,QHeaderView::ResizeToContents);
    auto edit=new QHBoxLayout;
    basket->addLayout(edit);
    button(edit,"−",[this]{adjust(-1);});
    button(edit,"+",[this]{adjust(1);});
    button(edit,"Remove",&PosWidget::onRemoveItem);
    button(edit,"Hold",&PosWidget::park);
    held=button(edit,"Held",&PosWidget::resume);
    m_totalLabel=new QLabel;
    m_totalLabel->setObjectName("heading");
    basket->addWidget(m_totalLabel);
    checkout=button(basket,"Take payment    F9",&PosWidget::onCheckoutClicked);
    checkout->setObjectName("primary");
    auto pay=new QShortcut(QKeySequence(Qt::Key_F9),this);
    connect(pay,&QShortcut::activated,checkout,&QPushButton::click);
    auto search=new QShortcut(QKeySequence("Ctrl+K"),this);
    connect(search,&QShortcut::activated,this,[this]{m_searchBar->setFocus();m_searchBar->selectAll();});
    calculateTotals();
}

void PosWidget::refresh(){
    executeSearch();
    calculateTotals();
    m_searchBar->setFocus();
}
void PosWidget::onSearchProduct(){m_searchTimer->start(150);}
void PosWidget::executeSearch(){updateProductTable(m_searchBar->text().trimmed());}

void PosWidget::updateProductTable(const QString &filter){
    m_productTable->setRowCount(0);
    QSqlQuery q;
    q.prepare("SELECT barcode,name,sell_price,stock_qty FROM products WHERE barcode LIKE ? OR name LIKE ? "
              "ORDER BY barcode=? DESC,name LIMIT 200");
    q.addBindValue("%"+filter+"%");
    q.addBindValue("%"+filter+"%");
    q.addBindValue(filter);
    if(!q.exec()) return;
    while(q.next()){
        int r=m_productTable->rowCount();
        m_productTable->insertRow(r);
        for(int c=0;c<4;++c){
            auto item=new QTableWidgetItem(c==2?QString::number(q.value(c).toDouble(),'f',2):q.value(c).toString());
            item->setToolTip(item->text());
            if(c==3 && q.value(c).toInt()<5) item->setForeground(QColor("#c13f24"));
            m_productTable->setItem(r,c,item);
        }
    }
}

void PosWidget::onAddToBill(){
    int r=m_productTable->currentRow();
    if(r<0) return;
    auto code=m_productTable->item(r,0)->text();
    for(int i=0;i<m_cartItems.size();++i) if(m_cartItems[i].barcode==code){
        m_cartTable->selectRow(i);
        adjust(1);
        return;
    }
    double price=m_productTable->item(r,2)->text().toDouble();
    if(code.isEmpty() || price<=0 || m_productTable->item(r,3)->text().toInt()<1){
        QMessageBox::warning(this,"Unavailable","Check barcode, price and stock in Inventory.");
        return;
    }
    m_cartItems.append(CartItem{code,m_productTable->item(r,1)->text(),price,1,price});
    updateCartTable();
    m_cartTable->selectRow(m_cartItems.size()-1);
    calculateTotals();
}
void PosWidget::adjust(int delta){
    int r=m_cartTable->currentRow();
    if(r<0) return;
    auto &item=m_cartItems[r];
    if(item.qty+delta<1) return onRemoveItem();
    QSqlQuery q;
    q.prepare("SELECT stock_qty FROM products WHERE barcode=?");
    q.addBindValue(item.barcode);
    if(delta>0 && (!q.exec() || !q.next() || q.value(0).toInt()<item.qty+delta)){
        QMessageBox::warning(this,"Stock limit","No more units available.");
        return;
    }
    item.qty+=delta;
    item.subtotal=item.qty*item.price;
    updateCartTable();
    m_cartTable->selectRow(r);
    calculateTotals();
}
void PosWidget::clearCart(){
    m_cartItems.clear();
    m_selectedCustomerId=0;
    m_selectedCustomerName.clear();
    m_lblCustomerName->setText("Walk-in");
    updateCartTable();
    calculateTotals();
}
void PosWidget::park(){
    if(m_cartItems.isEmpty()) return;
    QJsonArray lines;
    for(const auto &item:m_cartItems) lines.append(QJsonArray{item.barcode,item.qty});
    QSqlQuery q;
    q.prepare("INSERT INTO held_orders(customer,label,cart) VALUES(?,?,?)");
    q.addBindValue(m_selectedCustomerId);
    q.addBindValue(m_lblCustomerName->text());
    q.addBindValue(QJsonDocument(lines).toJson(QJsonDocument::Compact));
    if(!q.exec()){QMessageBox::warning(this,"Hold","Could not save cart.");return;}
    clearCart();
}
void PosWidget::resume(){
    if(!m_cartItems.isEmpty()){
        QMessageBox::information(this,"Held sales","Hold the current sale first.");
        return;
    }
    QSqlQuery q("SELECT id,label,datetime(created,'localtime'),customer,cart FROM held_orders ORDER BY id DESC");
    QStringList labels;
    QList<QVariantList> orders;
    while(q.next()){
        labels << "#"+q.value(0).toString()+"   "+q.value(1).toString()+"    "+q.value(2).toString();
        orders.append(QVariantList{q.value(0),q.value(1),q.value(3),q.value(4)});
    }
    if(labels.isEmpty()) return;
    auto choice=QInputDialog::getItem(this,"Held sales","Resume with current prices and stock",labels,0,false);
    if(choice.isEmpty()) return;
    auto order=orders[labels.indexOf(choice)];
    QList<CartItem> cart;
    for(const auto &line:QJsonDocument::fromJson(order[3].toByteArray()).array()){
        auto pair=line.toArray();
        if(pair.size()!=2) return;
        auto code=pair[0].toString();
        int qty=pair[1].toInt();
        q.prepare("SELECT name,sell_price,stock_qty FROM products WHERE barcode=?");
        q.addBindValue(code);
        if(!q.exec() || !q.next() || qty<1 || q.value(2).toInt()<qty || q.value(1).toDouble()<=0){
            QMessageBox::warning(this,"Cannot resume","Check price and availability for "+code);
            return;
        }
        double price=q.value(1).toDouble();
        cart.append(CartItem{code,q.value(0).toString(),price,qty,price*qty});
    }
    q.prepare("DELETE FROM held_orders WHERE id=?");
    q.addBindValue(order[0]);
    if(cart.empty() || !q.exec() || q.numRowsAffected()!=1) return;
    m_selectedCustomerId=order[2].toInt();
    m_selectedCustomerName=order[1].toString();
    m_lblCustomerName->setText(m_selectedCustomerName);
    m_cartItems=cart;
    updateCartTable();
    calculateTotals();
}

void PosWidget::updateCartTable() {
    m_cartTable->setRowCount(0);
    int row = 0;
    for (const auto &item : m_cartItems) {
        m_cartTable->insertRow(row);
        m_cartTable->setItem(row, 0, new QTableWidgetItem(item.name));
        m_cartTable->setItem(row, 1, new QTableWidgetItem(QString::number(item.qty)));
        m_cartTable->setItem(row, 2, new QTableWidgetItem(QString::number(item.price,'f',2)));
        m_cartTable->setItem(row, 3, new QTableWidgetItem(QString::number(item.subtotal,'f',2)));
        row++;
    }
}

void PosWidget::calculateTotals() {
    double total = 0;
    for (const auto &i : m_cartItems) total += i.subtotal;
    int units=0;
    for (const auto &i:m_cartItems) units+=i.qty;
    m_totalLabel->setText(QString("%1 units     /     Rs. %2").arg(units).arg(total,0,'f',2));
    checkout->setEnabled(units>0);
    QSqlQuery count("SELECT count(*) FROM held_orders");
    if(count.next()) held->setText("Held ("+count.value(0).toString()+")");
}

void PosWidget::onRemoveItem() {
    int row = m_cartTable->currentRow();
    if (row >= 0) {
        m_cartItems.removeAt(row);
        updateCartTable();
        calculateTotals();
    }
}

void PosWidget::onSelectCustomer() {
    SelectCustomerDialog dlg(this);
    if (dlg.exec() == QDialog::Accepted) {
        m_selectedCustomerId = dlg.getSelectedId();
        m_selectedCustomerName = dlg.getSelectedName();
        m_lblCustomerName->setText(m_selectedCustomerName);
    }
}

void PosWidget::onCheckoutClicked() {
    if (m_cartItems.isEmpty()) return;

    double billTotal = 0;
    for (auto &item : m_cartItems) billTotal += item.subtotal;

    int custId = 0;
    QString custName = "Walk-in Customer";
    QString custPhone = ""; // Store phone for WhatsApp
    double oldDebt = 0;

    // 1. Get Customer Details
    if (m_selectedCustomerId > 0) {
        custId = m_selectedCustomerId;
        custName = m_selectedCustomerName;
        QSqlQuery q;
        q.exec(QString("SELECT total_debt, phone FROM customers WHERE id=%1").arg(custId));
        if(!q.next()){ QMessageBox::warning(this,"Customer","Select an existing customer."); return; }
        {
            oldDebt = q.value(0).toDouble();
            custPhone = q.value(1).toString();
        }
    }

    PaymentDialog dlg(billTotal, custId, custName, oldDebt, this);
    if (dlg.exec() == QDialog::Accepted) {
        double tendered = dlg.getCashPaid();
        QString mode = dlg.getPaymentMode();
        double grandTotal = qRound64((billTotal + oldDebt) * 100) / 100.0;
        double paid = qMin(tendered, grandTotal);
        double change = qRound64((tendered - paid) * 100) / 100.0;
        double newBalance = qRound64((grandTotal - paid) * 100) / 100.0;
        double finalDebt = (newBalance > 0) ? newBalance : 0;

        // 2. Save to Database
        auto db = QSqlDatabase::database();
        auto failed = [this, &db](bool rollback) {
            if (rollback) db.rollback();
            QMessageBox::critical(this, "Sale not confirmed",
                "Check stock and database access. Reconcile any external payment before retrying. Do not charge twice.");
        };
        if (!db.transaction()) return failed(false);

        QSqlQuery qSale;
        qSale.prepare("INSERT INTO sales (timestamp, customer_id, total_amount, paid_amount, payment_mode) VALUES (datetime('now'), :cid, :total, :paid, :mode)");
        qSale.bindValue(":cid", custId);
        qSale.bindValue(":total", billTotal);
        qSale.bindValue(":paid", paid);
        qSale.bindValue(":mode", mode);
        if (!qSale.exec() || qSale.numRowsAffected() != 1) return failed(true);
        int saleId = qSale.lastInsertId().toInt();

        QString receiptMethod = mode;
        if (dlg.split()) {
            auto card = qRound64(dlg.cardAmount()*100);
            auto cash = qRound64(paid*100)-card;
            QSqlQuery tender;
            tender.prepare("INSERT INTO split_tenders(sale_id,cash_cents,card_cents) VALUES(?,?,?)");
            tender.addBindValue(saleId);
            tender.addBindValue(cash);
            tender.addBindValue(card);
            if (!tender.exec()) return failed(true);
            receiptMethod = QString("Cash %1 + Card %2").arg(cash/100.0,0,'f',2).arg(card/100.0,0,'f',2);
        }
        for (const auto &item : m_cartItems) {
            QSqlQuery qItem;
            qItem.prepare("INSERT INTO sale_items (sale_id, product_id, product_name, qty, price, subtotal) VALUES (:sid, :pid, :name, :qty, :price, :sub)");
            qItem.bindValue(":sid", saleId);
            qItem.bindValue(":pid", item.barcode);
            qItem.bindValue(":name", item.name);
            qItem.bindValue(":qty", item.qty);
            qItem.bindValue(":price", item.price);
            qItem.bindValue(":sub", item.subtotal);
            if (!qItem.exec() || qItem.numRowsAffected() != 1) return failed(true);

            QSqlQuery qStock;
            qStock.prepare("UPDATE products SET stock_qty = stock_qty - :qty WHERE barcode = :code AND stock_qty >= :qty");
            qStock.bindValue(":qty", item.qty);
            qStock.bindValue(":code", item.barcode);
            if (!qStock.exec() || qStock.numRowsAffected() != 1) return failed(true);
        }

        if (custId > 0) {
            QSqlQuery qDebt;
            qDebt.prepare("UPDATE customers SET total_debt = :d, last_payment_date = datetime('now') WHERE id = :id");
            qDebt.bindValue(":d", finalDebt);
            qDebt.bindValue(":id", custId);
            if (!qDebt.exec() || qDebt.numRowsAffected() != 1) return failed(true);
        }
        if (!db.commit()) return failed(true);

        // 3. Update UI & Shout to Dashboard
        updateProductTable();
        emit databaseUpdated();

        // 4. ASK THE SHOPKEEPER: PRINT OR WHATSAPP?
        QMessageBox msgBox(this);
        msgBox.setWindowTitle("Sale Complete");
        msgBox.setText("Transaction saved successfully.\nHow do you want to provide the receipt?");
        msgBox.setIcon(QMessageBox::Question);

        QPushButton *btnPrint = msgBox.addButton("🖨 Print Receipt", QMessageBox::ActionRole);
        QPushButton *btnWhatsApp = msgBox.addButton("📱 WhatsApp", QMessageBox::ActionRole);
        QPushButton *btnClose = msgBox.addButton("Close", QMessageBox::RejectRole);

        msgBox.exec();

        if (msgBox.clickedButton() == btnPrint) {
            // --- GENERATE HTML PDF ---
            QString receiptPath = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation) + "/receipt_" + QString::number(saleId) + ".html";
            QFile file(receiptPath);
            if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
                QTextStream out(&file);
                QString shopName = "DukanPro Store";
                QSqlQuery shopQ("SELECT shop_name FROM settings WHERE id=1");
                if(shopQ.next()) shopName = shopQ.value(0).toString();

                out << "<html><head><style>body { font-family: monospace; width: 300px; margin: auto; border: 1px dashed #000; padding: 15px; } h2 { text-align: center; margin: 0; } table { width: 100%; border-collapse: collapse; margin-top: 10px; } th { border-bottom: 1px solid #000; text-align: left; } td { text-align: left; padding: 4px 0; } .right { text-align: right; } .line { border-top: 1px solid #000; margin: 10px 0; } .bold { font-weight: bold; }</style></head><body>";
                out << "<h2>" << shopName.toHtmlEscaped() << "</h2>";
                out << "<p style='text-align:center'>Receipt #: " << saleId << "<br>" << QDateTime::currentDateTime().toString("dd-MMM-yyyy hh:mm AP") << "</p><hr>";
                out << "<p><b>Customer:</b> " << custName.toHtmlEscaped() << "</p>";
                out << "<table><tr><th>Item</th><th>Qty</th><th class='right'>Total</th></tr>";
                for (const auto &item : m_cartItems) {
                    out << "<tr><td>" << item.name.toHtmlEscaped() << "</td><td>" << item.qty << "</td><td class='right'>" << item.subtotal << "</td></tr>";
                }
                out << "</table><div class='line'></div><table>";
                out << "<tr><td>Current Bill:</td><td class='right'>" << billTotal << "</td></tr>";
                if (custId > 0) {
                    out << "<tr><td>Prev Balance:</td><td class='right'>" << oldDebt << "</td></tr>";
                    out << "<tr class='bold'><td>Grand Total:</td><td class='right'>" << grandTotal << "</td></tr>";
                }
                out << "<tr><td>Method</td><td>" << receiptMethod << "</td></tr>";
                if (change > 0) out << "<tr><td>Change</td><td>" << change << "</td></tr>";
                out << "<tr><td>Paid:</td><td class='right'>" << paid << "</td></tr>";
                if (custId > 0) out << "<tr class='bold'><td>Balance:</td><td class='right'>" << newBalance << "</td></tr>";
                out << "</table><br><p style='text-align:center'>Thank You!</p></body></html>";
                file.close();
                QDesktopServices::openUrl(QUrl::fromLocalFile(receiptPath));
            }
        }
        else if (msgBox.clickedButton() == btnWhatsApp) {
            // --- GENERATE WHATSAPP TEXT ---
            QString shopName = "DukanPro Store"; // Default
            QSqlQuery shopQ("SELECT shop_name FROM settings WHERE id=1");
            if(shopQ.next()) shopName = shopQ.value(0).toString();

            // Bold Title using Asterisks (*)
            QString text = "*" + shopName + "*\n";
            text += "Receipt #: " + QString::number(saleId) + "\n";
            text += "Date: " + QDateTime::currentDateTime().toString("dd-MMM-yyyy hh:mm AP") + "\n";
            text += "Customer: " + custName + "\n";
            text += "-------------------\n";

            // Loop Items
            for (const auto &item : m_cartItems) {
                // Example: Milk (2) : 200
                text += item.name + " (" + QString::number(item.qty) + ") : " + QString::number(item.subtotal,'f',2) + "\n";
            }
            text += "-------------------\n";

            // Math
            text += "Current Bill: " + QString::number(billTotal) + "\n";
            if (custId > 0) {
                text += "Prev Balance: " + QString::number(oldDebt) + "\n";
                text += "*Grand Total: " + QString::number(grandTotal) + "*\n";
            }
            text += "Method: " + receiptMethod + "\n";
            if (change > 0) text += "Change: " + QString::number(change, 'f', 2) + "\n";
            text += "Paid: " + QString::number(paid) + "\n";
            if (custId > 0) {
                text += "Remaining: " + QString::number(newBalance) + "\n";
            }
            text += "\nThank you for your business!";

            // Prepare Phone Number (Remove spaces, convert 0 to 92)
            if (custPhone.isEmpty()) custPhone = "00000000000"; // Fallback
            if (custPhone.startsWith("0")) custPhone.replace(0, 1, "92");
            custPhone = custPhone.remove(" ").remove("-");

            // Open WhatsApp Web
            QUrl url("https://wa.me/" + custPhone);
            QUrlQuery query;
            query.addQueryItem("text", text);
            url.setQuery(query);

            QDesktopServices::openUrl(url);
        }

        clearCart();
        m_searchBar->clear();
        refresh();
    }
}
