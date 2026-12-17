#pragma once
#include <QWidget>

class DeliveryController;

class MapWidget : public QWidget
{
    Q_OBJECT
public:
    explicit MapWidget(const DeliveryController* controlador, QWidget* parent = nullptr);
    void setOrden(int idOrden) { m_idOrden = idOrden; update(); }
    QSize minimumSizeHint() const override { return QSize(320, 280); }
protected:
    void paintEvent(QPaintEvent*) override;
private:
    const DeliveryController* m_ctrl;
    int m_idOrden = 0;
};
