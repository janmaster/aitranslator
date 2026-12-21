#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QApplication>
#include <QMainWindow>
#include <QSystemTrayIcon>
#include <QMenu>
#include <QAction>
#include <QMessageBox>
#include <QSettings>
#include <QDir>
#include <QFile>
#include <QCloseEvent>
#include <QClipboard>
#include <QEventLoop>
#include <QMimeData>
#include <QTimer>
#include <QKeySequenceEdit>
#include <QPushButton>
#include <QTranslator>
#include <QFileDialog>
#include <QComboBox>
#include <QDesktopServices>
#include <QUrl>
#include <QStandardPaths>
#include <QTableWidgetItem>

#include "globals.h"

#include "llm.h"
#include "QHotkey/qhotkey.h"
#include "mousebuttonhook.h"
#include "actionmenu.h"
#include "screencapture.h"
#include "floatingwindow.h"
#include "rectanglegrabber.h"

#include "widgetnetworkparam.h"
#include "widgetaction.h"

#include "promptfolderwatcher.h"
#include "action.h"

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE


#define ACTIONS_COUNT 4

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

    QMenu*              trayMenu;
    QSystemTrayIcon*    tray;

    QSettings* s;

    QList<llm::NetworkParam*> llm_conn_param;

    QList<llm::LlmConnector*> llm_conn;

    void setTray();
    void settings_load();
    void settings_save();

    void createDefaultPromptPath();

    llm::LlmConnector* getConnectorByFilename(const QString&);


protected:
    void closeEvent(QCloseEvent *event) override;
public slots:




private slots:
    void menu_about();
    void menu_options();
    void exit();
private slots:
    void connector_connected();
    void connector_disconnected();
    void connector_responseReceived(const llm::Response&);
    void connector_errorOccurred(const QString&);

private slots:
    //void onImageGrabbed(const QPixmap&);
    //void onImageMenu(llm::RequestParam);

    void onWindowClose();

    void addNewNetworkParam();
    void addConnector(llm::NetworkParam*);
    void delNetworkParam(int);
    void delNetworkParam(llm::NetworkParam*);

    void connectionNameChanged(QTableWidgetItem*);

    void saveNetworkParams();

    void refreshPromptTree();
    void on_pushButton_3_clicked();


    void updateMouseButtonCombobox();

    void send(QString, QString);

private:
    Ui::MainWindow *ui;


private: // отображение опций
    void viewNetworkParam(llm::NetworkParam*, int idx);


    void loadNetworkParams();

private:
    PromptFolderWatcher* m_watcher;

    void loadActions();
    WidgetAction* wa[6];
    Action* a[6];

};
#endif // MAINWINDOW_H
