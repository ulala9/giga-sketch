/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#include "GigaClipping.h"

#include <klocalizedstring.h>

#include "kis_config.h"
#include "kis_group_layer.h"
#include "kis_image.h"
#include "kis_layer.h"
#include "kis_layer_properties_icons.h"
#include "kis_processing_applicator.h"
#include "commands/kis_image_layer_add_command.h"
#include "commands/kis_image_layer_move_command.h"
#include "commands/kis_node_property_list_command.h"

namespace
{
bool isClipped(KisNodeSP node)
{
    KisLayer *layer = qobject_cast<KisLayer *>(node.data());
    return layer && layer->alphaChannelDisabled();
}

/// The node's property list with Inherit Alpha set to `on`.
KisBaseNode::PropertyList withInheritAlpha(KisNodeSP node, bool on)
{
    KisBaseNode::PropertyList props = node->sectionModelProperties();
    for (auto &prop : props) {
        if (prop.id == KisLayerPropertiesIcons::inheritAlpha.id()) {
            prop.state = on;
        }
    }
    return props;
}
} // namespace

bool GigaClipping::isClipGroup(KisNodeSP node)
{
    if (!qobject_cast<KisGroupLayer *>(node.data())) return false;
    KisNodeSP bottom = node->firstChild();
    if (!bottom || isClipped(bottom) || !bottom->nextSibling()) return false;
    for (KisNodeSP child = bottom->nextSibling(); child; child = child->nextSibling()) {
        if (!isClipped(child)) return false;
    }
    return true;
}

GigaClipping::Action GigaClipping::actionFor(KisNodeSP upper, KisNodeSP lower)
{
    if (!upper || !lower || !upper->parent() || upper->parent() != lower->parent()) return NotPossible;
    if (upper->prevSibling() != lower) return NotPossible;
    if (!qobject_cast<KisLayer *>(upper.data()) || !qobject_cast<KisLayer *>(lower.data())) return NotPossible;
    if (!upper->image()) return NotPossible;
    return isClipped(upper) ? Release : Clip;
}

bool GigaClipping::toggle(KisNodeSP upper, KisNodeSP lower)
{
    const Action action = actionFor(upper, lower);
    if (action == NotPossible) return false;

    KisImageSP image = upper->image().toStrongRef();
    if (!image) return false;

    const KUndo2MagicString name = action == Release ? kundo2_i18n("Release Clipping Mask")
                                                     : kundo2_i18n("Create Clipping Mask");
    KisProcessingApplicator applicator(image, KisNodeSP(), KisProcessingApplicator::NONE,
                                       KisImageSignalVector(), name);
    auto apply = [&applicator](KUndo2Command *cmd) {
        applicator.applyCommand(cmd, KisStrokeJobData::SEQUENTIAL, KisStrokeJobData::EXCLUSIVE);
    };

    if (action == Clip) {
        KisNodeSP parent = upper->parent();

        if (isClipGroup(lower)) {
            // Clip onto an existing clip group: join it at the top.
            apply(new KisImageLayerMoveCommand(image, upper, lower, lower->childCount()));
        } else {
            // The base: first unclipped layer at or below `lower`.
            KisNodeSP base = lower;
            while (isClipped(base) && base->prevSibling()) {
                base = base->prevSibling();
            }
            if (base->prevSibling()) {
                // Something below the base would be part of the clip: group base..upper.
                KisNodeList members;
                for (KisNodeSP n = base; n; n = n->nextSibling()) {
                    members << n;
                    if (n == upper) break;
                }
                KisGroupLayerSP group = new KisGroupLayer(image.data(),
                                                          i18nc("name of a group made for a clipping mask, %1 = layer name",
                                                                "%1 clip", base->name()),
                                                          OPACITY_OPAQUE_U8);
                apply(new KisImageLayerAddCommand(image, group, parent, upper, true, true));
                // Top layer first, each one to the bottom of the group: the order stays the
                // same, and undo (reverse order) puts the base back first, so every layer
                // finds the neighbor it was recorded above.
                for (auto it = members.crbegin(); it != members.crend(); ++it) {
                    apply(new KisImageLayerMoveCommand(image, *it, group, 0));
                }
            }
        }
    }

    apply(new KisNodePropertyListCommand(upper, withInheritAlpha(upper, action == Clip)));
    applicator.end();
    return true;
}

bool GigaClipping::altClickSolo()
{
    return KisConfig(true).readEntry<bool>("gigaAltClickSolo", true);
}

void GigaClipping::setAltClickSolo(bool on)
{
    KisConfig(false).writeEntry<bool>("gigaAltClickSolo", on);
}
