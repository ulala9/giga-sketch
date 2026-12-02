/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef GIGA_TIMELAPSE_BUTTON_H
#define GIGA_TIMELAPSE_BUTTON_H

#include <QPointer>
#include <QToolButton>
#include <QTimer>

#include "kritaui_export.h"

class KisViewManager;
class KisDocument;
class QMenu;

/**
 * Top-bar timelapse button (feature/timelapse-button).
 * Click = start/stop recording the current document. While recording: a red
 * dot (it flashes when a frame is taken) and the video length so far.
 * Right-click (or the small arrow) = export and settings menu.
 */
class KRITAUI_EXPORT GigaTimelapseButton : public QToolButton
{
    Q_OBJECT
public:
    explicit GigaTimelapseButton(KisViewManager *viewManager, QWidget *parent = nullptr);

    /// Shared with the menu actions in KisMainWindow (File > Timelapse).
    static void toggleRecording(KisViewManager *viewManager, QWidget *parent);
    static void exportVideo(KisViewManager *viewManager, bool thirtySeconds, QWidget *parent);

    QMenu *menuForTest() const { return m_menu; }

protected:
    void paintEvent(QPaintEvent *event) override;
    QSize sizeHint() const override;
    void contextMenuEvent(QContextMenuEvent *event) override;

private:
    KisDocument *document() const;
    void refresh();
    void rebuildMenu();
    QString lengthText() const;
    QString recordingTimeText() const;

    QPointer<KisViewManager> m_viewManager;
    QMenu *m_menu = nullptr;
    QTimer m_flash;
    QTimer m_tick;   // once a second while recording: time + blinking dot
    bool m_blinkOn = true;
    int m_exportPercent = -1;
};

#endif
