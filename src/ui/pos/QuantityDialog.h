#ifndef QUANTITYDIALOG_H
#define QUANTITYDIALOG_H

#include <QDialog>
#include <QSpinBox>
#include <QWidget>

class QuantityDialog : public QDialog {
    Q_OBJECT

public:
    // We added "QWidget *parent" so it knows where to pop up!
    explicit QuantityDialog(QWidget *parent = nullptr);
    int getQuantity() const;

private:
    QSpinBox *m_spinBox;
    void setupUI();
};

#endif // QUANTITYDIALOG_H