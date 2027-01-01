#ifndef ACALENDAR_H
#define ACALENDAR_H

#include <QDate>
#include <QEvent>
#include <QFocusEvent>
#include <QKeyEvent>
#include <QList>
#include <QMouseEvent>
#include <QPainter>
#include <QWidget>

class ACalendar : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(QDate selectedDate READ selectedDate WRITE setSelectedDate NOTIFY selectedDateChanged)

public:
    explicit ACalendar(QWidget *parent = nullptr);

    QDate selectedDate() const;      // date nulle si aucun jour n'est choisi
    QDate displayedMonth() const;    // premier jour du mois affiché
    QList<QDate> markedDates() const;

    void setMarkedDates(const QList<QDate> &dates); // jours signalés par un point

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

public slots:
    void setSelectedDate(const QDate &date); // affiche aussi son mois
    void setDisplayedMonth(const QDate &date);
    void showPreviousMonth();
    void showNextMonth();

signals:
    void selectedDateChanged(const QDate &date);
    void dateSelected(const QDate &date); // choix de l'utilisateur, même si le jour était déjà choisi
    void monthChanged(int year, int month);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void focusInEvent(QFocusEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;
    void changeEvent(QEvent *event) override;

private:
    // Élément sous la souris : un jour (1 à 31) ou l'une de ces valeurs.
    enum Target { NoTarget = 0, PreviousButton = -1, NextButton = -2 };

    int targetAt(const QPointF &pos) const;
    void setHovered(int target);
    void selectByUser(const QDate &date);

    qreal columnWidth() const;
    int firstColumn() const;
    QPointF buttonCenter(int target) const;
    QRectF dayRect(int day) const;

    QDate _selectedDate;
    QDate _month;
    QList<QDate> _markedDates;
    int _hovered;
    int _pressed;
    bool _showFocusRing;
};

#endif // ACALENDAR_H
