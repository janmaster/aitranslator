#include "widgetnetworkparam.h"
#include "ui_widgetnetworkparam.h"

WidgetNetworkParam::WidgetNetworkParam(llm::NetworkParam* np, QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::WidgetNetworkParam)
{
    ui->setupUi(this);

    QCompleter* cpl = new QCompleter(llm::endpoint_list(), ui->lineEndpoint);
    ui->lineEndpoint->setCompleter(cpl);
    ui->comboBox_timeout->setCurrentIndex(2);

    networkParam = np;

    ui->lineApiKey->setText(networkParam->api_key);
    ui->lineEndpoint->setText(networkParam->endpoint);

    ui->comboBox_timeout->setCurrentText(QString::number(networkParam->timeout / 1000) + " c.");

    connect(ui->lineApiKey, &QLineEdit::textChanged, this, [this](){
        networkParam->api_key = ui->lineApiKey->text();
        emit changed();
    });

    connect(ui->lineEndpoint, &QLineEdit::textChanged, this, [this](){
        networkParam->endpoint = ui->lineEndpoint->text();
        emit changed();
    });

    connect(ui->comboBox_timeout, &QComboBox::currentIndexChanged, this, [this](){
        networkParam->timeout = ui->comboBox_timeout->currentText().left(2).toInt() * 1000;
        emit changed();
    });

}



WidgetNetworkParam::~WidgetNetworkParam()
{
    delete ui;
}
