#pragma once
#include <QString>
#include "Ubicacion.h"

class Tienda
{
public:
    Tienda() = default;
    Tienda(int id, const QString& nombre, const Ubicacion& ubicacion)
        : m_id(id), m_nombre(nombre), m_ubicacion(ubicacion) {}
    int id() const { return m_id; }
    const QString& nombre() const { return m_nombre; }
    const Ubicacion& ubicacion() const { return m_ubicacion; }
private:
    int m_id = 0;
    QString m_nombre;
    Ubicacion m_ubicacion;
};
