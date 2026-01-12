#ifndef CUSTOMERWIDGET_H
#define CUSTOMERWIDGET_H

#include <QWidget>
#include <QTableWidget>
#include <QLineEdit>
#include <QPushButton>

class CustomerWidget : public QWidget {
    Q_OBJECT

public:
    explicit CustomerWidget(QWidget *parent = nullptr);
    void refresh(); // <--- REQUIRED

private slots:
    void loadCustomers();
    void onAddCustomer();

private:
    QTableWidget *m_table;
    QLineEdit *m_searchBar;
    QPushButton *m_btnAdd;

    void setupUI();
    void applyStyles();
};

#endif // CUSTOMERWIDGET_H