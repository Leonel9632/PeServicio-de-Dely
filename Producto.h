#pragma once
#include <QString>

class Producto
{
public:
    Producto() = default;
    Producto(int id, int idTienda, const QString& nombre, double precio, bool disponible = true)
        : m_id(id), m_idTienda(idTienda), m_nombre(nombre), m_precio(precio), m_disponible(disponible) {}
    int id() const { return m_id; }
    int idTienda() const { return m_idTienda; }
    const QString& nombre() const { return m_nombre; }
    double precio() const { return m_precio; }
    bool disponible() const { return m_disponible; }
private:
    int m_id = 0;
    int m_idTienda = 0;
    QString m_nombre;
    double m_precio = 0.0;
    bool m_disponible = true;
};
