#include "db/Returns.h"
#include "Dashboard.h"
#include "../inventory/InventoryWidget.h"
#include "../inventory/CustomerWidget.h"
#include "../settings/SettingsWidget.h"
#include "../pos/PosWidget.h"
#include <QtWidgets>
#include <QSqlQuery>

namespace {
QString money(double value) {
    return "Rs. " + QLocale(QLocale::English).toString(value,'f',2);
}
QLabel *label(QString text, QString style = "hint") {
    auto l = new QLabel(text);
    l->setTextFormat(Qt::PlainText);
    l->setObjectName(style);
    return l;
}
QVBoxLayout *panel(QLayout *host, QString title) {
    auto box = new QFrame;
    box->setObjectName("panel");
    host->addWidget(box);
    auto layout = new QVBoxLayout(box);
    layout->setContentsMargins(18,16,18,16);
    layout->setSpacing(12);
    layout->addWidget(label(title,"heading"));
    return layout;
}
QTableWidget *table(QLayout *host, QStringList headers) {
    auto t = new QTableWidget(0,headers.size());
    t->setHorizontalHeaderLabels(headers);
    t->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    t->verticalHeader()->hide();
    t->verticalHeader()->setDefaultSectionSize(42);
    t->setSelectionBehavior(QAbstractItemView::SelectRows);
    t->setSelectionMode(QAbstractItemView::SingleSelection);
    t->setEditTriggers(QAbstractItemView::NoEditTriggers);
    t->setShowGrid(false);
    host->addWidget(t);
    return t;
}
void row(QTableWidget *t, QStringList cells) {
    int r = t->rowCount();
    t->insertRow(r);
    for(int i=0;i<cells.size();++i) {
        auto item = new QTableWidgetItem(cells[i]);
        item->setToolTip(cells[i]);
        t->setItem(r,i,item);
    }
}
class Overview : public QWidget {
    QList<QLabel*> stats;
    QTableWidget *recent, *stock;
    QHBoxLayout *days;
public:
    Overview() {
        auto root = new QVBoxLayout(this);
        root->setSpacing(16);
        auto cards = new QHBoxLayout;
        root->addLayout(cards);
        for (QString name : {"Sales today","Orders today","Outstanding","Low stock"}) {
            auto layout = panel(cards,name);
            auto amount = label("","title");
            amount->setStyleSheet("color:#087b65;font-size:21px");
            amount->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Preferred);
            layout->addWidget(amount);
            stats << amount;
        }
        days = new QHBoxLayout;
        panel(root,"Sales   /   Last seven days")->addLayout(days);
        auto bottom = new QHBoxLayout;
        root->addLayout(bottom,1);
        recent = table(panel(bottom,"Latest transactions"),{"Receipt","Method","Paid"});
        stock = table(panel(bottom,"Restock soon"),{"Product","Units left"});
        bottom->setStretch(0,3);
        bottom->setStretch(1,2);
    }
    void refresh() {
        QSqlQuery q("SELECT coalesce(sum(total_amount),0),count(CASE WHEN total_amount>0 THEN 1 END),"
                    "(SELECT sum(total_debt) FROM customers),(SELECT count(*) FROM products WHERE stock_qty<5) "
                    "FROM sales WHERE timestamp>=datetime(date('now','localtime'),'utc') AND payment_mode!='Debt Payment'");
        if (q.next()) for(int i=0;i<4;++i) {
            auto value = i%2 ? q.value(i).toString() : money(q.value(i).toDouble());
            stats[i]->setText(value);
            stats[i]->setToolTip(value);
        }
        recent->setRowCount(0);
        q.exec("SELECT id,payment_mode,paid_amount FROM sales ORDER BY id DESC LIMIT 20");
        while(q.next()) row(recent,{"#"+q.value(0).toString(),q.value(1).toString(),money(q.value(2).toDouble())});
        stock->setRowCount(0);
        q.exec("SELECT name,stock_qty FROM products WHERE stock_qty<5 ORDER BY stock_qty,name LIMIT 50");
        while(q.next()) row(stock,{q.value(0).toString(),q.value(1).toString()});
        while(auto item=days->takeAt(0)){ delete item->widget(); delete item; }
        QMap<QDate,double> totals;
        double peak=1;
        q.exec("SELECT date(timestamp,'localtime'),sum(total_amount) FROM sales "
               "WHERE timestamp>=datetime(date('now','localtime','-6 days'),'utc') GROUP BY 1");
        while(q.next()){
            totals[q.value(0).toDate()] = q.value(1).toDouble();
            peak=qMax(peak,qAbs(q.value(1).toDouble()));
        }
        for(int i=6;i>=0;--i){
            auto date=QDate::currentDate().addDays(-i);
            auto column=new QWidget;
            auto stack=new QVBoxLayout(column);
            stack->setContentsMargins(2,0,2,0);
            stack->addStretch();
            auto value=label(QString::number(totals[date],'f',0));
            value->setAlignment(Qt::AlignCenter);
            stack->addWidget(value);
            auto bar=new QFrame;
            bar->setFixedHeight(5+int(85*qAbs(totals[date])/peak));
            bar->setStyleSheet(totals[date]<0?"background:#c75a45;border-radius:3px":i ? "background:#a3e0d0;border-radius:3px" : "background:#087b65;border-radius:3px");
            stack->addWidget(bar);
            auto caption=label(date.toString("ddd dd"));
            caption->setAlignment(Qt::AlignCenter);
            stack->addWidget(caption);
            column->setToolTip(date.toString()+"   "+money(totals[date]));
            days->addWidget(column,1);
        }
    }
};

class Ledger : public QWidget {
    QDateEdit *from,*until;
    QLineEdit *find;
    QLabel *summary;
    QTableWidget *entries;
    QComboBox *method;
public:
    Ledger() {
        auto root=new QVBoxLayout(this);
        auto filters=new QHBoxLayout;
        root->addLayout(filters);
        from=new QDateEdit(QDate::currentDate().addDays(-29));
        until=new QDateEdit(QDate::currentDate());
        for(auto edit : {from,until}) {
            edit->setCalendarPopup(true);
            edit->setDisplayFormat("dd MMM yyyy");
            filters->addWidget(edit);
            connect(edit,&QDateEdit::dateChanged,this,[this]{refresh();});
        }
        method=new QComboBox;
        method->addItems({"All methods","Cash","Card","Cash + Card","EasyPaisa","JazzCash","Bank Transfer","Debt Payment","Cash refund"});
        filters->addWidget(method);
        find=new QLineEdit;
        find->setPlaceholderText("Receipt # or customer");
        find->setClearButtonEnabled(true);
        filters->addWidget(find,1);
        auto save=new QPushButton("Export CSV");
        filters->addWidget(save);
        summary=label("","heading");
        root->addWidget(summary);
        entries=table(root,{"Receipt","Date","Customer","Method","Sale","Paid"});
        auto details=new QPushButton("Open selected receipt");
        root->addWidget(details);
        connect(details,&QPushButton::clicked,this,[this]{receipt();});
        connect(entries,&QTableWidget::cellDoubleClicked,this,[this]{receipt();});
        connect(method,&QComboBox::currentIndexChanged,this,[this]{refresh();});
        auto delay=new QTimer(this);
        delay->setSingleShot(true);
        connect(find,&QLineEdit::textChanged,this,[delay]{delay->start(180);});
        connect(delay,&QTimer::timeout,this,[this]{refresh();});
        connect(save,&QPushButton::clicked,this,[this]{
            refresh();
            auto path=QFileDialog::getSaveFileName(this,"Export visible transactions","transactions.csv","CSV (*.csv)");
            if(path.isEmpty()) return;
            QSaveFile file(path);
            if(!file.open(QIODevice::WriteOnly)) return warn();
            for(int r=-1;r<entries->rowCount();++r) {
                QStringList fields;
                for(int c=0;c<6;++c) {
                    auto s=(r<0?entries->horizontalHeaderItem(c):entries->item(r,c))->text();
                    if(!s.trimmed().isEmpty() && QString("=+-@").contains(s.trimmed().front())) s.prepend("'");
                    fields << "\""+s.replace("\"","\"\"")+"\"";
                }
                auto line=(fields.join(",")+"\r\n").toUtf8();
                if(file.write(line)!=line.size()) return warn();
            }
            if(!file.commit()) warn();
        });
    }
    void warn(){ QMessageBox::warning(this,"Transactions","Unable to complete this operation."); }
    void receipt(){
        int r=entries->currentRow();
        if(r<0) return;
        QDialog dialog(this);
        dialog.setWindowTitle("Receipt #"+entries->item(r,0)->text());
        auto layout=new QVBoxLayout(&dialog);
        layout->addWidget(label(entries->item(r,2)->text()+"   /   "+entries->item(r,3)->text(),"heading"));
        auto lines=table(layout,{"Item","Qty","Unit","Total"});
        QSqlQuery q;
        q.prepare("SELECT product_name,qty,price,subtotal FROM sale_items WHERE sale_id=?");
        q.addBindValue(entries->item(r,0)->text());
        if(!q.exec()) return warn();
        while(q.next()) row(lines,{q.value(0).toString(),q.value(1).toString(),money(q.value(2).toDouble()),money(q.value(3).toDouble())});
        layout->addWidget(label("Sale    Rs. "+entries->item(r,4)->text()+"       Paid    Rs. "+entries->item(r,5)->text(),"heading"));
        q.prepare("SELECT cash_cents,card_cents FROM split_tenders WHERE sale_id=?");
        q.addBindValue(entries->item(r,0)->text());
        if(q.exec() && q.next()) layout->addWidget(label("Cash "+money(q.value(0).toDouble()/100)+
            "     Card "+money(q.value(1).toDouble()/100)));
        auto id=entries->item(r,0)->text().toLongLong();
        q.prepare("SELECT original,refund,reason FROM cash_returns WHERE original=? OR refund=?");
        q.addBindValue(id);
        q.addBindValue(id);
        if(!q.exec()) return warn();
        if(q.next()) {
            layout->addWidget(label(QString("Sale #%1   /   Refund #%2    %3")
                .arg(q.value(0).toString(),q.value(1).toString(),q.value(2).toString())));
        } else if(entries->item(r,3)->text()=="Cash" && entries->item(r,2)->text()=="Walk-in" &&
                  entries->item(r,4)->text()==entries->item(r,5)->text()) {
            auto refund=new QPushButton("Return all items and record cash refund");
            layout->addWidget(refund);
            connect(refund,&QPushButton::clicked,&dialog,[this,&dialog,id,r]{
                auto reason=QInputDialog::getText(&dialog,"Return sale","Reason for return");
                if(reason.trimmed().isEmpty()) return;
                if(QMessageBox::question(&dialog,"Confirm full return",
                   "Restock all items and record a cash refund of Rs. "+entries->item(r,4)->text()+"?",
                   QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes) return;
                if(!Returns::record(id,reason)){
                    QMessageBox::warning(&dialog,"Return declined","Check the original sale, previous refunds and product records.");
                    return;
                }
                QMessageBox::information(&dialog,"Return recorded","Stock restored. Give the customer Rs. "+entries->item(r,4)->text()+" in cash.");
                dialog.accept();
            });
        }
        dialog.resize(620,430);
        if(dialog.exec()==QDialog::Accepted) refresh();
    }
    void refresh(){
        entries->setRowCount(0);
        QSqlQuery q;
        q.prepare("SELECT s.id,datetime(s.timestamp,'localtime'),coalesce(c.name,'Walk-in'),s.payment_mode,s.total_amount,s.paid_amount "
                  "FROM sales s LEFT JOIN customers c ON c.id=s.customer_id WHERE s.timestamp>=datetime(?,'utc') "
                  "AND s.timestamp<datetime(?,'utc') AND (coalesce(c.name,'Walk-in') LIKE ? OR s.id=?) "
                  "AND (?=0 OR s.payment_mode=?) ORDER BY s.id DESC LIMIT 2001");
        q.addBindValue(from->date().toString(Qt::ISODate));
        q.addBindValue(until->date().addDays(1).toString(Qt::ISODate));
        q.addBindValue("%"+find->text().trimmed()+"%");
        q.addBindValue(find->text().remove("#").trimmed());
        q.addBindValue(method->currentIndex());
        q.addBindValue(method->currentText());
        if(!q.exec()) return warn();
        double sales=0,paid=0;
        bool more=false;
        while(q.next()){
            if(entries->rowCount()==2000){more=true;break;}
            QStringList cells;
            for(int i=0;i<6;++i) cells << (i<4?q.value(i).toString():QString::number(q.value(i).toDouble(),'f',2));
            row(entries,cells);
            sales+=q.value(4).toDouble();
            paid+=q.value(5).toDouble();
        }
        summary->setText(QString("%1%2 shown     Sales   %3      Collected   %4")
            .arg(more?"Latest ":"").arg(entries->rowCount()).arg(money(sales),money(paid)));
        if(entries->rowCount()) entries->selectRow(0);
    }
};
}

Dashboard::Dashboard(QWidget *parent):QMainWindow(parent) {
    setWindowTitle("DukanPro   /   Retail");
    auto canvas=new QWidget;
    canvas->setObjectName("canvas");
    setCentralWidget(canvas);
    auto shell=new QHBoxLayout(canvas);
    shell->setContentsMargins(0,0,0,0);
    auto rail=new QFrame;
    rail->setObjectName("rail");
    shell->addWidget(rail);
    auto nav=new QVBoxLayout(rail);
    nav->setContentsMargins(14,28,14,24);
    auto brand=label("DukanPro","title");
    brand->setStyleSheet("color:#9cebd2");
    nav->addWidget(brand);
    auto store=label("");
    store->setWordWrap(true);
    store->setMaximumWidth(160);
    nav->addWidget(store);
    nav->addSpacing(28);
    auto main=new QVBoxLayout;
    main->setContentsMargins(16,20,22,16);
    shell->addLayout(main,1);
    auto header=new QHBoxLayout;
    main->addLayout(header);
    auto title=label("","title");
    header->addWidget(title,1);
    auto clock=label("");
    header->addWidget(clock);
    auto sale=new QPushButton("+  Register    F2");
    sale->setObjectName("primary");
    header->addWidget(sale);
    auto pages=new QStackedWidget;
    main->addWidget(pages);
    auto overview=new Overview;
    auto inventory=new InventoryWidget;
    auto customers=new CustomerWidget;
    auto pos=new PosWidget;
    auto ledger=new Ledger;
    auto settings=new SettingsWidget;
    for(QWidget *page : QList<QWidget*>{inventory,customers,settings}) {
        page->setStyleSheet("");
        for(auto w:page->findChildren<QWidget*>()) w->setStyleSheet("");
        for(auto t:page->findChildren<QTableWidget*>()){
            t->setShowGrid(false);
            t->verticalHeader()->setDefaultSectionSize(44);
            t->setAlternatingRowColors(true);
        }
    }
    for(QWidget *page : QList<QWidget*>{overview,pos,ledger,inventory,customers,settings}) {
        auto scroll=new QScrollArea;
        scroll->setWidgetResizable(true);
        scroll->setFrameShape(QFrame::NoFrame);
        scroll->setWidget(page);
        pages->addWidget(scroll);
    }
    auto group=new QButtonGroup(this);
    QStringList names={"Overview","Register","Transactions","Inventory","Customers","Settings"};
    for(int i=0;i<names.size();++i) {
        if(i==5) nav->addStretch();
        auto b=new QPushButton("F"+QString::number(i+1)+"    "+names[i]);
        b->setCheckable(true);
        b->setCursor(Qt::PointingHandCursor);
        group->addButton(b,i);
        nav->addWidget(b);
        b->setShortcut(QKeySequence(Qt::Key_F1+i));
    }
    nav->addWidget(label("●   Local database"));
    auto tick=[=]{clock->setText(QDateTime::currentDateTime().toString("ddd, d MMM    HH:mm    "));};
    auto timer=new QTimer(this);
    connect(timer,&QTimer::timeout,this,tick);
    timer->start(15000);
    tick();
    connect(group,&QButtonGroup::idClicked,this,[=](int i){
        title->setText(names[i]);
        pages->setCurrentIndex(i);
        sale->setVisible(i!=1);
        switch(i){
        case 0: overview->refresh();break;
        case 1: pos->refresh();break;
        case 2: ledger->refresh();break;
        case 3: inventory->refresh();break;
        case 4: customers->refresh();break;
        case 5: settings->refresh();break;
        }
    });
    connect(sale,&QPushButton::clicked,group->button(1),&QAbstractButton::click);
    connect(settings,&SettingsWidget::shopDetailsUpdated,store,&QLabel::setText);
    QSqlQuery q("SELECT shop_name FROM settings WHERE id=1");
    if(q.next()) store->setText(q.value(0).toString()=="DukanPro"?"Retail workspace":q.value(0).toString());
    group->button(0)->click();
}

void Dashboard::closeEvent(QCloseEvent *event) {
    if(findChild<PosWidget*>()->hasCart() &&
       QMessageBox::question(this,"Open sale","Discard the open basket and exit? Choose No to hold it first.",
                             QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes) {
        event->ignore();
        return;
    }
    QMainWindow::closeEvent(event);
}
