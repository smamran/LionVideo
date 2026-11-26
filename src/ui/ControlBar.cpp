#include "ControlBar.h"
#include "../utils/IconHelper.h"
#include "../utils/TimeFormatter.h"
#include "../utils/StyleManager.h"
#include <QActionGroup>
#include <QWindow>
#include <QPainter>
#include <QPainterPath>
#include <QStyle>

namespace ui {

namespace {
constexpr int kShadowPadH = 4;
constexpr int kShadowPadTop = 2;
constexpr int kShadowPadBottom = 6;
const QColor kAccentColor("#60CDFF");

QWidget *createGapWidget(QWidget *parent, int width) {
    auto *w = new QWidget(parent);
    w->setFixedWidth(width);
    w->setAttribute(Qt::WA_TransparentForMouseEvents);
    w->setStyleSheet("background: transparent;");
    return w;
}

QWidget *createDividerWidget(QWidget *parent) {
    auto *container = new QWidget(parent);
    container->setFixedSize(9, 20);
    container->setAttribute(Qt::WA_TransparentForMouseEvents);
    container->setStyleSheet("background: transparent;");

    auto *lay = new QHBoxLayout(container);
    lay->setContentsMargins(4, 2, 4, 2);
    lay->setSpacing(0);

    auto *line = new QWidget(container);
    line->setFixedSize(1, 16);
    line->setStyleSheet("background-color: rgba(255, 255, 255, 0.14);");
    lay->addWidget(line);
    return container;
}
} // namespace

ControlBar::ControlBar(QWidget *parent)
    : QWidget(parent) {
    setObjectName("ControlBarWidget");
    setAttribute(Qt::WA_TranslucentBackground, true);
    setAttribute(Qt::WA_NoSystemBackground, true);
    setMouseTracking(true);
    setupUI();
}

QSize ControlBar::sizeHint() const {
    return m_isPiP ? QSize(320, 74) : QSize(700, 84);
}

QSize ControlBar::minimumSizeHint() const {
    return m_isPiP ? QSize(260, 70) : QSize(280, 80);
}

void ControlBar::setupUI() {
    setStyleSheet(
        "#ControlBarWidget {"
        "  background: transparent;"
        "}"
        "QLabel {"
        "  color: #D4D4DA;"
        "  font-size: 12px;"
        "  font-weight: 500;"
        "  background: transparent;"
        "}"
        ".CtrlBtn {"
        "  background: transparent;"
        "  border: none;"
        "  border-radius: 7px;"
        "  padding: 4px;"
        "}"
        ".CtrlBtn:hover {"
        "  background-color: rgba(255, 255, 255, 0.10);"
        "}"
        ".CtrlBtn:pressed {"
        "  background-color: rgba(255, 255, 255, 0.16);"
        "}"
        ".CtrlBtn[active=\"true\"] {"
        "  background-color: rgba(96, 205, 255, 0.14);"
        "}"
        ".CtrlBtn[active=\"true\"]:hover {"
        "  background-color: rgba(96, 205, 255, 0.24);"
        "}"
        ".CtrlBtn[active=\"true\"]:pressed {"
        "  background-color: rgba(96, 205, 255, 0.30);"
        "}"
        "#PlayBtn {"
        "  background-color: #60CDFF;"
        "  border: none;"
        "  border-radius: 18px;"
        "}"
        "#PlayBtn[pip=\"true\"] {"
        "  border-radius: 16px;"
        "}"
        "#PlayBtn:hover {"
        "  background-color: #78D5FF;"
        "}"
        "#PlayBtn:pressed {"
        "  background-color: #44B8F0;"
        "}"
        "#SpeedBtn {"
        "  background: transparent;"
        "  border: none;"
        "  border-radius: 7px;"
        "  padding: 0 8px;"
        "  color: #E2E2E8;"
        "  font-size: 12px;"
        "  font-weight: 600;"
        "}"
        "#SpeedBtn:hover {"
        "  background-color: rgba(255, 255, 255, 0.10);"
        "  color: #FFFFFF;"
        "}"
        "#SpeedBtn:pressed {"
        "  background-color: rgba(255, 255, 255, 0.16);"
        "}"
        "#SpeedBtn[active=\"true\"] {"
        "  background-color: rgba(96, 205, 255, 0.14);"
        "  color: #60CDFF;"
        "}"
        "#SpeedBtn[active=\"true\"]:hover {"
        "  background-color: rgba(96, 205, 255, 0.24);"
        "}"
        "QSlider, ClickableSlider {"
        "  background: transparent;"
        "}"
        "QSlider::groove:horizontal {"
        "  height: 4px;"
        "  background: rgba(255, 255, 255, 0.22);"
        "  border-radius: 2px;"
        "}"
        "QSlider::sub-page:horizontal {"
        "  background: #60CDFF;"
        "  border-radius: 2px;"
        "}"
        "QSlider::add-page:horizontal {"
        "  background: rgba(255, 255, 255, 0.22);"
        "  border-radius: 2px;"
        "}"
        "QSlider::handle:horizontal {"
        "  background: #FFFFFF;"
        "  width: 12px;"
        "  height: 12px;"
        "  margin: -4px 0;"
        "  border-radius: 6px;"
        "}"
        "QSlider::handle:horizontal:hover {"
        "  background: #78D5FF;"
        "  width: 14px;"
        "  height: 14px;"
        "  margin: -5px 0;"
        "  border-radius: 7px;"
        "}"
    );

    m_mainLayout = new QVBoxLayout(this);
    m_mainLayout->setContentsMargins(14 + kShadowPadH, 8 + kShadowPadTop, 14 + kShadowPadH, 10 + kShadowPadBottom);
    m_mainLayout->setSpacing(4);

    // 1. Seekbar
    m_seekBar = new ClickableSlider(Qt::Horizontal, this);
    m_seekBar->setAttribute(Qt::WA_TranslucentBackground, true);
    connect(m_seekBar, &ClickableSlider::seekRequested, this, &ControlBar::seekRequested);
    m_mainLayout->addWidget(m_seekBar);

    // 2. Control Row
    m_bottomLayout = new QHBoxLayout();
    m_bottomLayout->setContentsMargins(0, 0, 0, 0);
    m_bottomLayout->setSpacing(4);

    // Playback buttons group
    m_prevBtn = new QPushButton(this);
    m_prevBtn->setProperty("class", "CtrlBtn");
    m_prevBtn->setIcon(utils::IconHelper::prevIcon());
    m_prevBtn->setIconSize(QSize(16, 16));
    m_prevBtn->setFixedSize(30, 30);
    m_prevBtn->setToolTip("Previous Track (PageUp)");
    m_prevBtn->setFocusPolicy(Qt::NoFocus);
    connect(m_prevBtn, &QPushButton::clicked, this, &ControlBar::prevClicked);

    m_playBtn = new QPushButton(this);
    m_playBtn->setObjectName("PlayBtn");
    m_playBtn->setIcon(utils::IconHelper::playIcon());
    m_playBtn->setIconSize(QSize(18, 18));
    m_playBtn->setFixedSize(36, 36);
    m_playBtn->setToolTip("Play / Pause (Space)");
    m_playBtn->setFocusPolicy(Qt::NoFocus);
    connect(m_playBtn, &QPushButton::clicked, this, &ControlBar::playToggled);

    m_nextBtn = new QPushButton(this);
    m_nextBtn->setProperty("class", "CtrlBtn");
    m_nextBtn->setIcon(utils::IconHelper::nextIcon());
    m_nextBtn->setIconSize(QSize(16, 16));
    m_nextBtn->setFixedSize(30, 30);
    m_nextBtn->setToolTip("Next (N)");
    m_nextBtn->setFocusPolicy(Qt::NoFocus);
    connect(m_nextBtn, &QPushButton::clicked, this, &ControlBar::nextClicked);

    m_bottomLayout->addWidget(m_prevBtn);
    m_bottomLayout->addWidget(m_playBtn);
    m_bottomLayout->addWidget(m_nextBtn);

    m_transportAudioGap = createGapWidget(this, 6);
    m_bottomLayout->addWidget(m_transportAudioGap);

    // Volume group
    m_volumeBtn = new QPushButton(this);
    m_volumeBtn->setProperty("class", "CtrlBtn");
    m_volumeBtn->setIcon(utils::IconHelper::volumeHighIcon());
    m_volumeBtn->setIconSize(QSize(16, 16));
    m_volumeBtn->setFixedSize(30, 30);
    m_volumeBtn->setToolTip("Mute / Unmute (M)");
    m_volumeBtn->setFocusPolicy(Qt::NoFocus);
    connect(m_volumeBtn, &QPushButton::clicked, this, &ControlBar::muteToggled);

    m_volumeSlider = new QSlider(Qt::Horizontal, this);
    m_volumeSlider->setObjectName("VolumeSlider");
    m_volumeSlider->setAttribute(Qt::WA_TranslucentBackground, true);
    m_volumeSlider->setCursor(Qt::PointingHandCursor);
    m_volumeSlider->setRange(0, 100);
    m_volumeSlider->setValue(70);
    m_volumeSlider->setFixedSize(74, 24);
    m_volumeSlider->setToolTip("Volume (Up/Down)");
    m_volumeSlider->setFocusPolicy(Qt::NoFocus);
    connect(m_volumeSlider, &QSlider::valueChanged, this, &ControlBar::volumeChanged);

    m_audioTimeGap = createGapWidget(this, 6);

    // Time Label
    m_timeLabel = new QLabel("00:00 / 00:00", this);
    m_timeLabel->setObjectName("TimeLabel");
    m_timeLabel->setAlignment(Qt::AlignVCenter | Qt::AlignLeft);

    m_bottomLayout->addWidget(m_volumeBtn);
    m_bottomLayout->addWidget(m_volumeSlider);
    m_bottomLayout->addWidget(m_audioTimeGap);
    m_bottomLayout->addWidget(m_timeLabel);

    m_bottomLayout->addStretch(1);

    // Speed button
    m_speedBtn = new QPushButton("1.0x", this);
    m_speedBtn->setObjectName("SpeedBtn");
    m_speedBtn->setFixedHeight(30);
    m_speedBtn->setMinimumWidth(40);
    m_speedBtn->setToolTip("Playback Speed");
    m_speedBtn->setFocusPolicy(Qt::NoFocus);
    connect(m_speedBtn, &QPushButton::clicked, this, &ControlBar::showSpeedMenu);
    m_bottomLayout->addWidget(m_speedBtn);

    // Loop button
    m_loopBtn = new QPushButton(this);
    m_loopBtn->setProperty("class", "CtrlBtn");
    m_loopBtn->setIcon(utils::IconHelper::loopIcon());
    m_loopBtn->setIconSize(QSize(16, 16));
    m_loopBtn->setFixedSize(30, 30);
    m_loopBtn->setToolTip("Loop Mode: Off (L)");
    m_loopBtn->setFocusPolicy(Qt::NoFocus);
    connect(m_loopBtn, &QPushButton::clicked, this, &ControlBar::loopToggled);
    m_bottomLayout->addWidget(m_loopBtn);

    // Shuffle button
    m_shuffleBtn = new QPushButton(this);
    m_shuffleBtn->setProperty("class", "CtrlBtn");
    m_shuffleBtn->setIcon(utils::IconHelper::shuffleIcon());
    m_shuffleBtn->setIconSize(QSize(16, 16));
    m_shuffleBtn->setFixedSize(30, 30);
    m_shuffleBtn->setToolTip("Shuffle: Off (S)");
    m_shuffleBtn->setFocusPolicy(Qt::NoFocus);
    connect(m_shuffleBtn, &QPushButton::clicked, this, &ControlBar::shuffleToggled);
    m_bottomLayout->addWidget(m_shuffleBtn);

    m_rightGroupDivider = createDividerWidget(this);
    m_bottomLayout->addWidget(m_rightGroupDivider);

    // PiP Button
    m_pipBtn = new QPushButton(this);
    m_pipBtn->setProperty("class", "CtrlBtn");
    m_pipBtn->setIcon(utils::IconHelper::pipIcon());
    m_pipBtn->setIconSize(QSize(16, 16));
    m_pipBtn->setFixedSize(30, 30);
    m_pipBtn->setToolTip("Picture-in-Picture (P)");
    m_pipBtn->setFocusPolicy(Qt::NoFocus);
    connect(m_pipBtn, &QPushButton::clicked, this, &ControlBar::pipToggled);
    m_bottomLayout->addWidget(m_pipBtn);

    // Playlist button
    m_playlistBtn = new QPushButton(this);
    m_playlistBtn->setProperty("class", "CtrlBtn");
    m_playlistBtn->setIcon(utils::IconHelper::playlistIcon());
    m_playlistBtn->setIconSize(QSize(16, 16));
    m_playlistBtn->setFixedSize(30, 30);
    m_playlistBtn->setToolTip("Play Queue (Ctrl+Q)");
    m_playlistBtn->setFocusPolicy(Qt::NoFocus);
    connect(m_playlistBtn, &QPushButton::clicked, this, &ControlBar::playlistToggled);
    m_bottomLayout->addWidget(m_playlistBtn);

    // Fullscreen button
    m_fullscreenBtn = new QPushButton(this);
    m_fullscreenBtn->setProperty("class", "CtrlBtn");
    m_fullscreenBtn->setIcon(utils::IconHelper::fullscreenIcon());
    m_fullscreenBtn->setIconSize(QSize(16, 16));
    m_fullscreenBtn->setFixedSize(30, 30);
    m_fullscreenBtn->setToolTip("Fullscreen (F)");
    m_fullscreenBtn->setFocusPolicy(Qt::NoFocus);
    connect(m_fullscreenBtn, &QPushButton::clicked, this, &ControlBar::fullscreenToggled);
    m_bottomLayout->addWidget(m_fullscreenBtn);

    m_mainLayout->addLayout(m_bottomLayout);
}

void ControlBar::setButtonActive(QPushButton *button, bool active) {
    if (!button) return;
    if (button->property("active").toBool() == active) return;
    button->setProperty("active", active);
    button->style()->unpolish(button);
    button->style()->polish(button);
    button->update();
}

void ControlBar::setPlaybackState(QMediaPlayer::PlaybackState state) {
    if (state == QMediaPlayer::PlayingState) {
        m_playBtn->setIcon(utils::IconHelper::pauseIcon());
    } else {
        m_playBtn->setIcon(utils::IconHelper::playIcon());
    }
}

void ControlBar::updateTimeDisplay() {
    if (m_isPiP && width() < 360) {
        m_timeLabel->setText(utils::TimeFormatter::formatTime(m_currentPosition, m_currentDuration >= 3600000));
    } else {
        m_timeLabel->setText(utils::TimeFormatter::formatTimeWithTotal(m_currentPosition, m_currentDuration));
    }
    m_timeLabel->setToolTip(utils::TimeFormatter::formatTimeWithTotal(m_currentPosition, m_currentDuration));
}

void ControlBar::setPosition(qint64 positionMs) {
    m_currentPosition = positionMs;
    if (!m_seekBar->isSliderDown()) {
        m_seekBar->setValue(positionMs);
    }
    updateTimeDisplay();
}

void ControlBar::setDuration(qint64 durationMs) {
    m_currentDuration = durationMs;
    m_seekBar->setRange(0, durationMs);
    updateTimeDisplay();
}

void ControlBar::setVolume(int volumePercent) {
    m_volume = volumePercent;
    if (m_volumeSlider->value() != volumePercent) {
        m_volumeSlider->blockSignals(true);
        m_volumeSlider->setValue(volumePercent);
        m_volumeSlider->blockSignals(false);
    }
    updateVolumeIcon();
}

void ControlBar::setMuted(bool isMuted) {
    m_isMuted = isMuted;
    updateVolumeIcon();
}

void ControlBar::updateVolumeIcon() {
    if (m_isMuted || m_volume == 0) {
        m_volumeBtn->setIcon(utils::IconHelper::volumeMutedIcon());
        m_volumeBtn->setToolTip("Unmute (M)");
    } else if (m_volume < 33) {
        m_volumeBtn->setIcon(utils::IconHelper::volumeLowIcon());
        m_volumeBtn->setToolTip("Mute (M)");
    } else if (m_volume < 66) {
        m_volumeBtn->setIcon(utils::IconHelper::volumeMedIcon());
        m_volumeBtn->setToolTip("Mute (M)");
    } else {
        m_volumeBtn->setIcon(utils::IconHelper::volumeHighIcon());
        m_volumeBtn->setToolTip("Mute (M)");
    }
}

void ControlBar::setPlaybackRate(qreal rate) {
    m_playbackRate = rate;
    m_speedBtn->setText(QString("%1x").arg(rate, 0, 'f', (rate == static_cast<int>(rate)) ? 1 : 2));
    setButtonActive(m_speedBtn, !qFuzzyCompare(rate, 1.0));
}

void ControlBar::setLoopMode(core::LoopMode mode) {
    switch (mode) {
    case core::LoopMode::None:
        m_loopBtn->setIcon(utils::IconHelper::loopIcon());
        setButtonActive(m_loopBtn, false);
        m_loopBtn->setToolTip("Loop: Off (L)");
        break;
    case core::LoopMode::All:
        m_loopBtn->setIcon(utils::IconHelper::getIcon(":/resources/icons/loop.svg", kAccentColor));
        setButtonActive(m_loopBtn, true);
        m_loopBtn->setToolTip("Loop: All (L)");
        break;
    case core::LoopMode::One:
        m_loopBtn->setIcon(utils::IconHelper::getIcon(":/resources/icons/loop_one.svg", kAccentColor));
        setButtonActive(m_loopBtn, true);
        m_loopBtn->setToolTip("Loop: Current (L)");
        break;
    }
}

void ControlBar::setShuffle(bool isShuffle) {
    if (isShuffle) {
        m_shuffleBtn->setIcon(utils::IconHelper::getIcon(":/resources/icons/shuffle.svg", kAccentColor));
        setButtonActive(m_shuffleBtn, true);
        m_shuffleBtn->setToolTip("Shuffle: On (S)");
    } else {
        m_shuffleBtn->setIcon(utils::IconHelper::shuffleIcon());
        setButtonActive(m_shuffleBtn, false);
        m_shuffleBtn->setToolTip("Shuffle: Off (S)");
    }
}

void ControlBar::setPlaylistOpen(bool isOpen) {
    m_isPlaylistOpen = isOpen;
    if (isOpen) {
        m_playlistBtn->setIcon(utils::IconHelper::getIcon(":/resources/icons/playlist.svg", kAccentColor));
        setButtonActive(m_playlistBtn, true);
    } else {
        m_playlistBtn->setIcon(utils::IconHelper::playlistIcon());
        setButtonActive(m_playlistBtn, false);
    }
}

void ControlBar::setFullscreen(bool isFullscreen) {
    m_isFullscreen = isFullscreen;
    if (m_isFullscreen) {
        m_fullscreenBtn->setIcon(utils::IconHelper::fullscreenExitIcon());
        m_fullscreenBtn->setToolTip("Exit Fullscreen (Esc or F)");
    } else {
        m_fullscreenBtn->setIcon(utils::IconHelper::fullscreenIcon());
        m_fullscreenBtn->setToolTip("Fullscreen (F)");
    }
}

void ControlBar::showSpeedMenu() {
    auto *menu = new QMenu(this);
    menu->setAttribute(Qt::WA_DeleteOnClose);
    menu->setStyleSheet(utils::StyleManager::getMenuDarkStyleSheet());

    const QList<qreal> speeds = {0.5, 0.75, 1.0, 1.25, 1.5, 2.0};
    for (qreal speed : speeds) {
        QString text = qFuzzyCompare(speed, 1.0) ? "1.0x (Normal)" : QString("%1x").arg(speed);
        QAction *action = menu->addAction(text);
        action->setCheckable(true);
        if (qFuzzyCompare(m_playbackRate, speed)) {
            action->setChecked(true);
        }
        connect(action, &QAction::triggered, this, [this, speed]() {
            emit speedChanged(speed);
        });
    }

    menu->exec(m_speedBtn->mapToGlobal(QPoint(0, -menu->sizeHint().height())));
}

void ControlBar::setPiPMode(bool isPiP) {
    m_isPiP = isPiP;
    m_leftPressed = false;
    m_isDragging = false;
    unsetCursor();

    m_playBtn->setProperty("pip", isPiP);
    m_playBtn->style()->unpolish(m_playBtn);
    m_playBtn->style()->polish(m_playBtn);

    if (isPiP) {
        m_pipBtn->setIcon(utils::IconHelper::getIcon(":/resources/icons/pip.svg", kAccentColor));
        setButtonActive(m_pipBtn, true);
        m_pipBtn->setToolTip("Exit Picture-in-Picture (P)");

        m_prevBtn->setFixedSize(28, 28);
        m_prevBtn->setIconSize(QSize(14, 14));
        m_playBtn->setFixedSize(32, 32);
        m_playBtn->setIconSize(QSize(16, 16));
        m_nextBtn->setFixedSize(28, 28);
        m_nextBtn->setIconSize(QSize(14, 14));
        m_volumeBtn->setFixedSize(28, 28);
        m_volumeBtn->setIconSize(QSize(14, 14));
        m_pipBtn->setFixedSize(28, 28);
        m_pipBtn->setIconSize(QSize(14, 14));
        m_fullscreenBtn->setFixedSize(28, 28);
        m_fullscreenBtn->setIconSize(QSize(14, 14));

        if (m_transportAudioGap) m_transportAudioGap->setFixedWidth(2);
        if (m_audioTimeGap) m_audioTimeGap->setFixedWidth(2);

        if (m_mainLayout) {
            m_mainLayout->setContentsMargins(10 + kShadowPadH, 6 + kShadowPadTop, 10 + kShadowPadH, 8 + kShadowPadBottom);
        }
        if (m_bottomLayout) {
            m_bottomLayout->setSpacing(3);
        }
        m_timeLabel->setStyleSheet("#TimeLabel { font-size: 11px; color: #D4D4DA; background: transparent; }");
    } else {
        m_pipBtn->setIcon(utils::IconHelper::pipIcon());
        setButtonActive(m_pipBtn, false);
        m_pipBtn->setToolTip("Picture-in-Picture (P)");

        m_prevBtn->setFixedSize(30, 30);
        m_prevBtn->setIconSize(QSize(16, 16));
        m_playBtn->setFixedSize(36, 36);
        m_playBtn->setIconSize(QSize(18, 18));
        m_nextBtn->setFixedSize(30, 30);
        m_nextBtn->setIconSize(QSize(16, 16));
        m_volumeBtn->setFixedSize(30, 30);
        m_volumeBtn->setIconSize(QSize(16, 16));
        m_pipBtn->setFixedSize(30, 30);
        m_pipBtn->setIconSize(QSize(16, 16));
        m_fullscreenBtn->setFixedSize(30, 30);
        m_fullscreenBtn->setIconSize(QSize(16, 16));

        if (m_transportAudioGap) m_transportAudioGap->setFixedWidth(6);
        if (m_audioTimeGap) m_audioTimeGap->setFixedWidth(6);

        if (m_mainLayout) {
            m_mainLayout->setContentsMargins(14 + kShadowPadH, 8 + kShadowPadTop, 14 + kShadowPadH, 10 + kShadowPadBottom);
        }
        if (m_bottomLayout) {
            m_bottomLayout->setSpacing(4);
        }
        m_timeLabel->setStyleSheet("#TimeLabel { font-size: 12px; color: #D4D4DA; background: transparent; }");
    }

    updateResponsiveVisibility();
    updateTimeDisplay();
}

void ControlBar::updateResponsiveVisibility() {
    if (m_isPiP) {
        m_speedBtn->setVisible(false);
        m_loopBtn->setVisible(false);
        m_shuffleBtn->setVisible(false);
        m_playlistBtn->setVisible(false);
        m_volumeSlider->setVisible(false);
        if (m_rightGroupDivider) m_rightGroupDivider->setVisible(false);
        return;
    }

    const int w = width();
    const bool showVolumeSlider = (w <= 0 || w >= 565);
    const bool showModifiers = (w <= 0 || w >= 475);

    m_volumeSlider->setVisible(showVolumeSlider);
    m_speedBtn->setVisible(showModifiers);
    m_loopBtn->setVisible(showModifiers);
    m_shuffleBtn->setVisible(showModifiers);
    if (m_rightGroupDivider) {
        m_rightGroupDivider->setVisible(showModifiers);
    }
    m_playlistBtn->setVisible(true);
}

void ControlBar::resizeEvent(QResizeEvent *event) {
    QWidget::resizeEvent(event);
    updateResponsiveVisibility();
    if (m_isPiP) {
        updateTimeDisplay();
    }
}

void ControlBar::enterEvent(QEnterEvent *event) {
    emit mouseHoverStateChanged(true);
    QWidget::enterEvent(event);
}

void ControlBar::leaveEvent(QEvent *event) {
    emit mouseHoverStateChanged(false);
    QWidget::leaveEvent(event);
}

void ControlBar::mousePressEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton && m_isPiP) {
        m_leftPressed = true;
        m_isDragging = false;
        m_dragStartGlobalPos = event->globalPosition().toPoint();
        m_dragStartWindowPos = window()->pos();
        event->accept();
        return;
    }
    QWidget::mousePressEvent(event);
}

void ControlBar::mouseMoveEvent(QMouseEvent *event) {
    emit mouseHoverStateChanged(true);
    if (m_leftPressed && m_isPiP && (event->buttons() & Qt::LeftButton)) {
        if (window() && window()->windowHandle()) {
            if (window()->windowHandle()->startSystemMove()) {
                m_leftPressed = false;
                m_isDragging = false;
                unsetCursor();
                event->accept();
                return;
            }
        }
        QPoint delta = event->globalPosition().toPoint() - m_dragStartGlobalPos;
        if (!m_isDragging && delta.manhattanLength() >= 4) {
            m_isDragging = true;
            setCursor(Qt::ClosedHandCursor);
        }
        if (m_isDragging) {
            window()->move(m_dragStartWindowPos + delta);
            event->accept();
            return;
        }
    }
    QWidget::mouseMoveEvent(event);
}

void ControlBar::paintEvent(QPaintEvent *event) {
    Q_UNUSED(event);
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);

    const QRectF cardRect(
        kShadowPadH + 0.5,
        kShadowPadTop + 0.5,
        width() - (kShadowPadH * 2) - 1.0,
        height() - (kShadowPadTop + kShadowPadBottom) - 1.0
    );
    const qreal radius = m_isPiP ? 10.0 : 12.0;

    // Soft multi-layer outer shadow (no QGraphicsDropShadowEffect conflict)
    p.setPen(Qt::NoPen);
    for (int i = 3; i >= 1; --i) {
        const qreal spread = i * 1.1;
        const qreal yOffset = i * 0.9;
        const int alpha = (4 - i) * 18;
        p.setBrush(QColor(0, 0, 0, alpha));
        p.drawRoundedRect(
            cardRect.adjusted(-spread, -spread + yOffset, spread, spread + yOffset),
            radius + spread,
            radius + spread
        );
    }

    // Crisp translucent glass surface
    p.setBrush(QColor(26, 26, 32, 238));
    p.setPen(QPen(QColor(255, 255, 255, 34), 1.0));
    p.drawRoundedRect(cardRect, radius, radius);

    // Subtle inner top highlight for Fluent depth
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(QColor(255, 255, 255, 12), 1.0));
    p.drawRoundedRect(cardRect.adjusted(1.0, 1.0, -1.0, -1.0), radius - 1.0, radius - 1.0);
}

void ControlBar::mouseReleaseEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton && m_leftPressed) {
        m_leftPressed = false;
        if (m_isDragging) {
            m_isDragging = false;
            unsetCursor();
            event->accept();
            return;
        }
        unsetCursor();
    }
    QWidget::mouseReleaseEvent(event);
}

} // namespace ui
