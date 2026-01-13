
#ifndef SETTINGSWIDGET_H
#define SETTINGSWIDGET_H

#include <QWidget>
#include <QLineEdit>
#include <QPushButton>

class SettingsWidget : public QWidget {
    Q_OBJECT

public:
    explicit SettingsWidget(QWidget *parent = nullptr);
    void refresh();

    signals:
        void shopDetailsUpdated(QString newName);

private slots:
    void onSaveShopDetails();
    void onChangePassword();

private:
    // Shop Details
    QLineEdit *m_shopNameInput;
    QLineEdit *m_shopPhoneInput;
    QPushButton *m_btnSaveDetails;

    // Security
    QLineEdit *m_currentPassInput;
    QLineEdit *m_newPassInput;
    QPushButton *m_btnChangePass;

    void setupUI();
    void applyStyles();
    void loadSettings();
};

#endif // SETTINGSWIDGET_H
