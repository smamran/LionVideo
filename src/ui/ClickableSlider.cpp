#include "ClickableSlider.h"
#include "../utils/TimeFormatter.h"
#include <QPainter>
#include <QPainterPath>
#include <algorithm>

namespace ui {

namespace {
constexpr int kTrackInset = 6;
} // namespace

ClickableSlider::ClickableSlider(Qt::Orientation orientation, QWidget *parent)
    : QSlider(orientation, parent) {
    setAttribute(Qt::WA_TranslucentBackground, true);
    setAttribute(Qt::WA_NoSystemBackground, true);
    setStyleSheet("background: transparent;");
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::NoFocus);
    setMouseTracking(true);
    setFixedHeight(18);

    // Create preview bubble (re-parented to host viewport/window when shown so it isn't clipped)
    m_previewBubble = new QLabel(this);
    m_previewBubble->setAttribute(Qt::WA_TransparentForMouseEvents);
    m_previewBubble->setStyleSheet(
        "QLabel {"
        "  background-color: rgba(26, 26, 32, 0.96);"
        "  color: #FFFFFF;"
        "  font-size: 11px;"
        "  font-weight: 600;"
        "  border: 1px solid rgba(255, 255, 255, 0.16);"
        "  border-radius: 5px;"
        "  padding: 3px 7px;"
        "}"
    );
    m_previewBubble->setAlignment(Qt::AlignCenter);
    m_previewBubble->hide();
}

QWidget *ClickableSlider::previewHostWidget() const {
    if (parentWidget() && parentWidget()->parentWidget()) {
        return parentWidget()->parentWidget();
    }
    if (window()) {
        return window();
    }
    return const_cast<ClickableSlider*>(this);
}

int ClickableSlider::valueFromPosition(int mouseX) const {
    const int usableW = width() - (kTrackInset * 2);
    if (usableW <= 0) return minimum();
    const double ratio = std::clamp(static_cast<double>(mouseX - kTrackInset) / static_cast<double>(usableW), 0.0, 1.0);
    return minimum() + static_cast<int>(ratio * (maximum() - minimum()));
}

void ClickableSlider::updatePreviewBubble(int mouseX) {
    if (maximum() <= minimum()) {
        hidePreviewBubble();
        return;
    }

    QWidget *host = previewHostWidget();
    if (m_previewBubble->parentWidget() != host) {
        m_previewBubble->setParent(host);
    }

    qint64 previewMs = valueFromPosition(mouseX);
    bool forceHours = maximum() >= 3600000;
    m_previewBubble->setText(utils::TimeFormatter::formatTime(previewMs, forceHours));
    m_previewBubble->adjustSize();

    const int bubbleW = m_previewBubble->width();
    const int bubbleH = m_previewBubble->height();
    const int clampedLocalX = std::clamp(mouseX, kTrackInset, std::max(kTrackInset, width() - kTrackInset));
    const QPoint anchorInHost = mapTo(host, QPoint(clampedLocalX, 0));
    const int posX = std::clamp(anchorInHost.x() - bubbleW / 2, 6, std::max(6, host->width() - bubbleW - 6));
    const int posY = std::max(6, anchorInHost.y() - bubbleH - 8);

    m_previewBubble->move(posX, posY);
    m_previewBubble->show();
    m_previewBubble->raise();
}

void ClickableSlider::hidePreviewBubble() {
    if (m_previewBubble && !m_isDragging) {
        m_previewBubble->hide();
    }
}

void ClickableSlider::mousePressEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton) {
        m_isDragging = true;
        int val = valueFromPosition(event->position().toPoint().x());
        setValue(val);
        emit sliderMoved(val);
        emit seekRequested(val);
        updatePreviewBubble(event->position().toPoint().x());
        update();
        event->accept();
        return;
    }
    QSlider::mousePressEvent(event);
}

void ClickableSlider::mouseMoveEvent(QMouseEvent *event) {
    m_hoverX = event->position().toPoint().x();
    updatePreviewBubble(m_hoverX);

    if (m_isDragging && (event->buttons() & Qt::LeftButton)) {
        int val = valueFromPosition(m_hoverX);
        setValue(val);
        emit sliderMoved(val);
        emit seekRequested(val);
    }
    update();
    QSlider::mouseMoveEvent(event);
}

void ClickableSlider::mouseReleaseEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton) {
        m_isDragging = false;
        if (!rect().contains(event->position().toPoint())) {
            hidePreviewBubble();
        }
        update();
        event->accept();
        return;
    }
    QSlider::mouseReleaseEvent(event);
}

void ClickableSlider::enterEvent(QEnterEvent *event) {
    m_isHovered = true;
    m_hoverX = event->position().toPoint().x();
    updatePreviewBubble(m_hoverX);
    update();
    QSlider::enterEvent(event);
}

void ClickableSlider::leaveEvent(QEvent *event) {
    m_isHovered = false;
    m_hoverX = -1;
    hidePreviewBubble();
    update();
    QSlider::leaveEvent(event);
}

void ClickableSlider::hideEvent(QHideEvent *event) {
    m_isHovered = false;
    m_isDragging = false;
    m_hoverX = -1;
    if (m_previewBubble) {
        m_previewBubble->hide();
    }
    QSlider::hideEvent(event);
}

void ClickableSlider::wheelEvent(QWheelEvent *event) {
    event->ignore();
}

void ClickableSlider::paintEvent(QPaintEvent *) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    const int w = width();
    const int h = height();
    const int trackLeft = kTrackInset;
    const int trackW = std::max(1, w - kTrackInset * 2);
    const int trackHeight = (m_isHovered || m_isDragging) ? 5 : 3;
    const qreal trackY = (h - trackHeight) / 2.0;

    // Background track
    QPainterPath bgPath;
    bgPath.addRoundedRect(trackLeft, trackY, trackW, trackHeight, trackHeight / 2.0, trackHeight / 2.0);
    painter.fillPath(bgPath, QColor(255, 255, 255, 52));

    // Hover ghost track indicator
    if (m_isHovered && m_hoverX > trackLeft && maximum() > minimum()) {
        const int hoverWidth = std::clamp(m_hoverX - trackLeft, 0, trackW);
        if (hoverWidth > 0) {
            QPainterPath hoverPath;
            hoverPath.addRoundedRect(trackLeft, trackY, hoverWidth, trackHeight, trackHeight / 2.0, trackHeight / 2.0);
            painter.fillPath(hoverPath, QColor(255, 255, 255, 65));
        }
    }

    // Active progress track
    double progressRatio = 0.0;
    if (maximum() > minimum()) {
        progressRatio = static_cast<double>(value() - minimum()) / static_cast<double>(maximum() - minimum());
    }
    progressRatio = std::clamp(progressRatio, 0.0, 1.0);
    const int progressW = static_cast<int>(progressRatio * trackW);

    if (progressW > 0) {
        QPainterPath progressPath;
        progressPath.addRoundedRect(trackLeft, trackY, progressW, trackHeight, trackHeight / 2.0, trackHeight / 2.0);
        painter.fillPath(progressPath, QColor("#60CDFF"));
    }

    // Thumb handle (expand on hover)
    if (m_isHovered || m_isDragging) {
        const int thumbRadius = 6;
        const int thumbX = std::clamp(trackLeft + progressW, trackLeft, trackLeft + trackW);
        const int thumbY = h / 2;

        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor(0, 0, 0, 90));
        painter.drawEllipse(QPoint(thumbX, thumbY), thumbRadius + 1, thumbRadius + 1);

        painter.setBrush(QColor("#FFFFFF"));
        painter.drawEllipse(QPoint(thumbX, thumbY), thumbRadius, thumbRadius);
    }
}

} // namespace ui
