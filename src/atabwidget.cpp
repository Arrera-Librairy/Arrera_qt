#include "arrera_qt/atabwidget.h"
#include "arrera_qt/arrera_theme.h"

#include <QFontMetrics>
#include <QMenu>
#include <QMouseEvent>
#include <QPainterPath>
#include <QResizeEvent>
#include <QShowEvent>
#include <QWheelEvent>

#include <algorithm>

namespace {
constexpr int kBarHeight = 30;
constexpr int kBarGap = 6;

QColor withAlpha(QColor col, int alpha)
{
    col.setAlpha(qBound(0, alpha, 255));
    return col;
}

class OverflowMenuButton : public QToolButton
{
public:
    explicit OverflowMenuButton(QWidget *parent = nullptr)
        : QToolButton(parent)
    {
        setFixedSize(kBarHeight, kBarHeight);
        setCursor(Qt::PointingHandCursor);
        setFocusPolicy(Qt::NoFocus);
        setToolTip(tr("Tous les onglets"));
    }

protected:
    void enterEvent(QEnterEvent *event) override
    {
        _hovered = true;
        update();
        QToolButton::enterEvent(event);
    }

    void leaveEvent(QEvent *event) override
    {
        _hovered = false;
        update();
        QToolButton::leaveEvent(event);
    }

    void paintEvent(QPaintEvent *event) override
    {
        Q_UNUSED(event);
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);

        const ArreraThemeTokens tokens = Arrera_Theme::currentTokens();
        const QColor windowText = palette().color(QPalette::WindowText);

        QColor bg = tokens.surfaceContainer;
        if (isDown()) {
            bg = withAlpha(windowText, 40);
        } else if (_hovered) {
            bg = withAlpha(windowText, 24);
        }

        const QRectF r = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
        painter.setBrush(bg);
        painter.setPen(QPen(tokens.outlineVariant, 1.0));
        painter.drawRoundedRect(r, r.height() / 2.0, r.height() / 2.0);

        painter.setPen(QPen(withAlpha(windowText, _hovered ? 235 : 185), 1.6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        painter.setBrush(Qt::NoBrush);
        const qreal cx = width() / 2.0;
        const qreal cy = height() / 2.0;
        QPainterPath chevron;
        chevron.moveTo(cx - 4.0, cy - 1.5);
        chevron.lineTo(cx, cy + 2.5);
        chevron.lineTo(cx + 4.0, cy - 1.5);
        painter.drawPath(chevron);
    }

private:
    bool _hovered = false;
};
} // namespace

ATabBar::ATabBar(QWidget *parent)
    : QTabBar(parent)
    , _tabStyle(TabStyle::Pill)
    , _hoveredIndex(-1)
    , _animProgress(1.0)
    , _startX(0.0)
    , _startW(0.0)
    , _lastPaintedX(0.0)
    , _lastPaintedW(0.0)
    , _anim(nullptr)
{
    setDrawBase(false);
    setExpanding(false);
    setUsesScrollButtons(true);
    setElideMode(Qt::ElideRight);
    setMouseTracking(true);
    setCursor(Qt::PointingHandCursor);
    setIconSize(QSize(14, 14));

    _anim = new QVariantAnimation(this);
    _anim->setDuration(Arrera_Theme::currentTokens().animationDuration);
    _anim->setEasingCurve(QEasingCurve::OutCubic);
    connect(_anim, &QVariantAnimation::valueChanged, this, [this](const QVariant &v) {
        _animProgress = v.toReal();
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
    update();
}

int ATabBar::preferredTotalWidth() const
{
    int total = 0;
    for (int i = 0; i < count(); ++i) {
        total += tabSizeHint(i).width();
    }
    return total;
}

QSize ATabBar::sizeHint() const
{
    const QSize base = QTabBar::sizeHint();
    return QSize(base.width(), kBarHeight + kBarGap);
}

QSize ATabBar::tabSizeHint(int index) const
{
    QFont f = font();
    if (f.pointSizeF() > 10.5) {
        f.setPointSizeF(f.pointSizeF() - 0.5);
    }
    f.setWeight(QFont::Medium);
    const QFontMetrics fm(f);

    const QString label = tabText(index);
    const bool hasIcon = !tabIcon(index).isNull();
    const bool hasText = !label.isEmpty();

    int w = 20;
    if (hasIcon) {
        w += iconSize().width();
    }
    if (hasIcon && hasText) {
        w += 6;
    }
    if (hasText) {
        w += fm.horizontalAdvance(label);
    }
    if (tabsClosable()) {
        w += 18;
    }

    return QSize(qMax(44, w), kBarHeight + kBarGap);
}

QSize ATabBar::minimumTabSizeHint(int index) const
{
    return tabSizeHint(index);
}

int ATabBar::visibleTabsRightEdge() const
{
    int rightEdge = width();
    for (QToolButton *btn : findChildren<QToolButton *>(Qt::FindDirectChildrenOnly)) {
        if (btn->isVisible()) {
            rightEdge = qMin(rightEdge, btn->geometry().left() - 4);
        }
    }
    return qMax(0, rightEdge);
}

QRectF ATabBar::barFrameRect(int rightEdge) const
{
    if (count() <= 0 || rightEdge <= 0) {
        return QRectF();
    }

    const qreal topOffset = (shape() == QTabBar::RoundedSouth || shape() == QTabBar::TriangularSouth)
                                ? kBarGap
                                : 0.0;
    const QRect firstR = tabRect(0);
    const QRect lastR = tabRect(count() - 1);
    const qreal left = qMax<qreal>(0.0, qMin(firstR.left(), lastR.left()));
    const qreal right = qMin<qreal>(rightEdge, qMax(firstR.right(), lastR.right()) + 1.0);
    return QRectF(left, topOffset, qMax<qreal>(0.0, right - left), kBarHeight);
}

void ATabBar::animateIndicatorTo(int index)
{
    if (index < 0 || index >= count() || !isVisible() || _lastPaintedW <= 0.0) {
        _animProgress = 1.0;
        update();
        return;
    }

    _startX = _lastPaintedX;
    _startW = _lastPaintedW;
    _anim->stop();
    _animProgress = 0.0;
    _anim->setStartValue(0.0);
    _anim->setEndValue(1.0);
    _anim->start();
}

void ATabBar::updateScrollButtonsStyle()
{
    const ArreraThemeTokens tokens = Arrera_Theme::currentTokens();
    const QColor windowText = palette().color(QPalette::WindowText);
    const QColor hoverCol = withAlpha(windowText, 24);
    const QColor pressedCol = withAlpha(windowText, 40);

    const QString qss = QStringLiteral(
        "QToolButton {"
        "  background-color: %1;"
        "  color: %2;"
        "  border: 1px solid %3;"
        "  border-radius: 11px;"
        "  margin: 3px 1px;"
        "  padding: 2px;"
        "}"
        "QToolButton:hover:!disabled { background-color: %4; }"
        "QToolButton:pressed:!disabled { background-color: %5; }"
        "QToolButton:disabled { opacity: 0.4; }"
    )
    .arg(tokens.surfaceContainer.name(QColor::HexArgb),
         windowText.name(QColor::HexArgb),
         tokens.outlineVariant.name(QColor::HexArgb),
         hoverCol.name(QColor::HexArgb),
         pressedCol.name(QColor::HexArgb));

    for (QToolButton *btn : findChildren<QToolButton *>(Qt::FindDirectChildrenOnly)) {
        btn->setStyleSheet(qss);
        btn->setCursor(Qt::PointingHandCursor);
    }
}

void ATabBar::mouseMoveEvent(QMouseEvent *event)
{
    const int idx = (event->pos().x() <= visibleTabsRightEdge()) ? tabAt(event->pos()) : -1;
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

void ATabBar::wheelEvent(QWheelEvent *event)
{
    QList<QToolButton *> scrollButtons;
    for (QToolButton *btn : findChildren<QToolButton *>(Qt::FindDirectChildrenOnly)) {
        if (btn->isVisible()) {
            scrollButtons.append(btn);
        }
    }

    if (scrollButtons.size() >= 2) {
        std::sort(scrollButtons.begin(), scrollButtons.end(), [](QToolButton *a, QToolButton *b) {
            return a->x() < b->x();
        });
        QToolButton *leftBtn = scrollButtons.first();
        QToolButton *rightBtn = scrollButtons.last();

        const int delta = (qAbs(event->angleDelta().x()) > qAbs(event->angleDelta().y()))
                              ? event->angleDelta().x()
                              : event->angleDelta().y();
        if (delta > 0 && leftBtn->isEnabled()) {
            leftBtn->click();
            event->accept();
            return;
        }
        if (delta < 0 && rightBtn->isEnabled()) {
            rightBtn->click();
            event->accept();
            return;
        }
    }

    QTabBar::wheelEvent(event);
}

void ATabBar::showEvent(QShowEvent *event)
{
    QTabBar::showEvent(event);
    updateScrollButtonsStyle();
    emit layoutChanged();
}

void ATabBar::resizeEvent(QResizeEvent *event)
{
    QTabBar::resizeEvent(event);
    updateScrollButtonsStyle();
    emit layoutChanged();
}

void ATabBar::tabInserted(int index)
{
    QTabBar::tabInserted(index);
    emit layoutChanged();
}

void ATabBar::tabRemoved(int index)
{
    QTabBar::tabRemoved(index);
    emit layoutChanged();
}

void ATabBar::tabLayoutChange()
{
    QTabBar::tabLayoutChange();
    updateScrollButtonsStyle();
    emit layoutChanged();
}

void ATabBar::changeEvent(QEvent *event)
{
    QTabBar::changeEvent(event);
    if (event->type() == QEvent::PaletteChange) {
        if (_anim) {
            _anim->setDuration(Arrera_Theme::currentTokens().animationDuration);
        }
        updateScrollButtonsStyle();
        update();
    } else if (event->type() == QEvent::EnabledChange) {
        setCursor(isEnabled() ? Qt::PointingHandCursor : Qt::ArrowCursor);
        update();
    } else if (event->type() == QEvent::FontChange) {
        updateGeometry();
        emit layoutChanged();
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
    const int rightEdge = visibleTabsRightEdge();
    const QRectF barRect = barFrameRect(rightEdge);

    // Calcule l'indicateur directement depuis tabRect(currentIndex()) pour rester 100% synchro même lors du défilement
    const int activeIdx = currentIndex();
    qreal indX = 0.0;
    qreal indW = 0.0;
    if (activeIdx >= 0 && activeIdx < count()) {
        const QRect curR = tabRect(activeIdx);
        if (_anim && _anim->state() == QAbstractAnimation::Running) {
            indX = _startX + (curR.x() - _startX) * _animProgress;
            indW = _startW + (curR.width() - _startW) * _animProgress;
        } else {
            indX = curR.x();
            indW = curR.width();
        }
        _lastPaintedX = indX;
        _lastPaintedW = indW;
    }

    // Fond global de la barre
    if (_tabStyle == TabStyle::Pill && barRect.width() > 2.0) {
        const qreal barRadius = kBarHeight / 2.0;
        const QRectF bgRect = barRect.adjusted(0.5, 0.5, -0.5, -0.5);
        painter.setBrush(isEnabled() ? tokens.surfaceContainer : withAlpha(windowText, 20));
        painter.setPen(QPen(tokens.outlineVariant, 1.0));
        painter.drawRoundedRect(bgRect, barRadius, barRadius);
    } else if (_tabStyle == TabStyle::Underline) {
        const qreal lineY = isSouth ? topOffset + 0.5 : (topOffset + kBarHeight - 0.5);
        painter.setPen(QPen(tokens.outlineVariant, 1.0));
        painter.drawLine(QPointF(0.0, lineY), QPointF(rightEdge, lineY));
    }

    // Clipping strict pour ne jamais déborder sur les boutons < >
    painter.save();
    const QRectF clipRect = (_tabStyle == TabStyle::Pill && barRect.width() > 4.0)
                                ? barRect.adjusted(2.0, 0.0, -2.0, 0.0)
                                : QRectF(0.0, 0.0, rightEdge, height());
    if (_tabStyle == TabStyle::Pill) {
        QPainterPath clipPath;
        clipPath.addRoundedRect(clipRect, kBarHeight / 2.0, kBarHeight / 2.0);
        painter.setClipPath(clipPath);
    } else {
        painter.setClipRect(clipRect);
    }

    if (_tabStyle == TabStyle::Pill) {
        if (_hoveredIndex >= 0 && _hoveredIndex != activeIdx
            && isTabEnabled(_hoveredIndex) && isEnabled()) {
            const QRect tr = tabRect(_hoveredIndex);
            const QRectF hoverRect(tr.x() + 2.0, topOffset + 2.0, tr.width() - 4.0, kBarHeight - 4.0);
            painter.setPen(Qt::NoPen);
            painter.setBrush(withAlpha(windowText, 18));
            painter.drawRoundedRect(hoverRect, hoverRect.height() / 2.0, hoverRect.height() / 2.0);
        }

        if (activeIdx >= 0 && indW > 0.0) {
            const QRectF indRect(indX + 2.0, topOffset + 2.0,
                                 qMax<qreal>(0.0, indW - 4.0), kBarHeight - 4.0);
            painter.setPen(Qt::NoPen);
            painter.setBrush(isEnabled() ? highlight : withAlpha(windowText, 65));
            painter.drawRoundedRect(indRect, indRect.height() / 2.0, indRect.height() / 2.0);
        }
    } else {
        if (_hoveredIndex >= 0 && _hoveredIndex != activeIdx
            && isTabEnabled(_hoveredIndex) && isEnabled()) {
            const QRect tr = tabRect(_hoveredIndex);
            const QRectF hoverRect(tr.x() + 2.0, topOffset + 2.0, tr.width() - 4.0, kBarHeight - 6.0);
            painter.setPen(Qt::NoPen);
            painter.setBrush(withAlpha(windowText, 16));
            painter.drawRoundedRect(hoverRect, tokens.radiusSmall, tokens.radiusSmall);
        }

        if (activeIdx >= 0 && indW > 0.0) {
            const qreal pillW = qMax<qreal>(14.0, indW - 16.0);
            const qreal pillX = indX + (indW - pillW) / 2.0;
            const qreal pillY = isSouth ? topOffset : (topOffset + kBarHeight - 2.5);
            const QRectF indRect(pillX, pillY, pillW, 2.5);
            painter.setPen(Qt::NoPen);
            painter.setBrush(isEnabled() ? highlight : withAlpha(windowText, 75));
            painter.drawRoundedRect(indRect, 1.25, 1.25);
        }
    }

    // Icônes et textes des onglets
    QFont f = font();
    if (f.pointSizeF() > 10.5) {
        f.setPointSizeF(f.pointSizeF() - 0.5);
    }

    for (int i = 0; i < count(); ++i) {
        const QRect rawR = tabRect(i);
        if (rawR.right() < 0 || rawR.left() > rightEdge) {
            continue;
        }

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
        const int spacing = (!icon.isNull() && !text.isEmpty()) ? 6 : 0;
        const int textW = text.isEmpty() ? 0 : fm.horizontalAdvance(text);
        const int closeReserve = tabsClosable() ? 16 : 0;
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

    painter.restore();
}

// ============================================================================
// ATabWidget
// ============================================================================

ATabWidget::ATabWidget(QWidget *parent)
    : QTabWidget(parent)
    , _tabBar(new ATabBar(this))
    , _overflowBtn(new OverflowMenuButton(this))
    , _tabStyle(TabStyle::Pill)
    , _cardPane(true)
    , _overflowMenuEnabled(true)
    , _hasCustomRadius(false)
    , _cornerRadius(16)
{
    setTabBar(_tabBar);
    setDocumentMode(false);

    _overflowBtn->setVisible(false);
    setCornerWidget(_overflowBtn, Qt::TopRightCorner);

    connect(_overflowBtn, &QToolButton::clicked, this, &ATabWidget::showOverflowMenu);
    connect(_tabBar, &ATabBar::layoutChanged, this, &ATabWidget::updateOverflowButton);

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

bool ATabWidget::isOverflowMenuEnabled() const
{
    return _overflowMenuEnabled;
}

void ATabWidget::setOverflowMenuEnabled(bool enabled)
{
    if (_overflowMenuEnabled == enabled) {
        return;
    }
    _overflowMenuEnabled = enabled;
    updateOverflowButton();
}

void ATabWidget::updateThemeTokens()
{
    if (!_hasCustomRadius) {
        _cornerRadius = Arrera_Theme::currentTokens().radiusLarge;
    }
}

void ATabWidget::updateOverflowButton()
{
    if (!_overflowBtn) {
        return;
    }
    const bool hasOverflow = _overflowMenuEnabled
                             && count() > 1
                             && (_tabBar->preferredTotalWidth() > width() - 8);

    if (_overflowBtn->isVisible() != hasOverflow) {
        _overflowBtn->setVisible(hasOverflow);
        updateGeometry();
    }
}

void ATabWidget::showOverflowMenu()
{
    QMenu menu(this);
    menu.setAttribute(Qt::WA_TranslucentBackground); // sinon, coins carrés derrière l'arrondi
#ifdef Q_OS_WIN
    menu.setWindowFlags(menu.windowFlags() | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint);
#endif
    const ArreraThemeTokens tokens = Arrera_Theme::currentTokens();
    const QColor textCol = palette().color(QPalette::Text);
    const QColor highlight = palette().color(QPalette::Highlight);
    const QColor highlightedText = palette().color(QPalette::HighlightedText);

    menu.setStyleSheet(QStringLiteral(
        "QMenu {"
        "  background-color: %1;"
        "  color: %2;"
        "  border: 1px solid %3;"
        "  border-radius: %4px;"
        "  padding: 4px;"
        "}"
        "QMenu::item {"
        "  padding: 6px 14px;"
        "  border-radius: %5px;"
        "}"
        "QMenu::item:selected {"
        "  background-color: %6;"
        "  color: %7;"
        "}"
    )
    .arg(tokens.surfaceElevated.name(QColor::HexArgb),
         textCol.name(QColor::HexArgb),
         tokens.outline.name(QColor::HexArgb))
    .arg(tokens.radiusMedium)
    .arg(tokens.radiusSmall)
    .arg(highlight.name(QColor::HexArgb),
         highlightedText.name(QColor::HexArgb)));

    for (int i = 0; i < count(); ++i) {
        QAction *act = menu.addAction(tabIcon(i), tabText(i));
        act->setCheckable(true);
        act->setChecked(i == currentIndex());
        act->setEnabled(isTabEnabled(i));
        connect(act, &QAction::triggered, this, [this, i]() {
            setCurrentIndex(i);
        });
    }

    menu.exec(_overflowBtn->mapToGlobal(QPoint(0, _overflowBtn->height() + 4)));
}

void ATabWidget::resizeEvent(QResizeEvent *event)
{
    QTabWidget::resizeEvent(event);
    updateOverflowButton();
}

void ATabWidget::showEvent(QShowEvent *event)
{
    QTabWidget::showEvent(event);
    updateOverflowButton();
}

void ATabWidget::tabInserted(int index)
{
    QTabWidget::tabInserted(index);
    updateOverflowButton();
}

void ATabWidget::tabRemoved(int index)
{
    QTabWidget::tabRemoved(index);
    updateOverflowButton();
}

void ATabWidget::changeEvent(QEvent *event)
{
    QTabWidget::changeEvent(event);
    if (event->type() == QEvent::PaletteChange) {
        updateThemeTokens();
        if (_overflowBtn) {
            _overflowBtn->update();
        }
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
