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

static QColor blendColors(const QColor& c1, const QColor& c2, float alpha)
{
    QColor res;
    res.setRgbF(c1.redF() * (1.0 - alpha) + c2.redF() * alpha,
                c1.greenF() * (1.0 - alpha) + c2.greenF() * alpha,
                c1.blueF() * (1.0 - alpha) + c2.blueF() * alpha);
    return res;
}

static QPointF mapToWidget(double x, double y, double side, double w, double h)
{
	return QPointF(x / 2.0 * side + w / 2.0, -y / 2.0 * side + h / 2.0);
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
	QColor fg = QApplication::palette().color(QPalette::WindowText);
	QColor bg = QApplication::palette().color(QPalette::Window);
    painter.setPen(fg);
    painter.drawText(QPointF(w/2.0-side/2.0, h/2.0), "side");
    painter.drawText(QPointF(w/2.0, h/2.0-side/3.0), "mid");
    const auto N = m_dataMid.size();
    if(N == 0) return;
    for(std::size_t i = 1; i < N; ++i){
        painter.setPen(blendColors(fg, bg, (static_cast<float>(i) / N)));
        painter.drawLine(mapToWidget(m_dataSide.at(i-1), m_dataMid.at(i-1), side, w, h),
                         mapToWidget(m_dataSide.at(i), m_dataMid.at(i), side, w, h));
    }
}
