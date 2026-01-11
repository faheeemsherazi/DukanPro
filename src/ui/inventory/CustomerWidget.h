#ifndef CUSTOMERWIDGET_H
#define CUSTOMERWIDGET_H

#include <QWidget>
#include <QTableWidget>
#include <QPushButton>
#include <QLineEdit>

class CustomerWidget : public QWidget {
    Q_OBJECT

public:
    explicit CustomerWidget(QWidget *parent = nullptr);
    void refresh(); // To reload list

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