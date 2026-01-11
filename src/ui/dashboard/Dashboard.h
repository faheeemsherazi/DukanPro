#ifndef DASHBOARD_H
#define DASHBOARD_H

#include <QMainWindow>
#include <QPushButton>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <QLabel>

class Dashboard : public QMainWindow {
    Q_OBJECT

public:
    // Constructor takes the username to display in the header
    explicit Dashboard(const QString &username, QWidget *parent = nullptr);

private slots:
    void onLogoutClicked();

    // Navigation Slots (to switch pages later)
    void showPosScreen();
    void showInventoryScreen();

private:
    // UI Components
    QWidget *m_centralWidget;
    QStackedWidget *m_mainStack; // The "Stage" that swaps screens
    QLabel *m_titleLabel;
    QLabel *m_userLabel;

    // Helper to create styled sidebar buttons
    QPushButton* createNavButton(const QString &text);
    void setupUI(const QString &username);
    void applyStyles();
};

#endif // DASHBOARD_H