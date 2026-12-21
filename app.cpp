#include "app.h"

App::App(QObject *parent)
    : QObject{parent}
{
    this->m_name = APPLICATION_NAME;
    this->m_company = APPLICATION_COMPANY;
    this->m_description = APPLICATION_DESCRIPTION;
    this->m_version = APPLICATION_VERSION;

    m_exePath = QApplication::applicationFilePath();
    m_appPath = QDir::homePath() + "/.config/" + QApplication::organizationName() + "/" + QApplication::applicationName();
    m_confPath = m_appPath +  "/" + QApplication::applicationName() + ".conf";

    if(!QFile::exists(m_confPath)){
        QDir dir(QFileInfo(m_confPath).absolutePath());
        if (!dir.exists()) {
            dir.mkpath(".");
        }
    }

    s = new QSettings(m_confPath, QSettings::IniFormat, this);

    connect(this, &App::changed, this, [this](){ needSave = true; });
}

void App::save(){

}

void App::load(){

}






























