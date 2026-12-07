/*
 * SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 * SPDX-License-Identifier: GPL-2.0-or-later
 */

#include "GigaLassoFillReverseKey.h"

#include <QAbstractSpinBox>
#include <QApplication>
#include <QComboBox>
#include <QGuiApplication>
#include <QKeyEvent>
#include <QKeySequence>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QTextEdit>
#include <QTimer>
#include <QToolTip>
#include <QWidget>

#include <klocalizedstring.h>

GigaLassoFillReverseKey::GigaLassoFillReverseKey(QObject *parent)
    : QObject(parent)
    , m_key(Qt::Key_Alt)
{
}

GigaLassoFillReverseKey::~GigaLassoFillReverseKey()
{
    setWatching(false);
}

void GigaLassoFillReverseKey::setKey(int key)
{
    if (!isAllowedKey(key)) {
        key = Qt::Key_Alt;
    }
    if (key == m_key) {
        return;
    }
    m_key = key;
    setHeld(false);
}

bool GigaLassoFillReverseKey::isAlt() const
{
    return m_key == Qt::Key_Alt;
}

void GigaLassoFillReverseKey::setWatching(bool on, QWidget *canvasWidget)
{
    if (on) {
        m_canvasWidget = canvasWidget;
    }
    if (on == m_watching) {
        return;
    }
    m_watching = on;
    // One filter on the application sees key events before Krita's input
    // manager (which filters the canvas widget) and before QAction shortcuts.
    if (on) {
        qApp->installEventFilter(this);
    } else {
        qApp->removeEventFilter(this);
        setHeld(false);
    }
}

bool GigaLassoFillReverseKey::isHeld() const
{
    if (isAlt()) {
        return QGuiApplication::queryKeyboardModifiers() & Qt::AltModifier;
    }
    return m_held;
}

bool GigaLassoFillReverseKey::isAllowedKey(int key)
{
    switch (key) {
    case 0:
    case Qt::Key_unknown:
    case Qt::Key_Control:
    case Qt::Key_Shift:
    case Qt::Key_Meta:
    case Qt::Key_Super_L:
    case Qt::Key_Super_R:
    case Qt::Key_AltGr:
    case Qt::Key_CapsLock:
    case Qt::Key_Space:
    case Qt::Key_Escape:
    case Qt::Key_Return:
    case Qt::Key_Enter:
    case Qt::Key_Tab:
    case Qt::Key_Backtab:
    case Qt::Key_Backspace:
        return false;
    default:
        return true;
    }
}

QString GigaLassoFillReverseKey::keyName(int key)
{
    if (key == Qt::Key_Alt) {
        return i18nc("keyboard key", "Alt");
    }
    return QKeySequence(key).toString(QKeySequence::NativeText);
}

void GigaLassoFillReverseKey::setHeld(bool held)
{
    if (held == m_held) {
        return;
    }
    m_held = held;
    Q_EMIT heldChanged(held);
}

bool GigaLassoFillReverseKey::receiverTakesKey(QObject *receiver) const
{
    // Only key events meant for the canvas window, and never for text input.
    QWidget *w = qobject_cast<QWidget *>(receiver);
    if (!w || !m_canvasWidget || w->window() != m_canvasWidget->window()) {
        return false;
    }
    if (qobject_cast<QLineEdit *>(w) || qobject_cast<QAbstractSpinBox *>(w) ||
        qobject_cast<QTextEdit *>(w) || qobject_cast<QPlainTextEdit *>(w) ||
        qobject_cast<GigaKeyCaptureButton *>(w)) {
        return false;
    }
    if (QComboBox *combo = qobject_cast<QComboBox *>(w)) {
        if (combo->isEditable()) return false;
    }
    if (w->testAttribute(Qt::WA_InputMethodEnabled) && w != m_canvasWidget) {
        return false; // other text-like widgets
    }
    return true;
}

bool GigaLassoFillReverseKey::eventFilter(QObject *watched, QEvent *event)
{
    switch (event->type()) {
    case QEvent::ShortcutOverride:
    case QEvent::KeyPress:
    case QEvent::KeyRelease: {
        QKeyEvent *ke = static_cast<QKeyEvent *>(event);
        if (isAlt()) {
            // Alt: just watch it (cursor cue); Krita needs to see Alt itself.
            if (ke->key() == Qt::Key_Alt && !ke->isAutoRepeat() && event->type() != QEvent::ShortcutOverride) {
                Q_EMIT heldChanged(event->type() == QEvent::KeyPress);
            }
            return false;
        }
        if (ke->key() != m_key || !receiverTakesKey(watched)) {
            return false;
        }
        // Only the bare key is ours: Ctrl+Z, Shift+Z, ... stay shortcuts.
        // A release always ends a hold we started.
        const Qt::KeyboardModifiers chord = Qt::ControlModifier | Qt::AltModifier |
                                            Qt::ShiftModifier | Qt::MetaModifier;
        if (event->type() != QEvent::KeyRelease && (ke->modifiers() & chord)) {
            return false;
        }
        if (event->type() == QEvent::KeyRelease && !m_held) {
            return false;
        }
        if (event->type() == QEvent::ShortcutOverride) {
            // Accepting the override = no QAction shortcut fires for it.
            event->accept();
            return true;
        }
        if (!ke->isAutoRepeat()) {
            setHeld(event->type() == QEvent::KeyPress);
        }
        event->accept();
        return true;
    }
    case QEvent::ApplicationDeactivate:
        setHeld(false);
        break;
    default:
        break;
    }
    return false;
}

// ---------------------------------------------------------------------------

GigaKeyCaptureButton::GigaKeyCaptureButton(QWidget *parent)
    : QPushButton(parent)
    , m_key(Qt::Key_Alt)
{
    setObjectName(QStringLiteral("gigaReverseKeyButton"));
    setToolTip(i18n("Click, then press the key to use"));
    setText(GigaLassoFillReverseKey::keyName(m_key));
    connect(this, &QPushButton::clicked, this, [this]() {
        if (!m_capturing) startCapture();
    });
}

void GigaKeyCaptureButton::setKey(int key)
{
    m_key = key;
    if (!m_capturing) {
        setText(GigaLassoFillReverseKey::keyName(key));
    }
}

void GigaKeyCaptureButton::startCapture()
{
    m_capturing = true;
    setText(i18n("Press a key..."));
    setFocus(Qt::OtherFocusReason);
    grabKeyboard();
}

void GigaKeyCaptureButton::stopCapture()
{
    if (!m_capturing) return;
    m_capturing = false;
    releaseKeyboard();
    setText(GigaLassoFillReverseKey::keyName(m_key));
}

void GigaKeyCaptureButton::choose(int key)
{
    stopCapture();
    if (key != m_key) {
        setKey(key);
        Q_EMIT keyChosen(key);
    }
}

bool GigaKeyCaptureButton::event(QEvent *e)
{
    // While capturing, a letter must not trigger the window's shortcuts.
    if (m_capturing && e->type() == QEvent::ShortcutOverride) {
        e->accept();
        return true;
    }
    return QPushButton::event(e);
}

void GigaKeyCaptureButton::keyPressEvent(QKeyEvent *event)
{
    if (!m_capturing) {
        QPushButton::keyPressEvent(event);
        return;
    }
    event->accept();
    if (event->isAutoRepeat()) return;
    const int key = event->key();
    if (key == Qt::Key_Escape) {
        stopCapture();
        return;
    }
    if (!GigaLassoFillReverseKey::isAllowedKey(key)) {
        QToolTip::showText(mapToGlobal(QPoint(0, height())),
                           i18n("The canvas already uses that key. Pick Alt or a letter/number key."), this);
        return;
    }
    choose(key);
}

void GigaKeyCaptureButton::keyReleaseEvent(QKeyEvent *event)
{
    if (m_capturing) {
        event->accept();
        return;
    }
    QPushButton::keyReleaseEvent(event);
}

void GigaKeyCaptureButton::focusOutEvent(QFocusEvent *event)
{
    stopCapture();
    QPushButton::focusOutEvent(event);
}
