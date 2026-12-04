#pragma once

// PetController.h
// ---------------
// The "brain" glue for the pet. It connects:
//   CharacterManager (pure logic: which character, when to rotate)
//   PetAnimator      (state, breathing, blinking, fades)
//   PetWindow        (drawing and mouse gestures)
// and exposes simple slots the menus and other modules can call.

#include "CharacterLibrary.h"
#include "CharacterManager.h"
#include "common/PetState.h"

#include <QObject>
#include <QTimer>
#include <QVector>

#include <memory>

namespace desktoppet {

class PetAnimator;
class PetWindow;

class PetController : public QObject {
    Q_OBJECT
public:
    PetController(QVector<CharacterAsset> characters, PetWindow* window, PetAnimator* animator,
                  std::chrono::milliseconds rotationInterval, QObject* parent = nullptr);

    // Show the first character and start the rotation countdown.
    void start(int initialIndex, bool autoRotate, PetState initialState);

    const QVector<CharacterAsset>& characters() const { return m_characters; }
    int currentIndex() const { return int(m_manager.currentIndex()); }
    bool autoRotate() const { return m_manager.autoRotate(); }
    PetState state() const;
    int indexOf(const QString& characterId) const;

public slots:
    void selectCharacter(int index);
    void nextCharacter();
    void setAutoRotate(bool enabled);
    void setSleeping(bool sleeping);
    void toggleSleep();

signals:
    void characterChanged(int index);
    void stateChanged(desktoppet::PetState state);
    void autoRotateChanged(bool enabled);
    void notepadRequested();   // 1 tap
    void quitRequested();      // 3 taps

private:
    void onTapped(int count);
    void beginTransitionTo(std::size_t index);
    void onTransitionMidpoint();

    QVector<CharacterAsset> m_characters;
    PetWindow* m_window;
    PetAnimator* m_animator;
    CharacterManager m_manager;
    QTimer m_rotationTimer;
    int m_pendingIndex = -1;
};

}  // namespace desktoppet
