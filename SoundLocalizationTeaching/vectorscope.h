#ifndef VECTORSCOPE_H
#define VECTORSCOPE_H

#include <QWidget>
#include <vector>

namespace Ui {
class VectorScope;
}

class VectorScope : public QWidget
{
    Q_OBJECT

public:
    explicit VectorScope(QWidget *parent = nullptr);
    ~VectorScope();

public slots:
    void receiveData(const std::vector<float>& stereoData);

private:
    Ui::VectorScope *ui;
};

#endif // VECTORSCOPE_H
