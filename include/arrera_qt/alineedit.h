#ifndef ALINEEDIT_H
#define ALINEEDIT_H

#include <QAbstractButton>
#include <QColor>
#include <QEvent>
#include <QFocusEvent>
#include <QLineEdit>
#include <QResizeEvent>
#include <QShowEvent>
#include <QVariantAnimation>

class ALineEdit : public QLineEdit
{
    Q_OBJECT
    Q_PROPERTY(bool clearButtonEnabled READ isClearButtonEnabled WRITE setClearButtonEnabled)
    Q_PROPERTY(bool passwordToggleEnabled READ isPasswordToggleEnabled WRITE setPasswordToggleEnabled)
    Q_PROPERTY(bool error READ hasError WRITE setError NOTIFY errorChanged)
    Q_PROPERTY(int cornerRadius READ cornerRadius WRITE setCornerRadius)

public:
    explicit ALineEdit(QWidget *parent = nullptr);
    explicit ALineEdit(const QString &placeholder, QWidget *parent = nullptr);

    QLineEdit::EchoMode echoMode() const;
    void setEchoMode(QLineEdit::EchoMode mode);

    bool isClearButtonEnabled() const;
    void setClearButtonEnabled(bool enable);

    bool isPasswordToggleEnabled() const;
    void setPasswordToggleEnabled(bool enable);

    bool hasError() const;
    void setError(bool error);

    int cornerRadius() const;
    void setCornerRadius(int radius);

    QLineEdit *lineEdit() { return this; }
    const QLineEdit *lineEdit() const { return this; }

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

signals:
    void errorChanged(bool error);

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void enterEvent(QEnterEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void focusInEvent(QFocusEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;
    void changeEvent(QEvent *event) override;

private:
    void init();
    void updateThemeColors();
    void updateActionButtons();
    void layoutActionButtons();
    void animateToCurrentState();
    QColor targetBackgroundColor() const;

    QAbstractButton *_clearBtn;
    QAbstractButton *_eyeBtn;

    QLineEdit::EchoMode _requestedEchoMode;
    bool _passwordVisible;
    bool _clearButtonEnabled;
    bool _passwordToggleEnabled;
    bool _hasError;
    bool _hasCustomRadius;
    int _cornerRadius;

    QColor _baseCol;
    QColor _hoverCol;
    QColor _focusCol;
    QColor _borderCol;
    QColor _currentCol;

    QVariantAnimation *_anim;
};

#endif // ALINEEDIT_H
