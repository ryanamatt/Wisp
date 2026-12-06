// src/backend/brightness/brightness.hpp

#pragma once

#include <QFileSystemWatcher>
#include <QObject>
#include <QQmlEngine>
#include <QString>
#include <QTimer>

class Brightness : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    // ----- Backlight -----
    Q_PROPERTY(bool hasBacklight READ hasBacklight NOTIFY brightnessChanged)
    Q_PROPERTY(int brightnessPercent READ brightnessPercent NOTIFY brightnessChanged)
    Q_PROPERTY(qreal brightnessValue READ brightnessValue NOTIFY brightnessChanged)

    // ----- Night Light (hyprsunset) -----
    Q_PROPERTY(bool nightlightEnabled READ nightlightEnabled NOTIFY nightlightChanged)
    Q_PROPERTY(qreal nightlightWarmth READ nightlightWarmth NOTIFY nightlightChanged)
    Q_PROPERTY(int currentKelvin READ currentKelvin NOTIFY nightlightChanged)
    Q_PROPERTY(int minKelvin READ minKelvin CONSTANT)
    Q_PROPERTY(int maxKelvin READ maxKelvin CONSTANT)

    // ----- Keyboard Backlight -----
    Q_PROPERTY(bool hasKeyboardBacklight READ hasKeyboardBacklight NOTIFY keyboardBacklightChanged)
    Q_PROPERTY(qreal keyboardValue READ keyboardValue NOTIFY keyboardBacklightChanged)
    Q_PROPERTY(int keyboardBacklightValue READ keyboardBacklightValue NOTIFY keyboardBacklightChanged)
    Q_PROPERTY(int maxKeyboardBacklightValue READ maxKeyboardBacklightValue NOTIFY keyboardBacklightChanged)

    // ----- Caps Lock -----
    Q_PROPERTY(bool hasCapsLock READ hasCapsLock NOTIFY capsLockChanged)
    Q_PROPERTY(bool capsLockActive READ capsLockActive NOTIFY capsLockChanged)

    // ----- Num Lock ----
    Q_PROPERTY(bool hasNumLock READ hasNumLock NOTIFY numLockChanged)
    Q_PROPERTY(bool numLockActive READ numLockActive NOTIFY numLockChanged)

public:
    explicit Brightness(QObject *parent = nullptr);

    [[nodiscard]] bool hasBacklight() const {
        return m_hasBacklight;
    }
    [[nodiscard]] int brightnessPercent() const {
        return m_brightnessPercent;
    }
    [[nodiscard]] qreal brightnessValue() const {
        return m_brightnessPercent / 100.0;
    }

    [[nodiscard]] bool nightlightEnabled() const {
        return m_nightlightEnabled;
    }
    [[nodiscard]] qreal nightlightWarmth() const {
        return m_nightlightWarmth;
    }
    [[nodiscard]] int currentKelvin() const;
    [[nodiscard]] static int minKelvin() {
        return kMinKelvin;
    }
    [[nodiscard]] static int maxKelvin() {
        return kMaxKelvin;
    }

    [[nodiscard]] bool hasKeyboardBacklight() const {
        return m_hasKeyboardBacklight;
    }
    [[nodiscard]] qreal keyboardValue() const {
        return m_keyboardValue;
    }
    [[nodiscard]] int keyboardBacklightValue() const;
    [[nodiscard]] int maxKeyboardBacklightValue() const {
        return m_keyboardMaxRaw;
    }

    [[nodiscard]] bool hasCapsLock() const {
        return m_hasCapsLock;
    }
    [[nodiscard]] bool capsLockActive() const {
        return m_capsLockActive;
    }

    [[nodiscard]] bool hasNumLock() const {
        return m_hasNumLock;
    }

    [[nodiscard]] bool numLockActive() const {
        return m_numLockActive;
    }

    Q_INVOKABLE void refreshBrightness();
    // V is between 0..1, inclusive
    Q_INVOKABLE void setBrightness(qreal val);

    Q_INVOKABLE void toggleNightlight();
    Q_INVOKABLE void setNightlightWarmth(qreal val);

    Q_INVOKABLE void refreshKeyboardBacklight();
    Q_INVOKABLE void updateKeyboardBacklightValue(qreal val);

    Q_INVOKABLE void refreshCapsLock();
    Q_INVOKABLE void refreshNumLock();

signals:
    void brightnessChanged();
    void nightlightChanged();
    void keyboardBacklightChanged();
    void capsLockChanged();
    void numLockChanged();

private:
    void onBacklightFileChanged(const QString &path);
    void writeBrightness();
    void applyNightlight() const;
    void writeKeyboardBacklight();
    void onCapsLockFileChanged(const QString &path);
    void onNumLockFileChanged(const QString &path);

    static constexpr int kMinKelvin = 2500;
    static constexpr int kMaxKelvin = 6500;

    void detectBacklightDevice();
    void detectKeyboardBacklightDevice();
    void detectCapsLockDevice();
    void detectNumLockDevice();

    // --- Backlight ---
    bool m_hasBacklight = false;
    QString m_backlightPath; // e.g. /sys/class/backlight/intel_backlight
    int m_backlightMaxRaw = 0;
    int m_brightnessPercent = 0;
    int m_pendingRawBrightness = 0;
    QFileSystemWatcher m_backlightWatcher;
    QTimer m_brightnessWriteDebounce;

    // --- Night Light ---
    bool m_nightlightEnabled = false;
    qreal m_nightlightWarmth = 0.5; // 0 = coolest (off-like), 1 = warmest
    QTimer m_nightlightWriteDebounce;

    // --- Keyboard Backlight ---
    bool m_hasKeyboardBacklight = false;
    QString m_keyboardPath; // e.g. /sys/class/leds/platform::kbd_backlight
    int m_keyboardMaxRaw = 0;
    qreal m_keyboardValue = 0.5;
    QTimer m_keyboardWriteDebounce;

    // --- Caps Lock ---
    bool m_hasCapsLock = false;
    QString m_capsLockPath; // e.g. /sys/class/leds/input20::capslock
    bool m_capsLockActive = false;
    QTimer m_capsLockPollTimer;
    QFileSystemWatcher m_capsLockWatcher;

    // --- Caps Lock ---
    bool m_hasNumLock = false;
    QString m_numLockPath; // e.g. /sys/class/leds/input20::numlock
    bool m_numLockActive = false;
    QTimer m_numLockPollTimer;
    QFileSystemWatcher m_numLockWatcher;
};
