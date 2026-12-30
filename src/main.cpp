#include <QApplication>
int runStore(QApplication &app);

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    return runStore(app);
}
