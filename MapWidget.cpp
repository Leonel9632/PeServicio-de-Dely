#include "MapWidget.h"
#include "DeliveryController.h"
#include <QPainter>
#include <QPolygonF>
#include <algorithm>

MapWidget::MapWidget(const DeliveryController* controlador, QWidget* parent)
    : QWidget(parent), m_ctrl(controlador)
{
    setMinimumSize(320, 280);
}

void MapWidget::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.fillRect(rect(), QColor("#eef3f7"));

    std::vector<Ubicacion> pts;
    for (const auto& t : m_ctrl->tiendas()) pts.push_back(t.ubicacion());
    for (const auto& c : m_ctrl->clientes()) pts.push_back(c.ubicacion());
    for (const auto& r : m_ctrl->repartidores()) pts.push_back(r.ubicacion());
    if (pts.empty())
    {
        p.drawText(rect(), Qt::AlignCenter, "Sin entidades registradas");
        return;
    }

    auto lat = [](const Ubicacion& a, const Ubicacion& b) { return a.latitud() < b.latitud(); };
    auto lon = [](const Ubicacion& a, const Ubicacion& b) { return a.longitud() < b.longitud(); };
    auto latMM = std::minmax_element(pts.begin(), pts.end(), lat);
    auto lonMM = std::minmax_element(pts.begin(), pts.end(), lon);
    double minLat = latMM.first->latitud(), maxLat = latMM.second->latitud();
    double minLon = lonMM.first->longitud(), maxLon = lonMM.second->longitud();
    if (maxLat - minLat < 0.002) { minLat -= 0.001; maxLat += 0.001; }
    if (maxLon - minLon < 0.002) { minLon -= 0.001; maxLon += 0.001; }

    const double m = 40.0, w = width(), h = height();
    auto mapa = [&](const Ubicacion& u)
    {
        double x = m + (u.longitud() - minLon) / (maxLon - minLon) * (w - 2 * m);
        double y = h - m - (u.latitud() - minLat) / (maxLat - minLat) * (h - 2 * m);
        return QPointF(x, y);
    };

    p.setPen(QPen(QColor("#d5dde4"), 1));
    for (int i = 0; i <= 8; i++)
    {
        p.drawLine(QPointF(m + i * (w - 2 * m) / 8, m), QPointF(m + i * (w - 2 * m) / 8, h - m));
        p.drawLine(QPointF(m, m + i * (h - 2 * m) / 8), QPointF(w - m, m + i * (h - 2 * m) / 8));
    }

    if (const Orden* o = m_ctrl->orden(m_idOrden))
    {
        const Tienda* t = m_ctrl->tienda(o->idTienda());
        const Cliente* c = m_ctrl->cliente(o->idCliente());
        const Repartidor* r = m_ctrl->repartidor(o->idRepartidor());
        if (t && c)
        {
            QPointF pt = mapa(t->ubicacion()), pc = mapa(c->ubicacion());
            p.setPen(QPen(QColor("#c0392b"), 3));
            p.drawLine(pt, pc);
            p.setPen(Qt::black);
            p.drawText((pt + pc) / 2 + QPointF(6, -6), QString("%1 km").arg(o->distancia(), 0, 'f', 2));
            if (r && o->estado() != "Entregado")
            {
                QPointF pr = mapa(r->ubicacion());
                p.setPen(QPen(QColor("#e67e22"), 2, Qt::DashLine));
                p.drawLine(pr, pt);
                double d = r->ubicacion().distanciaA(t->ubicacion());
                p.setPen(Qt::black);
                p.drawText((pr + pt) / 2 + QPointF(6, 12), QString("%1 km").arg(d, 0, 'f', 2));
            }
        }
    }

    auto etiqueta = [&](const QPointF& pos, const QString& txt)
    {
        p.setPen(Qt::black);
        p.drawText(pos + QPointF(10, -8), p.fontMetrics().elidedText(txt, Qt::ElideRight, 110));
    };

    for (const auto& t : m_ctrl->tiendas())
    {
        QPointF q = mapa(t.ubicacion());
        p.setPen(Qt::NoPen); p.setBrush(QColor("#2980b9"));
        p.drawRect(QRectF(q.x() - 7, q.y() - 7, 14, 14));
        etiqueta(q, t.nombre());
    }
    for (const auto& c : m_ctrl->clientes())
    {
        QPointF q = mapa(c.ubicacion());
        p.setPen(Qt::NoPen); p.setBrush(QColor("#27ae60"));
        p.drawEllipse(q, 7, 7);
        etiqueta(q, c.nombre());
    }
    for (const auto& r : m_ctrl->repartidores())
    {
        QPointF q = mapa(r.ubicacion());
        p.setPen(Qt::NoPen); p.setBrush(r.disponible() ? QColor("#e67e22") : QColor("#7f8c8d"));
        p.drawPolygon(QPolygonF({QPointF(q.x(), q.y() - 9), QPointF(q.x() - 8, q.y() + 7), QPointF(q.x() + 8, q.y() + 7)}));
        etiqueta(q, r.nombre());
    }

    p.setPen(Qt::black);
    p.drawText(8, 16, "Azul: tienda   Verde: cliente   Naranja: repartidor libre   Gris: ocupado");
}
