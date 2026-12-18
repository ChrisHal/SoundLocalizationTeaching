#include "vectorscope.h"
#include "ui_vectorscope.h"

VectorScope::VectorScope(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::VectorScope)
{
    ui->setupUi(this);
}

VectorScope::~VectorScope() { delete ui; }

void VectorScope::receiveData(const std::vector<float> &stereoData) {
    qDebug() << "data received";
}
