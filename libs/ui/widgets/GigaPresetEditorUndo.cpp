/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "GigaPresetEditorUndo.h"

#include <QApplication>
#include <QBoxLayout>
#include <QKeyEvent>
#include <QLineEdit>
#include <QToolButton>
#include <QWidget>

#include <klocalizedstring.h>

#include <brushengine/KisPaintOpPresetUpdateProxy.h>
#include <brushengine/kis_paintop_settings.h>
#include "kis_canvas_resource_provider.h"
#include "kis_icon_utils.h"

namespace {
const int MAX_STEPS = 100;
const int COMPRESS_MS = 400;

/// The box layout that holds @p w (searching nested layouts), and w's index in it.
QBoxLayout *findBoxLayout(QLayout *layout, QWidget *w, int *index)
{
    if (!layout) return nullptr;
    for (int i = 0; i < layout->count(); i++) {
        QLayoutItem *item = layout->itemAt(i);
        if (item->widget() == w) {
            if (QBoxLayout *box = qobject_cast<QBoxLayout *>(layout)) {
                *index = i;
                return box;
            }
            return nullptr;
        }
        if (item->layout()) {
            if (QBoxLayout *found = findBoxLayout(item->layout(), w, index)) return found;
        }
    }
    return nullptr;
}
}

GigaPresetEditorUndo::GigaPresetEditorUndo(KisCanvasResourceProvider *provider, QWidget *editor, QWidget *besideButton)
    : QObject(editor)
    , m_provider(provider)
    , m_editor(editor)
{
    m_compress.setSingleShot(true);
    m_compress.setInterval(COMPRESS_MS);
    connect(&m_compress, &QTimer::timeout, this, &GigaPresetEditorUndo::commitPending);

    QWidget *buttonParent = besideButton ? besideButton->parentWidget() : editor;
    m_undoButton = new QToolButton(buttonParent);
    m_undoButton->setObjectName(QStringLiteral("GigaBrushEditorUndo"));
    m_undoButton->setAutoRaise(true);
    m_undoButton->setToolTip(i18n("Undo the last change to this brush (Ctrl+Z while the brush editor has focus)"));
    m_redoButton = new QToolButton(buttonParent);
    m_redoButton->setObjectName(QStringLiteral("GigaBrushEditorRedo"));
    m_redoButton->setAutoRaise(true);
    m_redoButton->setToolTip(i18n("Redo (Ctrl+Shift+Z while the brush editor has focus)"));
    connect(m_undoButton, &QToolButton::clicked, this, &GigaPresetEditorUndo::undo);
    connect(m_redoButton, &QToolButton::clicked, this, &GigaPresetEditorUndo::redo);

    int index = -1;
    QBoxLayout *box = besideButton ? findBoxLayout(buttonParent->layout(), besideButton, &index) : nullptr;
    if (box) {
        box->insertWidget(index + 1, m_redoButton);
        box->insertWidget(index + 1, m_undoButton);
    } else if (editor->layout()) {
        editor->layout()->addWidget(m_undoButton);
        editor->layout()->addWidget(m_redoButton);
    }
    updateThemedIcons();

    if (m_provider) {
        connect(m_provider, &KisCanvasResourceProvider::sigPaintOpPresetChanged,
                this, &GigaPresetEditorUndo::slotPresetChanged);
        slotPresetChanged(m_provider->currentPreset());
    }
    qApp->installEventFilter(this);
    updateButtons();
}

GigaPresetEditorUndo::~GigaPresetEditorUndo()
{
    if (qApp) qApp->removeEventFilter(this);
}

void GigaPresetEditorUndo::updateThemedIcons()
{
    m_undoButton->setIcon(KisIconUtils::loadIcon("edit-undo"));
    m_redoButton->setIcon(KisIconUtils::loadIcon("edit-redo"));
}

bool GigaPresetEditorUndo::canUndo() const
{
    return !m_undo.isEmpty() || m_compress.isActive();
}

bool GigaPresetEditorUndo::canRedo() const
{
    return !m_redo.isEmpty();
}

GigaPresetEditorUndo::Snapshot GigaPresetEditorUndo::snapshot() const
{
    if (!m_preset || !m_preset->settings()) return Snapshot();
    return m_preset->settings()->getProperties();
}

void GigaPresetEditorUndo::slotPresetChanged(KisPaintOpPresetSP preset)
{
    if (preset == m_preset) return;
    if (m_presetConnection) disconnect(m_presetConnection);
    m_compress.stop();
    m_undo.clear();
    m_redo.clear();
    m_preset = preset;
    m_current = snapshot();
    m_baselineDirty = preset ? preset->isDirty() : false;
    if (preset && preset->updateProxy()) {
        m_presetConnection = connect(preset->updateProxy(), &KisPaintOpPresetUpdateProxy::sigSettingsChanged,
                                     this, &GigaPresetEditorUndo::slotSettingsChanged);
    }
    updateButtons();
}

void GigaPresetEditorUndo::slotSettingsChanged()
{
    // A change; wait until it settles (slider drags send many).
    if (snapshot() == m_current) return; // e.g. our own undo/redo
    m_compress.start();
    updateButtons();
}

void GigaPresetEditorUndo::commitPending()
{
    m_compress.stop();
    const Snapshot now = snapshot();
    if (now == m_current) { updateButtons(); return; }
    m_undo.append(m_current);
    if (m_undo.size() > MAX_STEPS) m_undo.removeFirst();
    m_redo.clear();
    m_current = now;
    updateButtons();
}

void GigaPresetEditorUndo::undo()
{
    if (m_compress.isActive()) commitPending();
    if (m_undo.isEmpty() || !m_preset) return;
    m_redo.append(m_current);
    m_current = m_undo.takeLast();
    apply(m_current);
    if (m_undo.isEmpty()) {
        // back where the brush was picked
        m_preset->setDirty(m_baselineDirty);
    }
    updateButtons();
    Q_EMIT sigApplied();
}

void GigaPresetEditorUndo::redo()
{
    if (m_compress.isActive()) commitPending();
    if (m_redo.isEmpty() || !m_preset) return;
    m_undo.append(m_current);
    m_current = m_redo.takeLast();
    apply(m_current);
    m_preset->setDirty(true);
    updateButtons();
    Q_EMIT sigApplied();
}

void GigaPresetEditorUndo::apply(const Snapshot &s)
{
    KisPaintOpSettingsSP settings = m_preset->settings();
    {
        // one update for the whole replacement
        KisPaintOpPreset::UpdatedPostponer postponer(m_preset);
        settings->resetSettings();
        for (auto it = s.constBegin(); it != s.constEnd(); ++it) {
            settings->setProperty(it.key(), it.value());
        }
    }
    // size, opacity, ... sliders in the toolbar
    if (m_preset->updateProxy()) m_preset->updateProxy()->notifyUniformPropertiesChanged();
}

void GigaPresetEditorUndo::updateButtons()
{
    m_undoButton->setEnabled(canUndo());
    m_redoButton->setEnabled(canRedo());
}

bool GigaPresetEditorUndo::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() != QEvent::ShortcutOverride && event->type() != QEvent::KeyPress) return false;
    QWidget *w = qobject_cast<QWidget *>(watched);
    if (!w || !m_editor || !m_editor->isVisible() || (w != m_editor && !m_editor->isAncestorOf(w))) return false;

    QKeyEvent *key = static_cast<QKeyEvent *>(event);
    const Qt::KeyboardModifiers mods = key->modifiers() & (Qt::ControlModifier | Qt::ShiftModifier | Qt::AltModifier | Qt::MetaModifier);
    const bool isUndo = key->key() == Qt::Key_Z && mods == Qt::ControlModifier;
    const bool isRedo = (key->key() == Qt::Key_Z && mods == (Qt::ControlModifier | Qt::ShiftModifier))
                     || (key->key() == Qt::Key_Y && mods == Qt::ControlModifier);
    if (!isUndo && !isRedo) return false;

    // A text field (also inside spin boxes) that can undo its own typing keeps Ctrl+Z.
    if (QLineEdit *edit = qobject_cast<QLineEdit *>(w)) {
        if (isUndo ? edit->isUndoAvailable() : edit->isRedoAvailable()) return false;
    }

    if (event->type() == QEvent::ShortcutOverride) {
        event->accept(); // don't let the canvas undo take it
        return true;
    }
    if (isUndo) undo(); else redo();
    return true;
}
