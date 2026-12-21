#ifndef PARAM_H
#define PARAM_H

#include <QObject>
#include <QFile>
#include <QTextStream>
#include <QDir>
#include <QFileInfo>
#include <QDebug>
#include <QSettings>
#include <QBuffer>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QImage>
#include <QPixmap>
#include <QByteArray>
#include <QNetworkAccessManager>
#include <QElapsedTimer>
#include <QNetworkRequest>
#include <QNetworkReply>
#include <QDebug>

namespace llm {

struct RequestParam {

    QString filename = QString();
    QString model = "google/gemini-3.1-flash-lite";
    QString system = "You are helpfull assistant";
    QString user = "Talk about picture you see";

    bool    reasoning = false;
    int     max_tokens = 1024;
    double  temperature = 0.7;
    bool    stream = false;

    void save(const QString& fileName = QString()) {
        if (!fileName.isEmpty())
            filename = fileName;

        if (filename.isEmpty()) {
            qWarning() << "RequestParam::save: no filename specified";
            return;
        }

        QDir().mkpath(QFileInfo(filename).absolutePath());

        QFile file(filename);
        if (!file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            qWarning() << "RequestParam::save: cannot open" << filename;
            return;
        }

        QTextStream out(&file);
        out.setEncoding(QStringConverter::Utf8);

        // Блок [system] — всегда первый
        out << "[system]\n";
        out << system << "\n\n";

        // Блок [user] — всегда второй
        out << "[user]\n";
        out << user << "\n\n";

        // Блок [parameters] — всегда третий
        out << "[parameters]\n";
        out << "model = " << model << "\n";
        out << "reasoning = " << (reasoning ? "true" : "false") << "\n";
        out << "max_tokens = " << max_tokens << "\n";
        out << "temperature = " << temperature << "\n";
        out << "stream = " << (stream ? "true" : "false") << "\n";

        file.close();

    }

    void load(const QString& fileName) {
        if (!fileName.isEmpty())
            filename = fileName;

        if (filename.isEmpty()) {
            qWarning() << "RequestParam::load: no filename specified";
            return;
        }

        QFile file(filename);
        if (!file.exists()) {
            qDebug() << "RequestParam::load: file not found, using defaults:" << filename;
            return;
        }
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            qWarning() << "RequestParam::load: cannot open" << filename;
            return;
        }

        QTextStream in(&file);
        in.setEncoding(QStringConverter::Utf8);

        enum Section { NONE, SYSTEM, USER, PARAMETERS } section = NONE;
        QString blockBuffer;

        while (!in.atEnd()) {
            QString line = in.readLine();
            QString trimmed = line.trimmed();

            // Определение секции
            if (trimmed == "[system]") {
                // Сохраняем предыдущий блок если был
                if (section == SYSTEM) system = blockBuffer.trimmed();
                section = SYSTEM;
                blockBuffer.clear();
                continue;
            }
            if (trimmed == "[user]") {
                if (section == SYSTEM) system = blockBuffer.trimmed();
                section = USER;
                blockBuffer.clear();
                continue;
            }
            if (trimmed == "[parameters]") {
                if (section == SYSTEM) system = blockBuffer.trimmed();
                if (section == USER)   user = blockBuffer.trimmed();
                section = PARAMETERS;
                blockBuffer.clear();
                continue;
            }

            // Накопление текста для многострочных блоков
            if (section == SYSTEM || section == USER) {
                blockBuffer += line + "\n";
                continue;
            }

            // Парсинг key = value в [parameters]
            if (section == PARAMETERS) {
                if (trimmed.isEmpty() || trimmed.startsWith('#') || trimmed.startsWith(';'))
                    continue;

                int eq = trimmed.indexOf('=');
                if (eq < 0) continue;

                QString key = trimmed.left(eq).trimmed().toLower();
                QString val = trimmed.mid(eq + 1).trimmed();

                if (key == "model") {
                    model = val;
                }
                else if (key == "reasoning" || key == "stream") {
                    // Bool: принимаем true/false/yes/no/1/0, остальное — дефолт
                    QString v = val.toLower();
                    bool &target = (key == "reasoning") ? reasoning : stream;
                    if (v == "true" || v == "yes" || v == "1")
                        target = true;
                    else if (v == "false" || v == "no" || v == "0")
                        target = false;
                    else
                        qWarning() << "RequestParam::load: invalid bool for" << key
                                   << ":" << val << ", keeping default";
                }
                else if (key == "max_tokens") {
                    // Int: заменяем запятую на точку, убираем ведущие нули
                    QString normalized = val.replace(',', '.');
                    bool ok = false;
                    int parsed = normalized.toInt(&ok);
                    if (ok && parsed > 0)
                        max_tokens = parsed;
                    else
                        qWarning() << "RequestParam::load: invalid int for max_tokens"
                                   << ":" << val << ", keeping default" << max_tokens;
                }
                else if (key == "temperature") {
                    // Double: заменяем запятую на точку
                    QString normalized = val.replace(',', '.');
                    bool ok = false;
                    double parsed = normalized.toDouble(&ok);
                    if (ok && parsed >= 0.0 && parsed <= 2.0)
                        temperature = parsed;
                    else
                        qWarning() << "RequestParam::load: invalid double for temperature"
                                   << ":" << val << ", keeping default" << temperature;
                }
                // Неизвестные ключи молча игнорируются
            }
        }

        // Сохраняем последний блок
        if (section == SYSTEM) system = blockBuffer.trimmed();
        if (section == USER)   user = blockBuffer.trimmed();

        file.close();
    }


};

QString MultimodalPrompt(const RequestParam &param, const QImage &img);
QString MultimodalPrompt(const RequestParam &param, const QPixmap &p);
/*
формат сохранения  RequestParam (default values)
очерёдность блоков строгая, system и user многострочные,
блок параметров - обычная группа как в ini файлах

[system]
You are helful assistant

[user]
Talk about picture you see

[parameters]
reasoning = false
max_tokens = 1024
temperature = 0.7
stream = false

*/

static const QStringList& endpoint_list() {
    static const QStringList list = {
        "https://openrouter.ai/api/v1/chat/completions",
        "https://routerai.ru/v1/chat/completions",
        "https://api.openai.com/v1/chat/completions",
        "https://api.groq.com/openai/v1/chat/completions",
        "https://api.deepseek.com/chat/completions",
        "https://api.cohere.com/v1/chat",
        "https://api.mistral.ai/v1/chat/completions",
        "https://ai.typestart.ru/api/v1/chat/completions",
        "http://localhost:8081/v1/chat",
        "http://localhost:11434/api/generate"
    };
    return list;
}


struct NetworkParam {

    QString name = "default";
    // QString endpoint = "https://ai.typestart.ru/api/v1/chat/completions";
    QString endpoint = "https://routerai.ru/api/v1/chat/completions";
    //QString api_key = "sk-zbpktcedsitk1";
    QString api_key = "sk-7NSQLTAJcWdJ2fQlipXpCpIpg7iMnqoL";
    int timeout = 30000;

    void toRowSaveList(QStringList* list) const {
        if(!list)
            return;
        *list   << name.toUtf8().toBase64()
                << endpoint.toUtf8().toBase64()
                << api_key.toUtf8().toBase64()
                << QString::number(timeout).toUtf8().toBase64();
    }

    void fromRowSaveList(QStringList* list) {
        if(!list)
            return;
        if(list->length() < 4)
            return;
        name = QByteArray::fromBase64(list->takeFirst().toUtf8());
        endpoint = QByteArray::fromBase64(list->takeFirst().toUtf8());
        api_key = QByteArray::fromBase64(list->takeFirst().toUtf8());
        timeout = QByteArray::fromBase64(list->takeFirst().toUtf8()).toInt();
    }

};

class NetworkParamList : public QList<NetworkParam> {
public:

    void save(QSettings &settings) const {
        QStringList sl;
        for (const NetworkParam &p : *this)
            p.toRowSaveList(&sl);
        settings.setValue("network_params", sl);
    }

    void load(QSettings &settings) {
        clear();
        QStringList sl = settings.value("network_params").toStringList();
        while (sl.size() >= 4) {
            NetworkParam p;
            p.fromRowSaveList(&sl);
            append(p);
        }
    }

    void add_default(){
        *this << NetworkParam();
    }
};



struct Response {
    QString       prompt;
    QString       response;
    int           time = 0;
};








class LlmConnector : public QObject
{
    Q_OBJECT

public:
    explicit LlmConnector(NetworkParam* endpoint, QObject* parent = nullptr);
    ~LlmConnector() override;

    // Управление соединением
    bool Connect(bool warmUp = false);
    bool Reconnect(bool warmUp = false);
    void Disconnect();

    // Отправка запросов
    void send(const QJsonDocument& prompt, int timeout = -1);
    void send(const QString& rawJson, int timeout = -1);


    // Таймаут по умолчанию
    void setDefaultTimeout(int ms);
    int defaultTimeout() const;

    NetworkParam* getNetworkParam() const {return m_endpoint; };

signals:
    void connected();
    void disconnected();
    void requestStarted(const QJsonDocument& prompt);
    void responseReceived(const Response& response);
    void errorOccurred(const QString& error);

private slots:
    void onReplyFinished();
    void onReplyError(QNetworkReply::NetworkError error);

private:
    struct PendingRequest {
        QJsonDocument prompt;
        QElapsedTimer timer;
        int timeout = 0;
    };

    bool performConnect(bool warmUp);
    void sendInternal(const QJsonDocument& prompt, int timeout);
    void handleResponse(QNetworkReply* reply, const QByteArray& data);
    void handleError(QNetworkReply* reply, const QString& errorMessage);
    void abortAllRequests();
    void cleanupReply(QNetworkReply* reply);
    QString extractResponseContent(const QJsonObject& obj) const;

    QNetworkAccessManager* m_nam = nullptr;
    QHash<QNetworkReply*, PendingRequest> m_pending;

    NetworkParam* m_endpoint;
    int m_defaultTimeout = 30000;
    bool m_isConnected = false;
};










}



Q_DECLARE_METATYPE(llm::Response)







#endif // PARAM_H
