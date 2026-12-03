/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef GIGA_DOCUMENT_TABS_H
#define GIGA_DOCUMENT_TABS_H

#include <QFrame>
#include <QMdiArea>
#include <QTabBar>
#include <QPointer>
#include <QTimer>

#include "kritaui_export.h"

class QMdiArea;
class QMdiSubWindow;
class QTabBar;
class QLabel;

/**
 * Giga Sketch: nicer document tabs (tabbed document mode, more than one
 * picture open):
 *   - a dot instead of "*" on tabs with unsaved changes; hovering the dot
 *     turns it into the close button (browser/editor habit);
 *   - the close button shows on the current tab and on the tab under the
 *     pointer only;
 *   - resting the pointer on a tab shows a small picture of that document
 *     with its name and size.
 *
 * Each tab gets our own close button (GigaDocumentTabs::CloseButton) in
 * place of Qt's; clicking it closes the sub-window like Qt's button did
 * (Krita then asks about unsaved changes as usual).
 * Preference: General > Window "Document tabs" (config key gigaDocumentTabs),
 * default on; off = Krita's tabs (also brings back the "*" in the title,
 * KisView::slotUpdateDocumentTitle).
 */
class KRITAUI_EXPORT GigaDocumentTabs : public QObject
{
    Q_OBJECT
public:
    explicit GigaDocumentTabs(QMdiArea *mdiArea, QObject *parent);

    static bool enabled();
    static void setEnabled(bool on);

    /// Re-attaches to the current tab bar and refreshes every tab's button.
    /// Cheap; called when sub-windows change.
    void sync();

    QTabBar *tabBar() const { return m_tabBar; }
    /// For the self-test.
    QWidget *closeButton(int index) const;
    QFrame *previewPopup() const { return m_preview; }
    void showPreview(int index);
    void hidePreview();

    bool eventFilter(QObject *watched, QEvent *event) override;

    class CloseButton;

private:
    QMdiSubWindow *subWindowAt(int index) const;
    void setHoveredTab(int index);

    QPointer<QMdiArea> m_mdiArea;
    QPointer<QTabBar> m_tabBar;
    QFrame *m_preview {nullptr};
    QLabel *m_previewImage {nullptr};
    QLabel *m_previewText {nullptr};
    QTimer m_previewTimer;
    int m_hovered {-1};
    int m_previewIndex {-1};
};

#endif // GIGA_DOCUMENT_TABS_H
