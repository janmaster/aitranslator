#include "widgetaction.h"
#include "ui_widgetaction.h"

WidgetAction::WidgetAction(const QString& path, QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::WidgetAction)
{
    ui->setupUi(this);
    param = new ActionParam;
    NULL_MOUSE_KEY = tr("Нет");
    ui->comboBox->clear();
    ui->comboBox->addItem(NULL_MOUSE_KEY);
    ui->comboBox->addItem("4");
    ui->comboBox->addItem("5");

    connect(ui->comboBox, &QComboBox::currentTextChanged, this, [this](const QString& str){
        if(str == NULL_MOUSE_KEY)
            param->mouseKey = 0;
        param->mouseKey = str.toInt();
        emit changed();
    });

    promptPath = path;
    cbActionList = new ComboBoxActionList(path, this);
    cbActionList->setSizePolicy(QSizePolicy::Minimum, QSizePolicy::Fixed);
    ui->ltAction->addWidget(cbActionList);

    keyEdit = new RestrictedKeySequenceEdit(this);
    ui->ltKey->addWidget(keyEdit);

    connect(cbActionList, &ComboBoxActionList::actionChanged, this, &WidgetAction::changed);
    connect(keyEdit, &RestrictedKeySequenceEdit::keySequenceChanged, this, &WidgetAction::changed);
    connect(ui->comboBox, &QComboBox::currentIndexChanged, this, &WidgetAction::changed);
    connect(ui->checkBox, &QCheckBox::checkStateChanged, this, &WidgetAction::changed);

}

void WidgetAction::hideUi(QWidget* wdg, bool isHidden){
    if(isHidden){
        wdg->hide();
        if(wdg == cbActionList){
            ui->label_3->hide();
        }
        else if (wdg == keyEdit) {
            ui->label_2->hide();
        }
    }
    else {
        wdg->show();
        if(wdg == cbActionList){
            ui->label_3->show();
        }
        else if (wdg == keyEdit) {
            ui->label_2->show();
        }
    }
}



WidgetAction::~WidgetAction()
{
    delete param;
    delete ui;
}

void WidgetAction::setTitle(const QString& title){
    ui->groupBox->setTitle(title);
}

void WidgetAction::setAction(const QString& value){
    blockSignals(true);
    cbActionList->setCurrentAction(value);
    blockSignals(false);
}

void WidgetAction::setKey(const QString& value){
    blockSignals(true);
    keyEdit->setKeySequence(QKeySequence::fromString(value));
    blockSignals(false);
}

void WidgetAction::setMouse(int value){
    blockSignals(true);
    if(value == 0)
        ui->comboBox->setCurrentIndex(0);
    else
        ui->comboBox->setCurrentText(QString::number(value));
    blockSignals(false);
}

void WidgetAction::setEnabled(bool value){
    blockSignals(true);
    ui->checkBox->setChecked(value);
    blockSignals(false);
}

QString WidgetAction::getAction(){
    return cbActionList->currentActionData();
}

QString WidgetAction::getKey(){
    return keyEdit->keySequence().toString();
}

int     WidgetAction::getMouse(){
    if(ui->comboBox->currentIndex() == 0)
        return 0;
    return ui->comboBox->currentText().toInt();
}

bool    WidgetAction::getEnabled(){
    return ui->checkBox->isChecked();
}


void WidgetAction::enableMouseKey(int key, bool enabled){
    int idx;
    if(key == 4)
        idx = 1;
    else
        idx = 2;
    QStandardItemModel* model = qobject_cast<QStandardItemModel*>(ui->comboBox->model());
    if (model) {
        QStandardItem* item = model->item(idx);
        if(enabled) {
            item->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
        }
        else {
            item->setFlags(Qt::NoItemFlags);
        }
    }
}






