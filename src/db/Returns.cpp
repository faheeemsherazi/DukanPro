#include "Returns.h"
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QVariant>

namespace {
bool reverseSale(qint64 id, const QString &reason) {
    QSqlQuery q;
    q.prepare("INSERT INTO sales(timestamp,customer_id,total_amount,paid_amount,payment_mode) "
              "SELECT datetime('now'),0,-total_amount,-total_amount,'Cash refund' FROM sales "
              "WHERE id=? AND customer_id=0 AND payment_mode='Cash' AND total_amount>0 "
              "AND round(paid_amount,2)=round(total_amount,2) "
              "AND round(total_amount,2)=round((SELECT sum(subtotal) FROM sale_items WHERE sale_id=sales.id),2)");
    q.addBindValue(id);
    if (!q.exec() || q.numRowsAffected()!=1) return false;
    const auto refund=q.lastInsertId();
    q.prepare("INSERT INTO cash_returns(original,refund,reason) VALUES(?,?,?)");
    q.addBindValue(id);
    q.addBindValue(refund);
    q.addBindValue(reason);
    if (!q.exec()) return false;

    QSqlQuery items;
    items.prepare("SELECT product_id,product_name,qty FROM sale_items WHERE sale_id=?");
    items.addBindValue(id);
    if(!items.exec()) return false;
    int count=0;
    while(items.next()) {
        const int units=items.value(2).toInt();
        if(units<1) return false;
        q.prepare("UPDATE products SET stock_qty=stock_qty+? WHERE barcode=? AND name=? AND stock_qty IS NOT NULL");
        q.addBindValue(units);
        q.addBindValue(items.value(0));
        q.addBindValue(items.value(1));
        if(!q.exec() || q.numRowsAffected()!=1) return false;
        ++count;
    }
    if(!count) return false;
    q.prepare("INSERT INTO sale_items(sale_id,product_id,product_name,qty,price,subtotal) "
              "SELECT ?,product_id,product_name,-qty,price,-subtotal FROM sale_items WHERE sale_id=?");
    q.addBindValue(refund);
    q.addBindValue(id);
    return q.exec() && q.numRowsAffected()==count;
}
}

bool Returns::record(qint64 id, const QString &reason) {
    auto db=QSqlDatabase::database();
    if(reason.trimmed().isEmpty() || !db.transaction()) return false;
    if(reverseSale(id,reason.trimmed()) && db.commit()) return true;
    db.rollback();
    return false;
}
