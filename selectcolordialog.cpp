#include "selectcolordialog.h"
#include "ui_selectcolordialog.h"
#include "color_style.h"

SelectColorDialog::SelectColorDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::SelectColorDialog)
{
    ui->setupUi(this);

    setWindowFlags(Qt::Dialog | Qt::FramelessWindowHint);
    setAttribute(Qt::WA_TranslucentBackground);

    // btnColor_*** を一括接続
    for (auto btn : findChildren<QPushButton*>()) {
        if (btn->objectName().startsWith("btnColor_")) {
            connect(btn, &QPushButton::clicked,
                    this, &SelectColorDialog::onColorButtonClicked);
        }
    }
}

SelectColorDialog::~SelectColorDialog()
{
    delete ui;
}

QString SelectColorDialog::selectedStyle() const
{
    return m_selectedStyle;
}

void SelectColorDialog::onColorButtonClicked()
{
    auto btn = qobject_cast<QPushButton*>(sender());
    if (!btn) return;

    PrintColor color = colorFromObjectName(btn->objectName());
    m_selectedStyle = ColorStyle::backgroundStyle[color];

    accept();
}

void SelectColorDialog::on_CloseBtn_clicked()
{
    m_selectedStyle.clear();
    this->close();
}

PrintColor SelectColorDialog::colorFromObjectName(const QString &name) const
{
    QString key = name.mid(QString("btnColor_").length());

    static QMap<QString, PrintColor> table = {
        { "Cyan", PrintColor::Cyan },
        { "Magenta", PrintColor::Magenta },
        { "Yellow", PrintColor::Yellow },
        { "Black", PrintColor::Black },
        { "White", PrintColor::White },
        { "Red", PrintColor::Red },
        { "Green", PrintColor::Green },
        { "Blue", PrintColor::Blue },
        { "Orange", PrintColor::Orange },
        { "Purple", PrintColor::Purple },
        { "Brown", PrintColor::Brown },
        { "Gray", PrintColor::Gray },
        { "Gold", PrintColor::Gold },
        { "Silver", PrintColor::Silver }
    };

    return table.value(key, PrintColor::Black);
}

