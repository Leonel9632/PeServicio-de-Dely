#pragma once
#include <vector>
#include <numeric>
#include <algorithm>
#include <QString>
#include <QStringList>
#include "ItemOrden.h"

class Orden
{
public:
    static constexpr int MAX_ITEMS = 10;

    static const QStringList& fases()
    {
        static const QStringList f{"Pendiente", "Preparando", "En camino", "Entregado"};
        return f;
    }

    Orden() = default;
    Orden(int id, int idCliente, int idTienda)
        : m_id(id), m_idCliente(idCliente), m_idTienda(idTienda) {}

    int id() const { return m_id; }
    int idCliente() const { return m_idCliente; }
    int idTienda() const { return m_idTienda; }
    int idRepartidor() const { return m_idRepartidor; }
    const QString& estado() const { return m_estado; }
    double distancia() const { return m_distancia; }
    double tarifa() const { return m_tarifa; }
    const std::vector<ItemOrden>& items() const { return m_items; }

    double subtotal() const
    {
        return std::accumulate(m_items.begin(), m_items.end(), 0.0,
            [](double acc, const ItemOrden& i) { return acc + i.subtotal(); });
    }
    double total() const { return subtotal() + m_tarifa; }

    void setId(int id) { m_id = id; }
    void setEstado(const QString& e) { m_estado = e; }
    void asignarEnvio(int idRepartidor, double distancia, double tarifa)
    {
        m_idRepartidor = idRepartidor;
        m_distancia = distancia;
        m_tarifa = tarifa;
    }

    bool agregarItem(const ItemOrden& item)
    {
        auto it = std::find_if(m_items.begin(), m_items.end(),
            [&](const ItemOrden& x) { return x.producto() == item.producto(); });
        if (it != m_items.end()) { it->sumarCantidad(item.cantidad()); return true; }
        if (static_cast<int>(m_items.size()) >= MAX_ITEMS) return false;
        m_items.push_back(item);
        return true;
    }
    void quitarItem(size_t indice)
    {
        if (indice < m_items.size()) m_items.erase(m_items.begin() + indice);
    }
    void vaciar() { m_items.clear(); }

    bool avanzarEstado()
    {
        int i = fases().indexOf(m_estado);
        if (i < 0 || i >= fases().size() - 1) return false;
        m_estado = fases().at(i + 1);
        return true;
    }

    QString serializar() const
    {
        QStringList its;
        for (const auto& i : m_items)
            its << QString("%1:%2:%3").arg(i.producto()).arg(i.cantidad()).arg(i.precio(), 0, 'f', 2);
        return QString("%1|%2|%3|%4|%5|%6|%7|%8|%9")
            .arg(m_id).arg(m_idCliente).arg(m_idTienda).arg(m_idRepartidor)
            .arg(m_estado).arg(m_distancia, 0, 'f', 4).arg(m_tarifa, 0, 'f', 2)
            .arg(subtotal(), 0, 'f', 2).arg(its.join(";"));
    }

    static Orden deserializar(const QString& linea, bool* ok = nullptr)
    {
        if (ok) *ok = false;
        const QStringList c = linea.split('|');
        if (c.size() < 9) return Orden();
        bool a, b, d, e, f, g;
        Orden o(c[0].toInt(&a), c[1].toInt(&b), c[2].toInt(&d));
        int idRep = c[3].toInt(&e);
        double dist = c[5].toDouble(&f);
        double tar = c[6].toDouble(&g);
        if (!(a && b && d && e && f && g) || !fases().contains(c[4])) return Orden();
        o.asignarEnvio(idRep, dist, tar);
        o.m_estado = c[4];
        if (!c[8].isEmpty())
        {
            for (const QString& txt : c[8].split(';'))
            {
                const QStringList p = txt.split(':');
                if (p.size() != 3) return Orden();
                o.agregarItem(ItemOrden(p[0], p[1].toInt(), p[2].toDouble()));
            }
        }
        if (ok) *ok = true;
        return o;
    }

private:
    int m_id = 0;
    int m_idCliente = 0;
    int m_idTienda = 0;
    int m_idRepartidor = 0;
    QString m_estado = "Pendiente";
    double m_distancia = 0.0;
    double m_tarifa = 0.0;
    std::vector<ItemOrden> m_items;
};
