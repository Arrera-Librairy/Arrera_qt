#include "arrera_qt/acalendar.h"
#include "arrera_qt/arrera_theme.h"

#include <QFontMetrics>
#include <QLocale>
#include <QPointer>

namespace {
constexpr int Columns = 7;
constexpr qreal Margin = 12.0;
constexpr qreal HeaderHeight = 40.0;
constexpr qreal WeekdaysHeight = 28.0;
constexpr qreal GridTop = Margin + HeaderHeight + WeekdaysHeight;
constexpr qreal ButtonSize = 34.0;
constexpr qreal MaxDaySize = 56.0;
constexpr qreal DotSize = 5.0;

QColor withAlpha(QColor col, int alpha)
{
    col.setAlpha(qBound(0, alpha, 255));
    return col;
}

QDate firstOfMonth(const QDate &date)
{
    return QDate(date.year(), date.month(), 1);
}
} // namespace

ACalendar::ACalendar(QWidget *parent)
    : QWidget(parent)
    , _selectedDate(QDate::currentDate())
    , _month(firstOfMonth(_selectedDate))
    , _hovered(NoTarget)
    , _pressed(NoTarget)
    , _showFocusRing(false)
{
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
}

QDate ACalendar::selectedDate() const
{
    return _selectedDate;
}

QDate ACalendar::displayedMonth() const
{
    return _month;
}

QList<QDate> ACalendar::markedDates() const
{
    return _markedDates;
}

void ACalendar::setMarkedDates(const QList<QDate> &dates)
{
    _markedDates = dates;
    update();
}

void ACalendar::setSelectedDate(const QDate &date)
{
    const bool changed = date != _selectedDate;
    _selectedDate = date;
    update();

    // Un slot relié à ces signaux peut supprimer le widget.
    const QPointer<ACalendar> guard(this);
    setDisplayedMonth(date);
    if (guard && changed) {
        emit selectedDateChanged(date);
    }
}

void ACalendar::setDisplayedMonth(const QDate &date)
{
    if (!date.isValid() || firstOfMonth(date) == _month) {
        return;
    }
    _month = firstOfMonth(date);
    if (_hovered > 0) {
        setHovered(NoTarget);
    }
    update();
    emit monthChanged(_month.year(), _month.month());
}

void ACalendar::showPreviousMonth()
{
    setDisplayedMonth(_month.addMonths(-1));
}

void ACalendar::showNextMonth()
{
    setDisplayedMonth(_month.addMonths(1));
}

void ACalendar::selectByUser(const QDate &date)
{
    const QPointer<ACalendar> guard(this);
    setSelectedDate(date);
    if (guard) {
        emit dateSelected(date);
    }
}

qreal ACalendar::columnWidth() const
{
    return (width() - Margin * 2.0) / Columns;
}

int ACalendar::firstColumn() const
{
    return _month.dayOfWeek() - 1; // la semaine commence le lundi
}

QPointF ACalendar::buttonCenter(int target) const
{
    const qreal offset = Margin + columnWidth() / 2.0;
    return QPointF(target == PreviousButton ? offset : width() - offset, Margin + HeaderHeight / 2.0);
}

QRectF ACalendar::dayRect(int day) const
{
    const int cell = firstColumn() + day - 1;
    const int rows = (firstColumn() + _month.daysInMonth() + Columns - 1) / Columns;
    const qreal rowHeight = (height() - GridTop - Margin) / rows;
    return QRectF(Margin + (cell % Columns) * columnWidth(), GridTop + (cell / Columns) * rowHeight,
                  columnWidth(), rowHeight);
}

int ACalendar::targetAt(const QPointF &pos) const
{
    for (const int button : {PreviousButton, NextButton}) {
        const QPointF delta = pos - buttonCenter(button);
        if (qAbs(delta.x()) <= ButtonSize / 2.0 && qAbs(delta.y()) <= ButtonSize / 2.0) {
            return button;
        }
    }
    for (int day = 1; day <= _month.daysInMonth(); ++day) {
        if (dayRect(day).contains(pos)) {
            return day;
        }
    }
    return NoTarget;
}

void ACalendar::setHovered(int target)
{
    if (target == _hovered) {
        return;
    }
    _hovered = target;
    if (target == NoTarget) {
        unsetCursor();
    } else {
        setCursor(Qt::PointingHandCursor);
    }
    update();
}

void ACalendar::mouseMoveEvent(QMouseEvent *event)
{
    if (isEnabled()) {
        setHovered(targetAt(event->position()));
    }
    QWidget::mouseMoveEvent(event);
}

void ACalendar::mousePressEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton) {
        QWidget::mousePressEvent(event);
        return;
    }
    _pressed = targetAt(event->position());
    update();
}

void ACalendar::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton) {
        QWidget::mouseReleaseEvent(event);
        return;
    }
    const int target = targetAt(event->position());
    const bool clicked = target != NoTarget && target == _pressed;
    _pressed = NoTarget;
    update();
    if (!clicked) {
        return;
    }
    // Rien après ces appels : un slot relié peut supprimer le widget.
    if (target == PreviousButton) {
        showPreviousMonth();
    } else if (target == NextButton) {
        showNextMonth();
    } else {
        selectByUser(_month.addDays(target - 1));
    }
}

void ACalendar::leaveEvent(QEvent *event)
{
    setHovered(NoTarget);
    QWidget::leaveEvent(event);
}

void ACalendar::keyPressEvent(QKeyEvent *event)
{
    // Sans jour choisi dans le mois affiché, la première touche choisit le premier du mois.
    const bool visible = _selectedDate.isValid() && firstOfMonth(_selectedDate) == _month;
    QDate date = visible ? _selectedDate : _month;

    switch (event->key()) {
    case Qt::Key_Left:
        date = visible ? date.addDays(-1) : date;
        break;
    case Qt::Key_Right:
        date = visible ? date.addDays(1) : date;
        break;
    case Qt::Key_Up:
        date = visible ? date.addDays(-Columns) : date;
        break;
    case Qt::Key_Down:
        date = visible ? date.addDays(Columns) : date;
        break;
    case Qt::Key_PageUp:
        date = date.addMonths(-1);
        break;
    case Qt::Key_PageDown:
        date = date.addMonths(1);
        break;
    case Qt::Key_Home:
        date = _month;
        break;
    case Qt::Key_End:
        date = _month.addDays(_month.daysInMonth() - 1);
        break;
    default:
        QWidget::keyPressEvent(event);
        return;
    }
    selectByUser(date);
}

void ACalendar::focusInEvent(QFocusEvent *event)
{
    QWidget::focusInEvent(event);
    const Qt::FocusReason reason = event->reason();
    _showFocusRing = (reason == Qt::TabFocusReason || reason == Qt::BacktabFocusReason || reason == Qt::ShortcutFocusReason);
    update();
}

void ACalendar::focusOutEvent(QFocusEvent *event)
{
    QWidget::focusOutEvent(event);
    _showFocusRing = false;
    update();
}

void ACalendar::changeEvent(QEvent *event)
{
    QWidget::changeEvent(event);
    switch (event->type()) {
    case QEvent::EnabledChange:
        _pressed = NoTarget;
        setHovered(NoTarget);
        update();
        break;
    case QEvent::PaletteChange:
    case QEvent::FontChange:
    case QEvent::LocaleChange:
        update();
        break;
    default:
        break;
    }
}

QSize ACalendar::sizeHint() const
{
    return QSize(320, 344);
}

QSize ACalendar::minimumSizeHint() const
{
    return QSize(248, 284);
}

void ACalendar::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    const ArreraThemeTokens tokens = Arrera_Theme::currentTokens();
    const QColor windowText = palette().color(QPalette::WindowText);
    const QColor highlight = palette().color(QPalette::Highlight);
    const QColor highlightedText = palette().color(QPalette::HighlightedText);
    const QColor textColor = isEnabled() ? windowText : withAlpha(windowText, 97);
    const QColor accent = isEnabled() ? highlight : withAlpha(windowText, 60);
    const auto overlay = [&](int target) {
        return withAlpha(windowText, _pressed == target ? 32 : 18);
    };

    // 1. Carte
    const QRectF card = rect();
    painter.setPen(Qt::NoPen);
    painter.setBrush(tokens.surfaceContainer);
    painter.drawRoundedRect(card, tokens.radiusLarge, tokens.radiusLarge);
    if (_showFocusRing && hasFocus() && isEnabled()) {
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(withAlpha(highlight, 195), 2.0));
        painter.drawRoundedRect(card.adjusted(1.0, 1.0, -1.0, -1.0), tokens.radiusLarge - 1.0, tokens.radiusLarge - 1.0);
    }

    // 2. Flèches
    for (const int button : {PreviousButton, NextButton}) {
        const QPointF center = buttonCenter(button);
        if (_hovered == button) {
            painter.setPen(Qt::NoPen);
            painter.setBrush(overlay(button));
            painter.drawEllipse(center, ButtonSize / 2.0, ButtonSize / 2.0);
        }
        const qreal dx = button == PreviousButton ? 2.5 : -2.5;
        const QPointF points[] = {center + QPointF(dx, -5.0), center + QPointF(-dx, 0.0), center + QPointF(dx, 5.0)};
        painter.setBrush(Qt::NoBrush);
        painter.setPen(QPen(textColor, 2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        painter.drawPolyline(points, 3);
    }

    // 3. Mois et année
    QFont titleFont = font();
    titleFont.setWeight(QFont::Bold);
    painter.setFont(titleFont);
    painter.setPen(textColor);
    QString title = locale().standaloneMonthName(_month.month());
    title = title.left(1).toUpper() + title.mid(1) + QLatin1Char(' ') + QString::number(_month.year());
    const qreal titleLeft = buttonCenter(PreviousButton).x() + ButtonSize / 2.0;
    const QRectF titleRect(titleLeft, Margin, width() - titleLeft * 2.0, HeaderHeight);
    title = QFontMetrics(titleFont).elidedText(title, Qt::ElideRight, static_cast<int>(titleRect.width()));
    painter.drawText(titleRect, Qt::AlignCenter, title);

    // 4. Initiales des jours
    painter.setFont(font());
    painter.setPen(withAlpha(windowText, isEnabled() ? 165 : 97));
    for (int column = 0; column < Columns; ++column) {
        const QRectF cell(Margin + column * columnWidth(), Margin + HeaderHeight, columnWidth(), WeekdaysHeight);
        painter.drawText(cell, Qt::AlignCenter, locale().standaloneDayName(column + 1, QLocale::NarrowFormat).toUpper());
    }

    // 5. Jours
    QFont dayFont = font();
    dayFont.setWeight(QFont::DemiBold);
    painter.setFont(dayFont);
    const QDate today = QDate::currentDate();
    for (int day = 1; day <= _month.daysInMonth(); ++day) {
        const QDate date = _month.addDays(day - 1);
        const QRectF cell = dayRect(day);
        const qreal radius = qMin(MaxDaySize, qMin(cell.width(), cell.height()) - 2.0) / 2.0;
        const bool selected = date == _selectedDate;

        painter.setPen(Qt::NoPen);
        if (selected) {
            painter.setBrush(accent);
            painter.drawEllipse(cell.center(), radius, radius);
        } else if (date == today) {
            painter.setBrush(withAlpha(accent, 40));
            painter.drawEllipse(cell.center(), radius, radius);
        }
        if (_hovered == day && !selected) {
            painter.setBrush(overlay(day));
            painter.drawEllipse(cell.center(), radius, radius);
        }
        if (_markedDates.contains(date)) {
            painter.setBrush(selected && isEnabled() ? highlightedText : accent);
            painter.drawEllipse(cell.center() + QPointF(0.0, radius * 0.72), DotSize / 2.0, DotSize / 2.0);
        }
        painter.setPen(selected && isEnabled() ? highlightedText : textColor);
        painter.drawText(cell, Qt::AlignCenter, QString::number(day));
    }
}
