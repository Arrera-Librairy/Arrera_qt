#ifndef ATABWIDGET_H
#define ATABWIDGET_H

#include <QColor>
#include <QEvent>
#include <QPainter>
#include <QTabBar>
#include <QTabWidget>
#include <QToolButton>
#include <QVariantAnimation>

class ATabBar : public QTabBar
{
    Q_OBJECT

public:
    enum class TabStyle {
        Pill,
        Underline
    };
    Q_ENUM(TabStyle)

    explicit ATabBar(QWidget *parent = nullptr);

    TabStyle tabStyle() const;
    void setTabStyle(TabStyle style);

    int preferredTotalWidth() const;

    QSize sizeHint() const override;

signals:
    void layoutChanged();

protected:
    QSize tabSizeHint(int index) const override;
    QSize minimumTabSizeHint(int index) const override;
    void paintEvent(QPaintEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void tabInserted(int index) override;
    void tabRemoved(int index) override;
    void tabLayoutChange() override;
    void changeEvent(QEvent *event) override;

private:
    void animateIndicatorTo(int index);
    void updateScrollButtonsStyle();
    int visibleTabsRightEdge() const;
    QRectF barFrameRect(int rightEdge) const;

    TabStyle _tabStyle;
    int _hoveredIndex;

    qreal _animProgress;
    qreal _startX;
    qreal _startW;
    qreal _lastPaintedX;
    qreal _lastPaintedW;

    QVariantAnimation *_anim;
};

class ATabWidget : public QTabWidget
{
    Q_OBJECT
    Q_PROPERTY(TabStyle tabStyle READ tabStyle WRITE setTabStyle NOTIFY tabStyleChanged)
    Q_PROPERTY(bool cardPane READ isCardPane WRITE setCardPane NOTIFY cardPaneChanged)
    Q_PROPERTY(int cornerRadius READ cornerRadius WRITE setCornerRadius NOTIFY cornerRadiusChanged)
    Q_PROPERTY(bool overflowMenuEnabled READ isOverflowMenuEnabled WRITE setOverflowMenuEnabled)

public:
    enum class TabStyle {
        Pill,
        Underline
    };
    Q_ENUM(TabStyle)

    explicit ATabWidget(QWidget *parent = nullptr);

    TabStyle tabStyle() const;
    void setTabStyle(TabStyle style);

    bool isCardPane() const;
    void setCardPane(bool enabled);

    int cornerRadius() const;
    void setCornerRadius(int radius);

    bool isOverflowMenuEnabled() const;
    void setOverflowMenuEnabled(bool enabled);

signals:
    void tabStyleChanged(TabStyle style);
    void cardPaneChanged(bool enabled);
    void cornerRadiusChanged(int radius);

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void tabInserted(int index) override;
    void tabRemoved(int index) override;
    void changeEvent(QEvent *event) override;

private:
    void updateThemeTokens();
    void updateOverflowButton();
    void showOverflowMenu();

    ATabBar *_tabBar;
    QToolButton *_overflowBtn;
    TabStyle _tabStyle;
    bool _cardPane;
    bool _overflowMenuEnabled;
    bool _hasCustomRadius;
    int _cornerRadius;
};

#endif // ATABWIDGET_H
