#pragma once
#include <QObject>
#include <QString>
#include <QStringList>
#include <QKeySequence>
#include <functional>
#include <memory>

namespace native {
struct ClipboardInfo {
    quint64 sequence = 0;
    bool secret = false;
    bool available = true;
    QString source;
    QStringList formats;
    QStringList allowedPolicyFormats;
};
// Cheap, payload-free change counter. Zero means this backend has no counter.
quint64 clipboardSequence();
ClipboardInfo clipboardInfo();
// True when a known password manager process is running (fails closed where
// the process list cannot be read). Used by the strict-privacy preference.
bool passwordManagerRunning();
bool setAutostart(bool enabled, QString& error);
bool autostartEnabled();
QString platformLimitations();

// Native clipboard-change notification (Windows: WM_CLIPBOARDUPDATE listener).
// The callback runs on the GUI thread; it is a no-op where unsupported.
class ClipboardWatcher {
public:
    explicit ClipboardWatcher(std::function<void()> callback);
    ~ClipboardWatcher();
    ClipboardWatcher(const ClipboardWatcher&)=delete;
    ClipboardWatcher& operator=(const ClipboardWatcher&)=delete;
private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

class Hotkey : public QObject {
    Q_OBJECT
public:
    explicit Hotkey(QObject* parent=nullptr);
    ~Hotkey() override;
    bool registerShortcut(const QKeySequence&, QString& error);
    void unregisterShortcut();
signals:
    void activated();
private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
}
