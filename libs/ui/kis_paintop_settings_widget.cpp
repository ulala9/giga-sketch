/* This file is part of the KDE project
 * SPDX-FileCopyrightText: 2008 Boudewijn Rempt <boud@valdyas.org>
 * SPDX-FileCopyrightText: 2011 Silvio Heinrich <plassy@web.de>
 *
 * SPDX-License-Identifier: LGPL-2.0-or-later
 */

#include "kis_paintop_settings_widget.h"
#include "kis_paintop_option.h"
#include "kis_paintop_options_model.h"
#include "GigaSavedPresets.h"
#include "GigaTaperOption.h"
#include "GigaSizeRangeOption.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QHash>
#include <QSet>
#include <QVBoxLayout>
#include <klocalizedstring.h>
#include "kis_categorized_list_model.h"
#include <QList>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <QPainter>
#include <QStyleOptionViewItem>
#include <QAction>
#include <QShowEvent>

#include <brushengine/kis_paintop_preset.h>
#include <kis_cmb_composite.h>
#include <kis_categorized_item_delegate.h>
#include <brushengine/kis_locked_properties_server.h>
#include <brushengine/kis_locked_properties_proxy.h>
#include <brushengine/kis_locked_properties.h>
#include <brushengine/kis_paintop_lod_limitations.h>

#include <lager/constant.hpp>
#include <KisLager.h>


struct KisPaintOpSettingsWidget::Private
{
    Private()
    {
    }

    QList<KisPaintOpOption*>    paintOpOptions;
    KisCategorizedListView*     optionsList;
    KisPaintOpOptionListModel*  model;
    QStackedWidget*             optionsStack;
    std::optional<lager::reader<KisPaintopLodLimitations>> lodLimitations;
    QLineEdit *gigaSearch {nullptr};      // Giga Sketch: find an option by name or keyword
    QLabel *gigaDescription {nullptr};    // Giga Sketch: what the shown page does
    bool gigaTaperAdded {false}; // Giga Sketch: "Taper" page added
    bool gigaSizeRangeAdded {false}; // Giga Sketch: "Size Range" page added
};

KisPaintOpSettingsWidget::KisPaintOpSettingsWidget(QWidget * parent)
        : KisPaintOpConfigWidget(parent)
        , m_d(new Private())
{
    setObjectName("KisPaintOpPresetsWidget");

    m_d->model       = new KisPaintOpOptionListModel(this);
    m_d->optionsList = new KisCategorizedListView(this);
    m_d->optionsList->setModel(m_d->model);
    m_d->optionsList->setItemDelegate(new KisCategorizedItemDelegate(m_d->optionsList));
    m_d->optionsList->setSizeAdjustPolicy(QAbstractScrollArea::AdjustToContents);
    m_d->optionsList->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    QSizePolicy policy =  QSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
    m_d->optionsList->setSizePolicy(policy);

    m_d->optionsList->setMinimumWidth(160); // this should be just big enough to show all of the setting names

    m_d->optionsStack = new QStackedWidget(this);
    policy = QSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
    m_d->optionsStack->setSizePolicy(policy);

    QHBoxLayout* layout = new QHBoxLayout(this);

    // Giga Sketch: a search box above the option list, a one-line description
    // above the page.
    m_d->gigaSearch = new QLineEdit(this);
    m_d->gigaSearch->setObjectName(QStringLiteral("GigaBrushOptionSearch"));
    m_d->gigaSearch->setPlaceholderText(i18n("Find option..."));
    m_d->gigaSearch->setClearButtonEnabled(true);
    m_d->gigaSearch->setToolTip(i18n("Type a setting's name or what it does, e.g. \"dual\", \"grain\", \"jitter\""));
    QVBoxLayout *listColumn = new QVBoxLayout();
    listColumn->setContentsMargins(0, 0, 0, 0);
    listColumn->addWidget(m_d->gigaSearch);
    listColumn->addWidget(m_d->optionsList);
    connect(m_d->gigaSearch, &QLineEdit::textChanged, this, &KisPaintOpSettingsWidget::gigaFilterOptions);

    m_d->gigaDescription = new QLabel(this);
    m_d->gigaDescription->setObjectName(QStringLiteral("GigaBrushOptionDescription"));
    m_d->gigaDescription->setWordWrap(true);
    m_d->gigaDescription->setEnabled(false); // dimmed text
    m_d->gigaDescription->setVisible(false);
    QVBoxLayout *pageColumn = new QVBoxLayout();
    pageColumn->setContentsMargins(0, 0, 0, 0);
    pageColumn->addWidget(m_d->gigaDescription);
    pageColumn->addWidget(m_d->optionsStack, 1);

    layout->addLayout(listColumn);
    layout->addLayout(pageColumn);

    layout->setStretch(0, 0);
    layout->setStretch(1, 1);

    m_saveLockedOption = false;

    connect(m_d->optionsList, SIGNAL(activated(QModelIndex)), this, SLOT(changePage(QModelIndex)));
    connect(m_d->optionsList, SIGNAL(clicked(QModelIndex)), this, SLOT(changePage(QModelIndex)));
    connect(m_d->optionsList, SIGNAL(rightClickedMenuDropSettingsTriggered()), this, SLOT(slotLockPropertiesDrop()));
    connect(m_d->optionsList, SIGNAL(rightClickedMenuSaveSettingsTriggered()), this, SLOT(slotLockPropertiesSave()));
    connect(m_d->optionsList, SIGNAL(sigEntryChecked(QModelIndex)), this, SLOT(slotEntryChecked(QModelIndex)));
    connect (m_d->optionsList, SIGNAL(lockAreaTriggered(QModelIndex)), this, SLOT(lockProperties(QModelIndex)));
    connect(m_d->optionsList, &KisCategorizedListView::gigaResetSectionTriggered, this, &KisPaintOpSettingsWidget::gigaResetSection);

    // allow the list viewport to be responsive to input release events
    m_d->optionsList->viewport()->installEventFilter(this);
}


KisPaintOpSettingsWidget::~KisPaintOpSettingsWidget()
{
    qDeleteAll(m_d->paintOpOptions);
    delete m_d;
}

void KisPaintOpSettingsWidget::addPaintOpOption(KisPaintOpOption *option)
{
    addPaintOpOption(option, option->category());
}

void KisPaintOpSettingsWidget::addPaintOpOption(KisPaintOpOption *option, KisPaintOpOption::PaintopCategory category)
{
    addPaintOpOption(option, m_d->model->categoryName(category));
}

void KisPaintOpSettingsWidget::addPaintOpOption(KisPaintOpOption *option, QString category)
{
    if (!option->configurationPage()) return;
    m_d->model->addPaintOpOption(option, m_d->optionsStack->count(), option->label(), category);
    connect(option, SIGNAL(sigSettingChanged()), SIGNAL(sigConfigurationItemChanged()));
    m_d->optionsStack->addWidget(option->configurationPage());
    m_d->paintOpOptions << option;

    m_d->lodLimitations =
        kislager::fold_optional_cursors(std::bit_or{}, m_d->lodLimitations,
                                      option->effectiveLodLimitations());
}

void KisPaintOpSettingsWidget::setConfiguration(const KisPropertiesConfigurationSP  config)
{
    Q_ASSERT(!config->getString("paintop").isEmpty());

    // Giga Sketch: every engine that uses Krita's shared Size/Opacity options
    // gets a "Taper" page (GigaTaperOption), added once, at the end of the
    // General group, without touching the engines' own widgets.
    if (!m_d->gigaTaperAdded) {
        m_d->gigaTaperAdded = true;
        if (GigaTaperOption::supportsPaintOp(config->getString("paintop"))) {
            addPaintOpOption(new GigaTaperOption());
        }
    }

    // Giga Sketch: every engine gets a "Size Range" page (GigaSizeRangeOption)
    if (!m_d->gigaSizeRangeAdded) {
        m_d->gigaSizeRangeAdded = true;
        addPaintOpOption(new GigaSizeRangeOption());
    }

    KisLockedPropertiesProxySP propertiesProxy = KisLockedPropertiesServer::instance()->createLockedPropertiesProxy(config);
    int indexcount = 0;
    Q_FOREACH (KisPaintOpOption* option, m_d->paintOpOptions) {
        option->startReadOptionSetting(propertiesProxy);

        KisLockedPropertiesServer::instance()->setPropertiesFromLocked(false);
        KisOptionInfo info;
        info.option = option;
        info.index = indexcount;

        m_d->model->categoriesMapper()->itemFromRow(m_d->model->indexOf(info).row())->setLocked(option->isLocked());
        m_d->model->categoriesMapper()->itemFromRow(m_d->model->indexOf(info).row())->setLockable(true);
        m_d->model->signalDataChanged(m_d->model->indexOf(info));
        indexcount++;
    }
}

void KisPaintOpSettingsWidget::writeConfiguration(KisPropertiesConfigurationSP config) const
{
    KisLockedPropertiesProxySP propertiesProxy = KisLockedPropertiesServer::instance()->createLockedPropertiesProxy(config);
    Q_FOREACH (const KisPaintOpOption* option, m_d->paintOpOptions) {
        option->startWriteOptionSetting(propertiesProxy);
    }
}

KisPaintopLodLimitations KisPaintOpSettingsWidget::lodLimitations() const
{
    KisPaintopLodLimitations l;

    Q_FOREACH (const KisPaintOpOption* option, m_d->paintOpOptions) {
        if (option->isCheckable() && !option->isChecked()) continue;
        option->lodLimitations(&l);
    }

    return l;
}

lager::reader<KisPaintopLodLimitations> KisPaintOpSettingsWidget::lodLimitationsReader() const
{
    return m_d->lodLimitations.value_or(lager::make_constant(KisPaintopLodLimitations()));
}

lager::reader<qreal> KisPaintOpSettingsWidget::effectiveBrushSize() const
{
    return lager::make_constant(1.0);
}

void KisPaintOpSettingsWidget::setImage(KisImageWSP image)
{
    KisPaintOpConfigWidget::setImage(image);

    Q_FOREACH (KisPaintOpOption* option, m_d->paintOpOptions) {
        option->setImage(image);
    }
}

void KisPaintOpSettingsWidget::setNode(KisNodeWSP node)
{
    KisPaintOpConfigWidget::setNode(node);

    Q_FOREACH (KisPaintOpOption* option, m_d->paintOpOptions) {
        option->setNode(node);
    }
}

void KisPaintOpSettingsWidget::setResourcesInterface(KisResourcesInterfaceSP resourcesInterface)
{
    KisPaintOpConfigWidget::setResourcesInterface(resourcesInterface);

    Q_FOREACH (KisPaintOpOption* option, m_d->paintOpOptions) {
        option->setResourcesInterface(resourcesInterface);
    }
}

void KisPaintOpSettingsWidget::setCanvasResourcesInterface(KoCanvasResourcesInterfaceSP canvasResourcesInterface)
{
    KisPaintOpConfigWidget::setCanvasResourcesInterface(canvasResourcesInterface);

    Q_FOREACH (KisPaintOpOption* option, m_d->paintOpOptions) {
        option->setCanvasResourcesInterface(canvasResourcesInterface);
    }
}

void KisPaintOpSettingsWidget::changePage(const QModelIndex& index)
{
    KisOptionInfo info;
    QPalette palette;
    palette.setColor(QPalette::Base, QColor(255,200,200));
    palette.setColor(QPalette::Text, Qt::black);

    if(m_d->model->entryAt(info, index)) {
        m_d->optionsStack->setCurrentIndex(info.index);
        // Giga Sketch: one line about the page
        const QString text = gigaOptionDescription(info.option ? info.option->label() : QString());
        m_d->gigaDescription->setText(text);
        m_d->gigaDescription->setVisible(!text.isEmpty());
    }

    notifyPageChanged();
}

void KisPaintOpSettingsWidget::notifyPageChanged()
{
}

void KisPaintOpSettingsWidget::lockProperties(const QModelIndex& index)
{
    KisOptionInfo info;
    if (m_d->model->entryAt(info, index)) {
        m_d->optionsList->setCurrentIndex(index);
        KisPropertiesConfigurationSP p = new KisPropertiesConfiguration();
        info.option->startWriteOptionSetting(p);

        if (!info.option->isLocked()){
            KisLockedPropertiesServer::instance()->addToLockedProperties(p);
            info.option->setLocked(true);
            m_d->model->categoriesMapper()->itemFromRow(index.row())->setLocked(true);
            m_d->model->signalDataChanged(index);

        }
        else {
            KisLockedPropertiesServer::instance()->removeFromLockedProperties(p);
            info.option->setLocked(false);
            m_d->model->categoriesMapper()->itemFromRow(index.row())->setLocked(false);
            m_d->model->signalDataChanged(index);

            if (m_saveLockedOption){
                Q_EMIT sigSaveLockedConfig(p);
            }
            else {
                Q_EMIT sigDropLockedConfig(p);
            }
            m_saveLockedOption = false;
        }
    }
}
void KisPaintOpSettingsWidget::slotLockPropertiesDrop()
{
    m_saveLockedOption = false;
    lockProperties(m_d->optionsList->currentIndex());
}
void KisPaintOpSettingsWidget::slotLockPropertiesSave()
{
    m_saveLockedOption = true;
    lockProperties(m_d->optionsList->currentIndex());
}
void KisPaintOpSettingsWidget::gigaResetSection(const QModelIndex &index)
{
    KisOptionInfo info;
    if (!m_d->model->entryAt(info, index) || !info.option) return;
    KisPropertiesConfigurationSP saved = GigaSavedPresets::savedConfiguration(GigaSavedPresets::current());
    if (!saved) return;
    // The page reads the saved values; then every page is written back into
    // the preset as after any edit (one undoable change).
    info.option->startReadOptionSetting(saved);
    Q_EMIT sigConfigurationItemChanged();
}

void KisPaintOpSettingsWidget::slotEntryChecked(const QModelIndex &index)
{
    Q_UNUSED(index);
    Q_EMIT sigConfigurationItemChanged();
}

bool KisPaintOpSettingsWidget::eventFilter(QObject *obj, QEvent *event)
{
    if (event->type() == (QEvent::MouseButtonRelease) || event->type() == QEvent::TabletRelease) {
        // bit of a hack to properly work with the KisCategorizedListView type:
        // get the mouse position and utilize indexAt() instead of currentIndex() to
        // ensure the pages don't swap back and forth if the user repeatedly clicks
        // another option's checkbox too quickly
        const QMouseEvent* mevent = static_cast<const QMouseEvent*>(event);
        QModelIndex index = m_d->optionsList->indexAt(mevent->pos());
        changePage(index);
        event->accept();
    }

    return QObject::eventFilter(obj, event);
}

// ---------------------------------------------------------------------------
// Giga Sketch: find options, and say what they do
// ---------------------------------------------------------------------------

namespace {
struct GigaOptionHelp {
    QString keywords;     // extra words that find the option
    QString description;  // one line shown above the page
};

QHash<QString, GigaOptionHelp> gigaOptionHelp()
{
    // Keyed by the option's label (the same i18n strings the engines use).
    static QHash<QString, GigaOptionHelp> help;
    if (!help.isEmpty()) return help;
    auto add = [](const QString &label, const QString &keywords, const QString &description) {
        help.insert(label, GigaOptionHelp{keywords, description});
    };
    add(i18n("Brush Tip"), QStringLiteral("tip shape stamp dab spacing diameter autobrush predefined"),
        i18n("The shape of one dab, its size and how far apart dabs are."));
    add(i18n("Size"), QStringLiteral("diameter width thickness pressure"),
        i18n("How the brush size reacts to pressure, speed, tilt and other inputs."));
    add(i18n("Opacity"), QStringLiteral("transparency alpha see-through"),
        i18n("How transparent each stroke gets, by pressure or other inputs."));
    add(i18n("Flow"), QStringLiteral("buildup wash density ink"),
        i18n("How much paint each dab adds: low flow builds up where dabs overlap."));
    add(i18n("Ratio"), QStringLiteral("aspect squash flat"),
        i18n("Squashes the brush tip into an oval or a flat shape."));
    add(i18n("Spacing"), QStringLiteral("density gaps dots dotted"),
        i18n("Changes the gap between dabs while you draw."));
    add(i18n("Mirror"), QStringLiteral("flip"),
        i18n("Flips the brush tip horizontally or vertically."));
    add(i18n("Softness"), QStringLiteral("hardness feather edge blur"),
        i18n("How soft the edge of the tip is."));
    add(i18n("Sharpness"), QStringLiteral("pixel aliased crisp threshold"),
        i18n("Makes the edges hard and pixel-crisp."));
    add(i18n("Rotation"), QStringLiteral("angle turn direction"),
        i18n("Turns the tip, e.g. with the stroke direction or the pen's rotation."));
    add(i18n("Scatter"), QStringLiteral("jitter spray random spread"),
        i18n("Spreads dabs randomly to the sides of the stroke."));
    add(i18n("Source"), QStringLiteral("color fill gradient pattern"),
        i18n("Where the paint color comes from: plain color, gradient, pattern, ..."));
    add(i18n("Darken"), QStringLiteral("shade"),
        i18n("Darkens the color as an input changes."));
    add(i18n("Mix"), QStringLiteral("blend color"),
        i18n("Mixes between the foreground and background color."));
    add(i18n("Hue"), QStringLiteral("color jitter shift"), i18n("Shifts the hue as an input changes."));
    add(i18n("Saturation"), QStringLiteral("color jitter"), i18n("Changes the saturation as an input changes."));
    add(i18n("Value"), QStringLiteral("brightness lightness jitter"), i18n("Changes the brightness as an input changes."));
    add(i18n("Painting Mode"), QStringLiteral("wash buildup"),
        i18n("Build up: overlapping strokes get darker. Wash: one stroke never goes above its opacity."));
    add(i18n("Airbrush"), QStringLiteral("rate continuous spray hold"),
        i18n("Keeps painting while the pen stays still."));
    add(i18n("Pattern"), QStringLiteral("texture grain paper canvas noise"),
        i18n("A paper grain or texture inside the stroke, fixed to the canvas or moving with the stroke."));
    add(i18n("Strength"), QStringLiteral("texture intensity"),
        i18n("How strongly the pattern shows."));
    add(i18n("Masked Brush"), QStringLiteral("dual brush mask second tip"),
        i18n("A second brush tip that cuts into the first one (a \"dual brush\")."));
    add(i18n("Taper"), QStringLiteral("taper start end tip point pointed thin"),
        i18n("Thin, pointed starts and ends of strokes."));
    add(i18n("Smudge Length"), QStringLiteral("smear wet blend drag"),
        i18n("How far the brush drags the color under it."));
    add(i18n("Smudge Radius"), QStringLiteral("smear wet blend"),
        i18n("How wide an area the brush picks color from."));
    add(i18n("Color Rate"), QStringLiteral("wet mix paint load"),
        i18n("How much new color the brush adds while smudging."));
    add(i18n("Lightness Strength"), QStringLiteral("texture lightness"),
        i18n("How strongly the brush tip's lightness shows."));
    add(i18n("Gradient"), QStringLiteral("color map"),
        i18n("Picks the paint color from the current gradient."));
    return help;
}
}

QString KisPaintOpSettingsWidget::gigaOptionDescription(const QString &label)
{
    return gigaOptionHelp().value(label).description;
}

void KisPaintOpSettingsWidget::gigaFilterOptions(const QString &textIn)
{
    const QString text = textIn.trimmed();
    QAbstractItemModel *model = m_d->optionsList->model();
    if (!model) return;
    const QHash<QString, GigaOptionHelp> help = gigaOptionHelp();
    auto matches = [&](const QString &label) {
        const GigaOptionHelp h = help.value(label);
        return label.contains(text, Qt::CaseInsensitive)
            || h.keywords.contains(text, Qt::CaseInsensitive)
            || h.description.contains(text, Qt::CaseInsensitive);
    };

    // Rows are found by their option's own category (the rows of a category
    // aren't always next to its header). A category whose name matches shows
    // all of its options ("dual" -> Masked Brush).
    QSet<QString> categoriesWithMatches;
    QHash<QString, bool> categoryExpanded;
    for (int r = 0; r < model->rowCount(); r++) {
        const QModelIndex index = model->index(r, 0);
        if (index.data(__CategorizedListModelBase::IsHeaderRole).toBool()) {
            categoryExpanded.insert(index.data(Qt::DisplayRole).toString(),
                                    index.data(__CategorizedListModelBase::ExpandCategoryRole).toBool());
        }
    }
    for (int r = 0; r < model->rowCount(); r++) {
        const QModelIndex index = model->index(r, 0);
        if (index.data(__CategorizedListModelBase::IsHeaderRole).toBool()) continue;
        KisOptionInfo info;
        const QString category = (m_d->model->entryAt(info, index) && info.option)
            ? m_d->model->categoryName(info.option->category()) : QString();
        const bool match = text.isEmpty() || matches(index.data(Qt::DisplayRole).toString()) || matches(category);
        if (match) categoriesWithMatches.insert(category);
        // no search: Krita's collapsed categories stay collapsed
        m_d->optionsList->setRowHidden(r, text.isEmpty() ? !categoryExpanded.value(category, true) : !match);
    }
    for (int r = 0; r < model->rowCount(); r++) {
        const QModelIndex index = model->index(r, 0);
        if (!index.data(__CategorizedListModelBase::IsHeaderRole).toBool()) continue;
        m_d->optionsList->setRowHidden(r, !text.isEmpty() && !categoriesWithMatches.contains(index.data(Qt::DisplayRole).toString()));
    }

    // show the first match
    if (!text.isEmpty()) {
        for (int r = 0; r < model->rowCount(); r++) {
            const QModelIndex index = model->index(r, 0);
            if (!m_d->optionsList->isRowHidden(r) && !index.data(__CategorizedListModelBase::IsHeaderRole).toBool()) {
                m_d->optionsList->setCurrentIndex(index);
                changePage(index);
                break;
            }
        }
    }
}
