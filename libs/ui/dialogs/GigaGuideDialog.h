/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef GIGA_GUIDE_DIALOG_H
#define GIGA_GUIDE_DIALOG_H

#include <QDialog>
#include <QStringList>
#include <QVector>

#include "kritaui_export.h"

class QLineEdit;
class QListWidget;
class QTextBrowser;

/**
 * Help > Giga Sketch Guide: short how-to pages for Giga Sketch's own
 * features. The pages are plain HTML files compiled into the app
 * (libs/ui/gigaguide/, listed in topics.txt), so editing a page needs no C++.
 *
 * Non-modal: it can stay open next to the canvas. One window per app;
 * opening it again just brings it to the front.
 */
class KRITAUI_EXPORT GigaGuideDialog : public QDialog
{
    Q_OBJECT
public:
    /// Show the guide (create it the first time), optionally on a page
    /// ("last-stroke.html").
    static GigaGuideDialog *showGuide(QWidget *parent, const QString &page = QString());

    // For the self-test.
    Q_INVOKABLE int topicCount() const { return m_topics.size(); }
    Q_INVOKABLE int visibleTopicCount() const;
    Q_INVOKABLE QString currentPage() const;
    Q_INVOKABLE QString currentTitle() const;
    Q_INVOKABLE int highlightCount() const;
    Q_INVOKABLE void setSearchText(const QString &text);
    Q_INVOKABLE bool openPage(const QString &page);
    /// Pages that failed to load (empty = all good).
    Q_INVOKABLE QStringList brokenPages() const;

private:
    explicit GigaGuideDialog(QWidget *parent);

    struct Topic {
        QString file;     // "last-stroke.html"
        QString title;    // from <title>
        QString html;
        QString plain;    // lower case, for search
    };

    void loadTopics();
    void applyFilter();
    void showTopic(int index);
    void highlightSearch();
    QStringList searchWords() const;

    QVector<Topic> m_topics;
    QStringList m_broken;
    QLineEdit *m_search {nullptr};
    QListWidget *m_list {nullptr};
    QTextBrowser *m_page {nullptr};
    int m_current {-1};
};

#endif
