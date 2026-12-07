/*
 * SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#ifndef GIGA_LASSO_FILL_REVERSE_KEY_H
#define GIGA_LASSO_FILL_REVERSE_KEY_H

#include <QObject>
#include <QPointer>
#include <QPushButton>

class QWidget;

/**
 * Giga Sketch: the Lasso Fill tool's "reverse key" (default Alt). While it is
 * held, a lasso erases instead of filling (or fills while eraser mode is on,
 * depending on the tool's setting).
 *
 * Alt is a modifier that Krita's input manager always sees (Alt + click is
 * "sample color" in the Giga Sketch input profile); the tool catches that
 * alternate action itself. Any other key is taken here: while the tool is
 * active, an application event filter eats that key's presses in the canvas
 * window (so e.g. Z doesn't swap brushes then) and remembers whether it is
 * held. Text fields keep the key. GUI thread only.
 */
class GigaLassoFillReverseKey : public QObject
{
    Q_OBJECT
public:
    explicit GigaLassoFillReverseKey(QObject *parent = nullptr);
    ~GigaLassoFillReverseKey() override;

    void setKey(int key);
    int key() const { return m_key; }
    bool isAlt() const;

    /// Starts/stops watching the keyboard for the canvas window of
    /// canvasWidget (only while the tool is active).
    void setWatching(bool on, QWidget *canvasWidget = nullptr);

    /// True while the key is held (for Alt: the current keyboard modifiers).
    bool isHeld() const;

    /// Keys a user may pick: Alt or any plain key except the ones the canvas
    /// uses itself (Ctrl, Shift, Meta, Space) and Esc/Enter/Tab/Backspace.
    static bool isAllowedKey(int key);
    static QString keyName(int key);

Q_SIGNALS:
    void heldChanged(bool held);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void setHeld(bool held);
    bool receiverTakesKey(QObject *receiver) const;

    int m_key;
    bool m_watching {false};
    bool m_held {false};
    QPointer<QWidget> m_canvasWidget;
};

/**
 * A button that shows a key; click it and press a key to change it.
 * Esc cancels, keys that aren't allowed show a short hint instead.
 */
class GigaKeyCaptureButton : public QPushButton
{
    Q_OBJECT
public:
    explicit GigaKeyCaptureButton(QWidget *parent = nullptr);
    void setKey(int key);
    int key() const { return m_key; }

Q_SIGNALS:
    void keyChosen(int key);

protected:
    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;
    bool event(QEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;

private:
    void startCapture();
    void stopCapture();
    void choose(int key);

    int m_key;
    bool m_capturing {false};
};

#endif
