#pragma once

#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QSlider>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QMenu>
#include "ClickableSlider.h"
#include "../core/MediaPlayerEngine.h"

namespace ui {

class ControlBar : public QWidget {
    Q_OBJECT

public:
    explicit ControlBar(QWidget *parent = nullptr);
    ~ControlBar() override = default;

    void setPlaybackState(QMediaPlayer::PlaybackState state);
    void setPosition(qint64 positionMs);
    void setDuration(qint64 durationMs);
    void setVolume(int volumePercent);
    void setMuted(bool isMuted);
    void setPlaybackRate(qreal rate);
    void setLoopMode(core::LoopMode mode);
    void setShuffle(bool isShuffle);
    void setFullscreen(bool isFullscreen);
    void setPiPMode(bool isPiP);
    void setPlaylistOpen(bool isOpen);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

signals:
    void playToggled();
    void nextClicked();
    void prevClicked();
    void seekRequested(qint64 positionMs);
    void volumeChanged(int volumePercent);
    void muteToggled();
    void speedChanged(qreal rate);
    void loopToggled();
    void shuffleToggled();
    void pipToggled();
    void playlistToggled();
    void fullscreenToggled();
    void mouseHoverStateChanged(bool isHovered);

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void enterEvent(QEnterEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private slots:
    void showSpeedMenu();
    void updateVolumeIcon();

private:
    void setupUI();
    void updateTimeDisplay();
    void updateResponsiveVisibility();
    void setButtonActive(QPushButton *button, bool active);

    QVBoxLayout *m_mainLayout = nullptr;
    QHBoxLayout *m_bottomLayout = nullptr;
    QWidget *m_transportAudioGap = nullptr;
    QWidget *m_audioTimeGap = nullptr;
    QWidget *m_rightGroupDivider = nullptr;

    ClickableSlider *m_seekBar = nullptr;
    QLabel *m_timeLabel = nullptr;

    QPushButton *m_playBtn = nullptr;
    QPushButton *m_prevBtn = nullptr;
    QPushButton *m_nextBtn = nullptr;

    QPushButton *m_volumeBtn = nullptr;
    QSlider *m_volumeSlider = nullptr;

    QPushButton *m_speedBtn = nullptr;
    QPushButton *m_loopBtn = nullptr;
    QPushButton *m_shuffleBtn = nullptr;
    QPushButton *m_pipBtn = nullptr;
    QPushButton *m_playlistBtn = nullptr;
    QPushButton *m_fullscreenBtn = nullptr;

    qint64 m_currentPosition = 0;
    qint64 m_currentDuration = 0;
    qreal m_playbackRate = 1.0;
    int m_volume = 70;
    bool m_isMuted = false;
    bool m_isFullscreen = false;
    bool m_isPiP = false;
    bool m_isPlaylistOpen = false;
    bool m_leftPressed = false;
    bool m_isDragging = false;
    QPoint m_dragStartGlobalPos;
    QPoint m_dragStartWindowPos;
};

} // namespace ui
