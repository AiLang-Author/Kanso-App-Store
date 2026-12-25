#pragma once
#include <QObject>
#include <QString>

namespace QKeychain {

class Job : public QObject {
    Q_OBJECT
public:
    enum Error { NoError = 0, EntryNotFound = 1, OtherError = 2 };
    explicit Job(const QString& service, QObject* parent = nullptr);
    ~Job() override;
    void setAutoDelete(bool on) { m_autoDelete = on; }
    void setKey(const QString& key) { m_key = key; }
    QString key() const { return m_key; }
    QString service() const { return m_service; }
    Error error() const { return m_error; }
    QString errorString() const { return m_errorString; }
    Q_INVOKABLE void start();

Q_SIGNALS:
    void finished(QKeychain::Job* job);

protected:
    void finish(Error err, const QString& text);
    bool m_autoDelete = false;
    QString m_service;
    QString m_key;
    Error m_error = NoError;
    QString m_errorString;
    bool m_running = false;
};

class ReadPasswordJob : public Job {
    Q_OBJECT
public:
    using Job::Job;
    QString textData() const { return m_text; }
private:
    friend class Job;
    QString m_text;
};

class WritePasswordJob : public Job {
    Q_OBJECT
public:
    using Job::Job;
    void setTextData(const QString& text) { m_text = text; }
    QString textData() const { return m_text; }
private:
    friend class Job;
    QString m_text;
};

class DeletePasswordJob : public Job {
    Q_OBJECT
public:
    using Job::Job;
};

} // namespace QKeychain
