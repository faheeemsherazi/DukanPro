#ifndef DASHBOARD_H
#define DASHBOARD_H

#include <QWidget>
#include <QPushButton>
#include <QStackedWidget>
#include <QLabel>
#include <QTableWidget>
#include <QVBoxLayout> // <--- This fixes the "Not Declared" error
#include <QHBoxLayout>

class Dashboard : public QWidget {
    Q_OBJECT

public:
    explicit Dashboard(QWidget *parent = nullptr);

private slots:
    void updateAppTitle(const QString &newName);
    void refreshStats();

private:
    QLabel *m_appTitle;
    QStackedWidget *m_stack;

    // Stat Labels
    QLabel *m_lblSalesToday;
    QLabel *m_lblProfitToday;
    QLabel *m_lblTotalDebt;
    QLabel *m_lblLowStock;

    QTableWidget *m_recentSalesTable;

    void setupUI();
    void setupStatsGrid(QVBoxLayout *layout);
    QPushButton* createSidebarButton(const QString &text);
    void loadShopName();
};

#endif // DASHBOARD_H