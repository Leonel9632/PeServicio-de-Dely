#pragma once
#include <QString>

class ItemOrden
{
public:
    ItemOrden() = default;
    ItemOrden(const QString& producto, int cantidad, double precio)
        : m_producto(producto), m_cantidad(cantidad), m_precio(precio) {}
    const QString& producto() const { return m_producto; }
    int cantidad() const { return m_cantidad; }
    double precio() const { return m_precio; }
    double subtotal() const { return m_cantidad * m_precio; }
    void sumarCantidad(int n) { m_cantidad += n; }
private:
    QString m_producto;
    int m_cantidad = 0;
    double m_precio = 0.0;
};
