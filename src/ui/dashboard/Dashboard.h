#pragma once
#include <QMainWindow>
class Dashboard : public QMainWindow {
protected:
    void closeEvent(QCloseEvent *event) override;
public:
    explicit Dashboard(QWidget *parent = nullptr);
};
