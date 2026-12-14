/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef GIGA_DRAWING_TIMER_DOCK_H
#define GIGA_DRAWING_TIMER_DOCK_H

#include <QDockWidget>
#include <QElapsedTimer>
#include <QSet>

#include <KoCanvasObserverBase.h>

class QComboBox;
class QLabel;
class QMenu;
class QPushButton;
class QSpinBox;
class QStackedWidget;
class QToolButton;
class QTreeWidget;
class QTreeWidgetItem;

/**
 * Giga Sketch: the Drawing Timer panel. Shows GigaDrawingTimer (libs/ui),
 * which does the counting: a clock with Start/Stop and Reset, and behind the
 * list button a plain listing of where the time went.
 */
class GigaDrawingTimerDock : public QDockWidget, public KoCanvasObserverBase
{
    Q_OBJECT
public:
    GigaDrawingTimerDock();

    QString observerName() override { return QStringLiteral("GigaDrawingTimerDock"); }
    // The timer works without a document: the panel never grays out.
    void setCanvas(KoCanvasBase *) override {}
    void unsetCanvas() override {}

protected:
    void showEvent(QShowEvent *event) override;

private:
    void refresh();
    void refreshClock();
    void fillList();
    void showDetails(bool on);
    QTreeWidgetItem *addSection(const QString &id, const QString &title);

    QStackedWidget *m_pages {nullptr};
    QLabel *m_clock {nullptr};
    QLabel *m_status {nullptr};
    QPushButton *m_startStop {nullptr};
    QPushButton *m_reset {nullptr};

    QComboBox *m_scope {nullptr};
    QTreeWidget *m_list {nullptr};
    QSet<QString> m_collapsed;
    QElapsedTimer m_listAge;

    QMenu *m_settings {nullptr};
    QSpinBox *m_pause {nullptr};
};

#endif
