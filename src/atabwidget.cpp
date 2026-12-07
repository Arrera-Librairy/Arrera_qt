#include "arrera_qt/atabwidget.h"
#include "arrera_qt/arrera_theme.h"

#include <QFontMetrics>
#include <QMouseEvent>
#include <QResizeEvent>

namespace {
constexpr int kBarHeight = 42;
constexpr int kBarGap = 8;

QColor blendColors(const QColor &base, const QColor &overlay, qreal ratio)
{
    const qreal clamped = qBound(0.0, ratio, 1.0);
    const qreal inv = 1.0 - clamped;
    return QColor::fromRgbF(
        base.redF() * inv + overlay.redF() * clamped,
        base.greenF() * inv + overlay.greenF() * clamped,
        base.blueF() * inv + overlay.blueF() * clamped,
        base.alphaF() * inv + overlay.alphaF() * clamped
    );
}

QColor withAlpha(QColor col, int alpha)
{
    col.setAlpha(qBound(0, alpha, 255));
    return col;
}
} // namespace

ATabBar::ATabBar(QWidget *parent)
    : QTabBar(parent)
    , _tabStyle(TabStyle::Pill)
    , _hoveredIndex(-1)
    , _indicatorX(0.0)
    , _indicatorW(0.0)
    , _startX(0.0)
    , _startW(0.0)
    , _targetX(0.0)
    , _targetW(0.0)
    , _anim(nullptr)
{
    setDrawBase(false);
    setExpanding(false);
    setUsesScrollButtons(true);
    setMouseTracking(true);
    setCursor(Qt::PointingHandCursor);
    setIconSize(QSize(16, 16));

    _anim = new QVariantAnimation(this);
    _anim->setDuration(Arrera_Theme::currentTokens().animationDuration);
    _anim->setEasingCurve(QEasingCurve::OutCubic);
    connect(_anim, &QVariantAnimation::valueChanged, this, [this](const QVariant &v) {
        const qreal t = v.toReal();
        _indicatorX = _startX + (_targetX - _startX) * t;
        _indicatorW = _startW + (_targetW - _startW) * t;
        update();
    });

    connect(this, &QTabBar::currentChanged, this, [this](int index) {
        animateIndicatorTo(index);
    });
}

ATabBar::TabStyle ATabBar::tabStyle() const
{
    return _tabStyle;
}

void ATabBar::setTabStyle(TabStyle style)
{
    if (_tabStyle == style) {
        return;
    }
    _tabStyle = style;
    updateGeometry();
    updateIndicatorImmediate();
    update();
}

QSize ATabBar::sizeHint() const
{
    const QSize base = QTabBar::sizeHint();
    return QSize(base.width(), kBarHeight + kBarGap);
}

QSize ATabBar::tabSizeHint(int index) const
{
    QFont f = font();
    f.setWeight(QFont::Medium);
    const QFontMetrics fm(f);

    const QString label = tabText(index);
    const bool hasIcon = !tabIcon(index).isNull();
    const bool hasText = !label.isEmpty();

    int w = 32;
    if (hasIcon) {
        w += iconSize().width();
    }
    if (hasIcon && hasText) {
        w += 8;
    }
    if (hasText) {
        w += fm.horizontalAdvance(label);
    }
    if (tabsClosable()) {
        w += 22;
    }

    return QSize(qMax(72, w), kBarHeight + kBarGap);
}

QSize ATabBar::minimumTabSizeHint(int index) const
{
    return tabSizeHint(index);
}

QRectF ATabBar::barFrameRect() const
{
    if (count() <= 0) {
        return QRectF();
    }

    const qreal topOffset = (shape() == QTabBar::RoundedSouth || shape() == QTabBar::TriangularSouth)
                                ? kBarGap
                                : 0.0;
    const QRect firstR = tabRect(0);
    const QRect lastR = tabRect(count() - 1);
    const qreal left = qMin(firstR.left(), lastR.left());
    const qreal right = qMax(firstR.right(), lastR.right()) + 1.0;
    return QRectF(left, topOffset, qMax<qreal>(0.0, right - left), kBarHeight);
}

void ATabBar::updateIndicatorImmediate()
{
    const int idx = currentIndex();
    if (idx < 0 || idx >= count()) {
        _indicatorX = 0.0;
        _indicatorW = 0.0;
        return;
    }
    const QRect r = tabRect(idx);
    _indicatorX = r.x();
    _indicatorW = r.width();
}

void ATabBar::animateIndicatorTo(int index)
{
    if (index < 0 || index >= count()) {
        _indicatorX = 0.0;
        _indicatorW = 0.0;
        update();
        return;
    }

    const QRect target = tabRect(index);
    if (!isVisible() || _indicatorW <= 0.0) {
        _indicatorX = target.x();
        _indicatorW = target.width();
        update();
        return;
    }

    _anim->stop();
    _startX = _indicatorX;
    _startW = _indicatorW;
    _targetX = target.x();
    _targetW = target.width();
    _anim->setStartValue(0.0);
    _anim->setEndValue(1.0);
    _anim->start();
}

void ATabBar::mouseMoveEvent(QMouseEvent *event)
{
    const int idx = tabAt(event->pos());
    if (idx != _hoveredIndex) {
        _hoveredIndex = idx;
        update();
    }
    QTabBar::mouseMoveEvent(event);
}

void ATabBar::leaveEvent(QEvent *event)
{
    _hoveredIndex = -1;
    update();
    QTabBar::leaveEvent(event);
}

void ATabBar::resizeEvent(QResizeEvent *event)
{
    QTabBar::resizeEvent(event);
    if (_anim && _anim->state() != QAbstractAnimation::Running) {
        updateIndicatorImmediate();
    }
}

void ATabBar::tabInserted(int index)
{
    QTabBar::tabInserted(index);
    updateIndicatorImmediate();
}

void ATabBar::tabRemoved(int index)
{
    QTabBar::tabRemoved(index);
    updateIndicatorImmediate();
}

void ATabBar::tabLayoutChange()
{
    QTabBar::tabLayoutChange();
    if (_anim && _anim->state() != QAbstractAnimation::Running) {
        updateIndicatorImmediate();
    }
}

void ATabBar::changeEvent(QEvent *event)
{
    QTabBar::changeEvent(event);
    if (event->type() == QEvent::PaletteChange) {
        if (_anim) {
            _anim->setDuration(Arrera_Theme::currentTokens().animationDuration);
        }
        update();
    } else if (event->type() == QEvent::EnabledChange) {
        setCursor(isEnabled() ? Qt::PointingHandCursor : Qt::ArrowCursor);
        update();
    }
}

void ATabBar::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    if (count() <= 0) {
        return;
    }

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    const ArreraThemeTokens tokens = Arrera_Theme::currentTokens();
    const QColor windowText = palette().color(QPalette::WindowText);
    const QColor highlight = palette().color(QPalette::Highlight);
    const QColor highlightedText = palette().color(QPalette::HighlightedText);

    const bool isSouth = (shape() == QTabBar::RoundedSouth || shape() == QTabBar::TriangularSouth);
    const qreal topOffset = isSouth ? kBarGap : 0.0;
    const QRectF barRect = barFrameRect();

    if (_tabStyle == TabStyle::Pill) {
        const qreal barRadius = kBarHeight / 2.0;
        const QRectF bgRect = barRect.adjusted(0.5, 0.5, -0.5, -0.5);
        painter.setBrush(isEnabled() ? tokens.surfaceContainer : withAlpha(windowText, 20));
        painter.setPen(QPen(tokens.outlineVariant, 1.0));
        painter.drawRoundedRect(bgRect, barRadius, barRadius);

        // Survol sur onglet inactif
        if (_hoveredIndex >= 0 && _hoveredIndex != currentIndex()
            && isTabEnabled(_hoveredIndex) && isEnabled()) {
            const QRect tr = tabRect(_hoveredIndex);
            const QRectF hoverRect(tr.x() + 3.0, topOffset + 3.0, tr.width() - 6.0, kBarHeight - 6.0);
            painter.setPen(Qt::NoPen);
            painter.setBrush(withAlpha(windowText, 18));
            painter.drawRoundedRect(hoverRect, hoverRect.height() / 2.0, hoverRect.height() / 2.0);
        }

        // Pilule active coulissante
        if (currentIndex() >= 0 && _indicatorW > 0.0) {
            const QRectF indRect(_indicatorX + 3.0, topOffset + 3.0,
                                 qMax<qreal>(0.0, _indicatorW - 6.0), kBarHeight - 6.0);
            painter.setPen(Qt::NoPen);
            painter.setBrush(isEnabled() ? highlight : withAlpha(windowText, 65));
            painter.drawRoundedRect(indRect, indRect.height() / 2.0, indRect.height() / 2.0);
        }
    } else {
        // Style Underline (Material 3 Primary Tabs)
        const qreal lineY = isSouth ? topOffset + 0.5 : (topOffset + kBarHeight - 0.5);
        painter.setPen(QPen(tokens.outlineVariant, 1.0));
        painter.drawLine(QPointF(0.0, lineY), QPointF(width(), lineY));

        if (_hoveredIndex >= 0 && _hoveredIndex != currentIndex()
            && isTabEnabled(_hoveredIndex) && isEnabled()) {
            const QRect tr = tabRect(_hoveredIndex);
            const QRectF hoverRect(tr.x() + 4.0, topOffset + 4.0, tr.width() - 8.0, kBarHeight - 10.0);
            painter.setPen(Qt::NoPen);
            painter.setBrush(withAlpha(windowText, 16));
            painter.drawRoundedRect(hoverRect, tokens.radiusSmall, tokens.radiusSmall);
        }

        if (currentIndex() >= 0 && _indicatorW > 0.0) {
            const qreal indW = qMax<qreal>(16.0, _indicatorW - 24.0);
            const qreal indX = _indicatorX + (_indicatorW - indW) / 2.0;
            const qreal indY = isSouth ? topOffset : (topOffset + kBarHeight - 3.0);
            const QRectF indRect(indX, indY, indW, 3.0);
            painter.setPen(Qt::NoPen);
            painter.setBrush(isEnabled() ? highlight : withAlpha(windowText, 75));
            painter.drawRoundedRect(indRect, 1.5, 1.5);
        }
    }

    // Icônes et textes des onglets
    QFont f = font();
    const int activeIdx = currentIndex();

    for (int i = 0; i < count(); ++i) {
        const QRect rawR = tabRect(i);
        const QRectF r(rawR.x(), topOffset, rawR.width(), kBarHeight);
        const bool isActive = (i == activeIdx);
        const bool tabEnabled = isEnabled() && isTabEnabled(i);

        QColor textCol;
        if (!tabEnabled) {
            textCol = withAlpha(windowText, 97);
        } else if (_tabStyle == TabStyle::Pill) {
            textCol = isActive ? highlightedText : withAlpha(windowText, 210);
        } else {
            textCol = isActive ? highlight : withAlpha(windowText, 180);
        }

        f.setWeight(isActive ? QFont::DemiBold : QFont::Medium);
        painter.setFont(f);
        painter.setPen(textCol);

        const QFontMetrics fm(f);
        const QIcon icon = tabIcon(i);
        const QString text = tabText(i);
        const int iSize = iconSize().width();
        const int spacing = (!icon.isNull() && !text.isEmpty()) ? 8 : 0;
        const int textW = text.isEmpty() ? 0 : fm.horizontalAdvance(text);
        const int closeReserve = tabsClosable() ? 18 : 0;
        const int totalW = (!icon.isNull() ? iSize : 0) + spacing + textW;

        qreal x = r.center().x() - (totalW + closeReserve) / 2.0;
        if (!icon.isNull()) {
            const QIcon::Mode mode = tabEnabled ? QIcon::Normal : QIcon::Disabled;
            icon.paint(&painter, static_cast<int>(x),
                       static_cast<int>(r.center().y() - iconSize().height() / 2.0),
                       iSize, iconSize().height(), Qt::AlignCenter, mode);
            x += iSize + spacing;
        }
        if (!text.isEmpty()) {
            const QRectF textR(x, r.top(), textW + 4, r.height());
            painter.drawText(textR, Qt::AlignVCenter | Qt::AlignLeft, text);
        }
    }
}

// ============================================================================
// ATabWidget
// ============================================================================

ATabWidget::ATabWidget(QWidget *parent)
    : QTabWidget(parent)
    , _tabBar(new ATabBar(this))
    , _tabStyle(TabStyle::Pill)
    , _cardPane(true)
    , _hasCustomRadius(false)
    , _cornerRadius(16)
{
    setTabBar(_tabBar);
    setDocumentMode(false);
    updateThemeTokens();
}

ATabWidget::TabStyle ATabWidget::tabStyle() const
{
    return _tabStyle;
}

void ATabWidget::setTabStyle(TabStyle style)
{
    if (_tabStyle == style) {
        return;
    }
    _tabStyle = style;
    _tabBar->setTabStyle(style == TabStyle::Pill ? ATabBar::TabStyle::Pill
                                                : ATabBar::TabStyle::Underline);
    update();
    emit tabStyleChanged(_tabStyle);
}

bool ATabWidget::isCardPane() const
{
    return _cardPane;
}

void ATabWidget::setCardPane(bool enabled)
{
    if (_cardPane == enabled) {
        return;
    }
    _cardPane = enabled;
    update();
    emit cardPaneChanged(_cardPane);
}

int ATabWidget::cornerRadius() const
{
    return _cornerRadius;
}

void ATabWidget::setCornerRadius(int radius)
{
    _hasCustomRadius = true;
    const int clamped = qMax(0, radius);
    if (_cornerRadius == clamped) {
        return;
    }
    _cornerRadius = clamped;
    update();
    emit cornerRadiusChanged(_cornerRadius);
}

void ATabWidget::updateThemeTokens()
{
    if (!_hasCustomRadius) {
        _cornerRadius = Arrera_Theme::currentTokens().radiusLarge;
    }
}

void ATabWidget::changeEvent(QEvent *event)
{
    QTabWidget::changeEvent(event);
    if (event->type() == QEvent::PaletteChange) {
        updateThemeTokens();
        update();
    }
}

void ATabWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    if (!_cardPane) {
        return;
    }

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    const ArreraThemeTokens tokens = Arrera_Theme::currentTokens();
    const QColor windowCol = palette().color(QPalette::Window);
    const QColor paneBg = (tokens.surfaceElevated != windowCol)
                              ? tokens.surfaceElevated
                              : tokens.surfaceContainer;

    QRectF paneRect;
    if (tabPosition() == QTabWidget::South) {
        const qreal bottom = _tabBar->isVisible() ? (_tabBar->geometry().top() - 1.0) : height();
        paneRect = QRectF(0.5, 0.5, width() - 1.0, qMax<qreal>(0.0, bottom - 1.0));
    } else {
        const qreal top = _tabBar->isVisible() ? (_tabBar->geometry().bottom() + 1.0) : 0.0;
        paneRect = QRectF(0.5, top + 0.5, width() - 1.0, qMax<qreal>(0.0, height() - top - 1.0));
    }

    if (paneRect.height() <= 2.0 || paneRect.width() <= 2.0) {
        return;
    }

    const qreal radius = static_cast<qreal>(_cornerRadius);
    painter.setBrush(paneBg);
    painter.setPen(QPen(tokens.outlineVariant, 1.0));
    painter.drawRoundedRect(paneRect, radius, radius);
}
