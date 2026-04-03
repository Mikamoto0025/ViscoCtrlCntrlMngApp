#ifndef SELECTCOLORDIALOG_H
#define SELECTCOLORDIALOG_H

#include <QDialog>
#include <QColor>
#include "color_def.h"

namespace Ui {
class SelectColorDialog;
}

class SelectColorDialog : public QDialog
{
    Q_OBJECT

public:
    explicit SelectColorDialog(QWidget *parent = nullptr);
    ~SelectColorDialog();
    QString selectedStyle() const;

private slots:
    void onColorButtonClicked();
    void on_CloseBtn_clicked();

private:
    Ui::SelectColorDialog *ui;
    QString m_selectedStyle;
    PrintColor colorFromObjectName(const QString& name) const;

};

#endif // SELECTCOLORDIALOG_H
