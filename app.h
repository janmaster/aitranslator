#ifndef APP_H
#define APP_H

#include <QApplication>
#include <QObject>
#include <QDir>
#include <QFile>
#include <QSettings>
#include <QMetaObject>
#include <QMetaProperty>
#include <QMetaType>


static QString toSqlType(QMetaType::Type type) {
    switch (type) {
    case QMetaType::Bool:       return "INTEGER";
    case QMetaType::Int:
    case QMetaType::UInt:
    case QMetaType::Short:
    case QMetaType::UShort:     return "INTEGER";
    case QMetaType::LongLong:
    case QMetaType::ULongLong:  return "INTEGER";
    case QMetaType::Double:
    case QMetaType::Float:      return "REAL";
    case QMetaType::QString:    return "TEXT";
    case QMetaType::QDateTime:  return "TEXT";   // ISO 8601
    case QMetaType::QDate:      return "TEXT";   // ISO 8601
    case QMetaType::QTime:      return "TEXT";   // ISO 8601
    case QMetaType::QUuid:      return "TEXT";
    case QMetaType::QByteArray: return "BLOB";
    default:                    return "TEXT";
    }
}

#define PROPERTY(Type, Name) \
Q_PROPERTY(Type Name READ get_##Name WRITE set_##Name NOTIFY changed) \
    public: \
    Type get_##Name() const { return m_##Name; } \
    void set_##Name(const Type& value) { \
        if (m_##Name != value) { \
            m_##Name = value; \
            emit changed(); \
        } \
    } \
    private: \
    Type m_##Name;


class App : public QObject
{
    Q_OBJECT
public:
    explicit App(QObject *parent = nullptr);

    PROPERTY(int, firstStart);
    PROPERTY(QString, version);
    PROPERTY(QString, name);
    PROPERTY(QString, company);
    PROPERTY(QString, description);

private:
    QSettings* s;
    QString m_exePath;
    QString m_appPath; // ридабл папка для сохранения чего бы то ни было
    QString m_confPath; // путь к файлу сохранений

    bool needSave = false;


public slots:
    void save();
    void load();


signals:
    void changed();
};

inline App app;


#endif // APP_H
