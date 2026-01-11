#ifndef DASHBOARD_H
#define DASHBOARD_H

#include <QWidget>
#include <QPushButton>
#include <QStackedWidget>
#include <QLabel>

class Dashboard : public QWidget {
    Q_OBJECT

public:
    explicit Dashboard(QWidget *parent = nullptr);

private slots:
    void updateAppTitle(const QString &newName);

private:
    QLabel *m_appTitle;
    QStackedWidget *m_stack;

    void setupUI();
    QPushButton* createSidebarButton(const QString &text);
    void loadShopName();
};

#endif // DASHBOARD_H