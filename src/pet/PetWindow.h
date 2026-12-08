#pragma once

// PetWindow.h
// -----------
// The transparent, borderless, always-on-top window that shows the animal.
// It is a "view": it draws what the animator and the current character say,
// and reports mouse gestures as signals. It contains no business rules.

#include "CharacterLibrary.h"
#include "PetAnimator.h"
#include "TapCounter.h"

#include <QPixmap>
#include <QPoint>
#include <QTimer>
#include <QWidget>

namespace desktoppet {

class PetWindow : public QWidget {
    Q_OBJECT
public:
    PetWindow(PetAnimator* animator, QWidget* parent = nullptr);

    void setCharacter(const CharacterAsset& character);
    const CharacterAsset& character() const { return m_character; }

    // Mirror the artwork so the pet faces the way it walks.
    void setFacingLeft(bool left);
    bool isBeingDragged() const { return m_pressed; }
    QPoint headTopGlobal() const;  // where speech bubbles should point

signals:
    void tapped(int count);                     // 1, 2 or 3 taps
    void contextMenuRequested(const QPoint& globalPos);
    void moved(const QPoint& topLeft);          // after a drag finishes
    void positionChanged();                     // any movement (drag or walk)
    void pressed();                             // user grabbed the pet
    void petted();                              // user rubbed the pet with the mouse

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
    void contextMenuEvent(QContextMenuEvent* event) override;
    void moveEvent(QMoveEvent* event) override;
    void leaveEvent(QEvent* event) override;

private:
    void handlePress(QMouseEvent* event);
    void rebuildFrames();
    QRectF characterRect() const;           // where the animal is drawn (widget coords)
    QPointF pupilOffset(const QPointF& eyeCenterWidget) const;
    void paintAwake(QPainter& painter);
    void drawEyes(QPainter& painter);       // painter is in head-layer viewBox coords
    void drawSleepZs(QPainter& painter, const QRectF& target);
    void drawHearts(QPainter& painter);

    PetAnimator* m_animator;
    CharacterAsset m_character;

    // SVGs are rendered once into pixmaps; painting a pixmap each frame is far
    // cheaper than re-parsing vector graphics 20 times per second.
    QPixmap m_tail, m_body, m_head, m_headBlink, m_sleep;
    qreal m_framesDpr = 0;
    double m_headLook = 0.0;   // smoothed head tilt towards the cursor, degrees

    TapCounter m_taps;
    QTimer m_tapTimer;
    bool m_dragging = false;
    bool m_pressed = false;
    QPoint m_pressGlobal;
    QPoint m_dragOffset;
    bool m_facingLeft = false;
    QPoint m_lastHover;
    double m_rubDistance = 0.0;
    qint64 m_lastPetMs = -100000;
};

}  // namespace desktoppet
