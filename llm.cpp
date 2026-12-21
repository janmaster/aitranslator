#include "llm.h"

namespace llm {

QString MultimodalPrompt(const RequestParam &param, const QImage &img) {
    QByteArray bytes;
    QBuffer buffer(&bytes);
    buffer.open(QIODevice::WriteOnly);
    img.save(&buffer, "PNG");
    QString base64 = QString::fromLatin1(bytes.toBase64());

    QJsonObject root;
    root["model"]       = param.model;
    root["temperature"] = param.temperature;
    root["max_tokens"]  = param.max_tokens;
    root["stream"]      = param.stream;

    QJsonArray messages;

    if (!param.system.isEmpty()) {
        QJsonObject sys;
        sys["role"]    = QStringLiteral("system");
        sys["content"] = param.system;
        messages.append(sys);
    }

    QJsonObject userMsg;
    userMsg["role"] = QStringLiteral("user");

    QJsonArray content;

    QJsonObject textPart;
    textPart["type"] = QStringLiteral("text");
    textPart["text"] = param.user;
    content.append(textPart);

    QJsonObject imagePart;
    imagePart["type"] = QStringLiteral("image_url");
    QJsonObject imageUrl;
    imageUrl["url"] = QStringLiteral("data:image/png;base64,%1").arg(base64);
    imagePart["image_url"] = imageUrl;
    content.append(imagePart);

    userMsg["content"] = content;
    messages.append(userMsg);
    root["messages"] = messages;

    return QString::fromUtf8(QJsonDocument(root).toJson(QJsonDocument::Compact));
}

QString MultimodalPrompt(const RequestParam &param, const QPixmap &p) {
    return MultimodalPrompt(param, p.toImage());
}




LlmConnector::LlmConnector(NetworkParam* endpoint, QObject* parent)
    : QObject(parent)
{
    m_endpoint = endpoint;
    qRegisterMetaType<Response>();
}

LlmConnector::~LlmConnector()
{
    abortAllRequests();
    if (m_nam) {
        m_nam->deleteLater();
        m_nam = nullptr;
    }
}

// ==================== Публичные методы ====================

bool LlmConnector::Connect(bool warmUp)
{
    return performConnect(warmUp);
}

bool LlmConnector::Reconnect(bool warmUp)
{
    abortAllRequests();

    if (m_nam) {
        m_nam->deleteLater();
        m_nam = nullptr;
    }
    m_isConnected = false;

    return performConnect(warmUp);
}

void LlmConnector::Disconnect()
{
    abortAllRequests();

    if (m_nam) {
        m_nam->deleteLater();
        m_nam = nullptr;
    }

    if (m_isConnected) {
        m_isConnected = false;
        emit disconnected();
    }
}


void LlmConnector::send(const QJsonDocument& prompt, int timeout)
{
    sendInternal(prompt, timeout);
}

void LlmConnector::send(const QString& rawJson, int timeout)
{
    qDebug()<<m_endpoint->endpoint;
    QJsonParseError err;
    QJsonDocument doc = QJsonDocument::fromJson(rawJson.toUtf8(), &err);
    if (err.error != QJsonParseError::NoError) {
        emit errorOccurred("Invalid JSON: " + err.errorString());
        return;
    }
    sendInternal(doc, timeout);
}


void LlmConnector::setDefaultTimeout(int ms)
{
    m_defaultTimeout = (ms > 0) ? ms : 30000;
}

int LlmConnector::defaultTimeout() const
{
    return m_defaultTimeout;
}

// ==================== Приватные методы ====================

bool LlmConnector::performConnect(bool warmUp)
{
    if (!m_nam) {
        m_nam = new QNetworkAccessManager(this);
    }

    if (!m_isConnected) {
        m_isConnected = true;
        emit connected();
    }

    if (warmUp) {
        QJsonObject obj;
        obj["model"] = "gpt-3.5-turbo";
        obj["messages"] = QJsonArray{ QJsonObject{{"role", "user"}, {"content", "ping"}} };
        obj["max_tokens"] = 1;

        sendInternal(QJsonDocument(obj), 15000);
    }

    return true;
}


void LlmConnector::sendInternal(const QJsonDocument& prompt, int timeout)
{
    if (!m_nam) {
        emit errorOccurred("Connector is not initialized. Call connect() first.");
        return;
    }
    if (m_endpoint->endpoint.isEmpty()) {
        emit errorOccurred("Endpoint URL is not set.");
        return;
    }

    QUrl url(m_endpoint->endpoint);
    QNetworkRequest request(url);

    QHttpHeaders headers;
    headers.append("Content-Type", "application/json");
    headers.append("Authorization", "Bearer " + m_endpoint->api_key);
    //headers.append("Referer", "https://typestart.ru");
    headers.append("X-Title", "AITranslator");

    for (qsizetype i = 0; i < headers.size(); ++i) {
        QByteArray name  = headers.nameAt(i).toUtf8();
        QByteArray value = headers.valueAt(i).toByteArray();
        request.setRawHeader(name, value);
    }

    if (!request.hasRawHeader("Content-Type")) {
        request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    }

    int effectiveTimeout = (timeout > 0) ? timeout : m_defaultTimeout;
    request.setTransferTimeout(effectiveTimeout);

    QNetworkReply* reply = m_nam->post(request, prompt.toJson(QJsonDocument::Compact));

    PendingRequest pr;
    pr.prompt = prompt;
    pr.timer.start();
    pr.timeout = effectiveTimeout;

    m_pending.insert(reply, pr);

    connect(reply, &QNetworkReply::finished, this, &LlmConnector::onReplyFinished);
    connect(reply, &QNetworkReply::errorOccurred, this, &LlmConnector::onReplyError);

    emit requestStarted(prompt);
}

void LlmConnector::onReplyFinished()
{
    QNetworkReply* reply = qobject_cast<QNetworkReply*>(sender());
    if (!reply) return;

    QByteArray data = reply->readAll();
    handleResponse(reply, data);
    cleanupReply(reply);
}

void LlmConnector::onReplyError(QNetworkReply::NetworkError error)
{
    QNetworkReply* reply = qobject_cast<QNetworkReply*>(sender());
    if (!reply) return;

    qDebug() << "=== Ошибка сети ===";
    qDebug() << "URL:" << reply->url().toString();
    qDebug() << "Error code:" << error;
    qDebug() << "Error string:" << reply->errorString();

    // Проверяем HTTP status даже при ошибке
    QVariant statusVar = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute);
    if (statusVar.isValid()) {
        qDebug() << "HTTP Status:" << statusVar.toInt();
    }

    QByteArray body = reply->readAll();
    qDebug() << "Body size:" << body.size();
    qDebug().noquote() << "Body:" << body;

    QString errorMsg = reply->errorString();
    if (reply->error() == QNetworkReply::TimeoutError ||
        reply->error() == QNetworkReply::OperationCanceledError) {
        errorMsg = "TIMEOUT";
    }
    handleError(reply, errorMsg);
    cleanupReply(reply);
}

void LlmConnector::handleResponse(QNetworkReply* reply, const QByteArray& data)
{
    auto it = m_pending.find(reply);
    if (it == m_pending.end()) return;

    PendingRequest pr = it.value();
    int elapsed = pr.timer.elapsed();

    QJsonParseError parseErr;
    QJsonDocument doc = QJsonDocument::fromJson(data, &parseErr);

    if (parseErr.error != QJsonParseError::NoError) {
        emit errorOccurred("Failed to parse response JSON: " + parseErr.errorString());
        return;
    }

    QString content = doc.isObject() ? extractResponseContent(doc.object())
                                     : QString::fromUtf8(data);

    Response response;
    response.prompt   = ""; //pr.prompt;
    response.response = content;
    response.time     = elapsed;

    emit responseReceived(response);
}

void LlmConnector::handleError(QNetworkReply* reply, const QString& errorMessage)
{
    emit errorOccurred(errorMessage);
}

void LlmConnector::cleanupReply(QNetworkReply* reply)
{
    reply->deleteLater();
    m_pending.remove(reply);
}

void LlmConnector::abortAllRequests()
{
    for (auto it = m_pending.begin(); it != m_pending.end(); ++it) {
        it.key()->abort();
    }
    m_pending.clear();
}

QString LlmConnector::extractResponseContent(const QJsonObject& obj) const
{
    if (obj.contains("choices") && obj["choices"].isArray()) {
        QJsonArray choices = obj["choices"].toArray();
        if (!choices.isEmpty()) {
            QJsonObject choice = choices.first().toObject();
            if (choice.contains("message")) {
                return choice["message"].toObject()["content"].toString();
            }
            if (choice.contains("text")) {
                return choice["text"].toString();
            }
        }
    }
    if (obj.contains("response")) return obj["response"].toString();
    if (obj.contains("text"))     return obj["text"].toString();
    if (obj.contains("generations") && obj["generations"].isArray()) {
        return obj["generations"].toArray().first().toObject()["text"].toString();
    }

    return QJsonDocument(obj).toJson(QJsonDocument::Compact);
}








































}