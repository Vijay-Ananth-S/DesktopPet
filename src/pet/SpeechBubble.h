#pragma once

// SpeechBubble.h
// --------------
// A small cartoon speech bubble that pops up above the pet, e.g.
//   "Good morning! ☀️"   "⏰ Call mum (18:30)"   "All done! 🎉"
// It is its own tiny transparent window so it can extend beyond the pet's
// window. It never takes keyboard focus and clicks on it just dismiss it.

#include <QPointer>
#include <QTimer>
#include <QWidget>

namespace desktoppet {

class SpeechBubble : public QWidget {
    Q_OBJECT
public:
    explicit SpeechBubble(QWidget* parent = nullptr);

    // Show `text` with the bubble's tail pointing at `anchorGlobal`.
    void say(const QString& text, const QPoint& anchorGlobal, int durationMs = 4500);
    void moveTo(const QPoint& anchorGlobal);  // follow the pet while it moves

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;

private:
    void fadeStep();

    QString m_text;
    QTimer m_hideTimer;
    QTimer m_fadeTimer;
    double m_opacity = 0.0;
    bool m_fadingIn = false;
};

}  // namespace desktoppet
