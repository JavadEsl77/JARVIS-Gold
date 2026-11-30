#pragma once

#include <QDateTime>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QObject>
#include <QTimer>
#include <QVariantList>
#include <QVariantMap>

class QNetworkReply;

class MarketController final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantMap market READ market NOTIFY marketChanged)
    Q_PROPERTY(QVariantList goldTrend READ goldTrend NOTIFY marketChanged)
    Q_PROPERTY(QVariantMap settings READ settings NOTIFY settingsChanged)
    Q_PROPERTY(QVariantMap initialGeometry READ initialGeometry CONSTANT)
    Q_PROPERTY(QString statusText READ statusText NOTIFY stateChanged)
    Q_PROPERTY(QString lastUpdatedText READ lastUpdatedText NOTIFY stateChanged)
    Q_PROPERTY(QString countdownText READ countdownText NOTIFY countdownChanged)
    Q_PROPERTY(QString platformMode READ platformMode CONSTANT)
    Q_PROPERTY(bool online READ online NOTIFY stateChanged)
    Q_PROPERTY(bool stale READ stale NOTIFY stateChanged)
    Q_PROPERTY(bool loading READ loading NOTIFY stateChanged)

public:
    explicit MarketController(QObject* parent = nullptr);

    QVariantMap market() const { return m_market; }
    QVariantList goldTrend() const { return m_goldTrend; }
    QVariantMap settings() const;
    QVariantMap initialGeometry() const;
    QString statusText() const;
    QString lastUpdatedText() const;
    QString countdownText() const;
    QString platformMode() const;
    bool online() const { return m_online; }
    bool stale() const { return m_stale; }
    bool loading() const { return m_pendingRequests > 0; }

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void saveSettings(const QString& themeKey, int refreshSeconds,
                                  const QVariantMap& visibility);
    Q_INVOKABLE void saveWindowGeometry(int x, int y, int width, int height);

signals:
    void marketChanged();
    void settingsChanged();
    void stateChanged();
    void countdownChanged();

private:
    void requestEndpoint(const QString& name, const QString& path);
    void finishEndpoint(const QString& name, QNetworkReply* reply);
    void completeRefresh();
    void rebuildMarket();
    void loadCache();
    void saveCache() const;
    void loadSettings();
    QString cachePath() const;
    QString settingsPath() const;

    QNetworkAccessManager m_network;
    QTimer m_clock;
    QJsonObject m_cache;
    QVariantMap m_market;
    QVariantList m_goldTrend;
    QString m_apiBase = QStringLiteral("https://telegram-ai-bot.javades755.workers.dev");
    QString m_themeKey = QStringLiteral("gold");
    QDateTime m_lastSuccess;
    QDateTime m_nextRefresh;
    int m_refreshSeconds = 300;
    int m_pendingRequests = 0;
    int m_successfulRequests = 0;
    bool m_online = false;
    bool m_stale = false;
    bool m_hasData = false;
    QVariantMap m_visibility;
    QVariantMap m_geometry;
};

