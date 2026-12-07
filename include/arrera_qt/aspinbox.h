#ifndef ASPINBOX_H
#define ASPINBOX_H

#include <QAbstractButton>
#include <QColor>
#include <QEvent>
#include <QLineEdit>
#include <QPainter>
#include <QResizeEvent>
#include <QSpinBox>
#include <QVariantAnimation>

class ASpinBox : public QSpinBox
{
    Q_OBJECT
    Q_PROPERTY(int cornerRadius READ cornerRadius WRITE setCornerRadius NOTIFY cornerRadiusChanged)

public:
    explicit ASpinBox(QWidget *parent = nullptr);

    int cornerRadius() const;
    void setCornerRadius(int radius);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

signals:
    void cornerRadiusChanged(int radius);

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void enterEvent(QEnterEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void changeEvent(QEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void init();
    void layoutStepperButtons();
    void updateStepperStates();
    void updateLineEditMargins();
    void updateThemeColors();
    void animateToCurrentState();
    QColor targetBackgroundColor() const;

    QAbstractButton *_minusBtn;
    QAbstractButton *_plusBtn;

    bool _hasCustomRadius;
    int _cornerRadius;

    QColor _baseCol;
    QColor _hoverCol;
    QColor _focusCol;
    QColor _borderCol;
    QColor _currentCol;

    QVariantAnimation *_anim;
};

#endif // ASPINBOX_H
