#include "vectorscope.h"
#include "ui_vectorscope.h"
#include <QPainter>
#include <QPainterPath>

VectorScope::VectorScope(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::VectorScope)
{
    ui->setupUi(this);
}

VectorScope::~VectorScope() { delete ui; }

void VectorScope::receiveData(const std::vector<float> &stereoData) {
    const auto Nsamples = stereoData.size() / 2;
    m_dataMid.resize(Nsamples);
    m_dataSide.resize(Nsamples);
    for(std::size_t i = 0; i< Nsamples; ++i){
        float left = stereoData.at(2*i);
        float right = stereoData.at(2*i + 1);
        m_dataMid.at(i) = (left + right)/2.0f;
        m_dataSide.at(i) = (right - left)/2.0f;
    }
    update();
}

void VectorScope::paintEvent(QPaintEvent *event)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    auto pen = painter.pen();
    painter.setPen(Qt::gray);
    double w = width();
    double h = height();
    double side = std::min(w, h);
    painter.drawLine(QPointF(w/2.0-side/2.0, h/2.0),
                     QPointF(w/2.0+side/2.0,h/2.0));
    painter.drawLine(QPointF(w/2.0, h/2.0-side/2.0),
                     QPointF(w/2.0, h/2.0+side/2.0));
    painter.setPen(pen);
    painter.setPen(QApplication::palette().color(QPalette::WindowText));
    painter.drawText(QPointF(w/2.0-side/2.0, h/2.0), "side");
    painter.drawText(QPointF(w/2.0, h/2.0-side/3.0), "mid");
    const auto N = m_dataMid.size();
    if(N == 0) return;
    QPainterPath path;
    path.moveTo(QPointF(m_dataSide.at(0)/2.0*side+w/2.0,
                              -m_dataMid.at(0)/2.0*side+h/2.0));
    for(std::size_t i = 1; i < N; ++i){
        path.lineTo(QPointF(m_dataSide.at(i)/2.0*side+w/2.0,
                          -m_dataMid.at(i)/2.0*side+h/2.0));
    }
    painter.drawPath(path);
}
