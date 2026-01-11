#ifndef INVENTORYWIDGET_H
#define INVENTORYWIDGET_H

#include <QWidget>
#include <QTableWidget>
#include <QPushButton>
#include <QLineEdit>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>

class InventoryWidget : public QWidget {
    Q_OBJECT

public:
    explicit InventoryWidget(QWidget *parent = nullptr);
    void loadData(); // Reloads list from Database

private slots:
    void onAddClicked();
    void onEditClicked();
    void onDeleteClicked();
    void onSearchChanged(const QString &text); // Live Search

private:
    QTableWidget *m_table;
    QLineEdit *m_searchInput;
    QPushButton *m_btnAdd;
    QPushButton *m_btnEdit;
    QPushButton *m_btnDelete;

    void setupUI();
    void applyStyles();
};

#endif // INVENTORYWIDGET_H