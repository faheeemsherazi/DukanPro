#ifndef SELECTCUSTOMERDIALOG_H
#define SELECTCUSTOMERDIALOG_H

#include <QDialog>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>
#include <QLabel>
#include <QGraphicsDropShadowEffect>

class SelectCustomerDialog : public QDialog {
    Q_OBJECT

public:
    explicit SelectCustomerDialog(QWidget *parent = nullptr);

    // Returns the selected ID and Name
    int getSelectedId() const;
    QString getSelectedName() const;

private slots:
    void onSearchChanged(const QString &text);
    void onConfirm();

private:
    QLineEdit *m_searchInput;
    QListWidget *m_listWidget;
    QPushButton *m_btnSelect;
    QPushButton *m_btnCancel;

    int m_selectedId = -1;
    QString m_selectedName;

    void setupUI();
    void loadCustomers();
    void applyStyles();
};

#endif // SELECTCUSTOMERDIALOG_H