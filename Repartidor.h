#pragma once
#include <QString>
#include "Ubicacion.h"
#include "Vehiculo.h"

class Repartidor
{
public:
    Repartidor() = default;
    Repartidor(int id, const QString& nombre, const Vehiculo& vehiculo,
               const Ubicacion& ubicacion, bool disponible = true)
        : m_id(id), m_nombre(nombre), m_vehiculo(vehiculo),
          m_ubicacion(ubicacion), m_disponible(disponible) {}
    int id() const { return m_id; }
    const QString& nombre() const { return m_nombre; }
    const Vehiculo& vehiculo() const { return m_vehiculo; }
    const Ubicacion& ubicacion() const { return m_ubicacion; }
    bool disponible() const { return m_disponible; }
    void setDisponible(bool d) { m_disponible = d; }
    void setUbicacion(const Ubicacion& u) { m_ubicacion = u; }
private:
    int m_id = 0;
    QString m_nombre;
    Vehiculo m_vehiculo;
    Ubicacion m_ubicacion;
    bool m_disponible = true;
};
