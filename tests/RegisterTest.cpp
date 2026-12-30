#include "db/Returns.h"
#include <QtWidgets>
#include <QSqlQuery>
#include "ui/pos/PosWidget.h"

int runStore(QApplication &app);

static QPushButton *button(QWidget *parent, QString text) {
    for(auto b : parent->findChildren<QPushButton*>())
        if (b->text().contains(text)) return b;
    qFatal("Missing control %s",qPrintable(text));
}
static void check(bool ok, const char *message) {
    if(!ok) qFatal("%s",message);
}
static void capture(QWidget *w, QString name) {
    QApplication::processEvents();
    if(qEnvironmentVariableIsSet("DUKAN_TEST_SHOTS"))
        w->grab().save(qEnvironmentVariable("DUKAN_TEST_SHOTS")+"/"+name+".png");
}
static void exercise() {
    QMainWindow *window=nullptr;
    for(auto widget : QApplication::topLevelWidgets())
        if(auto w=qobject_cast<QMainWindow*>(widget)) window=w;
    check(window,"Missing store window");
    auto pos=window->findChild<PosWidget*>();
    button(window,"F2 ")->click();
    auto input=pos->findChild<QLineEdit*>();
    auto scan=[input]{
        input->setText("701");
        input->returnPressed();
    };
    scan();
    scan();
    button(pos,"Hold")->click();
    QTimer::singleShot(10,[]{
        auto dialog=qobject_cast<QInputDialog*>(QApplication::activeModalWidget());
        check(dialog,"Missing held order");
        dialog->accept();
    });
    button(pos,"Held (1)")->click();
    check(button(pos,"Take payment")->isEnabled(),"Empty cart after resume");
    capture(window,"register");
    QTimer::singleShot(10,[]{
        auto payment=QApplication::activeModalWidget();
        payment->findChild<QComboBox*>()->setCurrentText("Cash + Card");
        payment->findChild<QLineEdit*>()->setText("100");
        QTimer::singleShot(0,[]{
            auto box=qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
            check(box && box->text().contains("150.00"),"Incorrect card portion");
            box->button(QMessageBox::Yes)->click();
        });
        button(payment,"Record terminal")->click();
    });
    QTimer::singleShot(2000,[]{
        auto box=qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
        check(box && box->windowTitle()=="Sale Complete","Sale failed");
        box->reject();
    });
    button(pos,"Take payment")->click();
    QSqlQuery q("SELECT total_amount,paid_amount,qty,stock_qty FROM sales JOIN sale_items ON sales.id=sale_id "
                "JOIN products ON product_id=barcode");
    check(q.next() && q.value(0).toDouble()==250 && q.value(1).toDouble()==250 &&
          q.value(2).toInt()==2 && q.value(3).toInt()==6,"Sale or stock mismatch");
    check(q.exec("SELECT cash_cents,card_cents FROM split_tenders") && q.next() &&
          q.value(0).toInt()==10000 && q.value(1).toInt()==15000,"Incorrect payment breakdown");
    button(window,"F3 ")->click();
    QTimer::singleShot(20,[]{
        auto dialog=QApplication::activeModalWidget();
        check(dialog && dialog->findChild<QTableWidget*>()->rowCount()==1,"Missing receipt line");
        qobject_cast<QDialog*>(dialog)->accept();
    });
    button(window,"Open selected")->click();
    for(int i=4;i<=6;++i){
        button(window,QString("F%1 ").arg(i))->click();
        capture(window,QString::number(i));
    }
    button(window,"F1 ")->click();
    capture(window,"overview");
    check(!Returns::record(1,"Wrong method"),"Split payment accepted for cash refund");
    check(q.exec("INSERT INTO sales(timestamp,customer_id,total_amount,paid_amount,payment_mode) "
                 "VALUES(datetime('now'),0,150,150,'Cash')"),"Cannot create cash sale");
    auto cashId=q.lastInsertId().toLongLong();
    q.prepare("INSERT INTO sale_items(sale_id,product_id,product_name,qty,price,subtotal) VALUES(?, '702','Brown bread',1,150,150)");
    q.addBindValue(cashId);
    check(q.exec(),"Cannot add cash sale item");
    check(Returns::record(cashId,"Unopened product"),"Cash return failed");
    check(!Returns::record(cashId,"Duplicate"),"Repeated refund accepted");
    check(q.exec("SELECT stock_qty,(SELECT sum(total_amount) FROM sales),(SELECT count(*) FROM cash_returns) "
                 "FROM products WHERE barcode='702'") && q.next() && q.value(0).toInt()==4 &&
          q.value(1).toDouble()==250 && q.value(2).toInt()==1,"Refund ledger or stock mismatch");
    window->close();
}
int main(int argc,char **argv) {
    QApplication app(argc,argv);
    QTemporaryDir dir;
    check(dir.isValid(),"Missing temporary folder");
    QFile file(dir.filePath("test.db"));
    check(file.open(QIODevice::NewOnly|QIODevice::WriteOnly),"Cannot create test file");
    file.close();
    qputenv("DUKANPRO_RESTORE_DB",file.fileName().toUtf8());
    QSettings::setPath(QSettings::IniFormat,QSettings::UserScope,dir.path());
    QTimer::singleShot(20,[]{
        auto login=QApplication::activeModalWidget();
        check(login,"Login not shown");
        auto fields=login->findChildren<QLineEdit*>();
        for(auto f:fields) if(!f->isReadOnly()) f->setText(QUuid::createUuid().toString());
        fields.last()->setText(fields[1]->text());
        QSqlQuery q;
        check(q.exec("INSERT INTO products(barcode,name,sell_price,stock_qty) VALUES "
                     "('701','Oat milk',125,8),('702','Brown bread',150,3),('703','Mint tea',320,12),"
                     "('704','Coffee beans',750,2),('705','Rice',270,16)"),"Cannot seed products");
        button(login,"Create administrator")->click();
        QTimer::singleShot(100,exercise);
    });
    return runStore(app);
}
