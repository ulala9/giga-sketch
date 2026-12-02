/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef GIGA_PRESET_EDITOR_UNDO_H
#define GIGA_PRESET_EDITOR_UNDO_H

#include <QMap>
#include <QObject>
#include <QPointer>
#include <QTimer>
#include <QVariant>
#include <QVector>

#include <kis_types.h>
#include <brushengine/kis_paintop_preset.h>
#include "kritaui_export.h"

class QToolButton;
class QWidget;
class KisCanvasResourceProvider;

/**
 * Giga Sketch: undo/redo for the brush editor.
 *
 * Every change to the current brush preset (from the editor pages, the
 * toolbar sliders, the brush popup, ...) is recorded as a snapshot of the
 * preset's properties. Quick changes (a slider drag) within 400 ms become one
 * step. Undo/redo put a snapshot back into the same settings object (so
 * everything that holds it stays valid); the editor pages then reload from it
 * through Krita's normal update path. Undoing every step makes the preset
 * clean again if it was clean when it was picked.
 *
 * Separate from the canvas undo: the history belongs to the current brush and
 * starts over when another brush is picked. Ctrl+Z / Ctrl+Shift+Z work while
 * the keyboard focus is inside the editor (a text field with its own undo
 * keeps Ctrl+Z). GUI thread only.
 */
class KRITAUI_EXPORT GigaPresetEditorUndo : public QObject
{
    Q_OBJECT
public:
    /// @p editor: the brush editor widget; @p besideButton: the buttons are put after it.
    GigaPresetEditorUndo(KisCanvasResourceProvider *provider, QWidget *editor, QWidget *besideButton);
    ~GigaPresetEditorUndo() override;

    bool canUndo() const;
    bool canRedo() const;
    int undoCount() const { return m_undo.size(); }

    QToolButton *undoButton() const { return m_undoButton; }
    QToolButton *redoButton() const { return m_redoButton; }

public Q_SLOTS:
    void undo();
    void redo();
    void updateThemedIcons();

Q_SIGNALS:
    /// The preset was changed by undo/redo (the editor refreshes its dirty marker).
    void sigApplied();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private Q_SLOTS:
    void slotPresetChanged(KisPaintOpPresetSP preset);
    void slotSettingsChanged();
    void commitPending();

private:
    using Snapshot = QMap<QString, QVariant>;
    Snapshot snapshot() const;
    void apply(const Snapshot &s);
    void updateButtons();

    KisCanvasResourceProvider *m_provider {nullptr};
    QPointer<QWidget> m_editor;
    KisPaintOpPresetSP m_preset;
    QMetaObject::Connection m_presetConnection;
    Snapshot m_current;
    QVector<Snapshot> m_undo;
    QVector<Snapshot> m_redo;
    bool m_baselineDirty {false};
    QTimer m_compress;
    QToolButton *m_undoButton {nullptr};
    QToolButton *m_redoButton {nullptr};
};

#endif // GIGA_PRESET_EDITOR_UNDO_H
