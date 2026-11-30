#include "market_controller.hpp"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSettings>
#include <QStandardPaths>
#include <QtMath>

#include <algorithm>

namespace {

QString persianDigits(QString text)
{
    static const QString latin = QStringLiteral("0123456789");
    static const QString persian = QStringLiteral("۰۱۲۳۴۵۶۷۸۹");
    for (qsizetype i = 0; i < text.size(); ++i) {
        const qsizetype digit = latin.indexOf(text.at(i));
        if (digit >= 0)
            text[i] = persian.at(digit);
    }
    return text;
}

QString price(double value)
{
    if (!qIsFinite(value) || value <= 0.0)
        return QStringLiteral("—");

    QString digits = QString::number(qRound64(value));
    QString grouped;
    grouped.reserve(digits.size() + digits.size() / 3);
    int count = 0;
    for (qsizetype i = digits.size() - 1; i >= 0; --i) {
        if (count == 3) {
            grouped.prepend(QChar(0x066C));
            count = 0;
        }
        grouped.prepend(digits.at(i));
        ++count;
    }
    return persianDigits(grouped);
}

QString percent(double value, bool available = true)
{
    if (!available || !qIsFinite(value))
        return QStringLiteral("—");
    const QString sign = value >= 0.0 ? QStringLiteral("+") : QStringLiteral("−");
    QString number = QString::number(qAbs(value), 'f', 2);
    number.replace('.', QChar(0x066B));
    return sign + persianDigits(number) + QStringLiteral("٪");
}

double number(const QJsonObject& object, const char* key)
{
    const QJsonValue value = object.value(QLatin1String(key));
    if (value.isDouble())
        return value.toDouble();
    if (value.isString())
        return value.toString().toDouble();
    return 0.0;
}

QVariantMap changeMap(double value, bool available = true)
{
    return {{QStringLiteral("text"), percent(value, available)},
            {QStringLiteral("positive"), value >= 0.0},
            {QStringLiteral("available"), available}};
}

QVariantMap historyChange(const QJsonObject& root, const char* key)
{
    const QJsonArray history = root.value(QStringLiteral("history")).toArray();
    double first = 0.0;
    double last = 0.0;
    for (const QJsonValue& row : history) {
        const double value = number(row.toObject(), key);
        if (value <= 0.0)
            continue;
        if (first <= 0.0)
            first = value;
        last = value;
    }
    if (first <= 0.0 || last <= 0.0)
        return changeMap(0.0, false);
    return changeMap(((last - first) / first) * 100.0, true);
}

} // namespace

MarketController::MarketController(QObject* parent)
    : QObject(parent)
{
    m_visibility = {
        {QStringLiteral("gold18"), true},
        {QStringLiteral("mesghal"), true},
        {QStringLiteral("ounce"), true},
        {QStringLiteral("coins"), true},
        {QStringLiteral("dollar"), true},
        {QStringLiteral("coinNim"), true},
        {QStringLiteral("coinRob"), true},
        {QStringLiteral("coinGhadim"), true},
        {QStringLiteral("coinParsian"), false},
        {QStringLiteral("coinArzesh"), false},
        {QStringLiteral("coinHobab"), false}
    };

    loadSettings();
    loadCache();

    m_clock.setInterval(1000);
    connect(&m_clock, &QTimer::timeout, this, [this] {
        emit countdownChanged();
        if (m_pendingRequests == 0 && QDateTime::currentDateTime() >= m_nextRefresh)
            refresh();
    });
    m_clock.start();
    QTimer::singleShot(0, this, &MarketController::refresh);
}

QVariantMap MarketController::settings() const
{
    return {{QStringLiteral("theme"), m_themeKey},
            {QStringLiteral("refreshSeconds"), m_refreshSeconds},
            {QStringLiteral("visibility"), m_visibility}};
}

QVariantMap MarketController::initialGeometry() const
{
    return m_geometry;
}

QString MarketController::statusText() const
{
    if (m_pendingRequests > 0 && !m_hasData)
        return QStringLiteral("در حال اتصال");
    if (m_online)
        return QStringLiteral("API متصل");
    if (m_stale)
        return QStringLiteral("نمایش دادهٔ ذخیره‌شده");
    return QStringLiteral("اتصال برقرار نیست");
}

QString MarketController::lastUpdatedText() const
{
    if (!m_lastSuccess.isValid())
        return QStringLiteral("هنوز بروزرسانی نشده");
    return QStringLiteral("آخرین بروزرسانی  •  ")
        + persianDigits(m_lastSuccess.toLocalTime().toString(QStringLiteral("HH:mm")));
}

QString MarketController::countdownText() const
{
    if (m_pendingRequests > 0)
        return QStringLiteral("در حال دریافت اطلاعات");
    const qint64 remaining = qMax<qint64>(0, QDateTime::currentDateTime().secsTo(m_nextRefresh));
    const QString value = QStringLiteral("%1:%2")
                              .arg(remaining / 60, 2, 10, QLatin1Char('0'))
                              .arg(remaining % 60, 2, 10, QLatin1Char('0'));
    return QStringLiteral("بروزرسانی بعدی  ") + persianDigits(value);
}

QString MarketController::platformMode() const
{
    const QString platform = QGuiApplication::platformName().toLower();
    if (platform.contains(QStringLiteral("wayland")))
        return QStringLiteral("Wayland • حالت شناور");
    if (platform.contains(QStringLiteral("xcb")))
        return QStringLiteral("X11 • حالت دسکتاپ");
    return platform;
}

void MarketController::refresh()
{
    if (m_pendingRequests > 0)
        return;

    m_pendingRequests = 3;
    m_successfulRequests = 0;
    emit stateChanged();
    emit countdownChanged();

    requestEndpoint(QStringLiteral("gold"), QStringLiteral("/api/gold?range=24h"));
    requestEndpoint(QStringLiteral("coin"), QStringLiteral("/api/coin?range=24h"));
    requestEndpoint(QStringLiteral("dollar"), QStringLiteral("/api/dollar?range=24h"));
}

void MarketController::requestEndpoint(const QString& name, const QString& path)
{
    QNetworkRequest request(QUrl(m_apiBase + path));
    request.setHeader(QNetworkRequest::UserAgentHeader, QStringLiteral("JARVISGold/1.1"));
    request.setTransferTimeout(15000);
    QNetworkReply* reply = m_network.get(request);
    connect(reply, &QNetworkReply::finished, this, [this, name, reply] {
        finishEndpoint(name, reply);
    });
}

void MarketController::finishEndpoint(const QString& name, QNetworkReply* reply)
{
    const QByteArray body = reply->readAll();
    if (reply->error() == QNetworkReply::NoError) {
        QJsonParseError parseError{};
        const QJsonDocument document = QJsonDocument::fromJson(body, &parseError);
        if (parseError.error == QJsonParseError::NoError && document.isObject()) {
            m_cache.insert(name, document.object());
            ++m_successfulRequests;
        }
    }
    reply->deleteLater();

    --m_pendingRequests;
    if (m_pendingRequests == 0)
        completeRefresh();
}

void MarketController::completeRefresh()
{
    if (m_successfulRequests > 0) {
        m_online = true;
        m_stale = false;
        m_lastSuccess = QDateTime::currentDateTimeUtc();
        m_cache.insert(QStringLiteral("lastSuccess"), m_lastSuccess.toString(Qt::ISODate));
        saveCache();
        rebuildMarket();
    } else {
        m_online = false;
        m_stale = m_hasData;
    }

    m_nextRefresh = QDateTime::currentDateTime().addSecs(m_refreshSeconds);
    emit stateChanged();
    emit countdownChanged();
}

void MarketController::rebuildMarket()
{
    const QJsonObject gold = m_cache.value(QStringLiteral("gold")).toObject();
    const QJsonObject coin = m_cache.value(QStringLiteral("coin")).toObject();
    const QJsonObject dollar = m_cache.value(QStringLiteral("dollar")).toObject();
    const QJsonObject goldCurrent = gold.value(QStringLiteral("current")).toObject();
    const QJsonObject coinCurrent = coin.value(QStringLiteral("current")).toObject();
    const QJsonObject dollarCurrent = dollar.value(QStringLiteral("current")).toObject();
    const QJsonObject gold24 = gold.value(QStringLiteral("changes")).toObject()
                                   .value(QStringLiteral("24h")).toObject();
    const QJsonObject coinOhlc = coin.value(QStringLiteral("ohlc")).toObject()
                                     .value(QStringLiteral("coin")).toObject();
    const QJsonObject dollarOhlc = dollar.value(QStringLiteral("ohlc")).toObject();

    m_market = {
        {QStringLiteral("gold18"), price(number(goldCurrent, "gold18"))},
        {QStringLiteral("mesghal"), price(number(goldCurrent, "mesghal"))},
        {QStringLiteral("ounce"), price(number(goldCurrent, "ounce"))},
        {QStringLiteral("coin"), price(number(coinCurrent, "coin"))},
        {QStringLiteral("coinNim"), price(number(coinCurrent, "coinNim"))},
        {QStringLiteral("coinRob"), price(number(coinCurrent, "coinRob"))},
        {QStringLiteral("coinGhadim"), price(number(coinCurrent, "coinGhadim"))},
        {QStringLiteral("coinParsian"), price(number(coinCurrent, "coinParsian"))},
        {QStringLiteral("coinArzesh"), price(number(coinCurrent, "coinArzesh"))},
        {QStringLiteral("coinHobab"), price(number(coinCurrent, "coinHobab"))},
        {QStringLiteral("dollar"), price(number(dollarCurrent, "price"))},
        {QStringLiteral("dollarHigh"), price(number(dollarCurrent, "high"))},
        {QStringLiteral("dollarLow"), price(number(dollarCurrent, "low"))},
        {QStringLiteral("goldChange"), changeMap(number(gold24, "percent"), gold24.value(QStringLiteral("available")).toBool(true))},
        {QStringLiteral("mesghalChange"), historyChange(gold, "mesghal")},
        {QStringLiteral("ounceChange"), historyChange(gold, "ounce")},
        {QStringLiteral("coinChange"), changeMap(number(coinOhlc, "changePercent"), !coinOhlc.isEmpty())},
        {QStringLiteral("coinNimChange"), historyChange(coin, "coinNim")},
        {QStringLiteral("coinRobChange"), historyChange(coin, "coinRob")},
        {QStringLiteral("coinGhadimChange"), historyChange(coin, "coinGhadim")},
        {QStringLiteral("coinParsianChange"), historyChange(coin, "coinParsian")},
        {QStringLiteral("coinArzeshChange"), historyChange(coin, "coinArzesh")},
        {QStringLiteral("coinHobabChange"), historyChange(coin, "coinHobab")},
        {QStringLiteral("dollarChange"), changeMap(number(dollarOhlc, "changePercent"), !dollarOhlc.isEmpty())}
    };

    m_goldTrend.clear();
    const QJsonArray history = gold.value(QStringLiteral("history")).toArray();
    QVector<double> values;
    values.reserve(history.size());
    for (const QJsonValue& row : history) {
        const double value = number(row.toObject(), "gold18");
        if (value > 0.0)
            values.push_back(value);
    }
    if (!values.isEmpty()) {
        const auto bounds = std::minmax_element(values.cbegin(), values.cend());
        const double span = qMax(1.0, *bounds.second - *bounds.first);
        for (double value : values)
            m_goldTrend.push_back((value - *bounds.first) / span);
    }

    m_hasData = number(goldCurrent, "gold18") > 0.0
             || number(coinCurrent, "coin") > 0.0
             || number(dollarCurrent, "price") > 0.0;
    emit marketChanged();
}

void MarketController::saveSettings(const QString& themeKey, int refreshSeconds,
                                    const QVariantMap& visibility)
{
    m_themeKey = themeKey;
    m_refreshSeconds = qBound(30, refreshSeconds, 3600);
    for (auto it = visibility.cbegin(); it != visibility.cend(); ++it) {
        if (m_visibility.contains(it.key()))
            m_visibility[it.key()] = it.value().toBool();
    }

    QSettings settings(settingsPath(), QSettings::IniFormat);
    settings.setValue(QStringLiteral("widget/apiBase"), m_apiBase);
    settings.setValue(QStringLiteral("widget/theme"), m_themeKey);
    settings.setValue(QStringLiteral("widget/refreshSeconds"), m_refreshSeconds);
    for (auto it = m_visibility.cbegin(); it != m_visibility.cend(); ++it)
        settings.setValue(QStringLiteral("visibility/") + it.key(), it.value());
    settings.sync();

    m_nextRefresh = QDateTime::currentDateTime().addSecs(m_refreshSeconds);
    emit settingsChanged();
    emit countdownChanged();
}

void MarketController::saveWindowGeometry(int x, int y, int width, int height)
{
    if (width < 420 || height < 650)
        return;
    m_geometry = {{QStringLiteral("valid"), true},
                  {QStringLiteral("x"), x}, {QStringLiteral("y"), y},
                  {QStringLiteral("width"), width}, {QStringLiteral("height"), height}};
    QSettings settings(settingsPath(), QSettings::IniFormat);
    settings.setValue(QStringLiteral("geometry/valid"), true);
    settings.setValue(QStringLiteral("geometry/x"), x);
    settings.setValue(QStringLiteral("geometry/y"), y);
    settings.setValue(QStringLiteral("geometry/width"), width);
    settings.setValue(QStringLiteral("geometry/height"), height);
}

QString MarketController::cachePath() const
{
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
         + QStringLiteral("/cache.json");
}

QString MarketController::settingsPath() const
{
    return QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation)
         + QStringLiteral("/settings.ini");
}

void MarketController::loadCache()
{
    QFile file(cachePath());
    if (file.open(QIODevice::ReadOnly)) {
        const QJsonDocument document = QJsonDocument::fromJson(file.readAll());
        if (document.isObject()) {
            m_cache = document.object();
            m_lastSuccess = QDateTime::fromString(
                m_cache.value(QStringLiteral("lastSuccess")).toString(), Qt::ISODate);
            rebuildMarket();
            m_stale = m_hasData;
        }
    }
    m_nextRefresh = QDateTime::currentDateTime();
}

void MarketController::saveCache() const
{
    const QString path = cachePath();
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile file(path);
    if (file.open(QIODevice::WriteOnly | QIODevice::Truncate))
        file.write(QJsonDocument(m_cache).toJson(QJsonDocument::Compact));
}

void MarketController::loadSettings()
{
    const QString path = settingsPath();
    QDir().mkpath(QFileInfo(path).absolutePath());
    QSettings settings(path, QSettings::IniFormat);
    m_apiBase = settings.value(QStringLiteral("widget/apiBase"), m_apiBase).toString();
    m_themeKey = settings.value(QStringLiteral("widget/theme"), m_themeKey).toString();
    m_refreshSeconds = qBound(30, settings.value(QStringLiteral("widget/refreshSeconds"), 300).toInt(), 3600);
    for (auto it = m_visibility.begin(); it != m_visibility.end(); ++it)
        it.value() = settings.value(QStringLiteral("visibility/") + it.key(), it.value()).toBool();
    int savedHeight = settings.value(QStringLiteral("geometry/height"), 800).toInt();
    const int layoutRevision = settings.value(QStringLiteral("widget/layoutRevision"), 0).toInt();
    if (layoutRevision < 2 && savedHeight > 800) {
        savedHeight = 800;
        settings.setValue(QStringLiteral("geometry/height"), savedHeight);
    }
    settings.setValue(QStringLiteral("widget/layoutRevision"), 2);
    settings.sync();

    m_geometry = {
        {QStringLiteral("valid"), settings.value(QStringLiteral("geometry/valid"), false)},
        {QStringLiteral("x"), settings.value(QStringLiteral("geometry/x"), 40)},
        {QStringLiteral("y"), settings.value(QStringLiteral("geometry/y"), 40)},
        {QStringLiteral("width"), settings.value(QStringLiteral("geometry/width"), 520)},
        {QStringLiteral("height"), savedHeight}
    };
}

