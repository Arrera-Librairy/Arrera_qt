#include "achatpreview.h"

#include "arrera_qt/arrera_theme.h"

#include <QPainter>
#include <QPainterPath>

#include <algorithm>

AChatView::AChatView(QWidget *parent)
    : QWidget(parent)
{
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
}

QSize AChatView::sizeHint() const
{
    return {360, 280};
}

void AChatView::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);

    struct Message { QString text; bool fromUser; };
    const Message messages[] = {
        {tr("Bonjour, que puis-je faire ?"), false},
        {tr("Ouvre mon agenda"), true},
        {tr("Votre agenda est ouvert."), false},
    };

    const ArreraThemeTokens tokens = Arrera_Theme::currentTokens();
    const int bubbleHeight = fontMetrics().height() + 22;
    QColor userColor = palette().color(QPalette::Highlight);
    userColor.setAlpha(56);

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    // Contour de la zone, invisible dans le programme.
    painter.setPen(QPen(tokens.outline, 1, Qt::DashLine));
    painter.setBrush(Qt::NoBrush);
    painter.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), 8, 8);

    int y = height() - 10 - 3 * bubbleHeight - 2 * 10;
    for (const Message &message : messages) {
        const int available = std::max(0, width() - 20);
        const int bubbleWidth =
            std::min(available, fontMetrics().horizontalAdvance(message.text) + 29);
        const int x = message.fromUser ? width() - 10 - bubbleWidth : 10;
        const QRectF bubble(x + 0.5, y + 0.5, bubbleWidth - 1, bubbleHeight - 1);
        painter.setPen(message.fromUser ? QPen(Qt::NoPen) : QPen(tokens.outlineVariant, 1));
        painter.setBrush(message.fromUser ? userColor : tokens.surfaceElevated);
        painter.drawRoundedRect(bubble, tokens.radiusLarge, tokens.radiusLarge);

        painter.setPen(palette().color(QPalette::Text));
        painter.drawText(bubble.adjusted(14, 0, -14, 0), Qt::AlignVCenter | Qt::AlignLeft,
                         message.text);
        y += bubbleHeight + 10;
    }
}

AChatInput::AChatInput(QWidget *parent)
    : QWidget(parent)
{
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

QString AChatInput::placeholderText() const
{
    return _placeholderText;
}

void AChatInput::setPlaceholderText(const QString &text)
{
    _placeholderText = text;
    update();
}

int AChatInput::maximumVisibleLines() const
{
    return _maximumVisibleLines;
}

void AChatInput::setMaximumVisibleLines(int lines)
{
    _maximumVisibleLines = std::max(1, lines);
}

QSize AChatInput::sizeHint() const
{
    return {360, 44};
}

void AChatInput::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);

    const ArreraThemeTokens tokens = Arrera_Theme::currentTokens();
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    painter.setPen(QPen(tokens.outline, 1));
    painter.setBrush(tokens.surfaceContainer);
    painter.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5),
                            tokens.radiusLarge, tokens.radiusLarge);

    painter.setPen(palette().color(QPalette::PlaceholderText));
    painter.drawText(rect().adjusted(14, 0, -48, 0), Qt::AlignVCenter | Qt::AlignLeft,
                     _placeholderText);

    const QPointF center(width() - 22.0, height() - 22.0);
    painter.setPen(Qt::NoPen);
    painter.setBrush(palette().color(QPalette::Highlight));
    painter.drawEllipse(center, 16, 16);

    QPainterPath arrow;
    arrow.moveTo(center + QPointF(0, 6));
    arrow.lineTo(center + QPointF(0, -6));
    arrow.moveTo(center + QPointF(-5, -1));
    arrow.lineTo(center + QPointF(0, -6));
    arrow.lineTo(center + QPointF(5, -1));
    painter.setPen(QPen(palette().color(QPalette::HighlightedText), 2, Qt::SolidLine,
                        Qt::RoundCap, Qt::RoundJoin));
    painter.setBrush(Qt::NoBrush);
    painter.drawPath(arrow);
}
