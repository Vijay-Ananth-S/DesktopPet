#pragma once

// FloatingCard.h
// --------------
// A modern floating window: no Windows title bar, rounded corners, a soft
// drop shadow, and its own slim header (icon, title, subtitle, pin and close
// buttons). Drag it by the header; resize it from the bottom-right corner.
//
// NotepadWindow and TodoWindow both derive from it and only add their
// content via contentLayout().

#include <QWidget>

class QLabel;
class QToolButton;
class QVBoxLayout;

namespace desktoppet {

class FloatingCard : public QWidget {
    Q_OBJECT
public:
    FloatingCard(const QString& emoji, const QString& title, QWidget* parent = nullptr);

    void setSubtitle(const QString& text);
    void setStayOnTop(bool onTop);
    bool stayOnTop() const;

signals:
    void stayOnTopToggled(bool onTop);
    void visibilityChanged(bool visible);
    void geometryChanged();

protected:
    QVBoxLayout* contentLayout() const { return m_content; }

    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void closeEvent(QCloseEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;
    void moveEvent(QMoveEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

    static constexpr int kShadow = 14;   // transparent margin that holds the shadow
    static constexpr int kHeader = 52;

private:
    QRect cardRect() const;
    bool inHeader(const QPoint& pos) const;
    bool inResizeCorner(const QPoint& pos) const;

    QLabel* m_subtitle;
    QToolButton* m_pin;
    QVBoxLayout* m_content;
    enum class Drag { None, Move, Resize } m_drag = Drag::None;
    QPoint m_dragStart;
    QRect m_startGeometry;
};

}  // namespace desktoppet
