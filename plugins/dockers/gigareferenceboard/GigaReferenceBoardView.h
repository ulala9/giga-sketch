/*
 *  SPDX-FileCopyrightText: 2026 The Giga Sketch contributors
 *
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */
#ifndef GIGA_REFERENCE_BOARD_VIEW_H
#define GIGA_REFERENCE_BOARD_VIEW_H

#include <QHash>
#include <QPointer>
#include <QUrl>
#include <QPolygonF>
#include <QRectF>
#include <QSet>
#include <QWidget>

#include <GigaCanvasInputKeys.h>
#include <GigaReferenceBoard.h>
#include <kis_types.h>
#include <KisReferenceImagesLayer.h>

class KisCanvas2;
class KisDocument;
class KisReferenceImage;
class QNetworkAccessManager;
class QVariantAnimation;

/**
 * Giga Sketch: draws the images that are "on the Board" with its own
 * camera (pan / zoom), independent of the painting canvas.
 *
 * Board coordinates are document points (the image's boardRect()). The
 * camera maps them to "view" pixels: view = board * zoom + pan. The view
 * is then flipped and turned around the widget center, in the same order
 * as the canvas (flip first, then rotate on screen):
 * widget = center + rotate(mirror(view - center)). With no flip/rotation,
 * view and widget pixels are the same. The angle = the canvas rotation
 * (when following it) + the Board's own turn (m_rotation).
 *
 * Everything runs on the interface thread; it only reads the reference
 * images and changes them through undo commands.
 */
class GigaReferenceBoardView : public QWidget
{
    Q_OBJECT
    // For the UI self-test (libs/ui/GigaSelfTest.cpp), which can't link this plugin.
    Q_PROPERTY(int imageCount READ imageCount)
    Q_PROPERTY(int focusedIndex READ focusedIndex)
    Q_PROPERTY(qreal rotation READ rotation)
    Q_PROPERTY(qreal zoom READ zoom)
    Q_PROPERTY(bool mirrored READ isMirrored)
    Q_PROPERTY(int selectedCount READ selectedCount)
public:
    explicit GigaReferenceBoardView(QWidget *parent = nullptr);
    ~GigaReferenceBoardView() override;

    void setCanvas(KisCanvas2 *canvas);

    int imageCount() const;
    KisReferenceImage *focusedImage() const { return m_focused; }
    int focusedIndex() const; ///< in z order, -1 = overview
    /// Degrees clockwise on screen: canvas angle (if followed) + own turn.
    qreal rotation() const { return effectiveRotation(); }
    qreal effectiveRotation() const { return (m_settings.rotateWithCanvas ? m_canvasRotation : 0.0) + m_rotation; }
    qreal zoom() const { return m_camera.zoom; }
    /// Drawn flipped left-right right now (canvas mirrored + "Flip With Canvas").
    bool isMirrored() const { return m_settings.flipWithCanvas && m_canvasMirrorX; }
    bool isMirroredVertically() const { return m_settings.flipWithCanvas && m_canvasMirrorY; }
    /// Widget position of the center of image @p index (z order).
    Q_INVOKABLE QPointF imageWidgetCenter(int index) const;
    int selectedCount() const { return m_selected.size(); }
    Q_INVOKABLE bool isImageSelected(int index) const; ///< in z order
    /// Widget position of a scale handle (0 top-left, 1 top-right,
    /// 2 bottom-right, 3 bottom-left of the selection), (-1,-1) if none shown.
    Q_INVOKABLE QPointF scaleHandleCenter(int corner) const;
    Q_INVOKABLE QSizeF imageBoardSize(int index) const;
    /// Self-tests: 1 = shown flipped horizontally, 2 = vertically (z order).
    Q_INVOKABLE int imageFlips(int index) const;

public Q_SLOTS:
    void fitAll(); ///< overview of the whole Board (Home / Esc)
    void arrange();
    void normalize(int mode); ///< GigaReferenceLayout::NormalizeMode
    void addFromCanvas();     ///< selected canvas references (or all of them)
    void sendAllToCanvas();
    void paste();
    void focusImage(KisReferenceImage *image);
    /// F over the Board: one selected image = focus it (like a click), several
    /// = frame them all (the selection stays), none = show the whole board.
    void focusSelection();
    /// Delete the focused image, else the outlined one (Delete / Backspace /
    /// the "clear" action's shortcut over the Board). Undoable.
    void deleteCurrent(); ///< the focused image, else every selected one
    void selectAll();
    void clearSelection();
    void arrangeSelected();
    /// Flip Horizontal / Vertical (Shift+H / Shift+V): the selection, else
    /// the focused image, else the last clicked one.
    void flipCurrent(Qt::Orientation orientation);
    void focusStep(int direction); ///< -1 previous, +1 next (arrangement order)
    void resetRotation(); ///< back to upright, animated (F1 / the canvas reset key)
    /**
     * Downloads web images in the background and adds them to the Board in
     * one undo step once all have arrived (or failed). Each entry is a list
     * of addresses to try in order (full size first, then the one shown).
     * http(s), data: and file: addresses work.
     */
    void addWebImages(const QList<QStringList> &images, const QUrl &referrer);

Q_SIGNALS:
    void contentChanged();
    /// "Adding 3 images…", "2 added, 1 couldn't be downloaded", or empty.
    void fetchStatusChanged(const QString &text);

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void keyReleaseEvent(QKeyEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;
    void enterEvent(QEnterEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dropEvent(QDropEvent *event) override;
    void contextMenuEvent(QContextMenuEvent *event) override;
    bool event(QEvent *event) override;

private Q_SLOTS:
    void refresh(); ///< re-reads which images are on the Board
    void slotLayerChanged();
    void slotSettingsChanged();
    void slotCanvasMirrorChanged(bool mirrorX, bool mirrorY);
    void slotCanvasRotationChanged(qreal angle);

private:
    struct Camera {
        qreal zoom = 1.0;
        QPointF pan;
    };

    KisReferenceImagesLayer *layer() const;
    /// Board images that are really still in the layer (guards against a
    /// shape removed a moment ago).
    QVector<KisReferenceImage *> liveImages() const;
    QTransform cameraTransform() const;
    QRectF displayRect(KisReferenceImage *image) const;
    KisReferenceImage *imageAt(const QPointF &widgetPos) const;
    QPointF toBoard(const QPointF &widgetPos) const;
    /// Widget pixels <-> view pixels (undoes / applies m_rotation and the flip).
    QTransform rotationTransform() const; ///< view -> widget
    QPointF toView(const QPointF &widgetPos) const;
    QPointF viewDelta(const QPointF &widgetDelta) const; ///< a widget-space move, in view space
    void setRotation(qreal degrees);
    bool isResetRotationKey(QKeyEvent *event) const;
    /// True if @p event is one of the shortcuts of the window action @p name.
    bool matchesActionShortcut(QKeyEvent *event, const QString &name) const;
    bool isFocusKey(QKeyEvent *event) const;  ///< plain F (focus the selection)
    int flipKey(QKeyEvent *event) const;      ///< Shift+H = Qt::Horizontal, Shift+V = Qt::Vertical, else 0
    bool isDeleteKey(QKeyEvent *event) const; ///< Delete, Backspace, or the "clear" shortcut
    void deleteImage(KisReferenceImage *image);
    void deleteImages(const QVector<KisReferenceImage *> &images);
    void setSelection(const QVector<KisReferenceImage *> &images);
    /// The images an action on `image` applies to: the whole selection if
    /// it is part of it, else just that image.
    QVector<KisReferenceImage *> targetsFor(KisReferenceImage *image) const;
    QPolygonF widgetPolygon(KisReferenceImage *image) const; ///< its outline on screen (turned/flipped)
    void updateMarquee(const QPointF &pos);

    // Scale handles at the corners of the selection's bounds.
    bool showsScaleHandles() const;
    QRectF selectionBounds() const;      ///< board units, as drawn now
    QPointF boardCorner(const QRectF &r, int corner) const;
    int scaleHandleAt(const QPointF &widgetPos) const; ///< -1 = none
    QRectF scaledRect(KisReferenceImage *image, const QRectF &start) const; ///< during a Scale drag
    void updateScale(const QPointF &pos, Qt::KeyboardModifiers modifiers);

    Camera cameraFitting(const QRectF &boardRect, qreal margin) const;
    void animateCamera(const Camera &target, int durationMs);
    void setCamera(const Camera &camera);
    void zoomAt(const QPointF &widgetPos, qreal factor);
    void stopCameraAnimation();

    // Shared by mouse and one-finger touch.
    void pressAt(const QPointF &pos, Qt::MouseButton button, Qt::KeyboardModifiers modifiers);
    void moveAt(const QPointF &pos);
    void releaseAt(const QPointF &pos);

    void pickColor(KisReferenceImage *image, const QPointF &widgetPos);
    void addImages(const QList<QImage> &images, const QStringList &files, const QPointF *dropBoardPos);

    // Web image downloads (addWebImages, drops of web links).
    struct WebItem {
        QStringList candidates; // still to try, in order
        QImage image;           // the result
        QImage fallback;        // e.g. the picture carried by a drag, if every address fails
    };
    struct WebBatch {
        QVector<WebItem> items;
        int pending = 0;
        QUrl referrer;
        QPointer<KisDocument> document; // dropped if the user switched documents meanwhile
        bool hasDropPos = false;
        QPointF dropPos;
    };
    void startWebBatch(const QVector<WebItem> &items, const QUrl &referrer, const QPointF *dropBoardPos);
    void fetchNext(int batchId, int index);
    void webItemDone(int batchId, int index, const QImage &image);
    void updateFetchStatus();
    void pushCommand(KUndo2Command *command);
    void updateCursor(const QPointF &pos);
    void reportViewportSize();

    QPointer<KisCanvas2> m_canvas;
    KisWeakSharedPtr<KisReferenceImagesLayer> m_layer;
    QVector<KisReferenceImage *> m_images; // on the Board, in z order
    GigaReferenceBoard::Settings m_settings;

    Camera m_camera;
    bool m_autoFit = true; // keep the overview while the user hasn't moved the camera
    QVariantAnimation *m_cameraAnimation {nullptr};
    Camera m_cameraFrom, m_cameraTo;

    // Board rectangles animate (~200 ms) when they change (arrange, undo...).
    QHash<KisReferenceImage *, QRectF> m_shownRects;
    // Flips turn over like a card on the same animation (m_rectT).
    QHash<KisReferenceImage *, GigaReferenceBoard::BoardFlips> m_shownFlips;
    QHash<KisReferenceImage *, GigaReferenceBoard::BoardFlips> m_flipFrom;
    QHash<KisReferenceImage *, QRectF> m_animFrom;
    QVariantAnimation *m_rectAnimation {nullptr};
    qreal m_rectT = 1.0;

    KisReferenceImage *m_focused {nullptr};
    KisReferenceImage *m_current {nullptr}; // last clicked (match-to for Normalize, start for ←/→)
    QVector<KisReferenceImage *> m_selected; // outlined, what Delete / drags / the menu act on

    enum class Drag { None, Pending, Pan, MoveImage, Touch, Zoom, Rotate, Marquee, Scale };
    Drag m_drag = Drag::None;
    QPointF m_pressPos;
    QPointF m_lastPos;
    KisReferenceImage *m_pressImage {nullptr};
    Qt::KeyboardModifiers m_pressModifiers;
    QVector<KisReferenceImage *> m_moving; // MoveImage: the images being dragged (the selection, or the pressed one)
    QPointF m_dragOffset; // board units, for MoveImage
    QVector<KisReferenceImage *> m_marqueeBase; // Shift+marquee: selection before the drag (added to)
    // Scale drag: start rects of m_moving, the fixed point and the factor.
    QHash<KisReferenceImage *, QRectF> m_scaleStart;
    QRectF m_scaleBounds;  // selection bounds at the press
    int m_scaleCorner = -1;
    QPointF m_scaleAnchor; // board units: opposite corner, or the center with Alt
    qreal m_scale = 1.0;
    // Just dropped by hand: drawn at these rects until their move lands.
    QHash<KisReferenceImage *, QRectF> m_dropRects;
    bool m_spaceHeld = false;
    QSet<int> m_heldKeys; // non-modifier keys held (Space...), for the canvas bindings

    // Canvas-style zoom / rotate drags (Settings > Canvas Input Settings).
    GigaCanvasInputKeys::Binding m_navBinding;
    qreal m_startZoom = 1.0;
    QPointF m_zoomAnchor;       // widget point that stays put while zooming
    qreal m_startRotation = 0.0;
    bool m_rotateSnapping = false; // stepped rotate: snapping started (after half a step)

    qreal m_rotation = 0.0; // degrees, the Board's own turn (Shift+Space on the Board)
    qreal m_canvasRotation = 0.0; // the canvas angle, followed when Settings::rotateWithCanvas
    // Canvas flip (Mirror View), followed when Settings::flipWithCanvas.
    bool m_canvasMirrorX = false;
    bool m_canvasMirrorY = false;
    QPointer<QObject> m_mirrorSource; // the canvas controller's proxy object
    QVariantAnimation *m_rotationAnimation {nullptr};
    qreal m_rotationFrom = 0.0;

    // Two-finger touch
    QPointF m_touchCenter;
    qreal m_touchDistance = 0.0;

    QPointer<QWidget> m_focusBeforeHover;

    QNetworkAccessManager *m_network {nullptr}; // made on the first web download
    QHash<int, WebBatch> m_webBatches;
    int m_nextBatchId = 1;
    int m_lastAdded = 0;
    int m_lastFailed = 0;
};

#endif
