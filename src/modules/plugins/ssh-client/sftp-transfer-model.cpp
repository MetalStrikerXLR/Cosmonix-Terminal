#include "sftp-transfer-model.h"
#include <QDebug>

SftpTransferModel::SftpTransferModel(QObject* parent)
    : QAbstractListModel(parent)
    , m_client(nullptr)
{
}

SftpTransferModel::~SftpTransferModel() = default;

void SftpTransferModel::setClient(SftpClient* client)
{
    if (m_client == client) {
        return;
    }

    if (m_client) {
        disconnect(m_client, nullptr, this, nullptr);
    }

    m_client = client;

    beginResetModel();
    m_jobs.clear();
    if (m_client) {
        m_jobs = m_client->activeJobs();
        connect(m_client, &SftpClient::jobAdded, this, &SftpTransferModel::handleJobAdded);
        connect(m_client, &SftpClient::jobProgress, this, &SftpTransferModel::handleJobProgress);
        connect(m_client, &SftpClient::jobFinished, this, &SftpTransferModel::handleJobFinished);
    }
    endResetModel();

    emit clientChanged();
}

int SftpTransferModel::rowCount(const QModelIndex& parent) const
{
    if (parent.isValid()) {
        return 0;
    }

    return m_jobs.size();
}

QVariant SftpTransferModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() >= m_jobs.size()) {
        return QVariant();
    }

    const auto& job = m_jobs.at(index.row());
    switch (role) {
        case IdRole: return job.id;
        case FileNameRole: return job.fileName;
        case SourceRole: return job.source;
        case DestRole: return job.dest;
        case ProgressRole: return job.progress;
        case SizeRole: return job.size;
        case StatusRole: return job.status;
        case IsUploadRole: return job.isUpload;
        case ErrorRole: return job.error;
    }

    return QVariant();
}

QHash<int, QByteArray> SftpTransferModel::roleNames() const
{
    QHash<int, QByteArray> roles;
    roles[IdRole] = "jobId";
    roles[FileNameRole] = "fileName";
    roles[SourceRole] = "source";
    roles[DestRole] = "dest";
    roles[ProgressRole] = "progress";
    roles[SizeRole] = "totalSize";
    roles[StatusRole] = "status";
    roles[IsUploadRole] = "isUpload";
    roles[ErrorRole] = "error";
    return roles;
}

void SftpTransferModel::clearFinished()
{
    for (int i = m_jobs.size() - 1; i >= 0; --i) {
        if (m_jobs[i].status == "completed" || m_jobs[i].status == "error") {
            beginRemoveRows(QModelIndex(), i, i);
            m_jobs.removeAt(i);
            endRemoveRows();
        }
    }
}

void SftpTransferModel::removeJob(const QString& id)
{
    for (int i = 0; i < m_jobs.size(); ++i) {
        if (m_jobs[i].id == id) {
            beginRemoveRows(QModelIndex(), i, i);
            m_jobs.removeAt(i);
            endRemoveRows();
            break;
        }
    }
}

SftpClient *SftpTransferModel::client() const
{
    return m_client;
}

void SftpTransferModel::handleJobAdded(const QString& id, const QString& fileName, bool isUpload)
{
    // Need to get full job details from client or just trust it's already in activeJobs if we check?
    // Signal usually suggests it was just added.
    auto jobs = m_client->activeJobs();
    for (const auto& job : std::as_const(jobs)) {
        if (job.id == id) {
            beginInsertRows(QModelIndex(), m_jobs.size(), m_jobs.size());
            m_jobs.append(job);
            endInsertRows();
            break;
        }
    }
}

void SftpTransferModel::handleJobProgress(const QString& id, qint64 progress, qint64 total)
{
    for (int i = 0; i < m_jobs.size(); ++i) {
        if (m_jobs[i].id == id) {
            m_jobs[i].progress = progress;
            m_jobs[i].size = total;
            m_jobs[i].status = "transferring";
            emit dataChanged(index(i), index(i), {ProgressRole, SizeRole, StatusRole});
            break;
        }
    }
}

void SftpTransferModel::handleJobFinished(const QString& id, bool success, const QString& error)
{
    for (int i = 0; i < m_jobs.size(); ++i) {
        if (m_jobs[i].id == id) {
            m_jobs[i].status = success ? "completed" : "error";
            m_jobs[i].error = error;
            emit dataChanged(index(i), index(i), {StatusRole, ErrorRole});
            break;
        }
    }
}
