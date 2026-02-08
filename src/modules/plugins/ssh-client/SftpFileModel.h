#ifndef SFTP_FILE_MODEL_H
#define SFTP_FILE_MODEL_H

#include <QQmlEngine>
#include <QAbstractListModel>
#include <QDateTime>
#include <QList>
#include "SftpClient.h"

struct SftpEntry {
    QString name;
    QString path;
    bool isDir;
    qint64 size = 0;
    QDateTime lastModified;
};

class SftpFileModel : public QAbstractListModel
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(SftpClient* client READ client WRITE setClient NOTIFY clientChanged)
    Q_PROPERTY(QString currentPath READ currentPath NOTIFY currentPathChanged)
    Q_PROPERTY(bool loading READ loading NOTIFY loadingChanged)

public:
    enum SftpRoles {
        NameRole = Qt::UserRole + 1,
        PathRole,
        IsDirRole,
        SizeRole,
        ModifiedRole
    };

    explicit SftpFileModel(QObject* parent = nullptr);
    ~SftpFileModel();

    //////////////////////////
    //--- Core Interface ---//
    //////////////////////////

    SftpClient* client() const { return m_client; }
    void setClient(SftpClient* client);

    QString currentPath() const { return m_currentPath; }
    bool loading() const { return m_loading; }

    Q_INVOKABLE void navigateTo(const QString& path);
    Q_INVOKABLE void navigateUp();
    Q_INVOKABLE void refresh();
    
    // QAbstractListModel interface
    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
    QHash<int, QByteArray> roleNames() const override;

signals:
    void clientChanged();
    void currentPathChanged();
    void loadingChanged();

private slots:
    void handleDirectoryListed(const QString& path, const QVariantList& files);
    void handleSftpError(const QString& message);

private:
    void clear();
    void setLoading(bool loading);

    SftpClient* m_client;
    QString m_currentPath;
    QList<SftpEntry> m_entries;
    bool m_loading;
};

#endif // SFTP_FILE_MODEL_H
