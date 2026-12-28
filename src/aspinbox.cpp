#include "arrera_qt/aspinbox.h"
#include "arrera_qt/arrera_theme.h"

#include <QEnterEvent>
#include <QFontMetrics>
#include <QShowEvent>

namespace {
constexpr int kButtonSize = 28;
constexpr int kButtonGap = 4;
constexpr int kRightPadding = 7;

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

class StepperButton : public QAbstractButton
{
public:
    enum class Kind { Minus, Plus };

    explicit StepperButton(Kind kind, QWidget *parent = nullptr)
        : QAbstractButton(parent)
        , _kind(kind)
    {
        setFixedSize(kButtonSize, kButtonSize);
        setFocusPolicy(Qt::NoFocus);
        setAutoRepeat(true);
        setAutoRepeatDelay(350);
        setAutoRepeatInterval(65);
        setCursor(Qt::PointingHandCursor);
    }

protected:
    void enterEvent(QEnterEvent *event) override
    {
        _hovered = true;
        update();
        QAbstractButton::enterEvent(event);
    }

    void leaveEvent(QEvent *event) override
    {
        _hovered = false;
        update();
        QAbstractButton::leaveEvent(event);
    }

    void changeEvent(QEvent *event) override
    {
        QAbstractButton::changeEvent(event);
        if (event->type() == QEvent::EnabledChange) {
            setCursor(isEnabled() ? Qt::PointingHandCursor : Qt::ArrowCursor);
            update();
        }
    }

    void paintEvent(QPaintEvent *event) override
    {
        Q_UNUSED(event);
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);

        const QColor windowText = palette().color(QPalette::WindowText);

        int bgAlpha = 18;
        if (!isEnabled()) {
            bgAlpha = 8;
        } else if (isDown()) {
            bgAlpha = 46;
        } else if (_hovered) {
            bgAlpha = 30;
        }

        painter.setPen(Qt::NoPen);
        painter.setBrush(withAlpha(windowText, bgAlpha));
        painter.drawRoundedRect(rect(), kButtonSize / 2.0, kButtonSize / 2.0);

        const QColor iconCol = isEnabled()
                                   ? withAlpha(windowText, _hovered ? 235 : 190)
                                   : withAlpha(windowText, 75);
        painter.setPen(QPen(iconCol, 1.8, Qt::SolidLine, Qt::RoundCap));

        const qreal cx = width() / 2.0;
        const qreal cy = height() / 2.0;
        const qreal arm = 4.5;

        painter.drawLine(QPointF(cx - arm, cy), QPointF(cx + arm, cy));
        if (_kind == Kind::Plus) {
            painter.drawLine(QPointF(cx, cy - arm), QPointF(cx, cy + arm));
        }
    }

private:
    Kind _kind;
    bool _hovered = false;
};
} // namespace

ASpinBox::ASpinBox(QWidget *parent)
    : QSpinBox(parent)
    , _minusBtn(nullptr)
    , _plusBtn(nullptr)
    , _hasCustomRadius(false)
    , _cornerRadius(12)
    , _anim(nullptr)
{
    init();
}

void ASpinBox::init()
{
    setMinimumHeight(42);
    setButtonSymbols(QAbstractSpinBox::NoButtons);
    setFocusPolicy(Qt::StrongFocus);

    if (QLineEdit *edit = lineEdit()) {
        edit->setFrame(false);
        edit->setAttribute(Qt::WA_MacShowFocusRect, false);
        edit->installEventFilter(this);
    }

    _minusBtn = new StepperButton(StepperButton::Kind::Minus, this);
    _plusBtn = new StepperButton(StepperButton::Kind::Plus, this);

    connect(_minusBtn, &QAbstractButton::clicked, this, &QSpinBox::stepDown);
    connect(_plusBtn, &QAbstractButton::clicked, this, &QSpinBox::stepUp);
    connect(this, &QSpinBox::valueChanged, this, [this]() {
        updateStepperStates();
    });

    _anim = new QVariantAnimation(this);
    _anim->setDuration(Arrera_Theme::currentTokens().animationDuration);
    connect(_anim, &QVariantAnimation::valueChanged, this, [this](const QVariant &v) {
        _currentCol = v.value<QColor>();
        update();
    });

    updateThemeColors();
    _currentCol = targetBackgroundColor();
    layoutStepperButtons();
    updateStepperStates();
    updateLineEditMargins();
}

int ASpinBox::cornerRadius() const
{
    return _cornerRadius;
}

void ASpinBox::setCornerRadius(int radius)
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

void ASpinBox::layoutStepperButtons()
{
    if (!_minusBtn || !_plusBtn) {
        return;
    }
    const int y = (height() - kButtonSize) / 2;
    const int plusX = width() - kRightPadding - kButtonSize;
    const int minusX = plusX - kButtonGap - kButtonSize;

    _minusBtn->setGeometry(minusX, y, kButtonSize, kButtonSize);
    _plusBtn->setGeometry(plusX, y, kButtonSize, kButtonSize);
    _minusBtn->raise();
    _plusBtn->raise();
}

void ASpinBox::updateLineEditMargins()
{
    QLineEdit *edit = lineEdit();
    if (!edit) {
        return;
    }
    const int stepperReserve = kRightPadding + kButtonSize * 2 + kButtonGap + 8;
    const int editRightMargin = qMax(0, width() - edit->geometry().right() - 1);
    const int extraRight = qMax(0, stepperReserve - editRightMargin);
    edit->setTextMargins(10, 0, extraRight, 0);
}

void ASpinBox::updateStepperStates()
{
    if (!_minusBtn || !_plusBtn) {
        return;
    }
    const bool editable = isEnabled() && !isReadOnly();
    _minusBtn->setEnabled(editable && (wrapping() || value() > minimum()));
    _plusBtn->setEnabled(editable && (wrapping() || value() < maximum()));
}

void ASpinBox::updateThemeColors()
{
    const ArreraThemeTokens tokens = Arrera_Theme::currentTokens();
    const QColor textCol = palette().color(QPalette::Text);
    const QColor windowText = palette().color(QPalette::WindowText);
    const QColor highlight = palette().color(QPalette::Highlight);
    const QColor highlightedText = palette().color(QPalette::HighlightedText);

    if (_anim) {
        _anim->setDuration(tokens.animationDuration);
    }
    if (!_hasCustomRadius) {
        _cornerRadius = tokens.radiusMedium;
    }

    _baseCol = tokens.surfaceContainer;
    _hoverCol = blendColors(_baseCol, windowText, 0.05);
    _focusCol = tokens.surfaceElevated;
    _borderCol = tokens.outline;

    if (QLineEdit *edit = lineEdit()) {
        // Fond transparent par la palette : une feuille de style sur ce champ interne
        // empêcherait Qt de transmettre les changements de thème à tout le QSpinBox.
        QPalette lePalette = edit->palette();
        lePalette.setColor(QPalette::Base, Qt::transparent);
        lePalette.setColor(QPalette::Text, isEnabled() ? textCol : withAlpha(textCol, 100));
        lePalette.setColor(QPalette::Highlight, highlight);
        lePalette.setColor(QPalette::HighlightedText, highlightedText);
        edit->setPalette(lePalette);
    }

    if (_minusBtn) {
        _minusBtn->update();
    }
    if (_plusBtn) {
        _plusBtn->update();
    }
}

QColor ASpinBox::targetBackgroundColor() const
{
    if (!isEnabled()) {
        return withAlpha(palette().color(QPalette::WindowText), 20);
    }
    if (hasFocus() || (lineEdit() && lineEdit()->hasFocus())) {
        return _focusCol;
    }
    if (underMouse()) {
        return _hoverCol;
    }
    return _baseCol;
}

void ASpinBox::animateToCurrentState()
{
    if (!_anim) {
        return;
    }
    const QColor target = targetBackgroundColor();
    if (!_currentCol.isValid()) {
        _currentCol = target;
        update();
        return;
    }
    _anim->stop();
    _anim->setStartValue(_currentCol);
    _anim->setEndValue(target);
    _anim->start();
}

void ASpinBox::resizeEvent(QResizeEvent *event)
{
    QSpinBox::resizeEvent(event);
    layoutStepperButtons();
    updateLineEditMargins();
}

void ASpinBox::showEvent(QShowEvent *event)
{
    QSpinBox::showEvent(event);
    layoutStepperButtons();
    updateStepperStates();
    updateLineEditMargins();
}

void ASpinBox::enterEvent(QEnterEvent *event)
{
    if (isEnabled() && !(lineEdit() && lineEdit()->hasFocus())) {
        animateToCurrentState();
    }
    QSpinBox::enterEvent(event);
}

void ASpinBox::leaveEvent(QEvent *event)
{
    if (isEnabled() && !(lineEdit() && lineEdit()->hasFocus())) {
        animateToCurrentState();
    }
    QSpinBox::leaveEvent(event);
}

void ASpinBox::changeEvent(QEvent *event)
{
    QSpinBox::changeEvent(event);
    switch (event->type()) {
    case QEvent::PaletteChange:
        updateThemeColors();
        if (_anim) {
            _anim->stop();
        }
        _currentCol = targetBackgroundColor();
        update();
        break;
    case QEvent::EnabledChange:
    case QEvent::ReadOnlyChange:
        updateStepperStates();
        updateThemeColors();
        if (_anim) {
            _anim->stop();
        }
        _currentCol = targetBackgroundColor();
        update();
        break;
    case QEvent::FontChange:
        updateGeometry();
        updateLineEditMargins();
        break;
    default:
        break;
    }
}

bool ASpinBox::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == lineEdit()) {
        if (event->type() == QEvent::FocusIn || event->type() == QEvent::FocusOut) {
            animateToCurrentState();
        } else if (event->type() == QEvent::Resize) {
            updateLineEditMargins();
        }
    }
    return QSpinBox::eventFilter(watched, event);
}

QSize ASpinBox::sizeHint() const
{
    const QSize base = QSpinBox::sizeHint();
    return QSize(qMax(140, base.width() + 56), qMax(42, base.height() + 10));
}

QSize ASpinBox::minimumSizeHint() const
{
    return QSize(120, 42);
}

void ASpinBox::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    const qreal radius = qMin<qreal>(_cornerRadius, height() / 2.0);
    const bool focused = hasFocus() || (lineEdit() && lineEdit()->hasFocus());

    painter.setBrush(_currentCol);
    if (!isEnabled()) {
        painter.setPen(QPen(withAlpha(palette().color(QPalette::WindowText), 28), 1.0));
    } else if (focused) {
        painter.setPen(QPen(palette().color(QPalette::Highlight), 2.0));
    } else {
        painter.setPen(QPen(_borderCol, 1.0));
    }

    const QRectF r = QRectF(rect()).adjusted(1.0, 1.0, -1.0, -1.0);
    painter.drawRoundedRect(r, radius, radius);
}
