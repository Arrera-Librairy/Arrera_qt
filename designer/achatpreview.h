#ifndef ACHATPREVIEW_H
#define ACHATPREVIEW_H

#include <QString>
#include <QWidget>

// Aperçus des widgets de chat, qui n'existent que dans la version Python d'Arrera Qt.
// Ils servent seulement à les placer dans Qt Designer : le programme Python charge les vrais.
// Les propriétés doivent porter le même nom que celles de la version Python.

// QWidget et non QScrollArea : Designer ajouterait un contenu qui remplacerait la conversation.
class AChatView : public QWidget
{
    Q_OBJECT

public:
    explicit AChatView(QWidget *parent = nullptr);

    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;
};

class AChatInput : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(QString placeholderText READ placeholderText WRITE setPlaceholderText)
    Q_PROPERTY(int maximumVisibleLines READ maximumVisibleLines WRITE setMaximumVisibleLines)

public:
    explicit AChatInput(QWidget *parent = nullptr);

    QString placeholderText() const;
    void setPlaceholderText(const QString &text);

    int maximumVisibleLines() const;
    void setMaximumVisibleLines(int lines);

    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QString _placeholderText;
    int _maximumVisibleLines = 6;
};

#endif // ACHATPREVIEW_H
