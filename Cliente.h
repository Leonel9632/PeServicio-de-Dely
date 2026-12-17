#pragma once
#include <QString>
#include "Ubicacion.h"

class Cliente
{
public:
    Cliente() = default;
    Cliente(int id, const QString& nombre, const QString& telefono, const Ubicacion& ubicacion)
        : m_id(id), m_nombre(nombre), m_telefono(telefono), m_ubicacion(ubicacion) {}
    int id() const { return m_id; }
    const QString& nombre() const { return m_nombre; }
    const QString& telefono() const { return m_telefono; }
    const Ubicacion& ubicacion() const { return m_ubicacion; }
private:
    int m_id = 0;
    QString m_nombre;
    QString m_telefono;
    Ubicacion m_ubicacion;
};
