/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "GigaDrawingTimer.h"

#include <algorithm>

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSaveFile>
#include <QSet>
#include <QStandardPaths>
#include <QUuid>

#include <KConfigGroup>
#include <KSharedConfig>
#include <klocalizedstring.h>

#include <KoToolFactoryBase.h>
#include <KoToolManager.h>
#include <KoToolRegistry.h>
#include <kis_image.h>
#include <kis_layer_utils.h>
#include <kis_node.h>
#include <kis_paintop_preset.h>

#include "KisDocument.h"
#include "KisViewManager.h"
#include "KisView.h"
#include "canvas/kis_canvas2.h"
#include "kis_canvas_resource_provider.h"

namespace
{
constexpr int TICK_MS = 200;
constexpr qint64 SAVE_EVERY_MS = 60 * 1000;
constexpr int MAX_LAYERS = 400; // kept one by one in "All time"
constexpr int MAX_SESSIONS = 50;

KConfigGroup settings()
{
    return KSharedConfig::openConfig()->group(QStringLiteral("GigaDrawingTimer"));
}

// Tools that paint one stroke with the current brush per pen down.
bool isStrokeTool(const QString &id)
{
    static const QSet<QString> ids = {
        QStringLiteral("KritaShape/KisToolBrush"), QStringLiteral("KritaShape/KisToolDyna"),
        QStringLiteral("KritaShape/KisToolMultiBrush"), QStringLiteral("KritaShape/KisToolLine"),
        QStringLiteral("KritaShape/KisToolRectangle"), QStringLiteral("KritaShape/KisToolEllipse"),
        QStringLiteral("KisToolPencil"),
    };
    return ids.contains(id);
}

// Painting tools where the eraser mode matters.
bool isErasingTool(const QString &id)
{
    return isStrokeTool(id) || id.startsWith(QLatin1String("KritaFill/")) || id == QLatin1String("GigaToolLassoFill");
}

QJsonObject itemsToJson(const QMap<QString, GigaDrawingTimer::Item> &items)
{
    QJsonObject out;
    for (auto it = items.begin(); it != items.end(); ++it) {
        QJsonObject o;
        o[QStringLiteral("name")] = it->name;
        o[QStringLiteral("ms")] = double(it->ms);
        if (it->strokes) o[QStringLiteral("strokes")] = it->strokes;
        if (!it->document.isEmpty()) o[QStringLiteral("document")] = it->document;
        out[it.key()] = o;
    }
    return out;
}

QMap<QString, GigaDrawingTimer::Item> itemsFromJson(const QJsonObject &in)
{
    QMap<QString, GigaDrawingTimer::Item> items;
    for (auto it = in.begin(); it != in.end(); ++it) {
        const QJsonObject o = it.value().toObject();
        GigaDrawingTimer::Item item;
        item.name = o[QStringLiteral("name")].toString();
        item.document = o[QStringLiteral("document")].toString();
        item.ms = qint64(o[QStringLiteral("ms")].toDouble());
        item.strokes = o[QStringLiteral("strokes")].toInt();
        items.insert(it.key(), item);
    }
    return items;
}

QJsonObject tallyToJson(const GigaDrawingTimer::Tally &t)
{
    return {
        {QStringLiteral("ms"), double(t.ms)},
        {QStringLiteral("strokes"), t.strokes},
        {QStringLiteral("undos"), t.undos},
        {QStringLiteral("longest"), double(t.longest)},
        {QStringLiteral("brushes"), itemsToJson(t.brushes)},
        {QStringLiteral("tools"), itemsToJson(t.tools)},
        {QStringLiteral("layers"), itemsToJson(t.layers)},
    };
}

GigaDrawingTimer::Tally tallyFromJson(const QJsonObject &o)
{
    GigaDrawingTimer::Tally t;
    t.ms = qint64(o[QStringLiteral("ms")].toDouble());
    t.strokes = o[QStringLiteral("strokes")].toInt();
    t.undos = o[QStringLiteral("undos")].toInt();
    t.longest = qint64(o[QStringLiteral("longest")].toDouble());
    t.brushes = itemsFromJson(o[QStringLiteral("brushes")].toObject());
    t.tools = itemsFromJson(o[QStringLiteral("tools")].toObject());
    t.layers = itemsFromJson(o[QStringLiteral("layers")].toObject());
    return t;
}

// Keeps the file small over the years: the layers with the least time are
// added up per document.
void foldSmallLayers(GigaDrawingTimer::Tally &t)
{
    if (t.layers.size() <= MAX_LAYERS) return;
    QStringList keys = t.layers.keys();
    std::sort(keys.begin(), keys.end(), [&t](const QString &a, const QString &b) {
        return t.layers[a].ms < t.layers[b].ms;
    });
    int tooMany = t.layers.size() - MAX_LAYERS * 3 / 4;
    for (const QString &key : keys) {
        if (tooMany <= 0) break;
        if (key.endsWith(QLatin1String("\nothers"))) continue;
        const GigaDrawingTimer::Item small = t.layers.take(key);
        GigaDrawingTimer::Item &sum = t.layers[small.document + QStringLiteral("\nothers")];
        sum.name = i18nc("drawing timer: several layers added up", "Other layers");
        sum.document = small.document;
        sum.ms += small.ms;
        sum.strokes += small.strokes;
        --tooMany;
    }
}

bool writeFile(const QString &path, const QByteArray &data)
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    QSaveFile file(path);
    return file.open(QIODevice::WriteOnly) && file.write(data) == data.size() && file.commit();
}
} // namespace

GigaDrawingTimer *GigaDrawingTimer::instance()
{
    static GigaDrawingTimer *s = new GigaDrawingTimer(qApp);
    return s;
}

GigaDrawingTimer::GigaDrawingTimer(QObject *parent)
    : QObject(parent)
{
    m_clock.start();
    m_writer.setMaxThreadCount(1); // saves never overtake each other
    m_pauseSeconds = qBound(1, settings().readEntry("pauseSeconds", 5), 600);
    load();

    m_tick.setInterval(TICK_MS);
    connect(&m_tick, &QTimer::timeout, this, &GigaDrawingTimer::tick);
    connect(qGuiApp, &QGuiApplication::applicationStateChanged, this, [this](Qt::ApplicationState state) {
        setAppActive(state == Qt::ApplicationActive);
    });
    connect(qApp, &QCoreApplication::aboutToQuit, this, [this]() {
        if (m_state == Counting) pause();
        saveNow();
    });
}

QString GigaDrawingTimer::filePath()
{
    return QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + QStringLiteral("/drawing-timer.json");
}

// ---------------------------------------------------------------------------
// Start, stop, reset

void GigaDrawingTimer::start()
{
    if (m_state != Stopped) return;
    m_dirty = true;
    setState(Paused); // the first stroke starts the clock
}

void GigaDrawingTimer::stop()
{
    if (m_state == Stopped) return;
    if (m_state == Counting) pause();
    m_penDown = false;
    m_dirty = true;
    setState(Stopped);
    saveInBackground();
}

void GigaDrawingTimer::reset()
{
    if (m_state == Counting) pause();
    if (m_session.ms > 0) {
        Summary done;
        done.start = m_sessionStart;
        done.end = QDateTime::currentDateTime();
        done.ms = m_session.ms;
        done.strokes = m_session.strokes;
        m_sessions.prepend(done);
        while (m_sessions.size() > MAX_SESSIONS) m_sessions.removeLast();
    }
    m_session = Tally();
    m_sessionStart = QDateTime();
    m_dirty = true;
    saveInBackground();
    Q_EMIT changed();
}

void GigaDrawingTimer::setPauseSeconds(int seconds)
{
    seconds = qBound(1, seconds, 600);
    if (seconds == m_pauseSeconds) return;
    m_pauseSeconds = seconds;
    settings().writeEntry("pauseSeconds", seconds);
    Q_EMIT changed();
}

void GigaDrawingTimer::setState(State state)
{
    if (state == m_state) return;
    m_state = state;
    if (state == Counting) {
        m_tick.start();
    } else {
        m_tick.stop();
    }
    Q_EMIT changed();
}

// ---------------------------------------------------------------------------
// Counting

void GigaDrawingTimer::penDown(KisCanvas2 *canvas)
{
    if (m_state == Stopped || !canvas || !canvas->viewManager()) return;

    const qint64 now = m_clock.elapsed();
    if (m_state == Counting) {
        settle(now); // the time so far belongs to the previous brush and layer
    }
    if (m_state != Counting) {
        m_settled = now;
        m_stretch = 0;
    }
    m_lastUse = now;
    m_penDown = true;
    if (!m_sessionStart.isValid()) m_sessionStart = QDateTime::currentDateTime();

    KisCanvasResourceProvider *resources = canvas->viewManager()->canvasResourceProvider();
    const QString toolId = KoToolManager::instance()->activeToolId();
    const bool stroke = isStrokeTool(toolId);

    m_tool = Item();
    KoToolFactoryBase *factory = KoToolRegistry::instance()->value(toolId);
    m_tool.name = factory ? factory->toolTip() : toolId;
    m_toolKey = toolId;
    if (isErasingTool(toolId) && resources->eraserMode()) {
        m_tool.name = i18nc("drawing timer: tool name, used to erase", "%1 (erasing)", m_tool.name);
        m_toolKey += QStringLiteral("+erase");
    }

    m_brush = Item();
    m_brushKey.clear();
    if (stroke) {
        if (KisPaintOpPresetSP preset = resources->currentPreset()) {
            m_brushKey = preset->name();
            m_brush.name = preset->name().replace(QLatin1Char('_'), QLatin1Char(' '));
        }
    }

    m_layer = Item();
    m_layerKey.clear();
    KisNodeSP node = canvas->viewManager()->activeNode();
    KisDocument *doc = canvas->imageView() ? canvas->imageView()->document() : nullptr;
    if (node && doc) {
        m_layer.document = documentName(doc);
        m_layer.name = node->name();
        m_layerKey = m_layer.document + QLatin1Char('\n') + node->uuid().toString(QUuid::WithoutBraces);
    }

    checkDay();
    if (stroke) {
        forAll([this](Tally &t) {
            ++t.strokes;
            if (!m_brushKey.isEmpty()) ++t.brushes[m_brushKey].strokes;
            if (!m_layerKey.isEmpty()) ++t.layers[m_layerKey].strokes;
        });
        ++m_days[m_todayDate].strokes;
    }
    credit(0); // names appear right away
    setState(Counting);
}

void GigaDrawingTimer::penUp()
{
    if (!m_penDown) return;
    m_penDown = false;
    m_lastUse = m_clock.elapsed();
}

void GigaDrawingTimer::undoUsed()
{
    if (m_state == Stopped) return;
    checkDay();
    forAll([](Tally &t) { ++t.undos; });
    m_dirty = true;
    Q_EMIT changed();
}

void GigaDrawingTimer::setAppActive(bool active)
{
    // Coming back changes nothing: the next stroke resumes the clock.
    if (active || m_state != Counting) return;
    pause();
}

void GigaDrawingTimer::pause()
{
    settle(m_clock.elapsed());
    m_penDown = false;
    if (m_state == Counting) setState(Paused);
    if (m_clock.elapsed() - m_lastSave > SAVE_EVERY_MS) saveInBackground();
}

void GigaDrawingTimer::tick()
{
    settle(m_clock.elapsed());
    if (m_state != Counting) return;

    if (!m_penDown && m_clock.elapsed() - m_lastSave > SAVE_EVERY_MS) saveInBackground();

    const qint64 second = m_session.ms / 1000;
    if (second != m_shownSecond) {
        m_shownSecond = second;
        Q_EMIT changed();
    }
}

/// Counts the time up to @p upTo; pauses if the last use is too long ago.
void GigaDrawingTimer::settle(qint64 upTo)
{
    if (m_state != Counting) return;
    const qint64 limit = m_lastUse + qint64(m_pauseSeconds) * 1000;
    const bool timeout = !m_penDown && upTo >= limit;
    // (limit can lie before m_settled if the setting was just lowered)
    const qint64 end = timeout ? qMax(limit, m_settled) : upTo;
    credit(end - m_settled);
    m_settled = end;
    if (timeout) setState(Paused);
}

void GigaDrawingTimer::credit(qint64 ms)
{
    checkDay();
    m_stretch += ms;
    forAll([this, ms](Tally &t) {
        t.ms += ms;
        t.longest = qMax(t.longest, m_stretch);
        auto add = [ms](QMap<QString, Item> &items, const QString &key, const Item &now) {
            if (key.isEmpty()) return;
            Item &item = items[key];
            item.name = now.name; // the newest name wins (renamed layers)
            item.document = now.document;
            item.ms += ms;
        };
        add(t.brushes, m_brushKey, m_brush);
        add(t.tools, m_toolKey, m_tool);
        add(t.layers, m_layerKey, m_layer);
    });
    m_days[m_todayDate].ms += ms;
    m_dirty = true;
}

void GigaDrawingTimer::checkDay()
{
    const QDate date = QDate::currentDate();
    if (date == m_todayDate) return;
    m_todayDate = date;
    m_today = Tally();
}

const GigaDrawingTimer::Tally &GigaDrawingTimer::today()
{
    checkDay();
    return m_today;
}

qint64 GigaDrawingTimer::dayMs(const QDate &date)
{
    return m_days.value(date).ms;
}

// ---------------------------------------------------------------------------
// Document names

QString GigaDrawingTimer::documentName(KisDocument *doc)
{
    QString name = QFileInfo(doc->path()).fileName();
    if (name.isEmpty()) name = i18nc("drawing timer: document without a file", "Unsaved document");

    // Saved for the first time, or under a new name: take the time along.
    const QString before = doc->property("gigaDrawingTimerName").toString();
    if (before != name) {
        if (!before.isEmpty()) renameDocument(doc, before, name);
        doc->setProperty("gigaDrawingTimerName", name);
    }
    return name;
}

void GigaDrawingTimer::renameDocument(KisDocument *doc, const QString &from, const QString &to)
{
    KisImageSP image = doc->image();
    if (!image) return;
    const QString prefix = from + QLatin1Char('\n');
    forAll([&](Tally &t) {
        const QStringList keys = t.layers.keys();
        for (const QString &key : keys) {
            if (!key.startsWith(prefix)) continue;
            const QString id = key.mid(prefix.size());
            // Other documents can have the same name ("Unsaved document")
            if (!KisLayerUtils::findNodeByUuid(image->root(), QUuid(id))) continue;
            const Item old = t.layers.take(key);
            Item &item = t.layers[to + QLatin1Char('\n') + id];
            item.name = old.name;
            item.document = to;
            item.ms += old.ms;
            item.strokes += old.strokes;
        }
    });
}

// ---------------------------------------------------------------------------
// File

QByteArray GigaDrawingTimer::serialize()
{
    checkDay();
    foldSmallLayers(m_total);

    QJsonObject days;
    for (auto it = m_days.begin(); it != m_days.end(); ++it) {
        if (!it->ms && !it->strokes) continue;
        days[it.key().toString(Qt::ISODate)] = QJsonObject {
            {QStringLiteral("ms"), double(it->ms)}, {QStringLiteral("strokes"), it->strokes}};
    }
    QJsonArray sessions;
    for (const Summary &s : std::as_const(m_sessions)) {
        sessions.append(QJsonObject {
            {QStringLiteral("start"), s.start.toString(Qt::ISODate)},
            {QStringLiteral("end"), s.end.toString(Qt::ISODate)},
            {QStringLiteral("ms"), double(s.ms)},
            {QStringLiteral("strokes"), s.strokes}});
    }
    const QJsonObject root {
        {QStringLiteral("version"), 1},
        {QStringLiteral("started"), m_state != Stopped},
        {QStringLiteral("sessionStart"), m_sessionStart.toString(Qt::ISODate)},
        {QStringLiteral("session"), tallyToJson(m_session)},
        {QStringLiteral("todayDate"), m_todayDate.toString(Qt::ISODate)},
        {QStringLiteral("today"), tallyToJson(m_today)},
        {QStringLiteral("total"), tallyToJson(m_total)},
        {QStringLiteral("days"), days},
        {QStringLiteral("sessions"), sessions},
    };
    return QJsonDocument(root).toJson(QJsonDocument::Compact);
}

void GigaDrawingTimer::saveInBackground()
{
    m_lastSave = m_clock.elapsed();
    if (!m_dirty) return;
    m_dirty = false;
    const QString path = filePath();
    const QByteArray data = serialize();
    m_writer.start([path, data]() { writeFile(path, data); });
}

void GigaDrawingTimer::saveNow()
{
    m_writer.waitForDone();
    if (!m_dirty) return;
    m_dirty = !writeFile(filePath(), serialize());
}

void GigaDrawingTimer::load()
{
    m_tick.stop();
    m_state = Stopped;
    m_penDown = false;
    m_session = m_today = m_total = Tally();
    m_sessionStart = QDateTime();
    m_todayDate = QDate::currentDate();
    m_days.clear();
    m_sessions.clear();

    QFile file(filePath());
    if (!file.open(QIODevice::ReadOnly)) return;
    const QJsonDocument json = QJsonDocument::fromJson(file.readAll());
    file.close();
    if (!json.isObject()) {
        // Damaged: keep it aside instead of overwriting it.
        QFile::rename(filePath(), filePath() + QStringLiteral(".damaged-")
                      + QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd-HHmmss")));
        return;
    }

    const QJsonObject root = json.object();
    m_session = tallyFromJson(root[QStringLiteral("session")].toObject());
    m_sessionStart = QDateTime::fromString(root[QStringLiteral("sessionStart")].toString(), Qt::ISODate);
    m_total = tallyFromJson(root[QStringLiteral("total")].toObject());
    if (QDate::fromString(root[QStringLiteral("todayDate")].toString(), Qt::ISODate) == m_todayDate) {
        m_today = tallyFromJson(root[QStringLiteral("today")].toObject());
    }
    const QJsonObject days = root[QStringLiteral("days")].toObject();
    for (auto it = days.begin(); it != days.end(); ++it) {
        const QDate date = QDate::fromString(it.key(), Qt::ISODate);
        if (!date.isValid()) continue;
        Summary &day = m_days[date];
        day.ms = qint64(it.value().toObject()[QStringLiteral("ms")].toDouble());
        day.strokes = it.value().toObject()[QStringLiteral("strokes")].toInt();
    }
    const QJsonArray sessions = root[QStringLiteral("sessions")].toArray();
    for (const QJsonValue &value : sessions) {
        const QJsonObject o = value.toObject();
        Summary s;
        s.start = QDateTime::fromString(o[QStringLiteral("start")].toString(), Qt::ISODate);
        s.end = QDateTime::fromString(o[QStringLiteral("end")].toString(), Qt::ISODate);
        s.ms = qint64(o[QStringLiteral("ms")].toDouble());
        s.strokes = o[QStringLiteral("strokes")].toInt();
        m_sessions.append(s);
    }
    // Left running at the last quit: still armed, waiting for a stroke.
    if (root[QStringLiteral("started")].toBool()) m_state = Paused;
}
