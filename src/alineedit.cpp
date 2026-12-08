#include "arrera_qt/alineedit.h"
#include "arrera_qt/arrera_theme.h"

#include <QApplication>
#include <QEnterEvent>
#include <QFontMetrics>
#include <QPainter>
#include <QPainterPath>

namespace {
constexpr int kActionBtnSize = 24;
constexpr int kActionGap = 4;
constexpr int kRightPadding = 10;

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

class InlineActionButton : public QAbstractButton
{
public:
    enum class Kind { Clear, PasswordEye };

    explicit InlineActionButton(Kind kind, QWidget *parent = nullptr)
        : QAbstractButton(parent)
        , _kind(kind)
    {
        setFixedSize(kActionBtnSize, kActionBtnSize);
        setCursor(Qt::PointingHandCursor);
        setFocusPolicy(Qt::NoFocus);
        if (kind == Kind::Clear) {
            setToolTip(tr("Effacer"));
        } else {
            setCheckable(true);
            setToolTip(tr("Afficher / masquer"));
        }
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

    void paintEvent(QPaintEvent *event) override
    {
        Q_UNUSED(event);
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);

        const QColor textCol = QApplication::palette().color(QPalette::WindowText);

        if (isDown()) {
            painter.setBrush(withAlpha(textCol, 40));
            painter.setPen(Qt::NoPen);
            painter.drawEllipse(rect());
        } else if (_hovered) {
            painter.setBrush(withAlpha(textCol, 22));
            painter.setPen(Qt::NoPen);
            painter.drawEllipse(rect());
        }

        const QColor iconCol = withAlpha(textCol, _hovered ? 220 : 155);
        painter.setPen(QPen(iconCol, 1.6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        painter.setBrush(Qt::NoBrush);

        if (_kind == Kind::Clear) {
            const qreal m = 8.0;
            painter.drawLine(QPointF(m, m), QPointF(width() - m, height() - m));
            painter.drawLine(QPointF(width() - m, m), QPointF(m, height() - m));
        } else {
            const qreal cx = width() / 2.0;
            const qreal cy = height() / 2.0;
            QPainterPath eye;
            eye.moveTo(cx - 7.5, cy);
            eye.quadTo(cx, cy - 5.5, cx + 7.5, cy);
            eye.quadTo(cx, cy + 5.5, cx - 7.5, cy);
            painter.drawPath(eye);

            painter.setBrush(iconCol);
            painter.drawEllipse(QPointF(cx, cy), 2.1, 2.1);

            if (isChecked()) {
                painter.setBrush(Qt::NoBrush);
                painter.drawLine(QPointF(cx - 6.5, cy + 5.5), QPointF(cx + 6.5, cy - 5.5));
            }
        }
    }

private:
    Kind _kind;
    bool _hovered = false;
};
} // namespace

ALineEdit::ALineEdit(QWidget *parent)
    : QLineEdit(parent)
    , _clearBtn(nullptr)
    , _eyeBtn(nullptr)
    , _requestedEchoMode(QLineEdit::Normal)
    , _passwordVisible(false)
    , _clearButtonEnabled(false)
    , _passwordToggleEnabled(true)
    , _hasError(false)
    , _hasCustomRadius(false)
    , _cornerRadius(12)
    , _anim(nullptr)
{
    init();
}

ALineEdit::ALineEdit(const QString &placeholder, QWidget *parent)
    : ALineEdit(parent)
{
    setPlaceholderText(placeholder);
}

void ALineEdit::init()
{
    setMinimumHeight(42);
    setFrame(false);
    setAutoFillBackground(false);
    setAttribute(Qt::WA_MacShowFocusRect, false);
    QLineEdit::setClearButtonEnabled(false);

    _clearBtn = new InlineActionButton(InlineActionButton::Kind::Clear, this);
    _clearBtn->setVisible(false);

    _eyeBtn = new InlineActionButton(InlineActionButton::Kind::PasswordEye, this);
    _eyeBtn->setVisible(false);

    _anim = new QVariantAnimation(this);
    _anim->setDuration(Arrera_Theme::currentTokens().animationDuration);
    connect(_anim, &QVariantAnimation::valueChanged, this, [this](const QVariant &v) {
        _currentCol = v.value<QColor>();
        update();
    });

    connect(this, &QLineEdit::textChanged, this, [this]() {
        updateActionButtons();
    });

    connect(_clearBtn, &QAbstractButton::clicked, this, [this]() {
        clear();
        setFocus();
    });

    connect(_eyeBtn, &QAbstractButton::toggled, this, [this](bool visible) {
        _passwordVisible = visible;
        QLineEdit::setEchoMode(_passwordVisible ? QLineEdit::Normal : _requestedEchoMode);
    });

    updateThemeColors();
    _currentCol = targetBackgroundColor();
    updateActionButtons();
}

QLineEdit::EchoMode ALineEdit::echoMode() const
{
    return _requestedEchoMode;
}

void ALineEdit::setEchoMode(QLineEdit::EchoMode mode)
{
    _requestedEchoMode = mode;
    if (mode != QLineEdit::Password && mode != QLineEdit::PasswordEchoOnEdit) {
        _passwordVisible = false;
        if (_eyeBtn) {
            _eyeBtn->setChecked(false);
        }
    }
    QLineEdit::setEchoMode(_passwordVisible ? QLineEdit::Normal : _requestedEchoMode);
    updateActionButtons();
}

bool ALineEdit::isClearButtonEnabled() const
{
    return _clearButtonEnabled;
}

void ALineEdit::setClearButtonEnabled(bool enable)
{
    if (_clearButtonEnabled == enable) {
        return;
    }
    _clearButtonEnabled = enable;
    updateActionButtons();
}

bool ALineEdit::isPasswordToggleEnabled() const
{
    return _passwordToggleEnabled;
}

void ALineEdit::setPasswordToggleEnabled(bool enable)
{
    if (_passwordToggleEnabled == enable) {
        return;
    }
    _passwordToggleEnabled = enable;
    if (!enable && _passwordVisible) {
        _passwordVisible = false;
        if (_eyeBtn) {
            _eyeBtn->setChecked(false);
        }
        QLineEdit::setEchoMode(_requestedEchoMode);
    }
    updateActionButtons();
}

bool ALineEdit::hasError() const
{
    return _hasError;
}

void ALineEdit::setError(bool error)
{
    if (_hasError == error) {
        return;
    }
    _hasError = error;
    update();
    emit errorChanged(_hasError);
}

int ALineEdit::cornerRadius() const
{
    return _cornerRadius;
}

void ALineEdit::setCornerRadius(int radius)
{
    _hasCustomRadius = true;
    const int clamped = qMax(0, radius);
    if (_cornerRadius == clamped) {
        return;
    }
    _cornerRadius = clamped;
    update();
}

void ALineEdit::updateActionButtons()
{
    if (!_clearBtn || !_eyeBtn) {
        return;
    }

    const bool isPasswordMode = (_requestedEchoMode == QLineEdit::Password
                                 || _requestedEchoMode == QLineEdit::PasswordEchoOnEdit);
    const bool showEye = _passwordToggleEnabled && isPasswordMode && isEnabled();
    const bool showClear = _clearButtonEnabled && !text().isEmpty()
                           && !isReadOnly() && isEnabled();

    _eyeBtn->setVisible(showEye);
    _clearBtn->setVisible(showClear);
    layoutActionButtons();
}

void ALineEdit::layoutActionButtons()
{
    if (!_clearBtn || !_eyeBtn) {
        return;
    }

    const int y = (height() - kActionBtnSize) / 2;
    int rightEdge = width() - kRightPadding;

    if (_eyeBtn->isVisible()) {
        rightEdge -= kActionBtnSize;
        _eyeBtn->setGeometry(rightEdge, y, kActionBtnSize, kActionBtnSize);
        _eyeBtn->raise();
        rightEdge -= kActionGap;
    }

    if (_clearBtn->isVisible()) {
        rightEdge -= kActionBtnSize;
        _clearBtn->setGeometry(rightEdge, y, kActionBtnSize, kActionBtnSize);
        _clearBtn->raise();
        rightEdge -= kActionGap;
    }

    const int rightMargin = (_eyeBtn->isVisible() || _clearBtn->isVisible())
                                ? (width() - rightEdge + 4)
                                : 12;
    setTextMargins(12, 0, rightMargin, 0);
}

void ALineEdit::updateThemeColors()
{
    const ArreraThemeTokens tokens = Arrera_Theme::currentTokens();
    const QPalette &appPal = QApplication::palette();
    const QColor textCol = appPal.color(QPalette::Text);
    const QColor windowText = appPal.color(QPalette::WindowText);
    const QColor highlight = appPal.color(QPalette::Highlight);
    const QColor highlightedText = appPal.color(QPalette::HighlightedText);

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

    QPalette lePalette = appPal;
    lePalette.setColor(QPalette::Base, Qt::transparent);
    lePalette.setColor(QPalette::Text, isEnabled() ? textCol : withAlpha(textCol, 100));
    lePalette.setColor(QPalette::PlaceholderText, withAlpha(textCol, isEnabled() ? 128 : 80));
    lePalette.setColor(QPalette::Highlight, highlight);
    lePalette.setColor(QPalette::HighlightedText, highlightedText);
    if (lePalette != palette()) {
        setPalette(lePalette);
    }

    if (_clearBtn) {
        _clearBtn->update();
    }
    if (_eyeBtn) {
        _eyeBtn->update();
    }
}

QColor ALineEdit::targetBackgroundColor() const
{
    const QColor windowText = QApplication::palette().color(QPalette::WindowText);
    if (!isEnabled()) {
        return withAlpha(windowText, 20);
    }
    if (hasFocus()) {
        return _focusCol;
    }
    if (underMouse()) {
        return _hoverCol;
    }
    return _baseCol;
}

void ALineEdit::animateToCurrentState()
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

void ALineEdit::resizeEvent(QResizeEvent *event)
{
    QLineEdit::resizeEvent(event);
    layoutActionButtons();
}

void ALineEdit::showEvent(QShowEvent *event)
{
    QLineEdit::showEvent(event);
    // Synchronise si setEchoMode/setClearButtonEnabled a été appelé via un pointeur QLineEdit*
    if (!_passwordVisible && QLineEdit::echoMode() != _requestedEchoMode) {
        _requestedEchoMode = QLineEdit::echoMode();
        updateActionButtons();
    }
    layoutActionButtons();
}

void ALineEdit::changeEvent(QEvent *event)
{
    QLineEdit::changeEvent(event);
    switch (event->type()) {
    case QEvent::ApplicationPaletteChange:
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
        updateActionButtons();
        updateThemeColors();
        if (_anim) {
            _anim->stop();
        }
        _currentCol = targetBackgroundColor();
        update();
        break;
    case QEvent::FontChange:
        updateGeometry();
        break;
    default:
        break;
    }
}

void ALineEdit::enterEvent(QEnterEvent *event)
{
    if (isEnabled() && !hasFocus()) {
        animateToCurrentState();
    }
    QLineEdit::enterEvent(event);
}

void ALineEdit::leaveEvent(QEvent *event)
{
    if (isEnabled() && !hasFocus()) {
        animateToCurrentState();
    }
    QLineEdit::leaveEvent(event);
}

void ALineEdit::focusInEvent(QFocusEvent *event)
{
    QLineEdit::focusInEvent(event);
    animateToCurrentState();
}

void ALineEdit::focusOutEvent(QFocusEvent *event)
{
    QLineEdit::focusOutEvent(event);
    animateToCurrentState();
}

QSize ALineEdit::sizeHint() const
{
    const QFontMetrics fm(font());
    return QSize(220, qMax(42, fm.height() + 18));
}

QSize ALineEdit::minimumSizeHint() const
{
    return QSize(110, 42);
}

void ALineEdit::paintEvent(QPaintEvent *event)
{
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);

        const ArreraThemeTokens tokens = Arrera_Theme::currentTokens();
        const QPalette &appPal = QApplication::palette();
        const qreal radius = qMin<qreal>(_cornerRadius, height() / 2.0);

        painter.setBrush(_currentCol);

        if (!isEnabled()) {
            painter.setPen(QPen(withAlpha(appPal.color(QPalette::WindowText), 28), 1.0));
        } else if (_hasError) {
            painter.setPen(QPen(tokens.danger, 2.0));
        } else if (hasFocus()) {
            painter.setPen(QPen(appPal.color(QPalette::Highlight), 2.0));
        } else {
            painter.setPen(QPen(_borderCol, 1.0));
        }

        const QRectF r = QRectF(rect()).adjusted(1.0, 1.0, -1.0, -1.0);
        painter.drawRoundedRect(r, radius, radius);
    }

    QLineEdit::paintEvent(event);
}
