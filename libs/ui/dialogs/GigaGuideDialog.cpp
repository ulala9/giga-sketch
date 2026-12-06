/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "GigaGuideDialog.h"

#include <QFile>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QListWidget>
#include <QPointer>
#include <QRegularExpression>
#include <QSplitter>
#include <QTextBlock>
#include <QTextBrowser>
#include <QTextDocument>
#include <QVBoxLayout>

#include <klocalizedstring.h>

namespace
{
const QString PAGE_ROOT = QStringLiteral(":/gigaguide/");

// Turn the page markup into what QTextBrowser shows well: key "chips" get a
// little air on both sides (Qt's rich text has no padding for inline text).
QString preparePage(QString html)
{
    static const QRegularExpression chip(QStringLiteral("<span class=\"k\">([^<]*)</span>"));
    html.replace(chip, QStringLiteral("<span class=\"k\">&nbsp;\\1&nbsp;</span>"));
    return html;
}

// Colors from the current theme, so the pages match Giga Dark and light themes.
QString pageStyleSheet(const QPalette &pal)
{
    const QColor text = pal.color(QPalette::Text);
    const QColor accent = pal.color(QPalette::Highlight);
    QColor chipBack = pal.color(QPalette::Base).lightness() < 128 ? pal.color(QPalette::Base).lighter(190)
                                                                  : pal.color(QPalette::Base).darker(115);
    return QStringLiteral(
               "body { color: %1; }"
               "h1 { font-size: x-large; margin-bottom: 8px; }"
               "h2 { font-size: large; color: %2; margin-top: 14px; margin-bottom: 4px; }"
               "li { margin-bottom: 4px; }"
               "p { margin-bottom: 6px; }"
               ".k { background-color: %3; font-weight: 600; white-space: pre; }"
               "code { background-color: %3; }")
        .arg(text.name(), accent.name(), chipBack.name());
}
} // namespace

GigaGuideDialog *GigaGuideDialog::showGuide(QWidget *parent, const QString &page)
{
    static QPointer<GigaGuideDialog> s_dialog;
    if (!s_dialog) {
        s_dialog = new GigaGuideDialog(parent);
        s_dialog->setAttribute(Qt::WA_DeleteOnClose);
    }
    if (!page.isEmpty()) s_dialog->openPage(page);
    s_dialog->show();
    s_dialog->raise();
    s_dialog->activateWindow();
    return s_dialog;
}

GigaGuideDialog::GigaGuideDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(i18nc("@title:window", "Giga Sketch Guide"));
    setModal(false);
    resize(860, 600);

    // Left: search box + topic list. Right: the page.
    QWidget *left = new QWidget(this);
    QVBoxLayout *leftLayout = new QVBoxLayout(left);
    leftLayout->setContentsMargins(0, 0, 0, 0);
    m_search = new QLineEdit(left);
    m_search->setPlaceholderText(i18n("Search the guide..."));
    m_search->setClearButtonEnabled(true);
    leftLayout->addWidget(m_search);
    m_list = new QListWidget(left);
    m_list->setWordWrap(true);
    leftLayout->addWidget(m_list, 1);

    m_page = new QTextBrowser(this);
    m_page->setOpenLinks(false); // we handle links ourselves (page names, web links)
    m_page->document()->setDefaultStyleSheet(pageStyleSheet(palette()));
    m_page->document()->setDocumentMargin(14);

    QSplitter *splitter = new QSplitter(this);
    splitter->addWidget(left);
    splitter->addWidget(m_page);
    splitter->setStretchFactor(1, 1);
    splitter->setSizes({260, 600});
    QHBoxLayout *layout = new QHBoxLayout(this);
    layout->setContentsMargins(8, 8, 8, 8);
    layout->addWidget(splitter);

    loadTopics();

    connect(m_search, &QLineEdit::textChanged, this, [this]() { applyFilter(); });
    connect(m_list, &QListWidget::currentRowChanged, this, [this](int row) {
        if (row < 0) return;
        showTopic(m_list->item(row)->data(Qt::UserRole).toInt());
    });
    connect(m_page, &QTextBrowser::anchorClicked, this, [this](const QUrl &url) {
        if (url.scheme().startsWith(QLatin1String("http"))) return; // no web links in the pages
        openPage(url.fileName());
    });

    applyFilter();
}

void GigaGuideDialog::loadTopics()
{
    QFile index(PAGE_ROOT + QStringLiteral("topics.txt"));
    if (!index.open(QIODevice::ReadOnly | QIODevice::Text)) {
        m_broken << QStringLiteral("topics.txt");
        return;
    }
    const QStringList lines = QString::fromUtf8(index.readAll()).split(QLatin1Char('\n'));
    static const QRegularExpression titleRe(QStringLiteral("<title>(.*)</title>"));
    for (QString line : lines) {
        line = line.trimmed();
        if (line.isEmpty() || line.startsWith(QLatin1Char('#'))) continue;
        QFile file(PAGE_ROOT + line);
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
            m_broken << line;
            continue;
        }
        Topic topic;
        topic.file = line;
        topic.html = preparePage(QString::fromUtf8(file.readAll()));
        const QRegularExpressionMatch m = titleRe.match(topic.html);
        if (!m.hasMatch()) {
            m_broken << line;
            continue;
        }
        QTextDocument doc;
        doc.setHtml(m.captured(1));
        topic.title = doc.toPlainText(); // decodes &amp; and friends
        doc.setHtml(topic.html);
        topic.plain = doc.toPlainText().toLower();
        m_topics << topic;
    }
}

QStringList GigaGuideDialog::searchWords() const
{
    return m_search->text().toLower().split(QLatin1Char(' '), Qt::SkipEmptyParts);
}

void GigaGuideDialog::applyFilter()
{
    // A topic matches when every search word appears in its title or text.
    const QStringList words = searchWords();
    const int keep = m_current;
    QSignalBlocker blocker(m_list);
    m_list->clear();
    int rowOfCurrent = -1;
    for (int i = 0; i < m_topics.size(); ++i) {
        const Topic &t = m_topics[i];
        bool all = true;
        for (const QString &w : words) {
            if (!t.plain.contains(w) && !t.title.toLower().contains(w)) {
                all = false;
                break;
            }
        }
        if (!all) continue;
        QListWidgetItem *item = new QListWidgetItem(t.title, m_list);
        item->setData(Qt::UserRole, i);
        if (i == keep) rowOfCurrent = m_list->count() - 1;
    }
    // Stay on the page you were reading if it still matches; else the first hit.
    const int row = rowOfCurrent >= 0 ? rowOfCurrent : (m_list->count() > 0 ? 0 : -1);
    m_list->setCurrentRow(row);
    if (row >= 0) {
        showTopic(m_list->item(row)->data(Qt::UserRole).toInt());
    } else {
        m_current = -1;
        m_page->setHtml(QStringLiteral("<p>%1</p>").arg(i18n("Nothing found. Try another word.").toHtmlEscaped()));
    }
}

void GigaGuideDialog::showTopic(int index)
{
    if (index < 0 || index >= m_topics.size()) return;
    if (index != m_current) {
        m_current = index;
        m_page->setHtml(m_topics[index].html);
    }
    highlightSearch();
}

void GigaGuideDialog::highlightSearch()
{
    // Mark every search word on the page and scroll to the first one.
    QList<QTextEdit::ExtraSelection> marks;
    QTextCharFormat format;
    QColor back = palette().color(QPalette::Highlight);
    back.setAlpha(110);
    format.setBackground(back);
    QTextDocument *doc = m_page->document();
    QTextCursor first;
    for (const QString &w : searchWords()) {
        QTextCursor c(doc);
        while (true) {
            c = doc->find(w, c);
            if (c.isNull()) break;
            QTextEdit::ExtraSelection mark;
            mark.cursor = c;
            mark.format = format;
            marks << mark;
            if (first.isNull() || c.position() < first.position()) first = c;
        }
    }
    m_page->setExtraSelections(marks);
    if (!first.isNull()) {
        QTextCursor at = first;
        at.clearSelection();
        m_page->setTextCursor(at);
        m_page->ensureCursorVisible();
    } else {
        m_page->moveCursor(QTextCursor::Start);
    }
}

int GigaGuideDialog::visibleTopicCount() const
{
    return m_list->count();
}

QString GigaGuideDialog::currentPage() const
{
    return m_current >= 0 ? m_topics[m_current].file : QString();
}

QString GigaGuideDialog::currentTitle() const
{
    return m_current >= 0 ? m_topics[m_current].title : QString();
}

int GigaGuideDialog::highlightCount() const
{
    return m_page->extraSelections().size();
}

void GigaGuideDialog::setSearchText(const QString &text)
{
    m_search->setText(text);
}

bool GigaGuideDialog::openPage(const QString &page)
{
    for (int i = 0; i < m_topics.size(); ++i) {
        if (m_topics[i].file != page) continue;
        // Clear a search that would hide the page.
        bool listed = false;
        for (int row = 0; row < m_list->count(); ++row) {
            if (m_list->item(row)->data(Qt::UserRole).toInt() == i) {
                m_list->setCurrentRow(row);
                listed = true;
            }
        }
        if (!listed) {
            m_current = i;
            m_search->clear(); // refilters and keeps m_current
        }
        showTopic(i);
        return true;
    }
    return false;
}

QStringList GigaGuideDialog::brokenPages() const
{
    return m_broken;
}
