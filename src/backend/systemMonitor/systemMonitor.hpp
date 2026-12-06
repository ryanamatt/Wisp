// src/backend/systemMonitor/systemMonitor.hpp

#pragma once

#include <QMetaType>
#include <QObject>
#include <QQmlEngine>
#include <QString>
#include <QThread>
#include <QTimer>
#include <QVariantList>
#include <chrono>
#include <filesystem>
#include <vector>

struct SystemStats {
    double cpuTemp;
    double cpuUsage;
    double memTotal;
    double memUsed;
    double gpuTemp;
    double gpuUsage;
    double uptimeSeconds;
    double loadAvg1;
    double loadAvg5;
    double loadAvg15;
    double netRxBytesPerSec;
    double netTxBytesPerSec;
};

Q_DECLARE_METATYPE(SystemStats)

// One real, physical partition discovered from /proc/mounts.
struct PartitionStats {
    QString device;     // e.g. /dev/nvme0n1p2
    QString mountpoint; // e.g. / or /home
    double total;       // GB
    double used;        // GB
};

// Does the actual (blocking) work of polling /proc, /sys, and spawning
// nvidia-smi. Lives on a dedicated QThread so none of this can stall the
// QML/UI thread.
class SystemMonitorWorker : public QObject {
    Q_OBJECT

public:
    explicit SystemMonitorWorker();

public slots:
    // Connected to QThread::started(), so this only runs once the
    // worker thread's own event loop is live. Creates and starts the
    // QTimer here (a QTimer must be created on the thread it runs on).
    void start();
    void updateSystem();
    void setLowPowerMode(bool enabled);

signals:
    void statsReady(SystemStats stats, QVariantList partitions);

private:
    SystemStats systemStats;
    QTimer *m_timer = nullptr;
    bool m_lowPower = false;
    std::chrono::steady_clock::time_point m_prevNetSampleTime;

    void getCpuTemp();

    unsigned long long m_prevIdle = 0;
    unsigned long long m_prevTotal = 0;
    void calculateCpuUsage();

    void getMemoryUsage();

    void getUptime();

    void getLoadAverage();

    void getPartitions();
    std::vector<PartitionStats> m_partitions;
    [[nodiscard]] QVariantList partitionsAsVariantList() const;

    unsigned long long m_prevRxBytes = 0;
    unsigned long long m_prevTxBytes = 0;
    bool m_hasPrevNetSample = false;
    void getNetworkStats();

    // GPU stats: supports NVIDIA (via nvidia-smi) and other vendors
    // (AMD/Intel) via sysfs.
    enum class GpuBackend : std::uint8_t { Unknown, None, Nvidia, Amd, Intel };
    GpuBackend m_gpuBackend = GpuBackend::Unknown;
    QString m_gpuHwmonTempPath;   // cached sysfs path, AMD/Intel with hwmon support
    QString m_gpuBusyPercentPath; // cached sysfs path, AMD/Intel with hwmon support

    bool detectNvidia();
    bool detectAmdCard(const std::filesystem::path &cardPath);
    bool detectIntelCard(const std::filesystem::path &cardPath);

    // Fallback path for plain i915 Intel GPUs (most integrated "Arc
    // Graphics" iGPUs) that don't expose gpu_busy_percent or a GPU hwmon
    // sensor. Busy % is derived from the delta in RC6 idle residency.
    QString m_gpuRc6Path;
    unsigned long long m_prevGpuRc6Ms = 0;
    std::chrono::steady_clock::time_point m_prevGpuSampleTime;
    bool m_hasPrevGpuSample = false;

    void getGpuStats();
    void detectGpuBackend();
    bool readNvidiaGpuStats();
    bool readAmdGpuStats();
    bool readIntelGpuStats();
};

class SystemMonitor : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(bool lowPowerMode READ lowPowerMode WRITE setLowPowerMode NOTIFY lowPowerModeChanged)

    Q_PROPERTY(double cpuTemp READ cpuTemp NOTIFY systemChanged)
    Q_PROPERTY(double cpuUsage READ cpuUsage NOTIFY systemChanged)
    Q_PROPERTY(double memTotal READ memTotal NOTIFY systemChanged)
    Q_PROPERTY(double memUsed READ memUsed NOTIFY systemChanged)
    Q_PROPERTY(double gpuTemp READ gpuTemp NOTIFY systemChanged)
    Q_PROPERTY(double gpuUsage READ gpuUsage NOTIFY systemChanged)
    Q_PROPERTY(double uptimeSeconds READ uptimeSeconds NOTIFY systemChanged)
    Q_PROPERTY(double loadAvg1 READ loadAvg1 NOTIFY systemChanged)
    Q_PROPERTY(double loadAvg5 READ loadAvg5 NOTIFY systemChanged)
    Q_PROPERTY(double loadAvg15 READ loadAvg15 NOTIFY systemChanged)
    Q_PROPERTY(QVariantList partitions READ partitions NOTIFY systemChanged)
    Q_PROPERTY(double netRxBytesPerSec READ netRxBytesPerSec NOTIFY systemChanged)
    Q_PROPERTY(double netTxBytesPerSec READ netTxBytesPerSec NOTIFY systemChanged)

public:
    explicit SystemMonitor(QObject *parent = nullptr);
    ~SystemMonitor() override;

    [[nodiscard]] bool lowPowerMode() const {
        return m_lowPowerMode;
    }
    Q_INVOKABLE void setLowPowerMode(bool enabled);

    [[nodiscard]] double cpuTemp() const;
    [[nodiscard]] double cpuUsage() const;
    [[nodiscard]] double memTotal() const;
    [[nodiscard]] double memUsed() const;
    [[nodiscard]] double gpuTemp() const;
    [[nodiscard]] double gpuUsage() const;
    [[nodiscard]] double uptimeSeconds() const;
    [[nodiscard]] double loadAvg1() const;
    [[nodiscard]] double loadAvg5() const;
    [[nodiscard]] double loadAvg15() const;
    [[nodiscard]] QVariantList partitions() const;
    [[nodiscard]] double netRxBytesPerSec() const;
    [[nodiscard]] double netTxBytesPerSec() const;

signals:
    void systemChanged();
    void lowPowerModeChanged();
    void lowPowerModeRequested(bool enabled); // to work thread

private slots:
    // Runs on the main thread (queued connection from the worker).
    void onStatsReady(SystemStats stats, QVariantList partitions);

private:
    QThread m_workerThread;
    bool m_lowPowerMode;
    SystemStats systemStats;
    QVariantList m_partitions;
};
